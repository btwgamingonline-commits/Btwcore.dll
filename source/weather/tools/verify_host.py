"""Verify every binary-derived hook/layout assumption against the exact EXE.
Requires pefile==2024.8.26 and capstone==5.0.9. Does not modify the EXE.
"""
from pathlib import Path
import hashlib
import json
import sys
import capstone as cs
import pefile

path = Path(sys.argv[1])
output = Path(sys.argv[2]) if len(sys.argv)>2 else None
data = path.read_bytes()
digest = hashlib.sha256(data).hexdigest()
assert digest=='84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133', 'EXE SHA-256 mismatch'
pe = pefile.PE(data=data)
assert pe.FILE_HEADER.Machine==0x8664
base=pe.OPTIONAL_HEADER.ImageBase
md=cs.Cs(cs.CS_ARCH_X86,cs.CS_MODE_64);md.detail=True
hook, stolen=0x61720,14
raw=pe.get_data(hook,stolen)
assert raw.hex()=='488bc44889581855565741544155'
instructions=list(md.disasm(raw,base+hook))
assert sum(i.size for i in instructions)==stolen
for i in instructions:
    assert not i.group(cs.CS_GRP_JUMP) and not i.group(cs.CS_GRP_CALL)
    assert all(op.type!=cs.x86.X86_OP_MEM or op.mem.base!=cs.x86.X86_REG_RIP for op in i.operands)
assert any(e.struct.BeginAddress==hook and e.struct.EndAddress==0x6270f for e in pe.DIRECTORY_ENTRY_EXCEPTION)
# AFTER native UpdateRenderCameraCallback::operator()(Node*,NodeVisitor*).
# RenderingManager/Sky::update happen before this callback's view-matrix write.
camera_hook,camera_stolen=0x86eb0,15
camera_raw=pe.get_data(camera_hook,camera_stolen)
assert camera_raw.hex()=='488bc448895820555657488d6c2480'
camera_instructions=list(md.disasm(camera_raw,base+camera_hook))
assert sum(i.size for i in camera_instructions)==camera_stolen
for i in camera_instructions:
    assert not i.group(cs.CS_GRP_JUMP) and not i.group(cs.CS_GRP_CALL)
    assert all(op.type!=cs.x86.X86_OP_MEM or op.mem.base!=cs.x86.X86_REG_RIP for op in i.operands)
assert any(e.struct.BeginAddress==camera_hook and e.struct.EndAddress==0x870a2 and e.struct.UnwindData==0x868ee0 for e in pe.DIRECTORY_ENTRY_EXCEPTION)
# Native Sky::setWeather writes secondary NodeMask directly at offset0xc4.
mask_write=next(md.disasm(pe.get_data(0x624bb,8),base+0x624bb))
assert mask_write.mnemonic=='mov' and mask_write.operands[0].mem.disp==0xc4
assert pe.get_data(0x736914,9).hex()=='40534883ec20488bd9'
# Native OSG allocation sizes in callers, before imported constructors.
allocations={}
for rva, size, name in [(0x564ec,0x118,'Program'),(0x4cc61c,0x110,'Shader'),(0x52ed9,0xb8,'Uniform')]:
    instruction=next(md.disasm(pe.get_data(rva,5),base+rva))
    assert instruction.mnemonic=='mov' and instruction.operands[0].reg==cs.x86.X86_REG_ECX
    assert instruction.operands[1].imm==size
    allocations[name]=size
# mCloudNode is stored at +0x38 by native create(); setWeather tests +0xc8.
i=next(md.disasm(pe.get_data(0x5beb2,8),base+0x5beb2))
assert i.mnemonic=='mov' and i.operands[0].mem.disp==0x38
i=next(md.disasm(pe.get_data(0x61774,12),base+0x61774))
assert i.mnemonic=='cmp' and i.operands[0].mem.disp==0xc8
imports={(d.dll.decode(),(i.name or b'').decode()) for d in pe.DIRECTORY_ENTRY_IMPORT for i in d.imports}
# Exact native virtual dispatch contract; names in a vtable may have identical
# addresses under MSVC /OPT:ICF, so runtime pointer-match discovery is not enough.
import struct
vtable,slot,thunk,iat=0x7910a0,41,0x47915d,0x78a108
assert struct.unpack('<Q',pe.get_data(vtable+slot*8,8))[0]==base+thunk
jump=pe.get_data(thunk,6)
assert jump[:2]==b'\xff\x25' and thunk+6+struct.unpack('<i',jump[2:])[0]==iat
named_iat={i.address-base:(d.dll.decode(),(i.name or b'').decode())
    for d in pe.DIRECTORY_ENTRY_IMPORT for i in d.imports}
assert named_iat[iat]==('osg.dll','?asGroup@Group@osg@@UEAAPEAV12@XZ')
# Native WeatherResult debug inputs: do not guess C++ member alignment.
blend_read=next(md.disasm(pe.get_data(0x62462,5),base+0x62462))
fog_read=next(md.disasm(pe.get_data(0x62502,4),base+0x62502))
assert blend_read.mnemonic=='movss' and blend_read.operands[1].mem.disp==0x40
assert fog_read.mnemonic=='movups' and fog_read.operands[1].mem.disp==0x44
for symbol in ['??0Program@osg@@QEAA@XZ','??0Shader@osg@@QEAA@W4Type@01@@Z',
    '?ref@Referenced@osg@@QEBAHXZ','?unref@Referenced@osg@@QEBAHXZ',
    '??0Uniform@osg@@QEAA@PEBDH@Z','?getOrCreateStateSet@Node@osg@@QEAAPEAVStateSet@2@XZ',
    '?setAttributeAndModes@StateSet@osg@@QEAAXPEAVStateAttribute@2@I@Z',
    '?getUniform@StateSet@osg@@QEAAPEAVUniform@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@Z',
    '?getNumChildren@Group@osg@@UEBAIXZ','?getChild@Group@osg@@QEAAPEAVNode@2@I@Z',
    '?getAttributePair@StateSet@osg@@QEAAPEAU?$pair@V?$ref_ptr@VStateAttribute@osg@@@osg@@I@std@@W4Type@StateAttribute@2@I@Z']:
    assert ('osg.dll',symbol) in imports, symbol
result={'exe':path.name,'sha256':digest,'machine':'AMD64','hook_rva':hex(hook),
    'after_master_camera_callback_hook':{'rva':hex(camera_hook),'end_rva':'0x870a2','stolen_bytes':camera_stolen,'three_pointer_args':True,'hidden_sret':False,'native_set_view_call':'0x87073','relocation_free_prologue':True,'instructions':[i.mnemonic+' '+i.op_str for i in camera_instructions]},
    'secondary_node_mask_offset':'0xc4',
    'stolen_bytes':stolen,'relocation_free_prologue':True,'native_function_boundary':True,
    'cloud_node_offset':'0x38','created_offset':'0xc8','native_allocation_bytes':allocations,
    'native_as_group_dispatch':{'vtable_rva':hex(vtable),'slot':slot,'thunk_rva':hex(thunk),'iat_rva':hex(iat),'named_import_verified':True},
    'weather_result_inputs':{'blend_offset':'0x40','fog_rgba_offset':'0x44','native_reads_verified':True},
    'instructions':[i.mnemonic+' '+i.op_str for i in instructions],
    'limitation':'Static verification of supplied EXE, not a live Windows/Osg compatibility run.'}
if output:
    output.parent.mkdir(parents=True,exist_ok=True);output.write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result,indent=2))
