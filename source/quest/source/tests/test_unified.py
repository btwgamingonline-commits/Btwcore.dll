"""Semantic comparison of every effective input record, not a second merger."""
import collections, hashlib, json, struct, sys, unittest, zlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'source/tools'))
from quest_catalog import records, norm, decode
from merge_plugins import ORDER
from quest_policy import VALUE

def effective(paths):
    out={}
    for path in paths:
        topic=None
        for tag,flags,ss,off in records(path):
            d=dict(ss)
            if tag==b'TES3':continue
            if tag==b'DIAL':topic=norm(decode(d[b'NAME'],'cp1251'))
            if tag==b'INFO':key=(tag,topic,d[b'INAM'])
            elif tag==b'SCPT':key=(tag,norm(decode(d[b'SCHD'][:32],'cp1251')))
            else:key=(tag,norm(decode(d[b'NAME'],'cp1251')))
            if tag==b'SCPT':
                # Header sizes are the only allowed semantic delta.
                ss=[(k,v[:44] if k==b'SCHD' else v)for k,v in ss]
            out[key]=(flags,ss)
    return out

class Unified(unittest.TestCase):
    def test_effective_content_is_preserved(self):
        old=effective([ROOT/'source/legacy_plugins'/(n+'.bin')for n in ORDER])
        new=effective([ROOT/'client/BTWQuest.esp'])
        added={key:value for key,value in new.items()if key not in old}
        self.assertEqual({key:value for key,value in new.items()if key in old},old)
        expected={'btw_es107_epoch','btw_es107_rev'}|{'btw_es107_'+str(i)+k for i in range(1,9)for k in ['seq','r','m','p','k','h','level','x','y','z','world']}
        self.assertEqual(set(added),{(b'GLOB',n)for n in expected})
        for flags,subs in added.values():
            self.assertEqual(flags,0);d=dict(subs);self.assertEqual(d[b'FNAM'],b'l');self.assertEqual(d[b'FLTV'],bytes(4))
        self.assertEqual(len(new),6113+90)
    def test_engine_script_lengths_and_locals(self):
        count=0
        for tag,flags,ss,off in records(ROOT/'client/BTWQuest.esp'):
            if tag!=b'SCPT':continue
            d=dict(ss);h=d[b'SCHD'];self.assertEqual(len(h),52)
            shorts,longs,floats,code,strings=struct.unpack_from('<5I',h,32)
            cv=d.get(b'SCVR',b'');self.assertEqual(code,len(d.get(b'SCDT',b'')))
            self.assertEqual(strings,len(cv));self.assertEqual(shorts+longs+floats,len([x for x in cv.replace(b'\r',b'\0').split(b'\0')if x]))
            if strings:self.assertEqual(cv[-1],0)
            count+=1
        self.assertEqual(count,610)
    def test_only_one_plugin_and_no_legacy_dependencies(self):
        self.assertEqual([p.name for p in ROOT.rglob('*.esp')],['BTWQuest.esp'])
        rows=list(records(ROOT/'client/BTWQuest.esp'));d=dict(rows[0][2])
        self.assertEqual(struct.unpack_from('<I',d[b'HEDR'],296)[0],len(rows)-1)
        self.assertEqual([decode(v,'cp1251')for k,v in rows[0][2]if k==b'MAST'],
            ['Morrowind.esm','Tribunal.esm','Bloodmoon.esm','Tamriel_Data.esm','TR_Mainland.esm'])
        report=json.loads((ROOT/'validation/merge_074.json').read_text())
        self.assertEqual(len(report['scriptHeaderRepairs']),392)
        self.assertEqual(report['closedAuthoredTopics'],469)
    def test_native_item_value_policy_survives_merge(self):
        expected={norm(i['refId'])for i in json.loads((ROOT/'database/quests_items.expanded.json').read_text())['items']};seen=set()
        for tag,flags,ss,off in records(ROOT/'client/BTWQuest.esp'):
            if tag not in VALUE:continue
            d=dict(ss);key=norm(decode(d[b'NAME'],'cp1251'))
            if key not in expected:continue
            field,at,width,size=VALUE[tag];self.assertEqual(d[field][at:at+width],bytes(width));seen.add(key)
        self.assertEqual(seen,expected)
    def test_crc_matches_actual_unified_bytes(self):
        data=(ROOT/'client/BTWQuest.esp').read_bytes()
        self.assertEqual(json.loads((ROOT/'server/data/requiredDataFiles.BTWQuest.example.json').read_text()),
                         [{'BTWQuest.esp':['0x%08X'%zlib.crc32(data)]}])
    def test_route_paths_have_real_source_edges(self):
        db=json.loads((ROOT/'database/interior_routes.json').read_text())
        edges={(e['from'],e['to'],e['reference'],e['via']):e for e in db['edges']}
        count=0
        for cell,route in db['routes'].items():
            if not route:continue
            self.assertTrue(route['cell'].startswith('exterior:'))
            self.assertEqual(route['path'][0]['from'],route['cell']);self.assertEqual(route['path'][-1]['to'],cell)
            for i,step in enumerate(route['path']):
                edge=edges[(step['from'],step['to'],step['reference'],step['via'])]
                self.assertEqual(edge['position'],step['position'])
                if i:self.assertEqual(route['path'][i-1]['to'],step['from'])
            count+=1
        self.assertGreater(count,4800)
        self.assertIsNotNone(db['routes']['interior:balmora, guild of mages'])

if __name__=='__main__':unittest.main()
