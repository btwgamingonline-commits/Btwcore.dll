import hashlib
import json
from pathlib import Path
import sys
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from quest_catalog import records,norm,closed_chain
ROOT=Path(__file__).resolve().parents[2]

class Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data=json.loads((ROOT/'source/content/adventures.json').read_text())
        cls.resources=json.loads((ROOT/'source/content/resource_index.json').read_text())
        cls.world=json.loads((ROOT/'source/content/world_index.json').read_text())
        for d in cls.data['documents']:cls.resources[norm(d['id'])]={'id':d['id'],'name':d['title'],'type':'BOOK','script':''}
        cls.byid={q['id']:q for q in cls.data['quests']}

    def test_counts_and_honest_content_categories(self):
        d=self.data;self.assertEqual(len(d['quests']),468);self.assertEqual(len(d['areas']),36)
        self.assertEqual(sum(q['kind']=='contract'for q in d['quests']),216)
        self.assertEqual(sum(q['kind']=='story'for q in d['quests']),144)
        self.assertEqual(sum(q['hidden']for q in d['quests']),36)
        self.assertEqual(sum(q['kind']=='deep'for q in d['quests']),72)
        self.assertEqual(len({q['arc']for q in d['quests']if q.get('arc')}),24)

    def test_new_journals_topics_and_books_without_world_or_script_overrides(self):
        journals=[];ids=set();info=0;topic=False;givers=set();books=set()
        for tag,flags,subs,_ in records(ROOT/'source/legacy_plugins/BTWQuestAdventures.esp.bin'):
            self.assertIn(tag,(b'TES3',b'DIAL',b'INFO',b'BOOK'));self.assertEqual(flags,0)
            d=dict(subs)
            if tag==b'DIAL':
                name=d[b'NAME'].rstrip(b'\0').decode('cp1251')
                self.assertNotIn(name,ids);ids.add(name);topic=d[b'DATA']==b'\x00'
                if topic:self.assertEqual(name,self.data['topic'])
                else:self.assertTrue(name.startswith('btw_ad_'));journals.append(name);self.assertEqual(d[b'DATA'],b'\x04')
            if tag==b'INFO':
                info+=1;self.assertNotIn(b'BNAM',d)
                raw=d[b'NAME'].rstrip(b'\0');self.assertEqual(raw.decode('cp1251').encode('cp1251'),raw)
                if topic:
                    self.assertEqual(d[b'DATA'],bytes(8)+bytes([255,255,255,0]))
                    givers.add(norm(d[b'ONAM'].rstrip(b'\0').decode('cp1251')))
            if tag==b'BOOK':
                import struct
                ident=d[b'NAME'].rstrip(b'\0').decode();books.add(ident)
                self.assertTrue(ident.startswith('btw_ad_d'));self.assertNotIn(b'SCRI',d);self.assertNotIn(b'ENAM',d)
                weight,value,scroll,skill,enchant=struct.unpack('<fiiii',d[b'BKDT'])
                self.assertLess(weight,0.11);self.assertEqual((value,scroll,skill,enchant),(0,0,-1,0))
                self.assertTrue(d[b'MODL']);self.assertTrue(d[b'ITEX']);self.assertTrue(d[b'TEXT'])
        self.assertEqual(set(journals),set(self.byid));self.assertGreater(info,1500)
        self.assertEqual(givers,set(self.data['givers']));self.assertEqual(books,{d['id']for d in self.data['documents']})

    def test_all_items_exist_and_no_scripted_rewards_or_consumables(self):
        for q in self.data['quests']:
            for id,n in q['reward'].items():
                self.assertIn(norm(id),self.resources);self.assertFalse(self.resources[norm(id)]['script'])
                self.assertIsInstance(n,int);self.assertGreater(n,0);self.assertLessEqual(n,1000)
            for s in q['steps']:
                for id,n in s.get('items',s.get('alternative',{})).items():
                    self.assertIn(norm(id),self.resources);self.assertGreater(n,0)
                    if s['kind']!='possess':self.assertFalse(self.resources[norm(id)]['script'])

    def test_all_targets_are_real_cells_and_finite(self):
        import math
        for q in self.data['quests']:
            for p in [q['board']]+[s['point']for s in q['steps']]+([q['discovery']]if q['hidden']else[]):
                self.assertIn(p['key'],self.world['cells']);self.assertFalse(self.world['cells'][p['key']]['deleted'])
                self.assertTrue(all(math.isfinite(x)for x in p['position']))
                if p.get('area'):self.assertIn(norm(p['cell']),self.data['areas'][p['area']]['cells'])

    def test_story_graph_is_acyclic_and_reachable(self):
        for q in self.data['quests']:
            seen=set();current=q
            while current.get('prerequisite'):
                self.assertNotIn(current['id'],seen);seen.add(current['id']);self.assertLessEqual(len(seen),11)
                parent=self.byid[current['prerequisite']];self.assertEqual(parent['arc'],q['arc']);current=parent

    def test_hidden_gates_and_choice_outcomes_are_explicit(self):
        for q in self.data['quests']:
            if q['hidden']:
                self.assertTrue(q['discoverItems']);self.assertTrue(q['discovery'])
            for s in q['steps']:
                self.assertIn(s['kind'],{'visit','report','handin','possess','hunt','choice'})
                if s['kind']=='choice':self.assertEqual(len(s['options']),2);self.assertEqual(len(q['choiceEndings']),2)

    def test_catalog_digest_and_native_metadata_agree(self):
        d=dict(self.data);digest=d.pop('digest')
        self.assertEqual(digest,hashlib.sha256(json.dumps(d,ensure_ascii=False,sort_keys=True,separators=(',',':')).encode()).hexdigest())
        self.assertIn(digest,(ROOT/'source/native/adventure_catalog.h').read_text())

    def test_hunts_target_only_existing_creatures_and_have_fallback(self):
        for q in self.data['quests']:
            for s in q['steps']:
                if s['kind']!='hunt':continue
                self.assertTrue(s['alternative']);self.assertLessEqual(s['count'],3)
                for target in s['targets']:self.assertEqual(self.resources[norm(target)]['type'],'CREA')

    def test_reused_reference_numbers_do_not_erase_mournhold_actors(self):
        matches=[r for r in self.world['actors']if norm(r['id'])=='daron']
        self.assertTrue(any(r['cell']=='interior:mournhold, great bazaar'for r in matches))

    def test_authored_markers_cover_each_live_objective(self):
        markers=json.loads((ROOT/'source/content/adventure_markers.json').read_text())
        expected={(q['id'],i*10)for q in self.data['quests']for i in range(1,len(q['steps'])+1)}
        self.assertEqual({(r['quest'],r['stage'])for r in markers},expected)
        self.assertEqual(len(markers),sum(len(q['steps'])for q in self.data['quests']))

    def test_every_giver_is_an_exact_existing_native_npc_instance(self):
        givers=self.data['givers'];self.assertEqual(len(givers),42)
        for key,g in givers.items():
            rr=[r for r in self.world['actors']if norm(r['id'])==key]
            self.assertEqual(len(rr),1);r=rr[0]
            self.assertEqual(g['uniqueIndex'],str(r['origin_index'])+'-0')
            self.assertEqual(g['point']['key'],r['cell']);self.assertEqual(g['point']['position'],r['position'])
            self.assertEqual(self.resources[key]['type'],'NPC_')
        for q in self.data['quests']:
            for p in [q['board']]+[s['point']for s in q['steps']if s['kind']!='visit']:
                self.assertIn(norm(p['giverId']),givers)
                for id in p.get('giverIds',[]):self.assertIn(norm(id),givers)

    def test_deep_stories_have_twelve_reachable_chapters_and_persistent_consequences(self):
        for k in range(1,7):
            chain=[self.byid['btw_ad_d%02d_%02d'%(k,j)]for j in range(1,13)]
            choices={s['choiceKey']for q in chain for s in q['steps']if s['kind']=='choice'}
            self.assertEqual(len(choices),2)
            self.assertEqual([j for j,q in enumerate(chain,1)if any(s['kind']=='choice'for s in q['steps'])],[3,7])
            for q in chain:
                self.assertTrue(3<=len(q['steps'])<=5)
                for name in ('branchText','branchReward'):
                    if q.get(name):self.assertIn(q[name]['key'],choices)
            self.assertNotEqual(*chain[-1]['branchReward']['rewards'])
            # The three physical copies must be issued before they are handed
            # back; a model that gives missing items for every step hides bugs.
            owned={}
            for q in chain:
                for id,n in q.get('grant',{}).items():owned[id]=owned.get(id,0)+n
                for s in q['steps']:
                    for id,n in s.get('items',{}).items():
                        if id.startswith('btw_ad_d'):
                            self.assertGreaterEqual(owned.get(id,0),n,q['id'])
                            if s['kind']=='handin':owned[id]-=n
            self.assertEqual(sum(owned.values()),0)

    def test_story_gates_use_verified_native_stage_allowlists(self):
        lore=json.loads((ROOT/'source/content/lore_gates.json').read_text())
        allowed={}
        for g in lore['gates'].values():allowed.setdefault(norm(g['journal']),set()).update(g['indices'])
        allowed.setdefault('bm_meadhall',set()).update([0,10,20,30,40,50,60,70,100,110,120])
        for q in self.data['quests']+list(self.data['givers'].values()):
            for g in q.get('gates',[]):self.assertLessEqual(set(g['indices']),allowed[norm(g['journal'])])

if __name__=='__main__':unittest.main()
