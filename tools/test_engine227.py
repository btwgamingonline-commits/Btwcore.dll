#!/usr/bin/env python3
"""Compile the actual 227 policy and adapter against typed test boundaries.

This is not a TES3MP executable build. The optional upstream check verifies
that the source overlay applies to the pinned public tree, without changing it.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--overlay-root', type=Path, default=ROOT/'source/engine227/overlay')
parser.add_argument('--upstream', type=Path, help='Pristine checkout of the pinned TES3MP tag')
args = parser.parse_args()
source = args.overlay_root.resolve()/'apps/openmw/mwmechanics'
test_dir = ROOT/'tests'
cxx = os.environ.get('CXX', 'c++')
flags = ['-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror', '-pedantic']

with tempfile.TemporaryDirectory(prefix='btw-engine227-') as directory:
    tmp = Path(directory)
    policy = tmp/'parry_policy'
    subprocess.run([cxx, *flags, '-I', str(source), str(test_dir/'test_engine_parry227.cpp'), '-o', str(policy)], check=True)
    subprocess.run([str(policy)], check=True)

    # Only these include boundaries are substituted in this fixture. All
    # production adapter logic and the production policy are compiled intact.
    engine = tmp/'apps/openmw/mwmechanics'
    engine.mkdir(parents=True)
    for name in ('btwcombat227.cpp', 'btwcombat227.hpp', 'btwparrypolicy227.hpp'):
        shutil.copy2(source/name, engine/name)
    wrappers = [
        'apps/openmw/mwmechanics/'+name for name in ('creaturestats.hpp','actorutil.hpp','combat.hpp','aisequence.hpp')
    ] + [
        'apps/openmw/mwbase/'+name for name in ('environment.hpp','mechanicsmanager.hpp')
    ] + [
        'apps/openmw/mwworld/'+name for name in ('class.hpp','inventorystore.hpp')
    ] + [
        'apps/openmw/mwmp/'+name for name in ('Main.hpp','LocalPlayer.hpp','Networking.hpp','MechanicsHelper.hpp')
    ] + ['components/esm/loadarmo.hpp','components/esm/loadweap.hpp','components/sceneutil/positionattitudetransform.hpp']
    for name in wrappers:
        target = tmp/name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text('#include "engine227_fixture.hpp"\n', encoding='utf-8')
    adapter = tmp/'parry_adapter'
    subprocess.run([cxx, *flags, '-I', str(tmp), '-I', str(engine), '-I', str(test_dir),
                    str(engine/'btwcombat227.cpp'), str(test_dir/'test_engine_adapter227.cpp'), '-o', str(adapter)], check=True)
    subprocess.run([str(adapter)], check=True)

sys.path.insert(0, str(test_dir))
from lua_runtime226 import runtimes, script
for runtime in runtimes():
    for name in ('test_brutal_activation226.lua','test_engine_permission227.lua'):
        script(runtime, test_dir/name, ROOT)
    print('PASS server grant fixtures:', runtime)

copies = ['scripts/btwSkills.lua','scripts/custom/btwSkills.lua','server/btwSkills.lua','server_install/scripts/custom/btwSkills.lua']
assert len({(ROOT/p).read_bytes() for p in copies})==1, 'Skill server trees differ'
print('PASS four identical server installation copies')

if args.upstream:
    subprocess.run([sys.executable, str(ROOT/'source/engine227/apply_overlay.py'),
                    '--check', str(args.upstream.resolve())], check=True)

print('PASS 227 source policy/adapter/server fixtures; full native engine build not performed by this test')
