#!/usr/bin/env python3
"""Run the new Lua facade against the already compiled reference host."""
import argparse
from pathlib import Path
import shutil
import socket
import subprocess
import tempfile
import os

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('reference',type=Path)
params=parser.parse_args()
reference=params.reference.resolve()
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='btw230-compat-') as base:
    dest=Path(base)
    binary=dest/'tes3mp-server';shutil.copyfile(reference/'tes3mp-server',binary);binary.chmod(0o755)
    home=dest/'fixture';(home/'scripts/custom').mkdir(parents=True);(home/'data').mkdir()
    for name in ('customEventHooks.lua','custom/btwTimerCompat230.lua','custom/btwEventClock98.lua'):
        shutil.copyfile(root/'scripts'/name,home/'scripts'/name)
    shutil.copyfile(root/'engine/tests/timer_compat230.lua',home/'scripts/fixture.lua')
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1',0));port=sock.getsockname()[1]
    (dest/'tes3mp-server-default.cfg').write_text(
        '[General]\nlocalAddress = 127.0.0.1\nport = '+str(port)+'\nmaximumPlayers = 2\n'
        'hostname = BTW offline compatibility fixture\nlogLevel = 1\npassword =\n'
        '[Plugins]\nhome = '+str(home)+'\nplugins = fixture.lua\n'
        '[MasterServer]\nenabled = false\naddress = 127.0.0.1\nport = 9\nrate = 10000\n')
    env=os.environ.copy()
    for key,sub in [('XDG_CONFIG_HOME','config'),('XDG_DATA_HOME','data'),('XDG_CACHE_HOME','cache')]:
        folder=dest/sub;folder.mkdir();env[key]=str(folder)
    p=subprocess.run([str(binary),'--resources',str(reference/'resources'),'--no-logs'],cwd=dest,
        env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=25)
    print(p.stdout)
    if p.returncode!=0 or 'PASS BTW230 native host Lua compatibility dispatcher' not in p.stdout:
        raise SystemExit('native host compatibility fixture failed')
