"""Extend the supplied list using the effective, strict-CP1251 0.7.0 audit.

No IDs, placements or stages are guessed. INFO item filters are references,
not proof that every other dialogue filter is satisfied. Only explicit item
requirements with forward Journal writers generate stage-specific hints.
Run: python source/tools/quest_items.py --base /path/to/BTWQuest_0.7.0 --out .
"""
import argparse
from collections import defaultdict, deque, Counter
import hashlib
import json
import math
from pathlib import Path
from quest_catalog import norm, tokens, lua, records, decode
from quest_dependencies import DependencyIndex, ENTITY_TAGS
from quest_markers import compare, cstr

ITEM_TYPES = {'MISC','WEAP','ARMO','CLOT','REPA','APPA','LOCK','PROB','INGR','BOOK','ALCH','LIGH'}

def load(p): return json.loads(p.read_text(encoding='utf-8'))
def save(p,d):
    p.parent.mkdir(parents=True,exist_ok=True)
    p.write_text(json.dumps(d,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()

def build(base,out,plugins=None):
    audit=base/'audit'; source=out/'source/quest_items'
    user=load(source/'quests_items.json'); entities=load(audit/'entities.json')
    placements=load(audit/'placements.json'); cells=load(audit/'cells.json')
    quests=load(audit/'quests.json'); dialogs=load(audit/'dialogues.json'); scripts=load(audit/'scripts.json')
    markers=load(audit/'quest_markers.json'); world=load(base/'source/content/world_index.json')
    qids={q['key']:i+1 for i,q in enumerate(quests)}; qs={q['key']:q for q in quests}
    corrections=load(source/'import_corrections.json')
    imported={norm(corrections.get(norm(x['refId']),x['refId'])):x for x in user}; items={}; rules=[]; rulekeys=set()
    missing=[]
    def item(key):
        entity=entities.get(key)
        if not entity or entity['type'] not in ITEM_TYPES:
            return None
        if key not in items:
            items[key]={'refId':entity['id'],'name':entity['name'],'recordType':entity['type'],
                        'plugin':entity['plugin'],'recordOffset':entity['offset'],
                        'imported':imported.get(key),'evidence':[],'locations':[]}
        return items[key]
    for key in imported:
        if not item(key): missing.append(imported[key])
    def evidence(key,value):
        row=item(key)
        if row is not None and value not in row['evidence']:row['evidence'].append(value)
    def usable(q): return [n for n in q['indices'] if n>0 and n not in {e['index']for e in q['entries']if e['finished']}]
    for dialog in dialogs:
        if dialog.get('deleted') or dialog['type']==4:continue
        topic_writers=[]
        for inf in dialog['infos'].values():
            if inf['deleted']:continue
            for line in inf['script'].splitlines():
                ts=[norm(t)for t in tokens(line)]
                for i,w in enumerate(ts[:-2]):
                    if w in ('journal','setjournalindex')and ts[i+1]in qs:
                        try:topic_writers.append((inf,ts[i+1],int(ts[i+2])))
                        except ValueError:pass
        for info in dialog['infos'].values():
            if info['deleted']:continue
            writes=defaultdict(list)
            for line in info['script'].splitlines():
                ts=[norm(t)for t in tokens(line)]
                for i,w in enumerate(ts[:-2]):
                    if w in ('journal','setjournalindex') and ts[i+1]in qs:
                        try:writes[ts[i+1]].append(int(ts[i+2]))
                        except ValueError:pass
            # Choice prompts and their result INFOs are separate records.
            # Retain the original Journal filters while connecting an item
            # prompt/hand-in to literal Journal writers in the same topic.
            if not writes:
                choices=[]
                for line in info['script'].splitlines():
                    ts=tokens(line)
                    if ts and norm(ts[0])=='choice':
                        for n in range(2,len(ts),2):
                            try:choices.append(int(ts[n]))
                            except ValueError:pass
                for inf,qkey,value in topic_writers:
                    choice_filters=[c for c in inf['conditions']if c['type']=='1'and c['rule'][2:4]=='50'and c['value']is not None]
                    if info['actor']and norm(inf['actor'])==norm(info['actor'])and choices and choice_filters and any(
                        all(compare(n,c['comparison'],c['value'])for c in choice_filters)for n in choices):writes[qkey].append(value)
                for c in info['conditions']:
                    if c['type']=='4'and c['name']in qs and c['name']not in writes:
                        writes[c['name']]=qs[c['name']]['indices']
            if not writes:continue
            required=[c for c in info['conditions']if c['type']=='5'and c['value']is not None
                      and not compare(0,c['comparison'],c['value'])]
            # A player RemoveItem is additional provenance, not a marker rule.
            remove=[];removed_counts={}
            for line in info['script'].splitlines():
                ts=[norm(t)for t in tokens(line)]
                if len(ts)>=5 and ts[:3]==['player','->','removeitem']:
                    try:qty=int(ts[4])
                    except ValueError:continue
                    if qty>0:remove.append(ts[3]);removed_counts[ts[3]]=qty
            locator='INFO:'+dialog['id']+':'+info['id']
            for qkey,values in writes.items():
                own=[c for c in info['conditions']if c['type']=='4'and c['name']==qkey and c['value']is not None]
                stages=[n for n in usable(qs[qkey])if all(compare(n,c['comparison'],c['value'])for c in own)
                        and any(v>n for v in values)]
                cond=sorted((qids[c['name']],int(c['comparison']),int(c['value']))for c in info['conditions']
                            if c['type']=='4'and c['name']in qids and c['value']is not None)
                for key in sorted({norm(c['name'])for c in required}|set(remove)):
                    if key=='gold_001':continue
                    row=item(key)
                    if row is None or key=='gold_001':continue
                    evidence(key,{'quest':qs[qkey]['id'],'source':locator,'plugin':info['plugin'],
                                  'role':'dialogue_requirement','stages':stages,
                                  'actor':info['actor'],'conditions':cond})
                    checks=[c for c in required if norm(c['name'])==key]
                    if not checks and key not in removed_counts:continue
                    # Smallest positive inventory count satisfying every filter.
                    need=next((n for n in range(1,1001)if all(compare(n,c['comparison'],c['value'])for c in checks)),None)if checks else removed_counts[key]
                    if need is None:continue
                    for stage in stages:
                        signature=(key,qids[qkey],stage,tuple(cond),need)
                        if signature in rulekeys:continue
                        rulekeys.add(signature);rules.append({'item':key,'qid':qids[qkey],'stage':stage,
                            'conditions':cond,'needed':need,'source':locator})
    # Preserve script provenance separately. Co-occurrence in a script is NOT
    # sufficient to assert the active branch or a safe current-stage marker.
    for script in scripts.values():
        lines=[tokens(line)for line in script['source'].splitlines()]
        journals=set(); refs=set()
        for raw in lines:
            ts=[norm(t)for t in raw]
            for i,w in enumerate(ts[:-1]):
                if w in ('journal','setjournalindex','getjournalindex')and ts[i+1]in qs:journals.add(ts[i+1])
                if w in ('getitemcount','removeitem')and i>=2 and ts[i-2:i]==['player','->']:refs.add(ts[i+1])
        for key in refs-{'gold_001'}:
            for qkey in sorted(journals):evidence(key,{'quest':qs[qkey]['id'],'source':'SCPT:'+script['id'],
                'plugin':script['plugin'],'role':'script_reference','stages':[]})
        # Explicit nested Journal guards + player inventory condition. Other
        # local/script conditions remain hints; no branch is executed here.
        stack=[]; ops={'==':0,'!=':1,'>':2,'>=':3,'<':4,'<=':5}
        for number,raw in enumerate(lines,1):
            ts=[norm(t)for t in raw]
            if not ts:continue
            if ts[0]=='endif':
                if stack:stack.pop()
                continue
            if ts[0]in ('else','elseif'):
                if stack:stack.pop()
                stack.append([])
            elif ts[0]=='if':stack.append([])
            if ts[0]in ('if','elseif'):
                for i,w in enumerate(ts[:-3]):
                    if w=='getjournalindex'and ts[i+1]in qs and ts[i+2]in ops:
                        try:stack[-1].append((qids[ts[i+1]],ops[ts[i+2]],int(ts[i+3])))
                        except ValueError:pass
            guards=sorted({c for level in stack for c in level})
            for i,w in enumerate(ts[:-3]):
                if w!='getitemcount'or i<2 or ts[i-2:i]!=['player','->']or ts[i+2]not in ops:continue
                key=ts[i+1]
                try:op=ops[ts[i+2]];value=int(ts[i+3])
                except ValueError:continue
                if not guards or key=='gold_001'or compare(0,str(op),value)or not item(key):continue
                need=next((n for n in range(1,1001)if compare(n,str(op),value)),None)
                if need is None:continue
                for qid in sorted({c[0]for c in guards}):
                    q=quests[qid-1]
                    for stage in usable(q):
                        if not all(compare(stage,str(op),v)for g,op,v in guards if g==qid):continue
                        signature=(key,qid,stage,tuple(guards),need)
                        if signature in rulekeys:continue
                        rulekeys.add(signature);rules.append({'item':key,'qid':qid,'stage':stage,
                            'conditions':guards,'needed':need,'source':'SCPT:'+script['id']+':'+str(number)})
                        evidence(key,{'quest':q['id'],'source':'SCPT:'+script['id']+':'+str(number),
                            'plugin':script['plugin'],'role':'guarded_script_requirement','stages':[stage]})
    # Audit/entities.json contains a dependency subset: reverse inventory
    # owners can be absent. Re-read the actual masters when supplied.
    if plugins:
        paths=[plugins/s['file']for s in world['sources']]+[base/'client/BTWQuestSimple.esp',base/'client/BTWQuestAdventures.esp']
        for p,s in zip(paths,world['sources']):
            if digest(p)!=s['sha256']:raise ValueError('Master hash differs: '+str(p))
        full=DependencyIndex(decode,norm,tokens,'cp1251')
        for p in paths:
            for tag,flags,subs,offset in records(p):
                if tag in ENTITY_TAGS or tag==b'TES3':full.consume(tag,flags,subs,offset,p.name)
        entities=full.entities
        wanted=set(items)
        wanted.update(key for key,entity in entities.items() if entity["type"]=="DOOR")
        for key,entity in entities.items():
            if entity['type']in ('NPC_','CREA','CONT')and any(norm(x['id'])in items for x in entity['inventory']):wanted.add(key)
        # Keep only relevant references while decoding CELLs; do not retain
        # the entire game world or invent reverse links from display names.
        class Relevant(dict):
            def __setitem__(self,k,v):
                if norm(v.get('id',''))in wanted:super().__setitem__(k,v)
        full.references=Relevant()
        for p in paths:
            for tag,flags,subs,offset in records(p):
                if tag in (b'TES3',b'CELL'):full.consume(tag,flags,subs,offset,p.name)
        added=list(full.references.values())
        for r in added:
            if r['key']in full.moves:r['cell']=full.moves[r['key']]['key']
        # Retain the old door graph, replace item/owner placements with the
        # full, correctly overridden index.
        placements=added  # complete effective door graph, not the dependency subset
        cells.update(full.cells)
    # Resolve actual loose references and direct inventory holders. A leveled
    # list is deliberately not converted into guaranteed contents.
    refs=defaultdict(list); incoming=defaultdict(list)
    for r in placements:
        if r.get('deleted')or not r.get('position'):continue
        refs[norm(r['id'])].append(r)
        if r.get('door_destination'):
            xyz=r['door_destination']['position']; dst='interior:'+norm(r['destination_cell'])if r.get('destination_cell')else f'exterior:{math.floor(xyz[0]/8192)},{math.floor(xyz[1]/8192)}'
            incoming[dst].append(r)
    holders=defaultdict(list)
    for entity in entities.values():
        if entity['type']in ('NPC_','CREA','CONT'):
            for inv in entity.get('inventory',[]):
                key=norm(inv['id'])
                if key in items and inv['count']!=0:holders[key].append((entity,inv))
    anchorcache={}
    def anchor(cell):
        if cell in anchorcache:return anchorcache[cell]
        seen={cell};todo=deque([(cell,0)]);found=None
        while todo and len(seen)<4096:
            at,depth=todo.popleft()
            if depth>=32:continue
            for door in sorted(incoming.get(at,[]),key=lambda r:r['key']):
                sourcecell=door['cell']
                if sourcecell.startswith('exterior:'):
                    found={'cell':sourcecell,'position':door['position'][:2],'doors':depth+1};break
                if sourcecell not in seen:seen.add(sourcecell);todo.append((sourcecell,depth+1))
            if found:break
        anchorcache[cell]=found;return found
    def location(r,kind,entity,qty=1):
        cell=cells[r['cell']]
        return {'kind':kind,'refId':r['id'],'recordType':entity['type'],
            'reference':r['key'],'uniqueIndex':str(r['origin_index'])+'-0',
            'originPlugin':r['origin_plugin'],'originIndex':r['origin_index'],
            'cellKey':r['cell'],'cell':cell['name']if cell['interior']else ', '.join(map(str,cell['grid'])),
            'position':r['position'][:3],'quantity':abs(qty),
            'worldAnchor':{'cell':r['cell'],'position':r['position'][:2],'doors':0}if not cell['interior']else anchor(r['cell'])}
    mismatches=[]
    for key,row in items.items():
        entity=entities[key]
        row['locations']=[location(r,'item',entity)for r in refs.get(key,[])]
        for holder,inv in holders[key]:
            row['locations'].extend(location(r,'container'if holder['type']=='CONT'else 'npc',holder,inv['count'])for r in refs.get(norm(holder['id']),[]))
        row['locations'].sort(key=lambda x:(x['reference'],x['kind']))
        row['markerSupport']='stage_hint'if any(r['item']==key for r in rules)else 'reference_only'
        row['unlocated']=not row['locations']
        if row['imported']and row['imported']['uniqueIndex']not in {x['uniqueIndex']for x in row['locations']if x['kind']=='item'}:
            mismatches.append({'refId':row['refId'],'importedUniqueIndex':row['imported']['uniqueIndex'],
                               'verifiedLooseIndices':[x['uniqueIndex']for x in row['locations']if x['kind']=='item']})
    ordered=sorted(items); ii={k:i for i,k in enumerate(ordered)}
    db={'schema':'BTWQuestItems/2','version':'0.7.1-test','profileDigest':markers['profile_digest'],
        'sources':world['sources'],'items':[items[k]for k in ordered],
        'rules':sorted(rules,key=lambda r:(r['qid'],r['stage'],r['item'],r['needed'],r['conditions'])),
        'unresolvedImports':missing,
        'limitations':['INFO hints retain Journal predicates; faction, Choice and script locals are not interpreted.',
                       'Unlocated/script-only items have no invented position.',
                       'Static inventory locations are checked against live contents before HUD drawing.']}
    save(out/'database/quests_items.expanded.json',db)
    # Backward-compatible root array: preserve original fields and add real data.
    compat=[]
    for key in ordered:
        row=items[key];old=row['imported']or{}
        entry={**old,'refId':row['refId'],'name':row['name'],'cooldown':old.get('cooldown','1'),
               'questIds':sorted({e['quest']for e in row['evidence']}),'locationCount':len(row['locations'])}
        loose=[r for r in row['locations']if r['kind']=='item']
        if old.get('uniqueIndex'):entry['originalUniqueIndex']=old['uniqueIndex']
        if len(loose)==1:entry['uniqueIndex']=loose[0]['uniqueIndex']
        elif old.get('uniqueIndex')not in {x['uniqueIndex']for x in loose}:entry.pop('uniqueIndex',None)
        compat.append(entry)
    # Keep unresolved imported records as non-actionable entries for inspection.
    compat.extend({**x,'unresolved':True,'locations':[]}for x in missing)
    save(out/'database/quests_items.json',compat)
    summary={'imported':len(user),'knownItems':len(items),'addedKnownItems':len(set(items)-set(imported)),
        'unresolvedImports':missing,'importPlacementMismatches':mismatches,
        'locations':sum(len(v['locations'])for v in items.values()),
        'locationKinds':dict(Counter(x['kind']for v in items.values()for x in v['locations'])),
        'stageRules':len(rules),'itemsWithStageRules':len({r['item']for r in rules}),
        'questsWithStageRules':len({r['qid']for r in rules}),
        'auditInputs':{name:digest(audit/name)for name in ['entities.json','placements.json','dialogues.json','quests.json','scripts.json','cells.json','quest_markers.json']}}
    save(out/'validation/quest_items_audit.json',summary)
    # Static cell/distance rejection precedes bounded native lookups. All real
    # locations remain available to the local HUD, including generic items.
    locations=[]; offsets=[0]
    for key in ordered:
        candidates=items[key]['locations']
        locations.extend((ii[key],x)for x in candidates)
        offsets.append(len(locations))
    flat=[];conds=[]
    for r in db['rules']:
        start=len(conds);conds.extend(r['conditions']);flat.append((ii[r['item']],r['qid'],r['stage'],start,len(r['conditions']),r['needed']))
    h=['/* Generated from effective 0.7.0 audit; do not edit by hand. */',
       '#ifndef BTW_QUEST_ITEMS_CATALOG_H','#define BTW_QUEST_ITEMS_CATALOG_H',
       'typedef struct{const char*id,*name;}QIItem;',
       'typedef struct{unsigned item,qid;int stage;unsigned condition,count,needed;}QIRule;',
       'typedef struct{unsigned item,refnum,kind;const char*id,*cell;float xyz[3];}QILocation;',
       '#define QI_ITEM_COUNT %du'%len(ordered),'#define QI_RULE_COUNT %du'%len(flat),
       '#define QI_LOCATION_COUNT %du'%len(locations),
       'static const QIItem qiItems[]={'+','.join('{'+cstr(items[k]['refId'])+','+cstr(items[k]['name'])+'}'for k in ordered)+'};',
       'static const unsigned char qiImported[]={'+','.join('1'if items[k]['imported']else '0'for k in ordered)+'};',
       'static const QIRule qiRules[]={'+','.join('{%d,%d,%d,%d,%d,%d}'%r for r in flat)+'};',
       'static const QMCond qiConditions[]={'+','.join('{%d,%d,%d}'%r for r in conds or[(0,0,0)])+'};',
       'static const unsigned qiLocationOffsets[]={'+','.join(map(str,offsets))+'};',
       'static const QILocation qiLocations[]={']
    for idx,x in locations:
        h.append('{%d,%du,%d,'% (idx,x['originIndex'],({'item':0,'container':1,'npc':2}[x['kind']]|(4 if x['cellKey'].startswith('interior:')else 0)))+
            cstr(x['refId'])+','+cstr(x['cell'])+',{'+','.join(format(float(v),'.9e')+'f'for v in x['position'])+'}},')
    h+=['};','#endif'];(out/'source/native/items_catalog.h').write_text('\n'.join(h)+'\n',encoding='utf-8')
    # Compact immutable Lua index: detection only; not inventory authority.
    lu=['-- Generated quest item metadata. No rewards, deletion or duplication.','return {version=2,items={']
    for key in ordered:
        row=items[key];lu.append('['+lua(key)+']='+lua({'refId':row['refId'],'name':row['name']})+',')
    lu+=['}}'];(out/'server/scripts/custom/btwQuestItemsProfile.lua').write_text('\n'.join(lu)+'\n',encoding='utf-8')
    summary['runtimeLocations']=len(locations);summary['fullMastersRead']=bool(plugins)
    save(out/'validation/quest_items_audit.json',summary)
    print(json.dumps({k:v for k,v in summary.items()if k not in ('auditInputs','importPlacementMismatches','unresolvedImports')},ensure_ascii=False))
    return db

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--base',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--plugins',type=Path)
    args=p.parse_args();build(args.base.resolve(),args.out.resolve(),args.plugins.resolve()if args.plugins else None)
