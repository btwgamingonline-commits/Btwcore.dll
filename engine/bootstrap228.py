#!/usr/bin/env python3
"""Import the complete pinned GPL TES3MP tree and the audited 227 overlay.

Two distinct commits retain the exact upstream subtree and the local delta.
Only the explicitly selected new source branch is published. This script
never reads/writes the existing ClassicGrid binary branch.
"""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import subprocess
from urllib.parse import urlsplit

ROOT = Path(__file__).resolve().parents[1]
META = json.loads((ROOT/'engine/upstream228.json').read_text(encoding='utf-8'))
PREFIX = META['source_prefix']
TARGET = ROOT/PREFIX
BRANCH = META['branch']
REF = 'refs/heads/'+BRANCH
OVERLAY = json.loads((ROOT/META['overlay_manifest']).read_text(encoding='utf-8'))
PATCH = (ROOT/META['overlay_manifest']).parent/OVERLAY['patch']


def git(*args: str, capture: bool = True) -> str:
    p = subprocess.run(['git', '-C', str(ROOT), *args], check=True,
                       stdout=subprocess.PIPE if capture else None,
                       text=True)
    return p.stdout.strip() if capture else ''


def verify_overlay() -> None:
    if not TARGET.is_dir():
        raise SystemExit('Missing full engine source')
    for row in OVERLAY['files']:
        path = TARGET/row['path']
        if not path.is_file() or git('hash-object', str(path)) != row['result_blob']:
            raise SystemExit('Overlay result differs from the verified 227 source: '+row['path'])
    for path in ('CMakeLists.txt', 'LICENSE', 'apps/openmw/CMakeLists.txt', 'components/CMakeLists.txt'):
        if not (TARGET/path).is_file():
            raise SystemExit('Incomplete imported source: '+path)


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--check', action='store_true', help='Read-only verification of the initial imported overlay')
    p.add_argument('--publish', action='store_true', help='Fast-forward only the named new source branch')
    args = p.parse_args()
    if args.check:
        verify_overlay()
        print('PASS initial engine source/overlay')
        return
    if git('rev-parse', '--show-toplevel') != str(ROOT):
        raise SystemExit('Run from the root of this repository')
    if git('status', '--porcelain', '--untracked-files=normal'):
        raise SystemExit('Refuse to import into a dirty checkout')
    start = git('rev-parse', 'HEAD')
    if not TARGET.exists() and not git('ls-files', '--', PREFIX):
        if args.publish:
            if os.environ.get('GITHUB_REF') != REF:
                raise SystemExit('Publishing is restricted to the designated source branch')
            origin = urlsplit(git('remote', 'get-url', 'origin'))
            if origin.hostname != 'github.com' or origin.path.removesuffix('.git').casefold() != '/btwgamingonline-commits/btwcore.dll':
                raise SystemExit('Unexpected publishing repository')
            remote = git('ls-remote', '--exit-code', 'origin', REF).split()[0]
            if remote != start:
                raise SystemExit('Source branch already changed; do not overwrite it')

        git('fetch', '--depth=1', '--no-tags', META['upstream_repository'], META['upstream_commit'], capture=False)
        if git('rev-parse', META['upstream_commit']+'^{tree}') != META['upstream_tree']:
            raise SystemExit('Upstream tree identity mismatch')
        if git('rev-parse', 'FETCH_HEAD') != META['upstream_commit']:
            raise SystemExit('Unexpected fetched revision')
        git('read-tree', '--prefix='+PREFIX+'/', '-u', META['upstream_commit'])
        staged = git('write-tree')
        if git('rev-parse', staged+':'+PREFIX) != META['upstream_tree']:
            raise SystemExit('Not a byte-identical upstream subtree')
        git('commit', '-m', 'Import complete TES3MP 0.8.1 GPL source at '+META['upstream_commit'], capture=False)
        import_commit = git('rev-parse', 'HEAD')
        # Check actual historical inputs before applying the already-tested patch.
        for row in OVERLAY['files']:
            f = TARGET/row['path']
            if row['base_blob'] is None:
                if f.exists():
                    raise SystemExit('Unexpected pre-existing overlay source: '+row['path'])
            elif not f.is_file() or git('hash-object', str(f)) != row['base_blob']:
                raise SystemExit('Overlay base mismatch: '+row['path'])
        cmd = ('apply', '--index', '--whitespace=error-all', '--directory='+PREFIX)
        git(*cmd, '--check', str(PATCH))
        git(*cmd, str(PATCH))
        verify_overlay()
        git('commit', '-m', 'Apply verified BTW 227 native parry, counterattack and movement source overlay', capture=False)
        print('UPSTREAM_IMPORT_COMMIT='+import_commit)
    else:
        # A retry on a completed import is validation-only; never reimport over
        # a later modification.
        verify_overlay()
    head = git('rev-parse', 'HEAD')
    if args.publish and head != start:
        remote = git('ls-remote', '--exit-code', 'origin', REF).split()[0]
        if remote != start or os.environ.get('GITHUB_REF') != REF:
            raise SystemExit('Source branch changed during import; no push')
        git('push', 'origin', 'HEAD:'+REF, capture=False)
    print('ENGINE_SOURCE_COMMIT='+head)
    output = os.environ.get('GITHUB_OUTPUT')
    if output:
        with open(output, 'a', encoding='utf-8') as stream:
            stream.write('commit='+head+'\n')


if __name__ == '__main__':
    main()
