#!/usr/bin/env python3
"""Package only the compatible BTW231 Lua change from the pinned baseline."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile,ZIP_DEFLATED

ROOT=Path(__file__).resolve().parents[1]
BASE='b8294b92d47a4ac9a64dce38b43090b7588f18d5'
PATHS=('scripts/custom/btwSkills.lua','scripts/btwSkills.lua','server/btwSkills.lua','server_install/scripts/custom/btwSkills.lua')

def sha(data):return hashlib.sha256(data).hexdigest()
def lf(data):return data.replace(b'\r\n',b'\n')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--base',default=BASE)
    p.add_argument('--source-commit')
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    git=lambda *a:subprocess.check_output(['git','-C',str(ROOT),*a])
    current=(ROOT/PATHS[0]).read_bytes()
    previous=git('show',args.base+':'+PATHS[0])
    for path in PATHS:
        if (ROOT/path).read_bytes()!=current or git('show',args.base+':'+path)!=previous:
            raise SystemExit('Divergent Lua copies require explicit variant review: '+path)
    commit=args.source_commit or git('rev-parse','HEAD').decode().strip()
    manifest={'version':231,'base_commit':BASE,'source_commit':commit,'targets':[]}
    for name in PATHS[:2]:
        manifest['targets'].append({'target':name,'required':name==PATHS[0],
            'variants':[{'source':name,'file':name,'before':sha(previous),'before_lf':sha(lf(previous)),'after':sha(current)}]})
    args.output.parent.mkdir(parents=True,exist_ok=True)
    with ZipFile(args.output,'w',compression=ZIP_DEFLATED,compresslevel=8) as z:
        for name in PATHS[:2]:z.writestr(name,current)
        z.writestr('manifest.json',json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
        z.write(ROOT/'tools/install_server_lua231.py','install_server_lua231.py')
        z.write(ROOT/'docs/ENGINE231_RU.md','README_RU.md')
        z.writestr('btwSkills231.patch',git('diff','--no-ext-diff',args.base,'--',PATHS[0]))
    if args.self_test:
        with tempfile.TemporaryDirectory(prefix='btw231-server-lua-') as d:
            temp=Path(d);server=temp/'server';package=temp/'update'
            for name in PATHS[:2]:
                target=server/name;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(lf(previous))
            with ZipFile(args.output) as z:z.extractall(package)
            cmd=['python3',str(package/'install_server_lua231.py'),'--root',str(server)]
            subprocess.run(cmd,check=True)
            assert not list(server.glob('BTW231_Lua_Backup_*'))
            subprocess.run(cmd+['--apply'],check=True)
            assert all((server/n).read_bytes()==lf(current) for n in PATHS[:2])
            subprocess.run(cmd,check=True)
            target=server/PATHS[1];target.write_bytes(target.read_bytes()+b'\n-- local fixture change\n')
            snap={n:(server/n).read_bytes() for n in PATHS[:2]}
            assert subprocess.run(cmd+['--apply']).returncode!=0
            assert all((server/n).read_bytes()==b for n,b in snap.items())
        print('PASS exact Lua update, LF compatibility, backup, idempotence, refusal of locally modified scripts')
    print('Packaged two existing optional/required load paths of the same verified Lua module.')

if __name__=='__main__':main()
