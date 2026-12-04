#!/usr/bin/env python3
"""Compile the touched C++ engine units through the generated Ninja build.

No fake engine headers: derive exact targets from CMake's compile database.
"""
import json
from pathlib import Path
import shlex
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
source = root/'engine/tes3mp'
build = Path(sys.argv[1]).resolve()
manifest = json.loads((root/'source/engine227/upstream.json').read_text(encoding='utf-8'))
database = json.loads((build/'compile_commands.json').read_text(encoding='utf-8'))
targets=[]
changed={change['path'] for change in manifest['files'] if change['path'].endswith('.cpp')}
history_file=root/'engine/source-history228.json'
if history_file.is_file():
    history=json.loads(history_file.read_text(encoding='utf-8'))
    prefix='engine/tes3mp/'
    diff=subprocess.check_output(['git','-C',str(root),'diff','--name-only',
        history['upstream_import_commit'],'HEAD','--',prefix+'apps/openmw/'],text=True)
    changed.update(line.removeprefix(prefix) for line in diff.splitlines()
                   if line.startswith(prefix) and line.endswith('.cpp'))
for change in sorted(changed):
    if change.endswith('_test.cpp'):
        continue # separately linked and executed by the real Bullet test target
    path=(source/change).resolve()
    if not path.is_file():
        # A reviewed deletion is not a translation unit.
        continue
    entries=[entry for entry in database if (Path(entry['directory'])/entry['file']).resolve()==path]
    if len(entries)>1:
        entries=[entry for entry in entries if 'CMakeFiles/tes3mp.dir/' in entry.get('command',' '.join(entry.get('arguments',[])))]
    if len(entries)!=1:
        raise SystemExit('Expected one actual compile command for '+str(path))
    entry=entries[0]
    args=entry.get('arguments') or shlex.split(entry['command'])
    output=(Path(entry['directory'])/args[args.index('-o')+1]).resolve()
    targets.append(str(output.relative_to(build)))
if len(targets)<8:
    raise SystemExit('Incomplete real-engine compile target list')
print('Compiling',len(targets),'real C++ translation units',flush=True)
subprocess.run(['cmake','--build',str(build),'--parallel','2','--target',*targets],check=True)
assert all((build/t).is_file() for t in targets)
print('PASS all',len(targets),'modified C++ engine translation units compiled with actual TES3MP headers',flush=True)
