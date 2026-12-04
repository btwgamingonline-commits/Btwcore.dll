"""Exact-image verification of the local BirdsYoink bridge, not a game test."""
import hashlib
import json
import struct
import sys
from pathlib import Path
import pefile
import capstone

path=Path(sys.argv[1]);raw=path.read_bytes()
assert hashlib.sha256(raw).hexdigest()=='84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133'
p=pefile.PE(data=raw);base=p.OPTIONAL_HEADER.ImageBase
m=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64)
assert p.get_data(0x28091d,5).hex()=='e82ee9dbff'
i=list(m.disasm(p.get_data(0x28091d,5),base+0x28091d));assert len(i)==1 and i[0].mnemonic=='call'
assert int(i[0].op_str,16)==base+0x3f250
assert p.get_data(0x3f250,12).hex()=='40534883ec20488bca498bd8'
assert p.get_data(0x3f26d,8).hex()=='f20f1180f0000000' # native node x/y
assert p.get_data(0x3f278,6).hex()=='8988f8000000' # native node z
assert p.get_data(0x2ad490,10).hex()=='488b01480588010000c3' # RefData offset
assert p.get_data(0x269030,15).hex()=='488bc448895820574881ec10010000'
assert struct.unpack('<Q',p.get_data(0x7b77a8,8))[0]==base+0x269030
assert struct.unpack('<Q',p.get_data(0x7b78b8,8))[0]==base+0x271f70
assert p.get_data(0x8bf70,4).hex()=='488b01c3' # Environment::getWorld
assert p.get_data(0x3c87c0,8).hex()=='488b0549185c00c3'
assert p.get_data(0x269152,23).hex()=='0fb6842440010000c1e00583c00b89442430488d442440'
col=struct.unpack('<Q',p.get_data(0x7b7268-8,8))[0]-base
descriptor=struct.unpack('<I',p.get_data(col+12,4))[0]
assert p.get_data(descriptor+16,64).split(b'\0',1)[0]==b'.?AVWorld@MWWorld@@'
result={'sha256':hashlib.sha256(raw).hexdigest(),'bridge_call':'0x28091d',
        'render_move':'0x3f250','ray_method':'0x269030','world_vtable':'0x7b7268',
        'refdata_offset':'0x188','node_position_offsets':['0xf0','0xf4','0xf8'],
        'ray_ignores_actors':True,'world_position_write':False,
        'scope':'Static binary/source correspondence. Windows game run is not available.'}
if len(sys.argv)>2:Path(sys.argv[2]).write_text(json.dumps(result,indent=2)+'\n')
print('PASS birds ABI: exact SHA-256, one E8, native render-only position writes, ray function/vtable, RefData layout, environment accessor, collision mask.')
