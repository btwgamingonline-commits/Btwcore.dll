"""Merge item acquisition hints with the unchanged 0.7.0 map catalog.
Generic resources (>32 possible locations) use local HUD detection, so a quest
for an ingredient does not flood the whole world map with every plant.
"""
import argparse,json,re
from pathlib import Path
from quest_markers import cstr
from quest_catalog import norm

def build(base,out):
    db=json.loads((out/'database/quests_items.expanded.json').read_text(encoding='utf-8'))
    old=json.loads((base/'audit/quest_markers.json').read_text(encoding='utf-8'))
    targets=old['targets'].copy();rules=old['rules'].copy();items={norm(r['refId']):(i,r)for i,r in enumerate(db['items'])}
    keys={};location_ids={};at=0
    for ii,item in enumerate(db['items']):
        for loc in item['locations']:at+=1;location_ids[(ii,loc['reference'])]=at
    for rule in db['rules']:
        ii,item=items[rule['item']]
        if len(item['locations'])>32:continue
        for loc in item['locations']:
            key=(ii,rule['needed'],loc['reference'])
            if key not in keys:
                keys[key]=len(targets)
                route=loc['worldAnchor']
                targets.append({'ref_id':loc['refId'],'cell':loc['cellKey'],
                    'cell_name':loc['cell']if loc['cellKey'].startswith('interior:')else '',
                    'position':loc['position'][:2],'world_anchor':route,'kind':'quest_item',
                    'label':'Квестовый предмет: '+item['name']+' — '+loc['cell'],
                    'item':ii+1,'needed':rule['needed'],'location':location_ids[(ii,loc['reference'])]})
            rules.append({'qid':rule['qid'],'stage':rule['stage'],'target':keys[key],
                          'conditions':rule['conditions'],'source':rule['source']})
    # Deduplicate identical item rules from multiple INFOs.
    seen=set();merged=[]
    for r in rules:
        k=(r['qid'],r['stage'],r['target'],tuple(tuple(c)for c in r['conditions']))
        if k in seen:continue
        seen.add(k);merged.append(r)
    rules=sorted(merged,key=lambda r:(r['qid'],r['stage'],r['target']))
    h=['/* Generated 0.7.1 local giver/objective/item map hints. */',
       'typedef struct{unsigned short qid;unsigned char op;int value;}QMCond;',
       'typedef struct{unsigned qid;int stage;unsigned target,condition,count;}QMRule;',
       'typedef struct{const char*id,*cell,*note;float x,y,gx,gy;unsigned flags,item,needed,location;}QMTarget;']
    conditions=[];flat=[]
    for r in rules:
        start=len(conditions);conditions.extend(r['conditions']);flat.append((r['qid'],r['stage'],r['target'],start,len(r['conditions'])))
    h+=['static const QMCond qmConditions[]={'+','.join('{%d,%d,%d}'%(q,int(op),v)for q,op,v in conditions or[(0,0,0)])+'};',
        'static const QMRule qmRules[]={'+','.join('{%d,%d,%d,%d,%d}'%r for r in flat)+'};',
        'static const QMTarget qmTargets[]={']
    for t in targets:
        route=t['world_anchor'];gx,gy=route['position']if route else(0,0)
        flags=int(t['cell'].startswith('interior:'))|(2 if route else 0)
        if t['kind']in ('quest_giver','authored_giver'):flags|=4
        if t['kind']=='quest_item':flags|=8
        vals=','.join(format(float(v),'.9e')+'f'for v in [*t['position'],gx,gy])
        h.append('{'+','.join(cstr(v)for v in [t['ref_id'],t['cell_name']if flags&1 else '',t['label'].replace('#','##')])+','+vals+',%d,%d,%d,%d},'%(flags,t.get('item',0),t.get('needed',0),t.get('location',0)))
    h+=['};','#define QM_TARGET_COUNT %du'%len(targets),'#define QM_RULE_COUNT %du'%len(rules)]
    previous=(base/'source/native/quest_markers.h').read_text()
    h+=re.findall(r'^#define QM_(?:MIN|MAX)_[XY] .*$',previous,re.M)
    (out/'source/native/quest_markers.h').write_text('\n'.join(h)+'\n')
    report={'originalTargets':len(old['targets']),'itemTargets':len(targets)-len(old['targets']),
            'totalTargets':len(targets),'rules':len(rules),'profileDigest':db['profileDigest']}
    (out/'validation/item_map_catalog.json').write_text(json.dumps(report,indent=2)+'\n');print(report)

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--base',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();build(a.base.resolve(),a.out.resolve())
