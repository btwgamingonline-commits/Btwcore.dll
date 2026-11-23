import importlib.util
import json
from pathlib import Path
import struct
import tempfile
import unittest

spec=importlib.util.spec_from_file_location('catalog',Path(__file__).parents[1]/'tools/quest_catalog.py')
c=importlib.util.module_from_spec(spec);spec.loader.exec_module(c)
D=c.DependencyIndex
def z(value):return value.encode('cp1251')+b'\0'
def root(index,plugin='Base.esm',masters=()):
    index.consume(b'TES3',0,[(b'MAST',z(v))for v in masters],0,plugin)
def cell(refs,name='Комната',grid=None):
    return [(b'NAME',z(name)),(b'DATA',struct.pack('<Iii',0 if grid else 1,*(grid or (0,0))))]+refs
def ref(raw,ident='Предмет',xyz=(1,2,3),deleted=False):
    value=[(b'FRMR',struct.pack('<I',raw)),(b'NAME',z(ident)),(b'DATA',struct.pack('<6f',*xyz,0,0,1))]
    return value+([(b'DELE',b'')]if deleted else[])

class Tests(unittest.TestCase):
    def index(self,scoped=False):return D(c.decode,c.norm,c.tokens,'cp1251',scoped_references=scoped)
    def test_reference_origin_survives_master_override(self):
        d=self.index();root(d)
        d.consume(b'CELL',0,cell(ref(12)),100,'Base.esm')
        root(d,'Patch.esp',['Base.esm'])
        d.consume(b'CELL',0,cell(ref(0x0100000c,xyz=(4,5,6))),200,'Patch.esp')
        self.assertEqual(len(d.references),1)
        r=d.references['base.esm:12'];self.assertEqual(r['position'],[4,5,6]);self.assertEqual(r['origin_plugin'],'Base.esm')
    def test_scoped_references_and_partial_master_override(self):
        d=self.index(scoped=True);root(d)
        d.consume(b'CELL',0,cell(ref(12,ident='Первый'),name='Первая'),100,'Base.esm')
        d.consume(b'CELL',0,cell(ref(12,ident='Второй',xyz=(7,8,9)),name='Вторая'),200,'Base.esm')
        first='interior:Первая|base.esm:12';second='interior:Вторая|base.esm:12'
        self.assertEqual(len(d.references),2)
        self.assertEqual(d.references[first]['id'],'Первый')
        self.assertEqual(d.references[second]['id'],'Второй')
        root(d,'Patch.esp',['Base.esm'])
        partial=[(b'FRMR',struct.pack('<I',0x0100000c)),(b'DATA',struct.pack('<6f',4,5,6,0,0,0))]
        d.consume(b'CELL',0,cell(partial,name='Первая'),300,'Patch.esp')
        self.assertEqual(len(d.references),2)
        self.assertEqual(d.references[first]['id'],'Первый')
        self.assertEqual(d.references[first]['position'],[4,5,6])
        self.assertEqual(d.references[first]['origin_plugin'],'Base.esm')
        self.assertEqual(d.references[first]['override_plugin'],'Patch.esp')
        self.assertEqual(d.references[second]['id'],'Второй')
        self.assertEqual(d.references[second]['position'],[7,8,9])
    def test_cell_header_and_reference_positions_are_distinct(self):
        d=self.index();root(d)
        d.consume(b'CELL',0,cell(ref(1),grid=(-2,3)),0,'Base.esm')
        self.assertEqual(d.references['base.esm:1']['cell'],'exterior:-2,3')
        self.assertEqual(d.cells['exterior:-2,3']['grid'],[-2,3])
    def test_deleted_references_and_moved_targets_are_recorded(self):
        d=self.index();root(d)
        data=cell([(b'MVRF',struct.pack('<I',1)),(b'CNDT',struct.pack('<ii',8,-9))]+ref(1,deleted=True))
        d.consume(b'CELL',0,data,0,'Base.esm')
        self.assertTrue(d.references['base.esm:1']['deleted'])
        self.assertEqual(d.moves['base.esm:1']['grid'],[8,-9])
    def test_inventory_and_leveled_ids_preserved(self):
        d=self.index();root(d)
        npc=[(b'NAME',z('NPC')),(b'FNAM',z('Некромант')),(b'SCRI',z('QuestScript')),
             (b'NPCO',struct.pack('<i',-2)+z('Меч').ljust(32,b'\0')),(b'NPCS',z('Spell'))]
        d.consume(b'NPC_',0,npc,0,'Base.esm')
        self.assertEqual(d.entities['npc']['inventory'],[{'id':'Меч','count':-2}])
        d.consume(b'LEVI',0,[(b'NAME',z('Loot')),(b'INAM',z('Меч'))],0,'Base.esm')
        self.assertEqual(d.entities['loot']['leveled_members'],['Меч'])
    def test_exact_identifier_matching_and_comments(self):
        d=self.index();known={'npc','red sword','timer'}
        self.assertEqual(d.referenced('NPC->AddItem "red sword" 1 ; timer\nset timer.day to 1',known),known)
        self.assertEqual(d.referenced('"npc other"',known),set())
    def test_script_literal_and_dynamic_coordinates_are_not_confused(self):
        d=self.index();ops=d.operations('SCPT:t','NPC->PositionCell 1, -2, 3, 90, "Балмора"\nNPC->Position x y z 0')
        self.assertEqual(ops[0]['literal_position'],[1,-2,3]);self.assertEqual(ops[0]['cell_name'],'Балмора')
        self.assertNotIn('literal_position',ops[1]);self.assertEqual(ops[0]['target'],'NPC')
    def test_script_rotation_units_follow_explicit_target(self):
        d=self.index();ops=d.operations('SCPT:t','NPC->PositionCell 1 2 3 5400 "Балмора"\nPlayer->Position 4 5 6 90\nPosition 7 8 9 5400')
        self.assertEqual(ops[0]['rotation_argument'],5400)
        self.assertEqual(ops[0]['rotation_z_degrees'],90)
        self.assertEqual(ops[0]['cell_name'],'Балмора')
        self.assertEqual(ops[1]['rotation_argument'],90)
        self.assertEqual(ops[1]['rotation_z_degrees'],90)
        self.assertIsNone(ops[2]['target'])
        self.assertEqual(ops[2]['rotation_argument'],5400)
        self.assertEqual(ops[2]['rotation_units'],'degrees_for_player_arcminutes_for_other_references')
        self.assertNotIn('rotation_z_degrees',ops[2])
    def test_malformed_and_nonfinite_positions_fail_closed(self):
        d=self.index();root(d)
        with self.assertRaises(ValueError):d.consume(b'CELL',0,cell(ref(1,xyz=(float('nan'),0,0))),0,'Base.esm')
        with self.assertRaises(ValueError):d.consume(b'NPC_',0,[(b'NAME',z('npc')),(b'NPCO',b'bad')],0,'Base.esm')

if __name__=='__main__':unittest.main()
