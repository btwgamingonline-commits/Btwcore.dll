"""Index effective TES3 resources and ALL actor placements for authored quests."""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from quest_catalog import records,decode,norm,tokens
from quest_dependencies import DependencyIndex

def build(paths,out):
    resources={};sources=[]
    for path in paths:
        sources.append({'file':path.name,'sha256':hashlib.sha256(path.read_bytes()).hexdigest()})
        for tag,flags,subs,offset in records(path):
            d=dict(subs)
            if tag not in {b'NPC_',b'CREA',b'INGR',b'MISC',b'BOOK',b'ALCH',b'WEAP',b'ARMO',b'CLOT',b'REPA',b'APPA',b'PROB',b'LOCK'}or b'NAME'not in d:continue
            text=lambda b:decode(b,'cp1251')
            ident=text(d[b'NAME']);key=norm(ident)
            if flags&32 or b'DELE'in d:resources.pop(key,None);continue
            row={'id':ident,'type':tag.decode(),'plugin':path.name,'name':text(d.get(b'FNAM',b'')),'script':text(d.get(b'SCRI',b''))}
            for k in ['ANAM','CNAM','RNAM','BNAM']:
                if k.encode()in d:row[k]=text(d[k.encode()])
            resources[key]=row
    index=DependencyIndex(decode,norm,tokens,'cp1251');actors={}
    for path in paths:
        for tag,flags,subs,offset in records(path):
            if tag not in (b'TES3',b'CELL'):continue
            index.consume(tag,flags,subs,offset,path.name)
            if tag==b'CELL':
                split=next((i for i,(k,v)in enumerate(subs)if k in (b'FRMR',b'MVRF')),len(subs))
                header=dict(subs[:split]);bits,x,y=struct.unpack('<Iii',header[b'DATA'])
                cellkey='interior:'+norm(decode(header.get(b'NAME',b''),'cp1251'))if bits&1 else f'exterior:{x},{y}'
                for key,row in index.references.items():
                    scoped=cellkey+'|'+key
                    if scoped in actors:
                        old=actors[scoped]
                        # Deletion/partial overrides may omit NAME. Do not
                        # accidentally keep the previous actor alive.
                        if not row['id']:row['id']=old['id']
                        actors[scoped]={**old,**row}
                    elif norm(row['id'])in resources and resources[norm(row['id'])]['type']in ('NPC_','CREA'):
                        actors[scoped]=row
                for key,moved in index.moves.items():
                    scoped=cellkey+'|'+key
                    if scoped in actors:actors[scoped]['cell']=moved['key']
                index.moves.clear()
                index.references.clear()
    actors=[r for r in actors.values()if not r['deleted']and'position'in r and r['cell']in index.cells and not index.cells[r['cell']]['deleted']]
    out.mkdir(parents=True,exist_ok=True)
    for name,obj in [('resource_index.json',resources),('world_index.json',{'sources':sources,'cells':index.cells,'actors':actors})]:
        (out/name).write_text(json.dumps(obj,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
    return len(resources),len(actors),len(index.cells)

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('plugins',nargs='+',type=Path);p.add_argument('--out',required=True,type=Path);a=p.parse_args();print(build(a.plugins,a.out))
