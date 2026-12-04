import hashlib,json,os,re,struct,sys,unittest,zlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'source/tools'))
from quest_catalog import records,norm,tokens
from quest_alternatives import redirect_text
PLAN=json.loads((ROOT/'source/quests/alternatives_073.json').read_text())
ROWS=PLAN['cases']+PLAN['supplementalRules']
REDIRECTS={(r['quest'],r['index']):r for r in ROWS if r['action']=='redirect'}
def text(v):return v.rstrip(b'\0').decode('cp1251')
class Alternatives(unittest.TestCase):
 def test_exact_scope_text_and_no_unresolved_rows(self):
  self.assertEqual(len(PLAN['cases']),153);self.assertEqual(len({r['quest']for r in PLAN['cases']}),93)
  self.assertEqual(len({(r['quest'],r['index'])for r in ROWS}),155)
  for r in ROWS:
   self.assertEqual(hashlib.sha256(r['text'].encode()).hexdigest(),r['sourceTextSHA256'])
   self.assertIn(r['action'],('redirect','retain_continue','retain_success','resolve_at_source'))
   self.assertGreater(len(r['explanation']),40);r['explanation'].encode('cp1251')
   self.assertNotIn('TODO',r['explanation'])
 def test_bridge_uses_explicit_reset_and_never_executes_rewards(self):
  source='\tJournal "TR_m2_TM_Vendetta" 200\r\n';out,edits=redirect_text(source,REDIRECTS)
  lines=[tokens(s)for s in out.splitlines()]
  self.assertEqual(lines,[['Journal','tr_m2_tm_vendetta','200'],['SetJournalIndex','tr_m2_tm_vendetta','15'],['Journal','tr_m2_tm_vendetta','15']])
  self.assertEqual(len(edits),1);self.assertEqual(redirect_text(out,REDIRECTS),(out,[]))
  untouched='; Journal "TR_m2_TM_Vendetta" 200\nif ( GetJournalIndex "TR_m2_TM_Vendetta" == 200 )\n'
  self.assertEqual(redirect_text(untouched,REDIRECTS),(untouched,[]))
  for r in REDIRECTS.values():
   for command in r.get('commands',[]):self.assertTrue(command.lower().startswith(('stopscript ','set ')))
 def test_every_note_and_neutral_target_is_an_actual_journal_record(self):
  seen={};topic=None;targets={(r['targetQuest'],r['targetIndex']):r['targetText']for r in ROWS if r.get('targetText')}
  targets.update({(r['quest'],r['index']):r['text']for r in PLAN['targetTextOverrides']})
  for tag,flags,ss,off in records(ROOT/'source/legacy_plugins/BTWQuestAlternatives.esp.bin'):
   d=dict(ss)
   if tag==b'DIAL':topic=norm(text(d[b'NAME']))
   elif tag==b'INFO'and topic:
    stage=struct.unpack_from('<i',d[b'DATA'],4)[0]
    if b'QSTN'in d:continue
    seen[topic,stage]=d
  for r in ROWS:
   key=(r['quest'],r['index']);d=seen[key]
   self.assertEqual(text(d[b'NAME']),targets.get(key,r['explanation']))
   self.assertEqual(b'QSTF'in d,r['finished'])
   self.assertEqual(b'QSTR'in d,not r['finished'])
  for key,wanted in targets.items():self.assertEqual(text(seen[key][b'NAME']),wanted)
 def test_reclassified_stages_are_not_blocked_by_native_or_server_policy(self):
  failure=json.loads((ROOT/'source/quests/nonfailure_policy.json').read_text());blocked={(r['quest'],r['index'])for r in failure['failures']}
  self.assertEqual(len(blocked),917);self.assertEqual(failure['uncertain'],[])
  self.assertFalse(blocked&{(r['quest'],r['index'])for r in ROWS})
  for r in REDIRECTS.values():self.assertNotIn((r['targetQuest'],r['targetIndex']),blocked)
  self.assertIn('#define QF_COUNT 917u',(ROOT/'source/native/failure_catalog.h').read_text())
 def test_crc_and_no_world_records(self):
  req={k:v for row in json.loads((ROOT/'server/data/requiredDataFiles.BTWQuest.example.json').read_text())for k,v in row.items()}
  self.assertEqual(req,{'BTWQuest.esp':['0x%08X'%(zlib.crc32((ROOT/'client/BTWQuest.esp').read_bytes())&0xffffffff)]})
  self.assertTrue({t for t,_,_,_ in records(ROOT/'source/legacy_plugins/BTWQuestAlternatives.esp.bin')}<={b'TES3',b'DIAL',b'INFO',b'SCPT'})
 def test_safe_side_effect_guards(self):
  scripts={};infos={};topic=None
  for t,f,ss,o in records(ROOT/'source/legacy_plugins/BTWQuestAlternatives.esp.bin'):
   d=dict(ss)
   if t==b'DIAL':topic=norm(text(d[b'NAME']))
   elif t==b'SCPT':scripts[norm(text(d[b'SCHD'][:32]))]=text(d[b'SCTX'])
   elif t==b'INFO':infos[topic,text(d[b'INAM'])]=text(d.get(b'BNAM',b''))
  self.assertNotIn('SetHealth 0',scripts['jeleenscript'])
  self.assertIn('GetJournalIndex TR_m4_MG_Ando_2 >= 100',scripts['tr_m4_mg_shockballsc'])
  for key in [('greeting 1','260930317475530310'),('материальные блага','173629641422024622')]:
   self.assertNotIn('startcombat',infos[key].lower());self.assertNotIn('setfight 100',infos[key].lower())
  self.assertIn('GetDeadCount "TR_m2_Laalalvo_Irano"',scripts['tr_m2_q_29_2_ass1script'])
 @unittest.skipUnless(os.getenv('BTW_QUEST_TEST_PLUGINS'),'original masters not supplied')
 def test_original_links_locals_and_unmodified_fields(self):
  original={};topic=None;wanted=json.loads((ROOT/'validation/quest_alternatives_audit.json').read_text())['patches'];names={r['source']for r in wanted}
  paths=[Path(os.environ['BTW_QUEST_TEST_PLUGINS'])/n for n in ['Morrowind.esm','Tribunal.esm','Bloodmoon.esm','Tamriel_Data.esm','TR_Mainland.esm']]+[ROOT/'source/legacy_plugins'/(n+'.bin') for n in ['BTWQuestSimple.esp','BTWQuestAdventures.esp','BTWQuestControl.esp','BTWQuestPolicy.esp']]
  for path in paths:
   for tag,flags,ss,off in records(path):
    d=dict(ss)
    if tag==b'DIAL':topic=norm(text(d[b'NAME']))
    elif tag==b'SCPT':key='SCPT:'+norm(text(d[b'SCHD'][:32]));original[key]=ss
    elif tag==b'INFO':key='INFO:'+topic+':'+text(d[b'INAM']);
    else:continue
    if tag==b'INFO'and key in names:original[key]=ss
  for tag,flags,ss,off in records(ROOT/'source/legacy_plugins/BTWQuestAlternatives.esp.bin'):
   d=dict(ss)
   if tag==b'DIAL':topic=norm(text(d[b'NAME']));continue
   if tag not in(b'SCPT',b'INFO'):continue
   key='SCPT:'+norm(text(d[b'SCHD'][:32]))if tag==b'SCPT'else'INFO:'+topic+':'+text(d[b'INAM']);old=dict(original[key])
   fields=(b'SCVR',)if tag==b'SCPT'else(b'INAM',b'PNAM',b'NNAM',b'DATA',b'ONAM',b'RNAM',b'CNAM',b'FNAM',b'ANAM',b'DNAM')
   for field in fields:self.assertEqual(old.get(field),d.get(field),(key,field))
   if tag==b'SCPT':self.assertEqual(old[b'SCHD'][:44],d[b'SCHD'][:44]);self.assertEqual(d[b'SCDT'],b'')
if __name__=='__main__':unittest.main()
