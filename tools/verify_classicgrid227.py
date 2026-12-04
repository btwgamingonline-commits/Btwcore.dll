#!/usr/bin/env python3
"""Read-only identity / ordinary import verification for the supplied game PE."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('exe', type=Path)
args = parser.parse_args()
file = args.exe.resolve()
data = file.read_bytes()
digest = hashlib.sha256(data).hexdigest()
expected = ''.join(re.findall(r'0x([0-9a-fA-F]{2})\b', (ROOT/'source/integration/host_fingerprint.h').read_text())).lower()
if digest!=expected or len(expected)!=64:
    raise SystemExit('This is not the supported ClassicGrid reference PE; no address reuse or admission changes')

def integer(off,fmt):
    return struct.unpack_from('<'+fmt,data,off)[0]

assert data[:2]==b'MZ','DOS signature'
nt = integer(0x3c,'I')
assert data[nt:nt+4]==b'PE\0\0' and integer(nt+4,'H')==0x8664,'Win64 PE'
sections_count = integer(nt+6,'H')
optional = nt+24
assert integer(optional,'H')==0x20b,'PE32+'
section_table = optional+integer(nt+20,'H')
sections=[]
for index in range(sections_count):
    off=section_table+40*index
    virtual_size,rva,raw_size,raw=struct.unpack_from('<IIII',data,off+8)
    sections.append((rva,raw_size,raw))

def raw_offset(rva,size=1):
    for start,raw_size,raw in sections:
        relative=rva-start
        if 0<=relative and relative+size<=raw_size and raw+relative+size<=len(data):
            return raw+relative
    raise ValueError('Import reference is outside initialized PE data')

def name_at(rva):
    raw=raw_offset(rva)
    end=data.find(b'\0',raw,min(raw+4096,len(data)))
    if end<0:raise ValueError('Unterminated import name')
    return data[raw:end].decode('ascii')

import_rva,import_size=struct.unpack_from('<II',data,optional+112+8)
imports={}
for i in range(min(4096,import_size//20+1)):
    desc=raw_offset(import_rva+20*i,20)
    original,stamp,chain,name_rva,first=struct.unpack_from('<IIIII',data,desc)
    if not (original or name_rva or first):break
    dll=name_at(name_rva).lower()
    thunk=original or first
    names=[]
    for j in range(65536):
        item=integer(raw_offset(thunk+j*8,8),'Q')
        if item==0:break
        if not item&(1<<63):names.append(name_at(item+2))
    else:raise ValueError('Invalid import-name table')
    imports[dll]=names
else:raise ValueError('Invalid import-descriptor table')

contract={'BTWSkills_Load','BTWShop_Load'}
loader=set(imports.get('btwcore.dll',[]))
assert 'BTWSkills_Load' in loader and loader<=contract,'Core loader ABI differs'
osg=imports.get('osg.dll',[])
look_at='?setViewMatrixAsLookAt@Camera@osg@@QEAAXAEBVVec3d@2@00@Z'
assert look_at in osg,'Expected OSG camera interface missing'
report={'file':file.name,'size':len(data),'sha256':digest,'machine':'x86_64','loader_imports':sorted(loader),
        'expected_core_contract_exports':sorted(contract),
        'camera_interfaces':sorted(n for n in osg if 'Camera@osg@@' in n and 'ViewMatrix' in n),
        'result':'PASS exact fingerprint and declared interfaces; not live camera or DLL execution'}
print(json.dumps(report,indent=2))
