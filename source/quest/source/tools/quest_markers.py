"""Build conservative stage-specific quest map hints; never place world actors.

Dialogue journal filters + a forward Journal writer identify possible speakers.
OnDeath writers identify possible kill objectives. This is static guidance,
not a full MWScript interpreter or a claim of universal objective coverage.
"""
from collections import defaultdict, deque, Counter
import json
import math

def compare(a, op, b):
    return {'0':a==b,'1':a!=b,'2':a>b,'3':a>=b,'4':a<b,'5':a<=b}.get(op,False)

def cstr(text):
    return json.dumps(text,ensure_ascii=True)

def build_head_catalog(index,targets,rules,out):
    """Group journal policy by NPC ID; positions are diagnostic metadata only.

    The native renderer resolves each matching NPC in the live world and reads
    its current RefData position. No world object or network marker is created.
    """
    norm=index.norm
    found={}
    for target in targets:
        key=norm(target['ref_id']);entity=index.entities.get(key)
        if not key or not entity or entity['type']!='NPC_':continue
        found.setdefault(key,{'id':entity['id'],'cell':target['cell'],'note':target['label'],
                              'xyz':target['position3'],'kind':1})
    keys=sorted(found);actors=[found[key]for key in keys];actor_ids={key:i for i,key in enumerate(keys)}
    groups=defaultdict(dict)
    for rule in rules:
        target=targets[rule['target']];actor=actor_ids.get(norm(target['ref_id']))
        if actor is None:continue
        kind=3 if rule['stage']>0 else 2 if target['kind']=='authored_giver'else 1
        condition=tuple(rule['conditions']);key=(rule['qid'],rule['stage'],condition,kind)
        groups[actor][key]=(rule,kind)
    flat=[];conditions=[];offsets=[0]
    for actor in range(len(actors)):
        for key,(rule,kind)in sorted(groups[actor].items()):
            start=len(conditions);conditions.extend(rule['conditions'])
            flat.append((actor,rule['qid'],rule['stage'],start,len(rule['conditions']),kind))
        offsets.append(len(flat))
    h=['/* Generated NPC journal eligibility, consumed by guarded local HUD. */',
       '#ifndef BTW_QUEST_HEAD_CATALOG_H','#define BTW_QUEST_HEAD_CATALOG_H',
       'typedef struct{const char*id,*cell,*note;float xyz[3];unsigned kind;}QHActor;',
       'typedef struct{unsigned actor,qid;int stage;unsigned condition,count,kind;}QHRule;',
       '#define QH_ACTOR_COUNT %du'%len(actors),'#define QH_RULE_COUNT %du'%len(flat),
       'static const QHActor qhActors[]={']
    for a in actors:
        h.append('{'+','.join(cstr(a[k])for k in ('id','cell','note'))+',{'+
                 ','.join(format(float(v),'.9e')+'f'for v in a['xyz'])+'},1},')
    if not actors:h.append('{"","","",{0,0,0},0},')
    h.extend(['};','static const QHRule qhRules[]={'+','.join('{%d,%d,%d,%d,%d,%d}'%r for r in flat or[(0,0,0,0,0,0)])+'};',
              'static const unsigned qhRuleOffsets[]={'+','.join(map(str,offsets))+'};',
              'static const QMCond qhConditions[]={'+','.join('{%d,%d,%d}'%(q,int(op),value)for q,op,value in conditions or[(0,'0',0)])+'};',
              '#endif'])
    (out/'source/native').mkdir(parents=True,exist_ok=True)
    (out/'source/native/head_catalog.h').write_text('\n'.join(h)+'\n',encoding='utf-8')
    document={'actors':actors,'rules':len(flat),'conditions':len(conditions),'condition_count':len(conditions),
              'runtime':'Live NPC RefData positions, journal cache, local HUD; actor scan 1Hz, projection 10Hz.'}
    (out/'audit/head_markers.json').write_text(json.dumps(document,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')

def build_markers(index, dialogs, scripts, quests, out, audit):
    norm=index.norm;tokens=index.tokenize
    quest_by_id={q['key']:q for q in quests}
    qids={q['key']:i+1 for i,q in enumerate(quests)}
    refs=defaultdict(list);incoming=defaultdict(list)
    for ref in index.references.values():
        if ref.get('deleted') or not ref.get('id') or 'position'not in ref:continue
        refs[norm(ref['id'])].append(ref)
        entity=index.entities.get(norm(ref['id']))
        if entity and entity['type']=='DOOR'and ref.get('door_destination'):
            dst=ref['door_destination']['position']
            cell='interior:'+norm(ref['destination_cell'])if ref.get('destination_cell')else f'exterior:{math.floor(dst[0]/8192)},{math.floor(dst[1]/8192)}'
            incoming[cell].append((ref['cell'],ref['position'][:2],'door'))
    # Explicit player teleports in an actor's dialogue can connect cities that
    # have no exterior CELL, e.g. travel services to Tribunal interiors.
    for dialog in dialogs.values():
        if dialog.get('deleted'):continue
        for info in dialog['infos'].values():
            if info['deleted']or not info['actor']:continue
            origins=refs.get(norm(info['actor']),[])
            if len(origins)!=1:continue
            for line in info['script'].splitlines():
                ts=tokens(line);low=[norm(t)for t in ts]
                if len(ts)>=8 and low[:3]==['player','->','positioncell']:
                    try:xyz=[float(v)for v in ts[3:6]]
                    except ValueError:continue
                    if not all(math.isfinite(v)for v in xyz):continue
                    incoming['interior:'+norm(ts[7])].append((origins[0]['cell'],origins[0]['position'][:2],'dialogue_teleport'))
    route_cache={}
    def anchor(cell):
        if cell in route_cache:return route_cache[cell]
        seen={cell};queue=deque([(cell,0)]);answer=None
        while queue and len(seen)<4096:
            at,depth=queue.popleft()
            if depth>=32:continue
            for source,xy,kind in sorted(incoming.get(at,[])):
                if source.startswith('exterior:'):
                    answer={'position':xy,'cell':source,'doors':depth+1,'via':kind};break
                if source not in seen:seen.add(source);queue.append((source,depth+1))
            if answer:break
        route_cache[cell]=answer;return answer
    targets=[];target_keys={};rules=[];rule_keys=set();rejected=Counter()
    def add(q,stage,actor,conditions,kind,source):
        entity=index.entities.get(norm(actor));placements=refs.get(norm(actor),[])
        if not entity or entity['type']not in ('NPC_','CREA'):
            rejected['missing_actor']+=1;return
        if not placements or len(placements)>4:
            rejected['missing_or_ambiguous_placement']+=1;return
        for ref in placements:
            cell=ref['cell'];tk=(q['key'] if stage else 'giver',ref['key'],cell,kind)
            if tk not in target_keys:
                point=ref['position'][:2]
                exterior=cell.startswith('exterior:')
                route={'position':point,'cell':cell,'doors':0,'via':'exterior_target'}if exterior else anchor(cell)
                cellname=index.cells.get(cell,{}).get('name','')
                label=('Возможная цель: '+q['title']+' — ' if stage else 'Квестовый персонаж: ')+(entity['name']or entity['id'])
                if cellname:label+=' ('+cellname+')'
                target_keys[tk]=len(targets)
                targets.append({'quest':q['id'],'qid':qids[q['key']],'ref_id':entity['id'],
                    'reference':ref['key'],'kind':kind,'cell':cell,'cell_name':cellname,
                    'position':point,'position3':ref['position'][:3],'world_anchor':route,'label':label,'confidence':'static_hint'})
            target=target_keys[tk]
            cond=tuple(sorted((qids.get(c['name'],0),c['comparison'],int(c['value']))for c in conditions if c['name']in qids))
            key=(qids[q['key']],stage,target,cond)
            if key in rule_keys:continue
            rule_keys.add(key);rules.append({'qid':qids[q['key']],'stage':stage,'target':target,
                                            'conditions':cond,'source':source})
    def usable(q):
        finished={i['index']for i in q['entries']if i['finished']}
        return [n for n in q['indices']if n>0 and n not in finished]
    for dialog in dialogs.values():
        if dialog.get('deleted')or dialog['type']==4:continue
        for info in dialog['infos'].values():
            if info['deleted']or not info['actor']:continue
            conditions=[c for c in info['conditions']if c['type']=='4'and c.get('value')is not None]
            writes=defaultdict(list)
            for line in info['script'].splitlines():
                ts=tokens(line);low=[norm(t)for t in ts]
                for i,word in enumerate(low[:-2]):
                    if word in ('journal','setjournalindex'):
                        try:writes[low[i+1]].append(int(ts[i+2]))
                        except ValueError:pass
            for key in set(writes)&set(quest_by_id):
                q=quest_by_id[key];own=[c for c in conditions if c['name']==key]
                if any(n>0 for n in writes[key])and all(compare(0,c['comparison'],c['value'])for c in own):
                    add(q,0,info['actor'],conditions,'quest_giver','INFO:'+dialog['id']+':'+info['id'])
                if not own:continue
                for stage in usable(q):
                    if any(n>stage for n in writes[key])and all(compare(stage,c['comparison'],c['value'])for c in own):
                        add(q,stage,info['actor'],conditions,'dialogue','INFO:'+dialog['id']+':'+info['id'])
    script_actors=defaultdict(list)
    for entity in index.entities.values():
        if entity['type']in ('NPC_','CREA')and entity['script']:script_actors[norm(entity['script'])].append(entity['id'])
    for key,script in scripts.items():
        lowlines=[[norm(t)for t in tokens(line)]for line in script['source'].splitlines()]
        if not any('ondeath'in line for line in lowlines):continue
        death_blocks=[]
        for ts in lowlines:
            if ts and ts[0]=='if':
                positive='ondeath'in ts and not any(ts[i]in ('==','<=','<')and ts[i+1]=='0'for i in range(len(ts)-1))
                death_blocks.append(positive)
            elif ts and ts[0]in ('else','elseif'):
                if death_blocks:death_blocks[-1]=False
            elif ts and ts[0]=='endif':
                if death_blocks:death_blocks.pop()
            if not any(death_blocks):continue
            for i,word in enumerate(ts[:-2]):
                if word not in ('journal','setjournalindex')or ts[i+1]not in quest_by_id:continue
                try:nextstage=int(ts[i+2])
                except ValueError:continue
                q=quest_by_id[ts[i+1]];previous=[n for n in usable(q)if n<nextstage]
                if not previous:continue
                for actor in script_actors[key]:add(q,max(previous),actor,[],'death_script','SCPT:'+script['id'])
    adventure_file=out/'source/content/adventures.json'
    adventures=json.loads(adventure_file.read_text(encoding='utf-8'))if adventure_file.exists()else{}
    givers={norm(k):v for k,v in adventures.get('givers',{}).items()}
    def gate_conditions(gates):
        alternatives=[()]
        for gate in gates or []:
            qid=qids.get(norm(gate['journal']))
            if not qid:raise ValueError('Unknown authored gate journal: '+gate['journal'])
            if 'indices'in gate:
                values=gate['indices']
                if not values:raise ValueError('Empty authored gate indices')
                alternatives=[old+((qid,'0',int(value)),)for old in alternatives for value in values]
            if 'index'in gate or 'min'in gate:
                value=gate.get('min',gate.get('index'))
                alternatives=[old+((qid,'3',int(value)),)for old in alternatives]
            if 'max'in gate:
                alternatives=[old+((qid,'5',int(gate['max'])),)for old in alternatives]
        return alternatives
    def authored_points(point):
        aliases=point.get('giverIds')or([point['giverId']]if point.get('giverId')else[])
        if not aliases:return [(point,())]
        result=[]
        for alias in aliases:
            giver=givers.get(norm(alias))
            if not giver:raise ValueError('Unknown authored giver: '+alias)
            p={**point,**giver['point'],'giverId':giver['id']}
            for condition in gate_conditions(giver.get('gates',[])):result.append((p,condition))
        return result
    def add_authored(q,stage,p,label,conditions,kind):
        cell=p['key'];xyz=p['position'][:3]
        if cell not in index.cells or len(xyz)!=3 or not all(math.isfinite(float(v))for v in xyz):
            raise ValueError('Authored quest target missing from loaded profile: '+q['key'])
        actor=p.get('giverId','');xy=xyz[:2]
        tk=('authored',q['key'],stage,cell,norm(actor))if stage else('giver',norm(actor),cell)
        if tk not in target_keys:
            route={'position':xy,'cell':cell,'doors':0,'via':'authored_exterior'}if cell.startswith('exterior:')else anchor(cell)
            target_keys[tk]=len(targets)
            targets.append({'quest':q['id'],'qid':qids[q['key']],'ref_id':actor,
                'reference':'authored:'+q['key']+':'+str(stage),'kind':kind,'cell':cell,
                'cell_name':index.cells[cell].get('name',''),'position':xy,'position3':xyz,
                'world_anchor':route,'label':label,'confidence':'authored_static_objective'})
        target=target_keys[tk];cond=tuple(sorted(conditions));key=(qids[q['key']],stage,target,cond)
        if key not in rule_keys:
            rule_keys.add(key);rules.append({'qid':qids[q['key']],'stage':stage,'target':target,
                'conditions':cond,'source':'BTWQuestAdventures.esp:'+q['key']})
        return target
    authored=out/'source/content/adventure_markers.json'
    if authored.exists():
        for row in json.loads(authored.read_text(encoding='utf-8')):
            key=norm(row['quest']);q=quest_by_id.get(key)
            if not q:continue
            if row['stage']not in q['indices']:raise ValueError('Unknown authored quest stage: '+key)
            for p,conditions in authored_points(row['point']):
                add_authored(q,row['stage'],p,'Поручение: '+row['label'],conditions,'authored_objective')
    for job in adventures.get('quests',[]):
        if job.get('hidden'):continue
        q=quest_by_id.get(norm(job['id']))
        if not q:continue
        prerequisites=job.get('prerequisite',[])
        if isinstance(prerequisites,str):prerequisites=[prerequisites]
        required=[]
        for key in prerequisites:
            qid=qids.get(norm(key))
            if not qid:raise ValueError('Unknown authored prerequisite: '+key)
            required.append((qid,'3',100))
        for p,own in authored_points(job['board']):
            for gates in gate_conditions(job.get('gates',[])):
                add_authored(q,0,p,'Доступное поручение: '+q['title'],tuple(required)+own+gates,'authored_giver')
    reviewed_count=0;reviewed_keys=set()
    for path in sorted((out/'source/review273/reviews').glob('*_markers.json')):
        for row in json.loads(path.read_text(encoding='utf-8')):
            q=quest_by_id.get(norm(row['quest']));actor=norm(row['actor'])
            entity=index.entities.get(actor);stage=row['stage'];key=(norm(row['quest']),stage,actor)
            if not q or stage not in usable(q)or not entity or entity['type']!='NPC_'or key in reviewed_keys:
                raise ValueError('Invalid reviewed dynamic marker: '+str(key))
            reviewed_keys.add(key);reviewed_count+=1
            prior=[r for r in rules if r['qid']==qids[q['key']]and r['stage']==stage and norm(targets[r['target']]['ref_id'])==actor]
            # Retain OR alternatives and every secondary journal condition.
            alternatives={tuple(r['conditions'])for r in prior}or{()}
            removed={id(r)for r in prior};rules[:]=[r for r in rules if id(r)not in removed]
            for cond in sorted(alternatives):
                before=len(rules)
                add_authored(q,stage,{'key':row['cell'],'position':row['position'],'giverId':entity['id']},
                             row['label'],cond,'reviewed_dynamic_objective')
                for rule in rules[before:]:rule['source']='review273:'+path.name+':'+row['reason_ru']
    rules.sort(key=lambda v:(v['qid'],v['stage'],v['target']))
    document={'profile_digest':audit['profile_digest'],'targets':targets,'rules':rules,
              'rejected':dict(rejected),'limitations':['Hints are statically inferred; unknown dialogue filters and dynamic script branches are not proved.',
              'Positions are plugin placements; moving, spawned or already dead actors require live-world handling.',
              'Unmapped stages intentionally have no invented target.']}
    (out/'audit/quest_markers.json').write_text(json.dumps(document,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    h=['/* Generated stage-specific local hints; no network protocol. */',
       'typedef struct {unsigned short qid;unsigned char op;int value;} QMCond;',
       'typedef struct {unsigned qid;int stage;unsigned target,condition,count;} QMRule;',
       'typedef struct {const char*id,*cell,*note;float x,y,gx,gy;unsigned flags;} QMTarget;']
    conditions=[];flat=[]
    for rule in rules:
        start=len(conditions);conditions.extend(rule['conditions']);flat.append((rule['qid'],rule['stage'],rule['target'],start,len(rule['conditions'])))
    h.append('static const QMCond qmConditions[] = {'+','.join('{%d,%d,%d}'%(q,int(op),value)for q,op,value in conditions or [(0,'0',0)])+'};')
    h.append('static const QMRule qmRules[] = {'+','.join('{%d,%d,%d,%d,%d}'%r for r in flat or [(0,0,0,0,0)])+'};')
    h.append('static const QMTarget qmTargets[] = {')
    for target in targets:
        route=target['world_anchor'];gx,gy=route['position']if route else (0,0)
        flags=int(target['cell'].startswith('interior:'))|(2 if route else 0)
        cell=target['cell_name']if flags&1 else ''
        floats=','.join(format(float(v),'.9e')+'f'for v in [*target['position'],gx,gy])
        h.append('{'+cstr(target['ref_id'])+','+cstr(cell)+','+cstr(target['label'].replace('#','##'))+','+floats+','+str(flags)+'},')
    if not targets:h.append('{"","","",0,0,0,0,0},')
    h.append('};');h.append('#define QM_RULE_COUNT %du'%len(rules));h.append('#define QM_TARGET_COUNT %du'%len(targets))
    bounds=index.terrain
    minx=min([0]+[p[0]for p in bounds]);maxx=max([0]+[p[0]for p in bounds])
    miny=min([0]+[p[1]for p in bounds]);maxy=max([0]+[p[1]for p in bounds])
    h.extend(['#define QM_MIN_X '+str(minx),'#define QM_MAX_X '+str(maxx),'#define QM_MIN_Y '+str(miny),'#define QM_MAX_Y '+str(maxy)])
    (out/'source/native').mkdir(parents=True,exist_ok=True)
    (out/'source/native/quest_markers.h').write_text('\n'.join(h)+'\n',encoding='utf-8')
    build_head_catalog(index,targets,rules,out)
    audit['map_markers']={'targets':len(targets),'rules':len(rules),'quests':len({r['qid']for r in rules}),
        'active_quests':len({r['qid']for r in rules if r['stage']>0}),
        'giver_hints':sum(t['kind']in('quest_giver','authored_giver')for t in targets),
        'reviewed_dynamic_positions':reviewed_count,'terrain_bounds':[minx,maxx,miny,maxy],'world_anchors':sum(t['world_anchor']is not None for t in targets),
        'mode':'Local inferred hints; no packets or shared actor objects.','rejected':dict(rejected)}
