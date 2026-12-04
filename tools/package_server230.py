#!/usr/bin/env python3
"""Create a variant-aware update from actual source changes, not user data."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile,ZIP_DEFLATED

ROOT=Path(__file__).resolve().parents[1]
REQUIRED={
    'scripts/customScripts.lua','scripts/customEventHooks.lua','scripts/customCommandHooks.lua',
    'scripts/eventHandler.lua','scripts/logicHandler.lua','scripts/player/base.lua','scripts/player/json.lua',
}


def git(*args):
    return subprocess.check_output(['git','-C',str(ROOT),*args])


def sha(data):return hashlib.sha256(data).hexdigest()
def lf(data):return data.replace(b'\r\n',b'\n')


def target_for(path):
    if path.startswith('server_install/scripts/custom/'):
        return path.removeprefix('server_install/')
    if path.startswith('server/'):
        return 'scripts/custom/'+path.removeprefix('server/')
    return path


def before(base,path):
    found=subprocess.run(['git','-C',str(ROOT),'show',base+':'+path],stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)
    return found.stdout if found.returncode==0 else None


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base',required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--audit',type=Path)
    parser.add_argument('--self-test',action='store_true')
    args=parser.parse_args()
    base=git('rev-parse',args.base).decode().strip()
    changed=git('diff','--name-only','-z',base,'--','scripts','server','server_install/scripts').decode().split('\0')
    changed+=git('ls-files','--others','--exclude-standard','-z','scripts/custom/btwTimerCompat230.lua').decode().split('\0')
    changed=sorted({p for p in changed if p.endswith('.lua') and '/tests/' not in p and (ROOT/p).is_file()})
    groups={};payloads={};fixtures={}
    for path in changed:
        target=target_for(path);old=before(base,path);data=(ROOT/path).read_bytes()
        variants=groups.setdefault(target,[])
        digest=sha(data)
        # Prefer actual load-path source copies; retain the original behavior
        # for distinct server_install and server historical variants.
        payload='variants/'+digest[:16]+'/'+target
        if path==target:payload=target
        if payload not in payloads:payloads[payload]=data
        row={'source':path,'file':payload,'before':sha(old) if old is not None else None,
             'before_lf':sha(lf(old)) if old is not None else None,'after':digest}
        if not any(v['before']==row['before'] and v['after']==digest for v in variants):variants.append(row)
        if path==target or target not in fixtures:fixtures[target]=old
    for target,variants in groups.items():
        variants.sort(key=lambda row:(row['source']!=target,row['source']))
        if target not in payloads:payloads[target]=payloads[variants[0]['file']]
        for v in variants:
            if v['after']==sha(payloads[target]):v['file']=target
        seen={}
        for v in variants:
            key=v['before_lf'];new=sha(lf(payloads[v['file']]))
            if key in seen and new!=seen[key]:raise SystemExit('Ambiguous baseline for '+target)
            seen[key]=new
    manifest={'version':230,'base_commit':base,'source_commit':git('rev-parse','HEAD').decode().strip(),
        'targets':[{'target':target,'required':target in REQUIRED or
                    (target.startswith('scripts/custom/') and '/custom/' not in target[len('scripts/custom/'):]
                     and target.rsplit('/',1)[1] not in ('customScripts.lua','customEventHooks.lua','customCommandHooks.lua','eventHandler.lua','logicHandler.lua')),
                    'variants':variants} for target,variants in sorted(groups.items())]}
    args.output.parent.mkdir(parents=True,exist_ok=True)
    with ZipFile(args.output,'w',compression=ZIP_DEFLATED,compresslevel=7) as archive:
        for name in sorted({v['file'] for t in manifest['targets'] for v in t['variants']}|set(groups)):
            archive.writestr(name,payloads[name])
        archive.writestr('manifest.json',json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
        archive.write(ROOT/'tools/install_server_lua230.py','install_server_lua230.py')
        archive.write(ROOT/'docs/SERVER230_INSTALL_RU.md','README_RU.md')
        if args.audit:archive.write(args.audit,'AUDIT_INVENTORY.json')
    print('Packaged',len(changed),'changed repository Lua copies,',len(groups),'installation paths')
    if args.self_test:
        with tempfile.TemporaryDirectory(prefix='btw230-update-test-') as name:
            temp=Path(name);package=temp/'package';server=temp/'server';server.mkdir()
            with ZipFile(args.output) as archive:archive.extractall(package)
            for target,old in fixtures.items():
                if old is not None:
                    path=server/target;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(lf(old))
            installer=['python3',str(package/'install_server_lua230.py'),'--root',str(server)]
            subprocess.run(installer,check=True)
            assert not list(server.glob('BTW230_Lua_Backup_*'))
            subprocess.run(installer+['--apply'],check=True)
            subprocess.run(installer,check=True)
            p=server/'scripts/customScripts.lua';p.write_bytes(p.read_bytes()+b'\n-- local modification\n')
            snapshot={str(p):p.read_bytes() for p in server.glob('scripts/**/*.lua')}
            result=subprocess.run(installer+['--apply'])
            assert result.returncode!=0 and snapshot=={str(p):p.read_bytes() for p in server.glob('scripts/**/*.lua')}
        print('PASS version-aware update preflight, apply, idempotence and modified-file protection')


if __name__=='__main__':main()
