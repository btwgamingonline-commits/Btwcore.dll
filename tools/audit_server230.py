#!/usr/bin/env python3
"""Inventory the actual server tree without running player data or network code.

Both the Lua 5.1 and LuaJIT 2.1 parsers are used. The dependency/registration
inventory is lexical evidence, not a claim that every runtime branch executed.
"""
import argparse
import collections
import hashlib
import importlib
import json
import re
import subprocess
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT=Path(__file__).resolve().parents[1]
PARSER=argparse.ArgumentParser(description=__doc__)
PARSER.add_argument('--output',type=Path,required=True)
PARSER.add_argument('--source-snapshot',type=Path)
args=PARSER.parse_args()

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def tracked_lua():
    all_names=subprocess.check_output(['git','-C',str(ROOT),'ls-files','-z'],text=True).split('\0')
    return sorted(name for name in all_names if name.endswith('.lua') and name.startswith(
        ('scripts/','server/','server_install/scripts/')) and (ROOT/name).is_file())

def tokens(source):
    """Return (token kind, value, line). Ignore actual Lua comments."""
    result=[]; i=0; line=1; size=len(source)
    long_open=re.compile(r'\[(=*)\[')
    identifier=re.compile(r'[A-Za-z_][A-Za-z_0-9]*')
    while i<size:
        start=i; c=source[i]
        if c.isspace():
            line+=c=='\n';i+=1;continue
        comment=source.startswith('--',i)
        opening=long_open.match(source,i+2 if comment else i)
        if opening:
            closing=']'+opening.group(1)+']'
            end=source.find(closing,opening.end())
            end=size if end<0 else end+len(closing)
            if not comment:result.append(('string','',line))
            line+=source.count('\n',i,end);i=end;continue
        if comment:
            end=source.find('\n',i)
            i=size if end<0 else end;continue
        if c in ('"',"'"):
            i+=1
            while i<size:
                if source[i]=='\\':i+=2;continue
                if source[i]==c:break
                i+=1
            value=source[start+1:i]
            result.append(('string',value,line));i=min(size,i+1)
            line+=source.count('\n',start,i);continue
        word=identifier.match(source,i)
        if word:
            result.append(('word',word.group(),line));i=word.end();continue
        result.append(('symbol',c,line));i+=1
    return result

def inventory(source):
    ts=tokens(source); vals=[v for _,v,_ in ts]; n=len(ts)
    requires=[]; dynamic=[]; hooks=[]; timers=[]; commands=[]; globals_=[]; api=set()
    def literal(index):
        return ts[index][1] if index<n and ts[index][0]=='string' else None
    for i,(kind,value,line) in enumerate(ts):
        if kind!='word':continue
        if value=='require':
            j=i+1
            if j<n and vals[j] in ('(',','):j+=1
            module=literal(j)
            if module and re.fullmatch(r'[A-Za-z0-9_.\-/]+',module):
                requires.append(module)
            elif j<n and vals[j]!='=':dynamic.append(line)
        if value in ('registerHandler','registerValidator','registerCommand') and i+2<n and vals[i+1]=='(':
            arg=literal(i+2)
            if arg:
                (commands if value=='registerCommand' else hooks).append([arg,value,line])
        if value in ('CreateTimer','CreateTimerEx') and i>=2 and vals[i-2:i]==['tes3mp','.'] and i+2<n and vals[i+1]=='(':
            callback=literal(i+2)
            if callback:timers.append([callback,value,line])
        if value=='tes3mp' and i+3<n and vals[i+1]=='.' and ts[i+2][0]=='word' and vals[i+3]=='(':
            api.add(vals[i+2])
        if value=='function' and i+2<n and ts[i+1][0]=='word' and vals[i+2]=='(' and (i==0 or vals[i-1]!='local'):
            globals_.append([vals[i+1],line])
        if i+2<n and vals[i+1:i+3]==['=','function'] and (i==0 or vals[i-1] not in ('local','.',':') or (i>=2 and vals[i-2:i]==['_G','.'])):
            globals_.append([value,line])
    return {'requires':sorted(set(requires)),'dynamic_require_lines':dynamic,
            'hooks':hooks,'timers':timers,'commands':commands,'global_functions':globals_,
            'tes3mp_api':sorted(api)}

names=tracked_lua()
syntax={}; source_index={}; cache={}
lua_runtimes={}
for name in ('lua51','luajit21'):
    module=importlib.import_module('lupa.'+name)
    lua=module.LuaRuntime(unpack_returned_tuples=True)
    lua_runtimes[name]=lua.eval('function(s,n) local f,e=loadstring(s,n); return f~=nil, e end')
for name in names:
    path=ROOT/name; h=digest(path)
    if h not in cache:
        raw=path.read_bytes()
        # Use bytes in both Lua runtimes; source may include Windows CRLF or legacy text.
        checks={}
        for runtime,parse in lua_runtimes.items():
            try:
                ok,error=parse(raw,'@'+name)
                checks[runtime]=None if ok else str(error).split('\n')[0][:240]
            except Exception as exc:checks[runtime]=type(exc).__name__+': '+str(exc)[:180]
        lex=inventory(raw.decode('utf-8',errors='replace'))
        cache[h]=(checks,lex)
    syntax[name]=cache[h][0]
    source_index[name]={'sha256':h,'size':path.stat().st_size,**cache[h][1]}

def resolve(module):
    rel=module.replace('.','/').lstrip('/')
    for name in ('scripts/'+rel+'.lua','scripts/'+rel+'/init.lua'):
        if name in source_index:return name
    return None

def closure(roots):
    visited=set();todo=list(roots);external=collections.defaultdict(set);links=[]
    while todo:
        name=todo.pop()
        if name in visited or name not in source_index:continue
        visited.add(name)
        for module in source_index[name]['requires']:
            target=resolve(module)
            if target:
                links.append([name,module,target]);todo.append(target)
            else:external[module].add(name)
    return sorted(visited),{k:sorted(v) for k,v in sorted(external.items())},links

api=set()
for path in (ROOT/'engine/tes3mp/apps/openmw-mp/Script').rglob('*.hpp'):
    api.update(re.findall(r'\{\s*"([A-Za-z_][A-Za-z_0-9]*)"\s*,\s*(?:[A-Za-z_]\w*::)+',path.read_text(errors='replace')))

def summarize(roots):
    active,external,links=closure(roots)
    global_owners=collections.defaultdict(list);command_owners=collections.defaultdict(list)
    timer_owners=collections.defaultdict(list);hooks=collections.Counter(); used=collections.defaultdict(set)
    for name in active:
        row=source_index[name]
        for symbol,line in row['global_functions']:global_owners[symbol].append([name,line])
        for command,kind,line in row['commands']:command_owners[command.lower()].append([name,line])
        for timer,kind,line in row['timers']:timer_owners[timer].append([name,line])
        for event,kind,line in row['hooks']:hooks[event+':'+kind]+=1
        for call in row['tes3mp_api']:used[call].add(name)
    return {'files':active,'external_requires':external,'edges':links,
        'global_candidates':{k:v for k,v in global_owners.items() if len({x[0] for x in v})>1},
        'command_candidates':{k:v for k,v in command_owners.items() if len(v)>1},
        'timer_callbacks':dict(timer_owners),
        'unresolved_timer_callback_candidates':{k:v for k,v in timer_owners.items() if k not in global_owners},
        'hook_counts':dict(hooks),
        'api_candidates':{k:sorted(v) for k,v in used.items() if api and k not in api},
        'api_referenced':len(used)}

duplicates=collections.defaultdict(list)
for name in names:
    # Historical locations are reported, not automatically made identical.
    duplicates[Path(name).name].append([name,source_index[name]['sha256']])
duplicates={k:v for k,v in duplicates.items() if len(v)>1 and len({x[1] for x in v})>1}
result={'commit':subprocess.check_output(['git','-C',str(ROOT),'rev-parse','HEAD'],text=True).strip(),
        'files':len(names),'unique_blobs':len(cache),'api_symbols_known':len(api),
        'syntax_failures':{k:{r:e for r,e in v.items() if e} for k,v in syntax.items() if any(v.values())},
        'root_loader':summarize(['scripts/serverCore.lua','scripts/customScripts.lua']),
        'alternate_loader':summarize(['scripts/custom/serverCore.lua','scripts/custom/customScripts.lua']),
        'divergent_copies':duplicates,'inventory':source_index}
args.output.parent.mkdir(parents=True,exist_ok=True)
args.output.write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
print('Lua sources',result['files'],'unique',result['unique_blobs'],'syntax failures',len(result['syntax_failures']))
print('Root static dependency closure',len(result['root_loader']['files']),'alternate',len(result['alternate_loader']['files']))
print('Divergent basename groups',len(duplicates),'known native API symbols',len(api))
if args.source_snapshot:
    args.source_snapshot.parent.mkdir(parents=True,exist_ok=True)
    with ZipFile(args.source_snapshot,'w',compression=ZIP_DEFLATED,compresslevel=6) as out:
        # Exact source texts only. No player data, database state, logs or APK.
        for name in names:out.write(ROOT/name,name)
        for name in ('tests/lua_runtime226.py','tools/test_full225.py','tools/test_hotfix226.py'):
            if (ROOT/name).is_file():out.write(ROOT/name,name)
        out.write(args.output,'server-audit.json')
