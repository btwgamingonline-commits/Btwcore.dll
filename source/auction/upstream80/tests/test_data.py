from pathlib import Path
import importlib.util, json, tempfile, unittest
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('migrate',ROOT/'source/tools/migrate_legacy.py');migration=importlib.util.module_from_spec(spec);spec.loader.exec_module(migration)

class Data(unittest.TestCase):
 def test_all_1350_ids_and_existing_indexes_preserved(self):
  old=json.loads((ROOT/'legacy/quests_items.original.json').read_text());new=json.loads((ROOT/'server/data/custom/quests_items.json').read_text())
  self.assertEqual(len(new),1350);self.assertEqual([x['refId']for x in new],[x['refId']for x in old])
  for a,b in zip(old,new):
   self.assertEqual(set(b),{'refId','uniqueIndex','cooldown'});self.assertEqual(b['cooldown'],str(a['cooldown']))
   self.assertEqual(b['uniqueIndex'],str(a.get('uniqueIndex','')))
  self.assertEqual(sum(not x['uniqueIndex']for x in new),1047)
 def test_offline_migration_dry_run_backup_and_resume(self):
  with tempfile.TemporaryDirectory()as tmp:
   data=Path(tmp);m=data/'custom/MarketPlace'
   def write(rel,value):p=data/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(json.dumps(value))
   write('player/Alice.json',{'inventory':[]})
   write('custom/quests_items.json',[{'refId':'quest_sword','uniqueIndex':'','cooldown':'1'}])
   write('custom/MarketPlace/HdvList.json',{'alice':[{'refId':'iron_sword','count':1,'price':123,'currency':'gold_001','charge':37}]})
   write('custom/MarketPlace/HdvInv.json',{'alice':[{'refId':'quest_sword','count':1,'price':0}]})
   write('custom/MarketPlace/ItemPrices.json',{'TradeCell':{'0-123':{'price':50,'currency':'arm_orb','owner':'alice'}}})
   original={'entry':{'description':'TradeCell'},'objectData':{'0-123':{'refId':'iron_shield','count':1,'charge':85,'enchantmentCharge':12,'soul':-1},'0-999':{'refId':'plate','count':1}},'packets':{'place':['0-123','0-999'],'delete':[]}}
   write('cell/TradeCell.json',original)
   self.assertEqual(migration.run(data),{'listings':2,'returns':1,'physical':1})
   self.assertEqual(json.loads((data/'cell/TradeCell.json').read_text()),original)
   migration.run(data,True);state=json.loads((m/'BTWAuction1.json').read_text())['state']
   self.assertEqual(len(state['listings']),2);self.assertEqual(len(state['transactions']),1)
   cell=json.loads((data/'cell/TradeCell.json').read_text());self.assertNotIn('0-123',cell['objectData']);self.assertEqual(cell['packets']['place'],['0-999'])
   shield=next(v['item']for v in state['listings'].values()if v['item']['refId']=='iron_shield');self.assertEqual(shield['charge'],85);self.assertEqual(shield['soul'],'')
   self.assertEqual(migration.run(data,True),{'listings':2,'returns':1,'physical':1})
   self.assertEqual(len(list(data.glob('btwauction_backup_*'))),1)
 def test_missing_owner_refuses_before_writing(self):
  with tempfile.TemporaryDirectory()as tmp:
   d=Path(tmp);(d/'custom/MarketPlace').mkdir(parents=True)
   (d/'custom/quests_items.json').write_text('[{"refId":"q"}]')
   (d/'custom/MarketPlace/HdvList.json').write_text('{"unknown":[{"refId":"item","count":1,"price":1}]}')
   with self.assertRaises(ValueError):migration.run(d,True)
   self.assertFalse((d/'.btwauction-migration-plan.json').exists())

if __name__=='__main__':unittest.main()
