import importlib.util
import json
from pathlib import Path
import struct
import tempfile
import unittest

spec=importlib.util.spec_from_file_location('catalog',Path(__file__).parents[1]/'tools/quest_catalog.py')
c=importlib.util.module_from_spec(spec);spec.loader.exec_module(c)
def rec(name,subs):return c.pack_record(name,b''.join(c.pack_sub(k,v)for k,v in subs))
def z(s):return s.encode('cp1251')+b'\0'
def header(master=None):
    subs=[(b'HEDR',bytes(300))]
    if master:subs += [(b'MAST',z(master)),(b'DATA',bytes(8))]
    return rec(b'TES3',subs)
def dialog():return rec(b'DIAL',[(b'NAME',z('Test_Quest')),(b'DATA',b'\4')])
def info(ident='one',text='Запись',previous='',nxt='',deleted=False):
    subs=[(b'INAM',z(ident)),(b'PNAM',z(previous)),(b'NNAM',z(nxt)),(b'DATA',struct.pack('<ii4b',4,10,0,0,0,0)),(b'NAME',z(text))]
    if deleted:subs += [(b'DELE',bytes(4))]
    return rec(b'INFO',subs)

class Tests(unittest.TestCase):
    def setUp(self):self.tmp=tempfile.TemporaryDirectory();self.root=Path(self.tmp.name)
    def tearDown(self):self.tmp.cleanup()
    def put(self,name,data):p=self.root/name;p.write_bytes(data);return p
    def test_cp1251_and_readonly(self):
        p=self.put('One.esm',header()+dialog()+info());original=p.read_bytes()
        result=c.build([p],self.root/'out');self.assertEqual(result['quests'],1)
        q=json.loads((self.root/'out/audit/quests.json').read_text());self.assertEqual(q[0]['entries'][0]['text'],'Запись')
        self.assertEqual(p.read_bytes(),original)
    def test_info_override_and_delete_in_load_order(self):
        base=self.put('Base.esm',header()+dialog()+info())
        patch=self.put('Patch.esp',header('Base.esm')+dialog()+info(text='Замена'))
        c.build([base,patch],self.root/'out');q=json.loads((self.root/'out/audit/quests.json').read_text())
        self.assertEqual(q[0]['entries'][0]['text'],'Замена')
        patch.write_bytes(header('Base.esm')+dialog()+info(deleted=True));c.build([base,patch],self.root/'out2')
        q=json.loads((self.root/'out2/audit/quests.json').read_text());self.assertEqual(q[0]['entries'],[])
    def test_missing_masters_are_not_reported_as_full_coverage(self):
        p=self.put('Patch.esp',header('Base.esm')+dialog()+info(nxt='external'))
        result=c.build([p],self.root/'out');self.assertEqual(result['missing_masters'][0]['master'],'Base.esm')
        self.assertEqual(result['reliable_transport_managed_quests'],0)
    def test_truncated_record_and_subrecord(self):
        for data in [header()+b'INFO',b'TES3'+struct.pack('<III',100,0,0),rec(b'TES3',[(b'HEDR',b'x')])[:-1]]:
            p=self.put('Broken.esm',data)
            with self.assertRaises(c.FormatError):list(c.records(p))
    def test_header_and_orphan_info(self):
        p=self.put('Empty.esm',b'')
        with self.assertRaises(c.FormatError):list(c.records(p))
        p.write_bytes(header()+info())
        with self.assertRaises(c.FormatError):c.build([p],self.root/'out')
    def test_commands_quotes_comments_and_unknown_functions(self):
        r=c.analyse('Journal "Test_Quest", 10 ; Journal "Other", 20\nplayer->RemoveItem "Some item" 1\nif ( GetDeadCount "NPC" > 0 )\nset currentday to Day',{'day'})
        self.assertEqual(r['quests'],{'test_quest'});self.assertTrue({'inventory','kill','wait'}<=r['categories'])
        self.assertEqual(c.tokens('AddTopic "name;semicolon" ; comment'),['AddTopic','name;semicolon'])
    def test_closed_chain_rejects_gaps_and_cycles(self):
        self.assertTrue(c.closed_chain([{'id':'1','previous':'','next':'2'},{'id':'2','previous':'1','next':''}]))
        self.assertFalse(c.closed_chain([{'id':'1','previous':'','next':'external'}]))
        self.assertFalse(c.closed_chain([{'id':'1','previous':'','next':'1'}]))
    def test_control_plugin_has_only_own_nine_globals(self):
        p=self.root/'Control.esp';c.control_plugin(p);records=list(c.records(p))
        self.assertEqual([r[0]for r in records],[b'TES3']+[b'GLOB']*9)
        self.assertEqual([dict(r[2])[b'NAME'].rstrip(b'\0').decode()for r in records[1:]],['btw_q_nonce','btw_q_ack','btw_q_ready']+['btw_q_key'+str(i)for i in range(4)]+['btw_q_topics_nonce','btw_q_topics_cursor'])

if __name__=='__main__':unittest.main()
