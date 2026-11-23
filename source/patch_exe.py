"""Patch only the exact supplied five-tab x64 EXE. Usage: python patch_exe.py input.exe output.exe"""
import hashlib,sys
from pathlib import Path
p=Path(sys.argv[1]);b=p.read_bytes()
assert hashlib.sha256(b).hexdigest()=='a651228bb22906eb89d421e638f9fa7a0f41c507d3081559a43f5ffa9bbb04d7','Unsupported EXE'
for old in [b'BTWShop.dll\0',b'BTWSkills.dll\0']:
 assert b.count(old)==1
 b=b.replace(old,b'BTWCore.dll\0'+b'\0'*(len(old)-12))
assert hashlib.sha256(b).hexdigest()=='84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133'
Path(sys.argv[2]).write_bytes(b)
