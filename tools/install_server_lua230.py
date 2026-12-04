#!/usr/bin/env python3
"""Checked, script-only BTW230 update. Default is a read-only preflight."""
import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import stat
import tempfile
import time


def digest(data):
    return hashlib.sha256(data).hexdigest()


def lf(data):
    return data.replace(b'\r\n',b'\n')


def checked_path(root,name):
    rel=PurePosixPath(name)
    if rel.is_absolute() or '..' in rel.parts or '\\' in name or not rel.parts:
        raise ValueError('Invalid relative path: '+name)
    p=root
    for part in rel.parts:
        p=p/part
        if p.is_symlink():raise ValueError('Symlink not supported: '+name)
    return p


def write_atomic(target,data,mode):
    target.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=target.parent,prefix='.btw230-',delete=False) as out:
        temp=Path(out.name)
        try:
            out.write(data);out.flush();os.fsync(out.fileno())
        except BaseException:
            temp.unlink(missing_ok=True);raise
    try:
        temp.chmod(mode);os.replace(temp,target)
    finally:
        temp.unlink(missing_ok=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',type=Path,required=True,help='Server home containing scripts/')
    parser.add_argument('--apply',action='store_true',help='Apply after stopping the game server')
    args=parser.parse_args()
    package=Path(__file__).resolve().parent
    root=args.root.resolve(strict=True)
    if not (root/'scripts').is_dir():raise SystemExit('Specify the actual server home with scripts/')
    manifest=json.loads((package/'manifest.json').read_text(encoding='utf-8'))
    if manifest.get('version')!=230:raise SystemExit('Unexpected update version')
    updates=[];errors=[];matched=0
    for entry in manifest['targets']:
        name=entry['target']
        if not name.startswith('scripts/') or not name.endswith('.lua'):
            raise SystemExit('Unexpected update target: '+name)
        target=checked_path(root,name)
        if target.exists() and not target.is_file():errors.append(name+': not a regular file');continue
        old=target.read_bytes() if target.exists() else None
        existing=digest(old) if old is not None else None
        normalized=digest(lf(old)) if old is not None else None
        choices=[];already=False
        for variant in entry['variants']:
            payload=checked_path(package,variant['file']).read_bytes()
            if digest(payload)!=variant['after']:raise SystemExit('Package checksum failed: '+variant['file'])
            if existing==variant['after'] or normalized==digest(lf(payload)):
                already=True;break
            if old is None:
                if variant['before'] is None:choices.append(payload)
            elif existing==variant['before'] or normalized==variant['before_lf']:
                # Preserve the installed file's newline convention.
                if b'\r\n' not in old:payload=lf(payload)
                elif b'\r\n' in old and b'\r\n' not in payload:payload=payload.replace(b'\n',b'\r\n')
                choices.append(payload)
        if already:matched+=1;continue
        if old is None and not entry['required'] and not choices:continue
        if not choices or len(set(choices))!=1:
            errors.append(name+(': missing' if old is None else ': unrecognized or ambiguous local version'));continue
        updates.append((name,target,old,choices[0],stat.S_IMODE(target.stat().st_mode) if old is not None else 0o644))
    print(f'Checked {len(manifest["targets"])} possible scripts; {matched} already updated; {len(updates)} to update')
    if errors:
        for error in errors:print('UNMATCHED',error)
        raise SystemExit('No files changed. Match the existing source version before installing.')
    if not args.apply:
        print('CHECK OK. Stop the server, then repeat with --apply. No files changed.');return
    if not updates:print('Already up to date.');return
    backup=Path(tempfile.mkdtemp(prefix='BTW230_Lua_Backup_'+time.strftime('%Y%m%d_') ,dir=root))
    # Backup all files before the first update. Never copy player/world data.
    for name,target,old,new,mode in updates:
        if old is not None:
            saved=backup/name;saved.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(target,saved)
    changed=[]
    try:
        for name,target,old,new,mode in updates:
            current=target.read_bytes() if target.exists() else None
            if current!=old:raise RuntimeError('File changed after preflight: '+name)
            write_atomic(target,new,mode);changed.append((target,old,new,mode))
    except BaseException:
        for target,old,new,mode in reversed(changed):
            if target.is_file() and target.read_bytes()==new:
                if old is None:target.unlink()
                else:write_atomic(target,old,mode)
        raise
    print('APPLIED',len(changed),'script files. Backup:',backup)


if __name__=='__main__':main()
