"""Inspect the linked private directory, not the Windows PE export table."""
import struct

def private_api(pe):
    magic=b'BTWPRIVATEAPI50'.ljust(16,b'\0')
    offsets=[]; start=0
    while True:
        found=pe.__data__.find(magic,start)
        if found<0:break
        offsets.append(found);start=found+len(magic)
    assert len(offsets)==1,('missing/ambiguous private directory',offsets)
    pos=offsets[0]
    count,stride,address=struct.unpack_from('<IIQ',pe.__data__,pos+16)
    assert count==133 and stride==16,(count,stride)
    base=pe.OPTIONAL_HEADER.ImageBase
    result={}
    for i in range(count):
        name,fn=struct.unpack('<QQ',pe.get_data(address-base+i*stride,16))
        label=pe.get_string_at_rva(name-base).decode('ascii')
        assert label not in result
        code=fn-base
        section=pe.get_section_by_rva(code)
        assert section and section.Characteristics&0x20000000,(label,'not executable')
        result[label]=code
    return result

def api(pe):
    return private_api(pe) if pe.__data__.find(b'BTWPRIVATEAPI50'.ljust(16,b'\0')) >= 0 else {
        x.name.decode():x.address for x in pe.DIRECTORY_ENTRY_EXPORT.symbols if x.name}
