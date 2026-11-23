import json,os,re,struct,sys,unittest,zlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'source/tools'))
from quest_catalog import records,norm
from quest_policy import VALUE,zero_value,rewrite,cell_item_metadata
DB=json.loads((ROOT/'database/quests_items.expanded.json').read_text());PLAN=json.loads((ROOT/'source/quests/nonfailure_policy.json').read_text());FAIL={}
for row in PLAN['failures']:FAIL.setdefault(row['quest'],{})[row['index']]=True
class Policy(unittest.TestCase):
 def test_all_item_values_are_native_overrides(self):
  seen=set()
  for tag,flags,ss,off in records(ROOT/'source/legacy_plugins/BTWQuestPolicy.esp.bin'):
   if tag not in VALUE:continue
   d=dict(ss);field,at,width,size=VALUE[tag];self.assertEqual(len(d[field]),size);self.assertEqual(d[field][at:at+width],bytes(width));seen.add(norm(d[b'NAME'].rstrip(b'\0').decode('cp1251')))
   if tag==b'ALCH':self.assertEqual(d[field][8:12],bytes(4))
  self.assertEqual(seen,{norm(i['refId'])for i in DB['items']})
  for row in DB['items']:self.assertEqual(row['value'],0);self.assertEqual(row['dropPolicy'],'destroy_server_authoritative')
 def test_clothing_preserves_two_byte_enchantment(self):
  self.assertEqual(zero_value(b'CLOT',[(b'CTDT',struct.pack('<ifHH',8,.1,600,75))])[0][1],struct.pack('<ifHH',8,.1,0,75))
 def test_failure_rules_preserve_successful_kills_and_reviewed_alternatives(self):
  text='Journal "mg_apprentice" 200\nJournal "mg_apprentice" 100\nJournal "da_sheogorath" 70\nPCExpell "mages guild"\n; PCExpell ignored\n';out,edits=rewrite(text,FAIL);self.assertEqual(len(edits),2)
  self.assertIn('Journal "mg_apprentice" 100',out);self.assertIn('Journal "da_sheogorath" 70',out);self.assertIn('; PCExpell ignored',out)
  for q,i in [('bm_trial',100),('hr_oldflame',101),('b4_warloverkill',1),('mv_strayedpilgrim',29),('tr_m1_pt_mai_3',202),('hr_findtharen',50),('hr_shishireport',30),('tr_m4_fg_mapb',40)]:self.assertNotIn(i,FAIL.get(q,{}),(q,i))
  self.assertGreater(len(PLAN['failures']),900)
 def test_static_soul_and_charge_metadata_are_preserved(self):
  soul='крылатый сумрак';subs=[(b'NAME',b'Test Cell\0'),(b'DATA',struct.pack('<Iii',1,0,0)),(b'FRMR',struct.pack('<I',0x0100002a)),(b'NAME',b'Misc_SoulGem_Grand\0'),(b'INTV',struct.pack('<i',25)),(b'XCHG',struct.pack('<f',1.5)),(b'XSOL',soul.encode('cp1251')+b'\0')]
  result=cell_item_metadata(subs,'TR_Mainland.esm',['Morrowind.esm'],{'misc_soulgem_grand'})
  self.assertEqual(result,[(('interior:test cell','morrowind.esm:42'),{'charge':25,'enchantmentCharge':1.5,'soul':soul})])
  self.assertEqual(cell_item_metadata(subs,'TR_Mainland.esm',['Morrowind.esm'],{'other'}),[])
 def test_no_world_placement_or_npc_record_is_replaced(self):
  self.assertTrue({t for t,_,_,_ in records(ROOT/'source/legacy_plugins/BTWQuestPolicy.esp.bin')}<={b'TES3',*VALUE,b'SCPT',b'DIAL',b'INFO'})
 def test_version_global_and_crc(self):
  globals_={dict(ss)[b'NAME'].rstrip(b'\0')for t,_,ss,_ in records(ROOT/'source/legacy_plugins/BTWQuestControl.esp.bin')if t==b'GLOB'};self.assertIn(b'btw_q_items_version',globals_)
  req={k:v for row in json.loads((ROOT/'server/data/requiredDataFiles.BTWQuest.example.json').read_text())for k,v in row.items()}
  self.assertEqual(req,{'BTWQuest.esp':['0x%08X'%(zlib.crc32((ROOT/'client/BTWQuest.esp').read_bytes())&0xffffffff)]})
 def test_personal_source_index_is_exact_and_sharded(self):
  shards=[json.loads((ROOT/'server/data/btwquest_pickups'/('%02x.json'%i)).read_text())for i in range(256)];seen=set();origins=0
  for i,shard in enumerate(shards):
   for uid,rows in shard.items():
    self.assertEqual(int(uid.split('-')[0])%256,i);self.assertTrue(uid.endswith('-0'))
    for row in rows:
     identity=(uid,norm(row['cell']),norm(row['owner']),row['kind']);self.assertNotIn(identity,seen);seen.add(identity)
     self.assertEqual(len(row['pos']),3)
     for item,qty in row['items'].items():self.assertIn(int(item),range(1,len(DB['items'])+1));self.assertGreater(qty,0)
  self.assertGreater(len(seen),100000)
  for item,row in enumerate(DB['items'],1):
   for loc in row['locations']:
    qty=int(loc['quantity'])
    if qty<=0:continue
    source=next(v for v in shards[int(loc['originIndex'])%256][loc['uniqueIndex']]if norm(v['cell'])==norm(loc['cell'])and norm(v['owner'])==norm(loc['refId']))
    self.assertEqual(source['items'][str(item)],qty);origins+=1
  self.assertGreater(origins,len(seen))
 @unittest.skipUnless(os.getenv('BTW_QUEST_TEST_PLUGINS'),'original master path not supplied')
 def test_master_fields_locals_info_links_and_all_failure_writers(self):
  master=Path(os.environ['BTW_QUEST_TEST_PLUGINS']);ids={norm(i['refId'])for i in DB['items']};original={};scripts={};infos={};oldScripts={};oldInfos={};topic=None
  paths=[master/n for n in ['Morrowind.esm','Tribunal.esm','Bloodmoon.esm','Tamriel_Data.esm','TR_Mainland.esm']]+[ROOT/'source/legacy_plugins/BTWQuestSimple.esp.bin',ROOT/'source/legacy_plugins/BTWQuestAdventures.esp.bin',ROOT/'source/legacy_plugins/BTWQuestPolicy.esp.bin']
  for path in paths:
   policy=path.name.removesuffix('.bin')=='BTWQuestPolicy.esp'
   for tag,flags,ss,off in records(path):
    d=dict(ss);deleted=b'DELE'in d or bool(flags&0x20)
    if tag in VALUE and b'NAME'in d and norm(d[b'NAME'].rstrip(b'\0').decode('cp1251'))in ids:
     ident=norm(d[b'NAME'].rstrip(b'\0').decode('cp1251'))
     if policy:self.assertEqual(ss,zero_value(tag,original[ident]))
     else:original[ident]=ss
    elif tag==b'SCPT':
     key=norm(d[b'SCHD'][:32].rstrip(b'\0').decode('cp1251'))
     if not policy:oldScripts[key]=d
     else:self.assertEqual(d.get(b'SCVR'),oldScripts[key].get(b'SCVR'));self.assertEqual(d[b'SCHD'][:44],oldScripts[key][b'SCHD'][:44])
     if deleted:scripts.pop(key,None)
     else:scripts[key]=d.get(b'SCTX',b'').rstrip(b'\0').decode('cp1251')
    elif tag==b'DIAL':topic=norm(d[b'NAME'].rstrip(b'\0').decode('cp1251'))
    elif tag==b'INFO':
     key=(topic,d[b'INAM'])
     if not policy:oldInfos[key]=d
     else:
      for field in (b'INAM',b'PNAM',b'NNAM',b'DATA',b'NAME',b'ONAM',b'QSTF',b'QSTR'):self.assertEqual(d.get(field),oldInfos[key].get(field),(key,field))
     if deleted:infos.pop(key,None)
     else:infos[key]=d.get(b'BNAM',b'').rstrip(b'\0').decode('cp1251')
  for key,text in list(scripts.items())+list(infos.items()):self.assertEqual(rewrite(text,FAIL)[1],[],key)
if __name__=='__main__':unittest.main()
