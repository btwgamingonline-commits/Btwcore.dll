import importlib.util
import json
from pathlib import Path
import tempfile
import unittest
import sys
import re
sys.path.insert(0,str(Path(__file__).parents[1]/'tools'))
from quest_markers import build_markers, compare
from quest_catalog import decode,norm,tokens
from quest_dependencies import DependencyIndex

class Tests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.out=Path(self.tmp.name);(self.out/'audit').mkdir()
        self.index=DependencyIndex(decode,norm,tokens,'cp1251')
        self.index.entities={'giver':{'id':'giver','type':'NPC_','name':'Квестодатель','script':''},
                             'door':{'id':'door','type':'DOOR','name':'','script':''}}
        self.index.references={'giver:1':{'key':'giver:1','id':'giver','cell':'interior:Дом','position':[100,200,0]},
            'door:1':{'key':'door:1','id':'door','cell':'exterior:-1,2','position':[-100,20000,0],
                       'destination_cell':'Дом','door_destination':{'position':[1,2,0]}}}
        self.index.cells={'interior:Дом':{'name':'Дом'}}
        self.quests=[{'key':'quest','id':'Quest','title':'Русское задание','indices':[0,10,20,100],
                      'entries':[{'index':100,'finished':True}]}]
        self.info={'id':'i','deleted':False,'actor':'giver','script':'Journal "Quest", 20',
                   'conditions':[{'type':'4','name':'quest','comparison':'0','value':10}]}
        self.dialogs={'topic':{'id':'Топик','type':0,'infos':{'i':self.info}}}
    def tearDown(self):self.tmp.cleanup()
    def build(self,scripts=None):
        audit={'profile_digest':'a'*64}
        build_markers(self.index,self.dialogs,scripts or{},self.quests,self.out,audit)
        return json.loads((self.out/'audit/quest_markers.json').read_text()),audit
    def add_quest(self,key,title=None):
        q={'key':key,'id':key,'title':title or key,'indices':[0,10,20,100],
           'entries':[{'index':100,'finished':True}]}
        self.quests.append(q);return q
    def authored(self,givers,quests,markers=None):
        content=self.out/'source/content';content.mkdir(parents=True,exist_ok=True)
        (content/'adventures.json').write_text(json.dumps({'givers':givers,'quests':quests}),encoding='utf-8')
        (content/'adventure_markers.json').write_text(json.dumps(markers or []),encoding='utf-8')
    def reviewed(self,rows):
        directory=self.out/'source/review273/reviews';directory.mkdir(parents=True,exist_ok=True)
        (directory/'fixture_markers.json').write_text(json.dumps(rows),encoding='utf-8')
    @staticmethod
    def allowed(data,stages):
        return [r for r in data['rules'] if stages.get(r['qid'],0)==r['stage'] and
                all(compare(stages.get(qid,0),op,value)for qid,op,value in r['conditions'])]
    def head_rules(self):
        text=(self.out/'source/native/head_catalog.h').read_text()
        body=re.search(r'static const QHRule qhRules\[\]=\{(.*?)\};',text,re.S).group(1)
        rows=[tuple(map(int,m))for m in re.findall(r'\{(\d+),(\d+),(-?\d+),(\d+),(\d+),(\d+)\}',body)]
        count=int(re.search(r'#define QH_RULE_COUNT (\d+)u',text).group(1))
        return rows[:count],text
    def test_only_matching_active_stage_has_a_target(self):
        data,audit=self.build();self.assertEqual([r['stage']for r in data['rules']],[10])
        self.assertEqual(audit['map_markers']['quests'],1)
        self.assertNotIn(0,[r['stage']for r in data['rules']])
        self.assertNotIn(100,[r['stage']for r in data['rules']])
    def test_interior_goal_has_real_exterior_entry(self):
        data,_=self.build();target=data['targets'][0]
        self.assertEqual(target['world_anchor']['position'],[-100,20000])
        self.assertEqual(target['cell'],'interior:Дом');self.assertIn('Квестодатель',target['label'])
    def test_no_exterior_entry_is_invented_for_sealed_room(self):
        del self.index.references['door:1'];data,_=self.build()
        self.assertIsNone(data['targets'][0]['world_anchor'])
    def test_cyclic_room_graph_is_bounded(self):
        self.index.references['door:1']['cell']='interior:Сосед'
        self.index.references['door:2']={'key':'door:2','id':'door','cell':'interior:Дом','position':[0,0,0],
            'destination_cell':'Сосед','door_destination':{'position':[0,0,0]}}
        data,_=self.build();self.assertIsNone(data['targets'][0]['world_anchor'])
    def test_ambiguous_generic_actor_is_skipped(self):
        for i in range(5):self.index.references['other:'+str(i)]=dict(self.index.references['giver:1'],key='other:'+str(i))
        data,_=self.build();self.assertEqual(data['rules'],[])
    def test_unrelated_dialogue_and_regressing_writer_are_not_goals(self):
        self.info['script']='Journal "Other", 20';data,_=self.build();self.assertEqual(data['rules'],[])
        self.info['script']='Journal "Quest", 5';data,_=self.build();self.assertEqual(data['rules'],[])
    def test_all_journal_conditions_are_preserved_for_runtime(self):
        self.quests.append({'key':'other','id':'Other','title':'Другое','indices':[0,1], 'entries':[]})
        self.info['conditions'].append({'type':'4','name':'other','comparison':'3','value':1})
        data,_=self.build();self.assertIn([2,'3',1],data['rules'][0]['conditions'])
    def test_stage_zero_giver_requires_own_zero_journal(self):
        self.info['conditions'][0]['value']=0
        data,audit=self.build();self.assertEqual(len(data['rules']),1)
        rule=data['rules'][0];self.assertEqual(rule['stage'],0)
        self.assertEqual(data['targets'][rule['target']]['kind'],'quest_giver')
        self.assertEqual(audit['map_markers']['giver_hints'],1)
        self.assertEqual(len(self.allowed(data,{1:0})),1)
        self.assertEqual(self.allowed(data,{1:10}),[])
        self.assertEqual(self.allowed(data,{1:100}),[])
    def test_unfiltered_first_journal_writer_is_a_starting_giver(self):
        self.info['conditions']=[]
        data,_=self.build();self.assertEqual([r['stage']for r in data['rules']],[0])
        self.assertEqual(len(self.allowed(data,{})),1)
    def test_several_available_jobs_share_one_npc_map_target(self):
        self.add_quest('other');self.info['conditions'][0]['value']=0
        self.dialogs['other']={'id':'Другое поручение','type':0,'infos':{'j':{
            'id':'j','deleted':False,'actor':'giver','script':'Journal Other 10',
            'conditions':[{'type':'4','name':'other','comparison':'0','value':0}]}}}
        data,_=self.build();rules=self.allowed(data,{})
        self.assertEqual(len(rules),2);self.assertEqual(len(data['targets']),1)
        self.assertEqual({r['qid']for r in rules},{1,2})
        self.assertEqual(len({r['target']for r in rules}),1)
        self.assertEqual(len(self.allowed(data,{1:100})),1)
    def test_equal_local_refnums_in_distinct_cells_are_not_deduplicated(self):
        self.info['conditions'][0]['value']=0
        self.index.cells['interior:Другой дом']={'name':'Другой дом'}
        # FRMR numbers are cell scoped; the dictionary key may include its source
        # while the decoded reference key itself is identical in two CELLs.
        self.index.references['other-cell:1']=dict(self.index.references['giver:1'],
            cell='interior:Другой дом',position=[100,200,50])
        data,_=self.build();self.assertEqual(len(data['targets']),2)
        self.assertEqual({t['reference']for t in data['targets']},{'giver:1'})
        self.assertEqual({t['cell']for t in data['targets']},{'interior:Дом','interior:Другой дом'})
        self.assertEqual({tuple(t['position3'])for t in data['targets']},{(100,200,0),(100,200,50)})
    def test_starting_giver_preserves_other_quest_prerequisites(self):
        self.add_quest('prerequisite');self.info['conditions'][0]['value']=0
        self.info['conditions'].append({'type':'4','name':'prerequisite','comparison':'3','value':100})
        data,_=self.build();self.assertEqual(self.allowed(data,{2:99}),[])
        self.assertEqual(len(self.allowed(data,{2:100})),1)
        self.assertEqual(len(self.allowed(data,{2:150})),1)
        self.assertEqual(self.allowed(data,{1:10,2:100}),[])
    def test_authored_thirsk_and_raven_rock_aliases_keep_availability_and_chain_gates(self):
        self.dialogs={};self.add_quest('prerequisite');self.add_quest('thirsk_state');self.add_quest('raven_state')
        givers={}
        for place,journal in [('thirsk','thirsk_state'),('raven_rock','raven_state')]:
            for phase,gate in [('early',{'indices':[0,10]}),('late',{'index':100})]:
                actor=place+'_'+phase;cell='interior:'+actor
                self.index.cells[cell]={'name':actor}
                self.index.entities[actor]={'id':actor,'type':'NPC_','name':actor,'script':''}
                givers[actor]={'id':actor,'point':{'key':cell,'position':[100,200,300]},
                               'gates':[{'journal':journal,**gate}]}
        self.authored(givers,[{'id':'Quest','board':{'giverIds':list(givers)},'prerequisite':'prerequisite'}])
        data,_=self.build()
        def actors(stages):return {data['targets'][r['target']]['ref_id']for r in self.allowed(data,stages)}
        self.assertEqual(actors({2:99}),set())
        self.assertEqual(actors({2:100}),{'thirsk_early','raven_rock_early'})
        self.assertEqual(actors({2:100,3:100}),{'thirsk_late','raven_rock_early'})
        self.assertEqual(actors({2:150,3:101,4:100}),{'thirsk_late','raven_rock_late'})
        self.assertEqual(actors({1:10,2:100}),set())
        self.assertTrue(all(t['kind']=='authored_giver'for t in data['targets']))
    def test_authored_giver_deduplicates_jobs_without_losing_individual_prerequisites(self):
        self.dialogs={};self.add_quest('other');self.add_quest('prerequisite')
        givers={'giver':{'id':'giver','point':{'key':'interior:Дом','position':[100,200,0]}}}
        self.authored(givers,[{'id':'Quest','board':{'giverId':'giver'}},
            {'id':'other','board':{'giverId':'giver'},'prerequisite':['prerequisite']}])
        data,_=self.build();self.assertEqual(len(data['targets']),1)
        self.assertEqual(len(self.allowed(data,{})),1)
        self.assertEqual(len(self.allowed(data,{3:100})),2)
        self.assertEqual(len(self.allowed(data,{1:100,3:100})),1)
    def test_hidden_authored_quest_has_no_starting_giver_hint(self):
        self.dialogs={};self.authored({},[{'id':'Quest','hidden':True,'board':{'key':'interior:Дом','position':[1,2,3]}}])
        data,_=self.build();self.assertEqual(data['rules'],[])
    def test_active_and_starting_head_rules_remain_separate_for_same_npc(self):
        self.add_quest('other')
        self.dialogs['start']={'id':'Новое поручение','type':0,'infos':{'j':{
            'id':'j','deleted':False,'actor':'giver','script':'Journal Other 10',
            'conditions':[{'type':'4','name':'other','comparison':'0','value':0}]}}}
        data,_=self.build();rules,text=self.head_rules()
        self.assertEqual(len(rules),2);self.assertIn('#define QH_ACTOR_COUNT 1u',text)
        self.assertEqual({(r[0],r[1],r[2],r[5])for r in rules},{(0,1,10,3),(0,2,0,1)})
        self.assertEqual(len(self.allowed(data,{1:10})),2)
        self.assertEqual(len(self.allowed(data,{1:100,2:100})),0)
    def test_head_rules_preserve_secondary_journal_conditions(self):
        self.add_quest('prerequisite')
        self.info['conditions'].append({'type':'4','name':'prerequisite','comparison':'3','value':100})
        _,_=self.build();rules,text=self.head_rules()
        self.assertEqual(rules[0][2],10);self.assertEqual(rules[0][4],2);self.assertEqual(rules[0][5],3)
        self.assertIn('{2,3,100}',text)
    def test_creature_objectives_do_not_get_npc_head_rules(self):
        self.index.entities['giver']['type']='CREA'
        data,_=self.build();rules,text=self.head_rules()
        self.assertEqual(len(data['rules']),1);self.assertEqual(rules,[])
        self.assertIn('#define QH_ACTOR_COUNT 0u',text)
    def test_reviewed_moved_npc_replaces_only_its_quest_and_stage_target(self):
        self.quests[0]['indices'].append(30);self.add_quest('other')
        self.index.entities['other_npc']={'id':'other_npc','type':'NPC_','name':'Другой NPC','script':''}
        self.index.references['other:1']={'key':'other:1','id':'other_npc','cell':'interior:Дом','position':[300,400,50]}
        def info(ident,actor,quest,stage,nextstage):
            return {'id':ident,'deleted':False,'actor':actor,'script':f'Journal "{quest}" {nextstage}',
                    'conditions':[{'type':'4','name':quest.lower(),'comparison':'0','value':stage}]}
        self.dialogs['topic']['infos']['other_npc']=info('other_npc','other_npc','Quest',10,20)
        self.dialogs['topic']['infos']['other_stage']=info('other_stage','giver','Quest',20,30)
        self.dialogs['topic']['infos']['other_quest']=info('other_quest','giver','other',10,20)
        self.index.cells['exterior:4,-2']={'name':'Святилище'};self.index.terrain={(4,-2)}
        xyz=[34000,-10000,1153]
        self.reviewed([{'quest':'Quest','stage':10,'actor':'GIVER','cell':'exterior:4,-2','position':xyz,
                        'label':'NPC: конечная точка','reason_ru':'Проверенный оригинальный PositionCell'}])
        data,audit=self.build()
        def matches(qid,stage,actor):
            return [(r,data['targets'][r['target']])for r in data['rules']if r['qid']==qid and
                    r['stage']==stage and data['targets'][r['target']]['ref_id']==actor]
        moved=matches(1,10,'giver');self.assertEqual(len(moved),1)
        rule,target=moved[0]
        self.assertEqual(target['position3'],xyz);self.assertEqual(target['position'],xyz[:2])
        self.assertEqual(target['cell'],'exterior:4,-2');self.assertEqual(target['world_anchor']['position'],xyz[:2])
        self.assertEqual(target['kind'],'reviewed_dynamic_objective')
        self.assertEqual(rule['source'],'review273:fixture_markers.json:Проверенный оригинальный PositionCell')
        self.assertEqual(matches(1,10,'other_npc')[0][1]['position3'],[300,400,50])
        self.assertEqual(matches(1,20,'giver')[0][1]['position3'],[100,200,0])
        self.assertEqual(matches(2,10,'giver')[0][1]['position3'],[100,200,0])
        self.assertEqual(audit['map_markers']['reviewed_dynamic_positions'],1)
    def test_reviewed_map_coordinates_do_not_change_head_actor_identity_or_policy(self):
        # Reviewed NPCs may have no usable static placement. Their map target is
        # an explicit destination; the head policy remains attached to the NPC
        # ID so the live runtime can read the actual RefData position instead.
        del self.index.references['giver:1']
        for cell in ('exterior:4,-2','exterior:5,-2'):self.index.cells[cell]={'name':cell}
        self.index.terrain={(4,-2),(5,-2)}
        row={'quest':'Quest','stage':10,'actor':'giver','cell':'exterior:4,-2',
             'position':[34000,-10000,1153],'label':'Конечная точка','reason_ru':'Проверено'}
        self.reviewed([row]);data,_=self.build();before,_=self.head_rules()
        actors=json.loads((self.out/'audit/head_markers.json').read_text())['actors']
        self.assertEqual(actors[0]['id'],'giver');self.assertEqual(actors[0]['xyz'],row['position'])
        self.assertEqual(data['targets'][data['rules'][0]['target']]['position3'],row['position'])
        row.update(cell='exterior:5,-2',position=[43000,-11000,2000])
        self.reviewed([row]);data,_=self.build();after,_=self.head_rules()
        actors=json.loads((self.out/'audit/head_markers.json').read_text())['actors']
        self.assertEqual(actors[0]['id'],'giver');self.assertEqual(actors[0]['xyz'],row['position'])
        self.assertEqual(data['targets'][data['rules'][0]['target']]['position3'],row['position'])
        self.assertEqual(before,after);self.assertEqual({(r[0],r[1],r[2],r[5])for r in after},{(0,1,10,3)})
    def test_comparison_semantics_match_tes3mp(self):
        self.assertTrue(compare(10,'0',10));self.assertTrue(compare(10,'1',20))
        self.assertTrue(compare(11,'2',10));self.assertTrue(compare(10,'3',10))
        self.assertTrue(compare(9,'4',10));self.assertTrue(compare(10,'5',10));self.assertFalse(compare(0,'?',0))
    def test_ondeath_writer_has_previous_stage_only(self):
        self.dialogs={};self.index.entities['giver']['script']='death'
        scripts={'death':{'id':'death','source':'if (OnDeath)\nJournal Quest 20\nendif'}}
        data,_=self.build(scripts);self.assertEqual(data['rules'][0]['stage'],10)
        self.assertEqual(data['targets'][0]['kind'],'death_script')
    def test_writer_outside_ondeath_block_does_not_create_a_kill_hint(self):
        self.dialogs={};self.index.entities['giver']['script']='mixed'
        scripts={'mixed':{'id':'mixed','source':'if (OnDeath)\nset done to 1\nendif\nJournal Quest 20'}}
        data,_=self.build(scripts);self.assertEqual(data['rules'],[])
    def test_dialogue_teleport_can_anchor_a_city_without_exterior(self):
        self.index.entities['traveler']={'id':'traveler','name':'','script':'','type':'NPC_'}
        self.index.references['traveler:1']={'key':'traveler:1','id':'traveler','cell':'exterior:1,1','position':[9000,9000,0]}
        self.dialogs['travel']={'id':'travel','type':0,'infos':{'t':{'id':'t','deleted':False,'actor':'traveler',
            'conditions':[],'script':'player->PositionCell 1 2 3 0 "Дом"'}}}
        del self.index.references['door:1'];data,_=self.build()
        self.assertEqual(data['targets'][0]['world_anchor']['via'],'dialogue_teleport')
    def test_terrain_bounds_include_origin_like_native_renderer(self):
        self.index.terrain={(2,3),(-4,-5)};_,audit=self.build()
        self.assertEqual(audit['map_markers']['terrain_bounds'],[-4,2,-5,3])

if __name__=='__main__':unittest.main()
