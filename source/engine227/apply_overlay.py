#!/usr/bin/env python3
"""Apply the bounded source overlay to the pinned public TES3MP 0.8.1 tree.

This deliberately does not modify or authorize the existing ClassicGrid PE.
"""
import argparse
import json
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
MANIFEST = json.loads((HERE/'upstream.json').read_text(encoding='utf-8'))
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('checkout', type=Path)
parser.add_argument('--check', action='store_true', help='Validate without modifying the checkout')
args = parser.parse_args()
root = args.checkout.resolve()

def git(*args):
    return subprocess.check_output(['git','-C',str(root),*args], text=True).strip()

if not root.is_dir() or Path(git('rev-parse','--show-toplevel')).resolve()!=root:
    raise SystemExit('Specify the root of a TES3MP git checkout')
if git('rev-parse','HEAD')!=MANIFEST['upstream_commit']:
    raise SystemExit('Checkout the exact upstream commit in upstream.json first; do not overwrite a customized ClassicGrid tree')

for record in MANIFEST['files']:
    path = record['path']
    if record['base_blob'] is None:
        if (root/path).exists():
            raise SystemExit('New source already exists: '+path)
        overlay = HERE/'overlay'/path
        if git('hash-object',str(overlay))!=record['result_blob']:
            raise SystemExit('Overlay source does not match the patch: '+path)
    else:
        if not (root/path).is_file() or git('hash-object','--',path)!=record['base_blob']:
            raise SystemExit('Changed or missing upstream source: '+path)
        if git('status','--porcelain','--',path):
            raise SystemExit('Uncommitted source change: '+path)

patch = HERE/MANIFEST['patch']
subprocess.run(['git','-C',str(root),'apply','--check','--whitespace=error-all',str(patch)],check=True)
print('PASS exact upstream commit, base blobs, overlay sources and git apply --check')
if not args.check:
    subprocess.run(['git','-C',str(root),'apply','--whitespace=error-all',str(patch)],check=True)
    for record in MANIFEST['files']:
        if git('hash-object','--',record['path'])!=record['result_blob']:
            raise SystemExit('Patched source differs from manifest: '+record['path'])
    print('PASS overlay applied; original ClassicGrid fingerprint and authentication have not been changed')
