import argparse,collections,hashlib,json,re,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'source/tools'))
from quest_catalog import norm,records
DB=json.loads((ROOT/'database/quests_items.expanded.json').read_text(encoding='utf-8'))
ITEMS={norm(x['refId']):x for x in DB['items']}
class QuestItems(unittest.TestCase):
    def test_all_65_imports_survive_with_corrected_ids(self):
        self.assertEqual(sum(x['imported']is not None for x in DB['items']),65)
        self.assertEqual(DB['unresolvedImports'],[])
        self.assertEqual(ITEMS['bk_hanginggardenswasten']['imported']['refId'],'bk_hanginggardenwasten')
        self.assertEqual(ITEMS['bk_divinemetaphysics']['imported']['refId'],'bk_divinemethaphysics')
    def test_database_is_case_consistent_without_duplicate_ids(self):
        self.assertEqual(len(DB['items']),len(ITEMS));self.assertGreater(len(ITEMS),1000)
        self.assertNotIn('gold_001',ITEMS)
        self.assertEqual([norm(x['refId'])for x in DB['items']],sorted(ITEMS))
    def test_skull_index_is_verified_instead_of_imported(self):
        row=ITEMS['misc_skull_llevule'];self.assertEqual(row['imported']['uniqueIndex'],'68421-0')
        self.assertTrue(any(l['uniqueIndex']=='376620-0'and l['kind']=='item'for l in row['locations']))
        compat={norm(r['refId']):r for r in json.loads((ROOT/'database/quests_items.json').read_text())}
        self.assertEqual(compat['misc_skull_llevule']['uniqueIndex'],'376620-0')
        self.assertEqual(compat['misc_skull_llevule']['originalUniqueIndex'],'68421-0')
    def test_full_reverse_inventory_index_finds_creature_and_container(self):
        self.assertTrue(any(x['refId']=='wraith_sul_senipul'and x['kind']=='npc'for x in ITEMS['bonebiter_bow_unique']['locations']))
        self.assertTrue(any(x['refId']=='caryarel_barrel'and x['kind']=='container'for x in ITEMS['misc_lw_bowl_chapel']['locations']))
    def test_unplaced_item_has_no_made_up_coordinates(self):
        self.assertEqual(ITEMS['devil_tanto_tgamg']['locations'],[])
        self.assertTrue(ITEMS['devil_tanto_tgamg']['unlocated'])
    def test_rules_are_active_only_and_item_names_resolve(self):
        for r in DB['rules']:
            self.assertIn(r['item'],ITEMS);self.assertGreater(r['stage'],0);self.assertGreater(r['needed'],0)
            for q,op,v in r['conditions']:self.assertGreater(q,0);self.assertIn(op,range(6));self.assertIsInstance(v,int)
        self.assertLess(len(DB['rules']),20000) # catch accidental topic-wide Cartesian product
    def test_choice_requirements_and_unfiltered_handins_are_preserved(self):
        active={r['item']for r in DB['rules']}
        self.assertTrue({'shadow_shield','misc_goblet_dagoth','bk_sottildescodebook','bk_ajira1','bk_ajira2'}<=active)
        for key in ['shadow_shield','misc_goblet_dagoth']:
            self.assertTrue(any(r['item']==key and r['source'].startswith('INFO:')for r in DB['rules']))
    def test_every_location_has_explicit_source_identity(self):
        for row in DB['items']:
            seen=set()
            for loc in row['locations']:
                self.assertEqual(loc['uniqueIndex'],str(loc['originIndex'])+'-0')
                self.assertEqual(loc['reference'],norm(loc['originPlugin'])+':'+str(loc['originIndex']))
                self.assertEqual(len(loc['position']),3)
                self.assertIn(loc['kind'],('item','npc','container'))
                pair=(loc['reference'],loc['kind']);self.assertNotIn(pair,seen);seen.add(pair)
    def test_map_extension_keeps_existing_targets_and_profile(self):
        report=json.loads((ROOT/'validation/item_map_catalog.json').read_text())
        self.assertEqual(report['originalTargets'],6383);self.assertGreater(report['itemTargets'],1000)
        self.assertEqual(report['profileDigest'],DB['profileDigest'])
    def test_client_resources_are_transparent_and_distinct(self):
        from PIL import Image
        path=ROOT/'client/Data Files/textures/btwquest';im=Image.open(path/'quest_item.png')
        self.assertEqual(im.size,(32,32));self.assertEqual(im.mode,'RGBA')
        self.assertEqual(im.getpixel((0,0))[3],0)
        self.assertNotEqual((path/'quest_item.png').read_bytes(),(path/'giver_available.png').read_bytes())
    def test_server_drop_plan_is_bounded_and_separate_from_acquisition(self):
        s=(ROOT/'server/scripts/custom/btwQuestItems.lua').read_text()
        self.assertIn('planDestroy',s);self.assertNotIn('registerValidator(\'OnObjectActivate\'',s)
        self.assertNotIn('AddItem',s)
    def test_all_known_items_have_audit_provenance(self):
        for row in DB['items']:
            self.assertTrue(row['imported']or row['evidence'])
            self.assertIn(row['recordType'],('MISC','WEAP','ARMO','CLOT','REPA','APPA','LOCK','PROB','INGR','BOOK','ALCH','LIGH'))
if __name__=='__main__':unittest.main()
