#!/usr/bin/env python3
"""Run the targeted, offline RC226 regression suite.

Requires a C compiler and Python 3; Lua 5.1/LuaJIT (Lupa) are preferred.
Installed Lua 5.4 can exercise the fixtures, explicitly labeled as such.
The host processes below are mocks, not a live TES3MP/Win64 run.
"""
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile
import wave

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tests'))
from lua_runtime226 import runtimes, script

cc=shlex.split(os.environ.get('CC','cc'))
base=['-std=c11','-O2']
win_fixture=['-fno-builtin','-fshort-wchar','-ffunction-sections',
             '-fdata-sections','-Wl,--gc-sections','-w']
strict=['-Wall','-Wextra','-Werror']
results=[]


def run(label,action):
    print('RUN',label,flush=True)
    try:
        action()
    except Exception as exc:
        print('FAIL',label,type(exc).__name__,exc,flush=True)
        results.append((label,False))
    else:
        results.append((label,True))


def command(args):
    subprocess.run([str(x) for x in args],cwd=ROOT,check=True)


with tempfile.TemporaryDirectory(prefix='btw226-regression-') as name:
    dest=Path(name)
    def c_test(label,paths,flags):
        output=dest/label
        command(cc+base+flags+[ROOT/p for p in paths]+['-lm','-o',output])
        command([output])
    native=[
        ('reconcile_gate',['tests/test_auction_sync226.c'],strict),
        ('client_protocol',['tests/test_auction_client226.c','source/auction/client/BTWAuction.c'],strict),
        ('sound_notice',['tests/test_confirmation_notice226.c'],strict),
        ('core_direct_calls',['tests/test_core_embedded226.c'],win_fixture),
        ('gui_main_thread',['source/integration/test_gui_bridge.c'],win_fixture),
        ('door_motion',['tests/test_door_motion.c'],win_fixture),
        ('door_runtime',['tests/test_door_runtime.c'],win_fixture),
        ('door_embedded',['tests/test_door_runtime.c'],win_fixture+['-DBTW_CORE_PRIVATE']),
        ('enchantment_context',['tests/test_enchantment_context223.c'],win_fixture),
        ('brutal_policy',['tests/test_brutal_combat225.c','source/brutalcombat/BTWBrutalCombat.c'],strict+['-pedantic']),
        ('brutal_adapter',['tests/test_brutal_runtime225.c','source/brutalcombat/BTWBrutalCombat.c'],strict+['-pedantic']),
    ]
    for label,files,flags in native:
        run(label,lambda l=label,p=files,f=flags:c_test(l,p,f))
    def embedded_symbols():
        objects=[]
        for path in ('source/core.c','source/doorpreview/BTWDoorPreview.c','source/enchantmentfix/BTWEnchantmentFix.c'):
            obj=dest/(Path(path).stem+'.o')
            command(cc+base+['-DBTW_CORE_PRIVATE','-D__try=','-D__finally=','-fno-builtin','-fshort-wchar','-w',
                             '-include',ROOT/'source/integration/module_api.h','-c',ROOT/path,'-o',obj])
            objects.append(obj)
        combined=dest/'combined.o'
        command(['ld','-r','-o',combined,*objects])
        symbols=subprocess.check_output(['nm','-g',str(combined)],text=True).splitlines()
        names=[row.split()[-1] for row in symbols if row.split()]
        assert names.count('DllMain')==1
        for function in ('BTWDoorPreview_Initialize','BTWEnchantmentFix_Initialize'):
            assert any(row.endswith(' T '+function) for row in symbols)
        assert 'BTWSkills_Load' not in names
        print('PASS private modules resolve directly in a single relocatable host fixture')
    run('embedded_symbols_not_win64',embedded_symbols)

for runtime in runtimes():
    for path in ('tests/test_server_hotfix226.lua','tests/test_brutal_activation226.lua',
                 'server/tests/test_auction_reservation210.lua'):
        run(runtime+' '+path,lambda r=runtime,p=path:script(r,ROOT/p,ROOT))
for path in ('tests/test_boosty_recovery192.py','tests/test_boosty_backend226.py',
             'tests/test_boosty_flow210.py','tests/test_boosty_combined_events.py'):
    run(path,lambda p=path:command([sys.executable,ROOT/p]))

def copies():
    for filename in ('btwAuction.lua','btwBoosty86.lua','btwSkills.lua','oblivion.lua'):
        expected=(ROOT/'scripts/custom'/filename).read_bytes()
        for folder in ('scripts','server','server_install/scripts/custom'):
            assert expected==(ROOT/folder/filename).read_bytes(),(folder,filename)
    print('PASS four canonical modules identical in all four deployment trees')
run('deployment_copies',copies)

def gift_sound():
    manifest=json.loads((ROOT/'source/audio119/PCM121_MANIFEST.json').read_text())
    clip=next(x for x in manifest['clips'] if x['id']==6)
    path=ROOT/'client/Data Files/Sound/btw_gift/confirm.wav'
    with wave.open(str(path),'rb') as sound:
        assert (sound.getnchannels(),sound.getsampwidth(),sound.getframerate(),sound.getnframes())==(1,2,22050,clip['samples'])
        assert hashlib.sha256(sound.readframes(sound.getnframes())).hexdigest()==clip['pcm_sha256']
    assert hashlib.sha256(path.read_bytes()).hexdigest()==clip['wav_sha256']
    print('PASS legacy Gift audio matches original project PCM and WAV digests')
run('gift_sound_resource',gift_sound)

passed=sum(ok for _,ok in results)
print(f'RESULT {passed}/{len(results)} targeted groups passed; no Win64/live server claim',flush=True)
for label,ok in results:
    if not ok:print('FAILED_GROUP',label,flush=True)
raise SystemExit(passed!=len(results))
