#!/usr/bin/env python3
"""Verify source provenance for the evolving engine branch without requiring
future source edits to match the initial 227 overlay byte-for-byte.
"""
import json
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
meta = json.loads((root/'engine/upstream228.json').read_text(encoding='utf-8'))
history = json.loads((root/'engine/source-history228.json').read_text(encoding='utf-8'))
prefix = meta['source_prefix']


def git(*args):
    return subprocess.check_output(['git', '-C', str(root), *args], text=True).strip()


baseline = history['upstream_import_commit']
overlay = history['initial_overlay_commit']
if git('rev-parse', baseline+':'+prefix) != meta['upstream_tree']:
    raise SystemExit('Upstream import commit does not contain its pinned source tree')
if git('rev-parse', overlay+':'+prefix) != history['initial_overlay_tree']:
    raise SystemExit('Initial audited overlay tree mismatch')
if git('rev-parse', overlay+'^') != baseline:
    raise SystemExit('Initial overlay does not directly follow the upstream import')
subprocess.run(['git','-C',str(root),'merge-base','--is-ancestor',overlay,'HEAD'],check=True)
for path in ('CMakeLists.txt','LICENSE','apps/openmw/CMakeLists.txt','components/CMakeLists.txt'):
    if not (root/prefix/path).is_file():
        raise SystemExit('Incomplete source checkout: '+path)
report={'source_commit':git('rev-parse','HEAD'),'source_tree':git('rev-parse','HEAD:'+prefix),
        'upstream_import':baseline,'upstream_tree':meta['upstream_tree'],'initial_overlay':overlay}
print('PASS source provenance and editable engine tree')
print(json.dumps(report,indent=2))
