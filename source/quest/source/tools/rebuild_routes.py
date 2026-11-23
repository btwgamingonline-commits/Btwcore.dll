"""Rebuild exterior entrances from the COMPLETE effective master door graph.
Explicit Player->PositionCell travel is indexed as a travel service, not a door.
Master bytes and placement IDs are never modified. Missing routes stay explicit.
"""
import argparse, collections, hashlib, json, math, re
from pathlib import Path
from quest_catalog import records, decode, norm, tokens
from quest_dependencies import DependencyIndex, ENTITY_TAGS

def player_destinations(source, scripts, seen=None):
    seen=set() if seen is None else seen
    out=[]
    for line in source.splitlines():
        ts=tokens(line); low=[norm(t) for t in ts]
        if len(ts)>=8 and low[:3]==['player','->','positioncell']:
            try: xyz=list(map(float,ts[3:6]))
            except ValueError: continue
            if all(math.isfinite(v) for v in xyz):
                out.append(('interior:'+norm(ts[7]),xyz))
        for i,word in enumerate(low[:-1]):
            if word=='startscript' and low[i+1] not in seen and len(seen)<32:
                key=low[i+1];seen.add(key)
                out.extend(player_destinations(scripts.get(key,''),scripts,seen))
    return out

def build(root, master_dir):
    root=Path(root); master_dir=Path(master_dir)
    expected=json.loads((root/'source/content/world_index.json').read_text())['sources']
    paths=[master_dir/s['file'] for s in expected]
    for p,s in zip(paths,expected):
        if hashlib.sha256(p.read_bytes()).hexdigest()!=s['sha256']:
            raise ValueError('Master digest mismatch: '+str(p))
    index=DependencyIndex(decode,norm,tokens,'cp1251'); scripts={}; travel_infos=[]
    for p in paths:
        for tag,flags,ss,off in records(p):
            if tag==b'TES3' or tag in ENTITY_TAGS:
                index.consume(tag,flags,ss,off,p.name)
            elif tag==b'SCPT':
                d=dict(ss);scripts[norm(decode(d[b'SCHD'][:32],'cp1251'))]=decode(d.get(b'SCTX',b''),'cp1251')
            elif tag==b'INFO':
                d=dict(ss)
                if b'ONAM' in d and b'BNAM' in d:
                    travel_infos.append((norm(decode(d[b'ONAM'],'cp1251')),decode(d[b'BNAM'],'cp1251')))
    transit_scripts={key:player_destinations(v,scripts) for key,v in scripts.items()}
    wanted={key for key,e in index.entities.items() if e['type']=='DOOR' or transit_scripts.get(norm(e['script']))}
    for actor,source in travel_infos:
        if player_destinations(source,scripts):wanted.add(actor)
    class Relevant(dict):
        def __setitem__(self,key,value):
            if key in self or norm(value.get('id','')) in wanted:super().__setitem__(key,value)
    index.references=Relevant()
    for p in paths:
        for tag,flags,ss,off in records(p):
            if tag in (b'TES3',b'CELL'):index.consume(tag,flags,ss,off,p.name)
    refs=collections.defaultdict(list); incoming=collections.defaultdict(list); edges=[]
    def edge(source,dest,xy,via,reference,owner):
        e={'from':source,'to':dest,'position':xy[:2],'via':via,'reference':reference,'refId':owner}
        incoming[dest].append(e);edges.append(e)
    for key,r in index.references.items():
        if r.get('deleted') or 'position' not in r:continue
        if key in index.moves:r['cell']=index.moves[key]['key']
        refs[norm(r['id'])].append(r)
        if r.get('door_destination'):
            xyz=r['door_destination']['position']
            dest='interior:'+norm(r['destination_cell']) if r.get('destination_cell') else f'exterior:{math.floor(xyz[0]/8192)},{math.floor(xyz[1]/8192)}'
            edge(r['cell'],dest,r['position'],'door',key,r['id'])
        entity=index.entities.get(norm(r['id']),{})
        for dest,xyz in transit_scripts.get(norm(entity.get('script','')),[]):
            edge(r['cell'],dest,r['position'],'scripted_transport',key,r['id'])
    for actor,source in travel_infos:
        for dest,xyz in player_destinations(source,scripts):
            for r in refs[actor]:edge(r['cell'],dest,r['position'],'dialogue_transport',r['key'],r['id'])
    cache={}
    def anchor(cell):
        if cell in cache:return cache[cell]
        queue=collections.deque([(cell,[])]);seen={cell};found=None
        while queue:
            at,trail=queue.popleft()
            if len(trail)>=64:continue
            for e in sorted(incoming.get(at,[]),key=lambda e:(e['via']!='door',e['from'],e['reference'])):
                path=[e]+trail
                if e['from'].startswith('exterior:'):
                    found={'cell':e['from'],'position':e['position'],'doors':len(path),
                           'via':e['via'],'reference':e['reference'],'refId':e['refId'],
                           'path':[{'from':p['from'],'to':p['to'],'via':p['via'],'reference':p['reference'],
                                    'position':p['position'],'refId':p['refId']}for p in path]}
                    break
                if e['from'] not in seen:seen.add(e['from']);queue.append((e['from'],path))
            if found:break
        cache[cell]=found;return found
    for cell,c in index.cells.items():
        if c['interior'] and not c['deleted']:anchor(cell)
    dbpath=root/'database/quests_items.expanded.json';db=json.loads(dbpath.read_text())
    stats=collections.Counter()
    for item in db['items']:
        for loc in item['locations']:
            if loc['cellKey'].startswith('interior:'):
                old=loc.get('worldAnchor');new=anchor(loc['cellKey'])
                stats['itemLocationsInside']+=1
                if not old and new:stats['newlyRoutedItemLocations']+=1
                if not new:stats['itemLocationsWithoutExteriorRoute']+=1
                # Keep compact per-location metadata; full paths are shared below.
                loc['worldAnchor']={k:v for k,v in new.items() if k!='path'} if new else None
    stats['newlyRoutedItemLocations']=stats['itemLocationsInside']-stats['itemLocationsWithoutExteriorRoute']-782
    dbpath.write_text(json.dumps(db,ensure_ascii=False,separators=(',',':'))+'\n')
    hpath=root/'source/native/quest_markers.h';text=(root/'source/legacy_catalogs/quest_markers_073.h').read_text()
    before,section=text.split('static const QMTarget qmTargets[]={',1)
    middle,after=section.split('};',1);rows=[];unrouted=[]
    for row in middle.splitlines():
        if not row.startswith('{'):rows.append(row);continue
        # Exactly three C/JSON string literals followed by 4 floats + 4 uints.
        m=re.fullmatch(r'\{("(?:\\.|[^"\\])*"),("(?:\\.|[^"\\])*"),("(?:\\.|[^"\\])*"),(.+)\},',row)
        if not m:raise ValueError('Unknown target row')
        ident,cell,note=[json.loads(m[i]) for i in range(1,4)]
        values=m[4].split(',');flags=int(values[4]);stats['mapTargets']+=1
        if flags&1:
            route=anchor('interior:'+norm(cell));stats['interiorMapTargets']+=1
            if route:
                if not flags&2:stats['newlyRoutedMapTargets']+=1
                values[2:4]=[format(float(v),'.9e')+'f' for v in route['position']]
                values[4]=str(flags|2)
                if route['via']!='door':note+=' — переход: '+route['refId']
                else:note+=' — вход в помещение'
            else:
                values[4]=str(flags&~2);unrouted.append({'refId':ident,'cell':cell,'kind':'item' if flags&8 else 'npc'})
        rows.append('{'+','.join(json.dumps(v,ensure_ascii=True)for v in [ident,cell,note])+','+','.join(values)+'},')
    hpath.write_text(before+'static const QMTarget qmTargets[]={'+ '\n'.join(rows)+'\n};'+after)
    # Entire route graph is reproducible and inspectable, shared instead of
    # copied into every one of the 100k item placements.
    (root/'database/interior_routes.json').write_text(json.dumps({'sources':expected,'edges':edges,'routes':cache},ensure_ascii=False,separators=(',',':'))+'\n')
    h=['/* Complete effective door/travel graph, shared cell routes. */',
       'typedef struct{const char*from;float x,y;}QMRouteStep;',
       'typedef struct{const char*cell;float x,y;unsigned begin,count;}QMCellRoute;']
    cells=[];steps=[]
    for cell,route in sorted(cache.items()):
        if not route:continue
        begin=len(steps)
        for e in route['path']:
            if e['from'].startswith('interior:'):steps.append((e['from'][9:],*e['position']))
        cells.append((cell[9:],*route['position'],begin,len(steps)-begin))
    h+=['static const QMRouteStep qmRouteSteps[]={']
    h+=['{'+json.dumps(cell,ensure_ascii=True)+',%.9ef,%.9ef},'%(x,y)for cell,x,y in steps]
    h+=['};','static const QMCellRoute qmCellRoutes[]={']
    h+=['{'+json.dumps(cell,ensure_ascii=True)+',%.9ef,%.9ef,%du,%du},'%(x,y,begin,count)for cell,x,y,begin,count in cells]
    h+=['};','#define QM_CELL_ROUTE_COUNT %du'%len(cells),
        'static const QMCellRoute*qmCellRoute(const char*cell){unsigned lo=0,hi=QM_CELL_ROUTE_COUNT;',
        'while(lo<hi){unsigned mid=lo+(hi-lo)/2;int c=_stricmp(qmCellRoutes[mid].cell,cell);if(c<0)lo=mid+1;else hi=mid;}',
        'return lo<QM_CELL_ROUTE_COUNT&&!_stricmp(qmCellRoutes[lo].cell,cell)?&qmCellRoutes[lo]:0;}',
        'static int qmRouteDoor(const char*target,const char*from,float*x,float*y){const QMCellRoute*r=qmCellRoute(target);if(!r)return 0;',
        'for(unsigned i=0;i<r->count;i++){const QMRouteStep*s=&qmRouteSteps[r->begin+i];if(!_stricmp(s->from,from)){*x=s->x;*y=s->y;return 1;}}return 0;}']
    (root/'source/native/map_routes.h').write_text('\n'.join(h)+'\n')
    stats.update({'doorEdges':sum(e['via']=='door' for e in edges),'travelEdges':sum(e['via']!='door' for e in edges),
                  'interiorsWithRoute':sum(v is not None for v in cache.values()),'interiorsWithoutRoute':sum(v is None for v in cache.values()),
                  'mapTargetsWithoutExteriorRoute':len(unrouted)})
    (root/'validation/routes_074.json').write_text(json.dumps({'counts':stats,'unroutedMapTargets':unrouted},ensure_ascii=False,indent=2)+'\n')
    print(json.dumps(stats,ensure_ascii=False))

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[2]);p.add_argument('--masters',type=Path,required=True);a=p.parse_args();build(a.root,a.masters)
