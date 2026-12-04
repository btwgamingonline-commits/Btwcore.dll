"""Seal BTWQuest checksums and ZIP after successful build/tests; no uploads.

Usage: python source/tools/package_release.py --plugins /masters --output outputs/BTWQuest_0.7.0_TES3MP081.zip
The five masters and copies of both generated gameplay ESPs are required.
"""
import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import zipfile
import zlib

ROOT=Path(__file__).resolve().parents[2]
VERSION='0.7.0'
UPSTREAM_COMMIT='49be5b6405d6ab427e06ed350cf76c715a1f3bdd'
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def crc(p):return '0x%08X'%(zlib.crc32(p.read_bytes())&0xffffffff)
def write(p,value):p.parent.mkdir(parents=True,exist_ok=True);p.write_text(json.dumps(value,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
def files():
    for directory in ['client','server','source','audit','validation']:
        for p in sorted((ROOT/directory).rglob('*')):
            parts=p.relative_to(ROOT).parts
            if ('reviews'in parts and 'base_patched'in parts)or p.name=='build_base_review.py':continue
            if p.is_file()and not any(x.startswith('.')or x=='__pycache__'for x in parts)and p.suffix.lower()not in ('.pyc','.obj','.lib','.pdb'):yield p
    for n in ['README_RU.md','INTEGRATION_RU.md','NEW_QUESTS_RU.md','LORE_RU.md','QUESTS_RU.md','requirements-build.txt','manifest.json','SHA256SUMS.txt']:
        if(ROOT/n).exists():yield ROOT/n

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--plugins',required=True,type=Path);ap.add_argument('--output',required=True,type=Path)
    a=ap.parse_args()
    if (ROOT/'.btwquest_catalog_in_progress').exists():raise SystemExit('Incomplete catalog')
    summary=json.loads((ROOT/'audit/summary.json').read_text())
    simplification=json.loads((ROOT/'audit/quest_simplification.json').read_text())
    adventures=json.loads((ROOT/'audit/adventures_summary.json').read_text())
    content=json.loads((ROOT/'source/content/adventures.json').read_text())
    reviewed=json.loads((ROOT/'audit/candidate273_review.json').read_text())
    review=reviewed['summary']
    markers=json.loads((ROOT/'audit/quest_markers.json').read_text())
    heads=json.loads((ROOT/'audit/head_markers.json').read_text())
    topics=json.loads((ROOT/'source/content/topics.json').read_text())
    compile_summary=json.loads((ROOT/'validation/mwscript_compile_summary.json').read_text())
    assert review['candidates']==273 and review['decisions']=={'patched':167,'reviewed_preserved':106}
    assert review['supplemental_scripts']==18 and review['dialogue_overrides']==82
    assert review['patched_scripts_total']==253 and review['unreviewed_candidates']==0
    assert review['source_hashes_and_line_anchors_verified']is True
    assert len(reviewed['candidates'])==273 and len(reviewed['supplemental'])==18 and len(reviewed['dialogues'])==82
    assert simplification['scripts']==253 and simplification['edits']==1914 and simplification['calendar_changes']is False
    assert markers['profile_digest']==summary['profile_digest']
    assert len(markers['targets'])==summary['map_markers']['targets']and len(markers['rules'])==summary['map_markers']['rules']
    assert len(heads['actors'])>0 and heads['rules']>0
    ascii_lower=str.maketrans('ABCDEFGHIJKLMNOPQRSTUVWXYZ','abcdefghijklmnopqrstuvwxyz')
    assert topics['version']==1 and topics['topics']and len(topics['topics'])==len(set(topics['topics']))
    assert topics['topics']==sorted(topics['topics'],key=lambda value:value.translate(ascii_lower))
    assert topics['digest']==hashlib.sha256(('\n'.join(topics['topics'])+'\n').encode('utf-8')).hexdigest()
    topic_count=len(topics['topics'])
    assert '#define Q_TOPIC_COUNT %du'%topic_count in(ROOT/'source/native/topics_catalog.h').read_text()
    assert topics['digest']in(ROOT/'server/scripts/custom/btwQuestTopicsProfile.lua').read_text()
    assert compile_summary['upstream_commit']==UPSTREAM_COMMIT
    assert re.fullmatch('[0-9a-f]{64}',compile_summary['compiler_sha256'])
    assert compile_summary['scripts']==360 and compile_summary['includes_preserved_reviewed_candidates']is True
    assert compile_summary['dialogue_result_wrappers']==34 and compile_summary['compiler_inputs']==394 and compile_summary['failed']==0
    assert digest(ROOT/'client/BTWQuestSimple.esp')==simplification['sha256']
    inputs={s['file']:s for s in summary['sources']}
    assert inputs['BTWQuestSimple.esp']['sha256']==simplification['sha256']
    assert inputs['BTWQuestAdventures.esp']['sha256']==adventures['esp_sha256']==digest(ROOT/'client/BTWQuestAdventures.esp')
    assert content['digest'].encode()in(ROOT/'client/BTWQuest.dll').read_bytes()
    assert summary['profile_digest'].encode()in(ROOT/'client/BTWQuest.dll').read_bytes()
    compiled=(ROOT/'validation/mwscript_compile.txt').read_text()
    assert re.search(r'^TES3MP 0\.8\.1 compiler: 394 (?:inputs|scripts); 0 failed$',compiled,re.M)and 'ERROR 'not in compiled
    assert len(re.findall(r'^SCRIPT ',compiled,re.M))==394
    baseline=(ROOT/'validation/test_output.txt').read_text()
    for marker in ['PASS 29 quest server scenarios','PASS native queue:',
                   'PASS actual map runtime:','PASS Windows x64 PE,',
                   'PASS 28 adventure scenarios; all 468 catalog quests executed',
                   'placements; original input SHA-256 unchanged',
                   'PASS all 12 topic server scenarios','PASS native topics:',
                   'PASS head markers:','PASS head policy:']:
        assert marker in baseline, 'Missing passed baseline check: '+marker
    # Reuse the completed full run; sealing is not another test runner.
    assert 'PASS real UTF-8 JSON account transactions:' in baseline
    assert [int(v)for v in re.findall(r'^Ran (\d+) tests? in ',baseline,re.M)]==[8,9,25,18,13], 'Expected 73 Python checks (8+9+25+18+13)'
    required=[]
    for s in summary['sources']:
        path=a.plugins/s['file'];assert digest(path)==s['sha256']
        required.append({s['file']:[crc(path)]})
    required.append({'BTWQuestControl.esp':[crc(ROOT/'client/BTWQuestControl.esp')]})
    write(ROOT/'server/data/requiredDataFiles.BTWQuest.example.json',required)
    manifest=json.loads((ROOT/'manifest.json').read_text())
    manifest.update(version=VERSION,status='candidate_reviewed_quests_topics_and_local_npc_markers_not_live_playtested',profile_digest=summary['profile_digest'],
                    managed_journals=summary['reliable_transport_managed_quests'],input_esms=[s for s in summary['sources']if s['file'].lower().endswith('.esm')],
                    input_plugins=summary['sources'],simplification={k:v for k,v in simplification.items()if k not in ('rules','excluded','dialogues','candidate_review','supplemental_reviews')})
    manifest['adventures']=adventures
    manifest['journal_records_total']=summary['quests']
    manifest['dll_sha256']=digest(ROOT/'client/BTWQuest.dll')
    manifest['dll_crc32']=crc(ROOT/'client/BTWQuest.dll')[2:]
    manifest['control_esp_crc32']=crc(ROOT/'client/BTWQuestControl.esp')[2:]
    manifest['simple_esp_crc32']=crc(ROOT/'client/BTWQuestSimple.esp')[2:]
    manifest['adventures_esp_crc32']=crc(ROOT/'client/BTWQuestAdventures.esp')[2:]
    manifest['map_markers']=summary['map_markers']
    manifest['candidate273_review']=review
    manifest['head_markers']={'actors':len(heads['actors']),'rules':heads['rules'],'condition_count':heads['condition_count'],'runtime':heads['runtime']}
    manifest['topics']={'count':topic_count,'digest':topics['digest'],'version':topics['version']}
    manifest['mwscript_compiler']=compile_summary
    manifest['validation_sources']={name:{'sha256':digest(ROOT/name),'bytes':(ROOT/name).stat().st_size}for name in
        ['audit/candidate273_review.json','audit/head_markers.json','audit/quest_markers.json','source/content/topics.json','validation/mwscript_compile_summary.json']}
    manifest['client_files']={str(p.relative_to(ROOT/'client')):{'sha256':digest(p),'crc32_hex':crc(p)[2:],'bytes':p.stat().st_size}
                              for p in files()if p.is_relative_to(ROOT/'client')}
    manifest.pop('files',None)
    write(ROOT/'manifest.json',manifest)
    checks=json.loads((ROOT/'validation/checks.json').read_text())
    checks.update(created_utc=datetime.now(timezone.utc).isoformat(),release_dll_sha256=manifest['dll_sha256'],
                  profile_digest=summary['profile_digest'],
                  parser='73 Python tests: 8 parser + 9 dependency + 25 map-generator + 18 simplification + 13 adventure catalog passed',
                  server='29 transport/recovery + 28 adventure/NPC + 12 topic scenarios; all 468 quests executed in Lua model; actual UTF-8 JSON transactions and constructor recovery passed',
                  simplification={'scripts':253,'edits':1914,'reviewed_preserved_candidates':106,'unreviewed_candidates':0,
                                  'supplemental_scripts':18,'dialogue_overrides':82,
                                  'compiler':'Exact TES3MP 0.8.1 compiler: 360 SCPT (including reviewed preserved candidates) + 34 BNAM wrappers = 394 inputs; 0 failed.',
                                  'runtime':'Selected Python frame-model fixtures; no game/physics/network execution',
                                  'clock':'No writes to global Day/DaysPassed/GameHour/Month/Year/TimeScale in patched scripts'},
                  build='Windows x64 DLL and BTWcore loader compiled; exports/imports, ASLR/NX, unwind, no RWX sections and profile digest verified')
    checks['native']='Actual C queue/hooks, bounded topic delivery, map runtime, head projection and personal head policy passed under GCC UBSan with engine/GUI mocks'
    checks['candidate273_review']=review
    checks['head_markers']=manifest['head_markers']
    checks['topics']={**manifest['topics'],'transport':'Bounded PlayerTopic packets; HIGH_PRIORITY/RELIABLE_ORDERED; dialogue pause; connection-local cursor retries',
                      'persistence':'Virtual topic catalog is not copied into account saves; native NPC INFO filters remain in force'}
    checks['mwscript_compiler']=compile_summary
    checks['adventures']={**adventures,'model_execution':'All 468 quests executed; not a live game playthrough',
                         'extra_io_test':'Account constructor repairs a missing main file before registration; corrupt marker fails closed'}
    checks['full_data_checks'].update(text_fragments=summary['text_roundtrip']['fragments'],
                                     cyrillic_fragments=summary['text_roundtrip']['cyrillic_fragments'],
                                     roundtrip_errors=summary['text_roundtrip']['failures'])
    checks['full_data_checks']['all_five_input_hashes_unchanged']=True
    checks['full_data_checks']['patch_hash_matches_profile']=True
    checks['full_data_checks']['placements']=summary['dependencies']['placements']
    checks['full_data_checks']['missing_masters']=summary['missing_masters']
    checks['limitations']=[
        'All 273 temporal candidates reviewed: 167 changed, 106 intentionally preserved; preserved scripts are compiled but not claimed live-playtested',
        'Per-player NPCs/cells and private world clocks remain unimplemented',
        'Inferred map/NPC hints retain journal conditions; static inference does not prove every INFO filter, dynamic branch or all quest playthroughs',
        'Native NPC topic enters server GUI dialogue; no new NPC AI scenes or private actor instancing',
        'Cross-profile pending WAL migration is not automatic',
        'Live playthroughs, two real clients, live packet-loss injection and FPS/memory measurements not performed']
    write(ROOT/'validation/checks.json',checks)
    selected=list(files())
    for p in selected:
        assert p.suffix.lower() not in ('.esm','.exe')
    assert [p.name for p in selected if p.suffix.lower()=='.dll']==['BTWQuest.dll']
    selected=[p for p in selected if p.name!='SHA256SUMS.txt']
    (ROOT/'SHA256SUMS.txt').write_text(''.join(digest(p)+'  '+str(p.relative_to(ROOT))+'\n'for p in sorted(selected)),encoding='utf-8')
    selected.append(ROOT/'SHA256SUMS.txt')
    a.output.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(a.output,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6)as z:
        for p in sorted(selected):z.write(p,Path('BTWQuest_'+VERSION)/p.relative_to(ROOT))
    with zipfile.ZipFile(a.output)as z:assert z.testzip()is None
    print(json.dumps({'archive':str(a.output.resolve()),'bytes':a.output.stat().st_size,'files':len(selected),
                      'dll_sha256':manifest['dll_sha256'],'profile':summary['profile_digest'],
                      'simple_esp_crc32':manifest['simple_esp_crc32'],'archive_sha256':digest(a.output)},indent=2))

if __name__=='__main__':main()
