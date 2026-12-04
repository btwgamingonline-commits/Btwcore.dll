#!/usr/bin/env python3
"""Run the restored project regression suite using real Lua 5.1/LuaJIT.

This supplements tools/test_brutal225.py and the clean Win64 build. No live
server, real player data or network endpoint is used by these test fixtures.
"""
import importlib
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)
cc = shlex.split(os.environ.get('CC', 'cc'))
groups = '''combat_perks68 combat_balance193 skill_update205 auction_reservation210
craft_confirmation192 spellbook_ranks194 quest_drop103 quest_personal100 quest_pickup218
instances217 world_boss98 player_progress220 necromancer75 traps96 smith102 second_life68
spellforge_static221 reanimate73 oblivion_preauth99 oblivion_time_integration70
security56 oblivion_bans events103 ash_disabled_network sync_authority summon_equipment81'''.split()
lua_tests = [(f'server/tests/test_{g}.lua', str(ROOT/'server/oblivion.lua') if g=='oblivion_bans' else str(ROOT)) for g in groups]
lua_tests += [('server/tests/test_rc42_stealth_loadout.lua', str(ROOT/'server/weaponMastery.lua')),
              ('server/tests/test_drop_targeted58.lua', str(ROOT)),
              ('tests/test_gladiator_slow.lua', str(ROOT)), ('tests/test_bleed223.lua', str(ROOT)),
              ('source/quest/source/tests/test_container_delivery.lua', str(ROOT/'source/quest'))]
results = []


def run(label, action):
    print('RUN', label, flush=True)
    try:
        action()
    except Exception as exc:
        results.append((label, False))
        print('FAIL', label, type(exc).__name__, str(exc), flush=True)
    else:
        results.append((label, True))
        print('PASS', label, flush=True)


def run_lua(runtime, file, arg):
    lua = runtime.LuaRuntime(unpack_returned_tuples=True)
    lua.globals().arg = lua.table_from({0: file, 1: arg})
    if file.endswith('test_events103.lua'):
        lua.globals().package.path = str(ROOT/'scripts/?.lua')+';'+lua.globals().package.path
    lua.globals().print = lambda *a: print(*a, flush=True)
    if file.endswith('test_drop_targeted58.lua'):
        lua.execute('local f=load; load=function(s,...) if type(s)=="string" then return loadstring(s,...) end; return f(s,...) end')
    lua.execute((ROOT/file).read_text(encoding='utf-8'))


for name in ('lua51', 'luajit21'):
    runtime = importlib.import_module('lupa.' + name)
    for file, arg in lua_tests:
        run(name+' '+file, lambda m=runtime, p=file, a=arg: run_lua(m,p,a))

native_tests = ['tests/test_combat_balance193.c', 'source/quest/source/tests/test_head_markers.c',
                'tests/test_craft_confirmation192.c', 'tests/test_gui_cfg210.c',
                'tests/test_mastery_description207.c', 'tests/test_sign194.c',
                'tests/test_view_distance212.c', 'tests/test_projectile210.c',
                'tests/test_spellbook_runtime.c', 'tests/test_door_motion.c',
                'tests/test_door_runtime.c', 'tests/test_enchantment_context223.c']
with tempfile.TemporaryDirectory(prefix='btw225-regression-') as name:
    dest=Path(name)
    def run_c(path):
        output=dest/Path(path).stem
        subprocess.run(cc+['-std=c11','-O2','-fno-builtin','-fshort-wchar','-ffunction-sections',
                           '-fdata-sections','-Wl,--gc-sections','-w',str(ROOT/path),'-lm','-o',str(output)],check=True)
        subprocess.run([str(output)],check=True)
    for path in native_tests:
        run(path, lambda p=path:run_c(p))

for file in ['tests/test_netsync_replay.py','tests/test_boosty_recovery192.py',
             'tests/test_boosty_combined_events.py','tests/test_boosty_flow210.py']:
    run(file,lambda p=file:subprocess.run([sys.executable,str(ROOT/p)],check=True))

passed=sum(ok for _,ok in results)
print(f'RESULT {passed}/{len(results)} regression groups passed',flush=True)
for label, ok in results:
    if not ok: print('FAILED_GROUP',label,flush=True)
sys.exit(0 if passed==len(results) else 1)
