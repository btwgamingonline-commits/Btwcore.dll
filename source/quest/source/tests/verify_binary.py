import argparse
import hashlib
import json
from pathlib import Path
import pefile

def main():
    parser=argparse.ArgumentParser();parser.add_argument('project',type=Path);parser.add_argument('--host',type=Path)
    args=parser.parse_args();root=args.project;dll=root/'client/BTWQuest.dll';p=pefile.PE(str(dll))
    assert p.FILE_HEADER.Machine==0x8664 and p.OPTIONAL_HEADER.Magic==0x20b
    assert p.FILE_HEADER.Characteristics&0x2000
    names={e.name.decode()for e in p.DIRECTORY_ENTRY_EXPORT.symbols}
    assert names=={'BTWQuest_'+n for n in ('GetABI','GetVersion','Initialize','Activate','Tick','GetStatus','GetPending','Shutdown','GetMapStatus','GetMapMarkerCount','GetHeadStatus','GetHeadMarkerCount','GetNifStatus','GetNifMarkerCount','GetQuestItemCount','GetItemStatus','GetItemMarkerCount','GetDropStatus','GetTopicCount','GetTopicStatus','GetTopicsLoaded','GetAdventureCount','GetAdventureDigest','GetAdventureTitle','OpenAdventureBoard','GetGiverCount','GetGiverRefId','GetGiverName','GetAdventureGiver')}
    assert {e.dll.decode().lower()for e in p.DIRECTORY_ENTRY_IMPORT}=={'kernel32.dll','msvcrt.dll','bcrypt.dll'}
    assert p.OPTIONAL_HEADER.DllCharacteristics&0x140==0x140
    assert p.DIRECTORY_ENTRY_EXCEPTION
    assert not any(s.Characteristics&0x20000000 and s.Characteristics&0x80000000 for s in p.sections)
    summary=json.loads((root/'validation/quest_items_audit.json').read_text())
    db=json.loads((root/'database/quests_items.expanded.json').read_text())
    assert db['profileDigest'].encode() in dll.read_bytes()
    if args.host:
        assert hashlib.sha256(args.host.read_bytes()).hexdigest()=='84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133'
        h=pefile.PE(str(args.host))
        for rva,signature in [(0x3d3290,'40555356574154415541564157488d'),(0x3d3590,'4055535657415541564157488d6c24'),(0x3d4d50,'48895c241848896c24205657415648')]:
            assert h.get_data(rva,15)==bytes.fromhex(signature)
        assert h.get_data(0x28f4b0,8)==bytes.fromhex('488b014883c010c3')
        assert h.get_data(0x300bf0,5)==bytes.fromhex('488d4118c3')
        # Script opcode call sites provide independent name->function evidence.
        import struct
        for site,target in [(0x22b001,0x3d3290),(0x22c236,0x3d3590)]:
            data=h.get_data(site,5);assert data[0]==0xe8 and site+5+struct.unpack('<i',data[1:])[0]==target
        for rva,signature in [(0x28eac0,'40534883ec20418b'),(0x28eb20,'33c0c702ffffffff'),
                              (0x28baa0,'40534883ec40488b'),(0x28bdc0,'48895c2408488974'),
                              (0x2bd790,'488b4120c3'),(0x271840,'48895c241048896c'),
                              (0x2712c0,'4055535657415441'),(0x275510,'48895c2418555657'),
                              (0x1b83d0,'40534883ec20'),(0x1e24c0,'40555356574154415541564157488d'),(0x1e3bd0,'40534883ec20418bd8e822f2ffff8b'),(0x1418e0,'488bc4488958104889681848897020'),(0x1b8330,'48895c2408574883ec20488bf9c60100')]:
            assert h.get_data(rva,len(bytes.fromhex(signature)))==bytes.fromhex(signature),hex(rva)
        # Parse the exact production preflight arrays instead of trusting a
        # second hand-written copy of their instruction bytes.
        import re
        for name in ['items_runtime.h','head_markers.h','nif_markers.h']:
            text=(root/'source/native'/name).read_text()
            arrays={k:bytes(int(n.strip(),0)for n in v.split(',')if n.strip())for k,v in re.findall(r'static const BYTE (\w+)\[\]=\{([^}]+)\}',text)}
            for rva,key in re.findall(r'qhSignature\((0x[0-9a-f]+)u?,(\w+),sizeof',text):
                assert h.get_data(int(rva,16),len(arrays[key]))==arrays[key],(name,rva,key)
        base=h.OPTIONAL_HEADER.ImageBase
        for vt,slot,rva in [(0x7b1328,3,0x1e24c0),(0x7b1328,4,0x1e3bd0),(0x7b1328,5,0x1e2d80),(0x7b7268,42,0x2712c0),(0x7b7268,45,0x271840),(0x7b7268,46,0x275510),
                            (0x7bd2c0,20,0x338760),(0x7bcd40,20,0x330960),(0x7cb820,20,0x44b810)]:
            assert struct.unpack('<Q',h.get_data(vt+slot*8,8))[0]==base+rva
        core=pefile.PE(str(root/'test_core/BTWCore.dll'))
        exports={e.name for e in core.DIRECTORY_ENTRY_EXPORT.symbols}
        required={i.name for e in h.DIRECTORY_ENTRY_IMPORT if e.dll.lower()==b'btwcore.dll'for i in e.imports}
        assert required=={b'BTWShop_Load',b'BTWSkills_Load'}and required<=exports
    print('PASS Windows x64 PE, exports/imports, ASLR/NX, unwind, profile digest;',
          'host signatures verified;' if args.host else 'host EXE not supplied in this run;',
          hashlib.sha256(dll.read_bytes()).hexdigest())
if __name__=='__main__':main()
