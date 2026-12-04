#!/usr/bin/env python3
"""Run the compiled TES3MP server in an isolated loopback-only fixture."""
import argparse
import os
from pathlib import Path
import shutil
import socket
import subprocess
import tempfile

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('server',type=Path)
parser.add_argument('resources',type=Path)
args=parser.parse_args()
server=args.server.resolve();resources=args.resources.resolve()
fixture=Path(__file__).resolve().parent/'tests/timer230.lua'
with tempfile.TemporaryDirectory(prefix='btw230-native-server-') as name:
    dest=Path(name);binary=dest/'tes3mp-server'
    shutil.copy2(server,binary)
    home=dest/'fixture-server';(home/'scripts').mkdir(parents=True)
    (home/'data').mkdir()
    shutil.copy2(fixture,home/'scripts/timer230.lua')
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as probe:
        probe.bind(('127.0.0.1',0));port=probe.getsockname()[1]
    config=(
        '[General]\nlocalAddress = 127.0.0.1\nport = '+str(port)+
        '\nmaximumPlayers = 2\nhostname = BTW offline 230 fixture\nlogLevel = 1\npassword =\n'
        '[Plugins]\nhome = '+str(home)+'\nplugins = timer230.lua\n'
        '[MasterServer]\nenabled = false\naddress = 127.0.0.1\nport = 9\nrate = 10000\n'
    )
    (dest/'tes3mp-server-default.cfg').write_text(config)
    env=os.environ.copy()
    for key,sub in [('XDG_CONFIG_HOME','config'),('XDG_DATA_HOME','data'),('XDG_CACHE_HOME','cache')]:
        location=dest/sub;location.mkdir();env[key]=str(location)
    result=subprocess.run([str(binary),'--resources',str(resources),'--no-logs'],
                          cwd=dest,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                          text=True,timeout=25)
    print(result.stdout)
    if result.returncode!=0 or 'PASS BTW230 native timer lifecycle' not in result.stdout:
        raise SystemExit('Compiled server fixture failed')
