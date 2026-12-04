#!/usr/bin/env python3
"""Offline regressions for the actual new server Lua modules."""
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tests'))
from lua_runtime226 import runtimes,script

for runtime in runtimes():
    for filename in ('test_runtime230.lua','test_lifecycle230.lua'):
        print('RUN',runtime,filename,flush=True)
        script(runtime,ROOT/'server/tests'/filename,ROOT)
print('PASS BTW230 isolated runtime and connection lifecycle')
