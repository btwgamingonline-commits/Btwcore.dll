"""Static verification of exact client adapter and produced PE. pefile required."""
import argparse
import hashlib
from pathlib import Path
import struct
import pefile
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[3]/"tools"))
from core_api import api

def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("dll",type=Path)
    parser.add_argument("--host",type=Path)
    parser.add_argument("--gui",type=Path)
    parser.add_argument("--unified",action="store_true")
    args=parser.parse_args()
    dll=pefile.PE(str(args.dll))
    assert dll.FILE_HEADER.Machine==0x8664
    assert dll.OPTIONAL_HEADER.Magic==0x20b
    assert dll.FILE_HEADER.Characteristics&0x2000
    exports=set(api(dll))
    assert {"BTWNameGuard_"+x for x in ["Initialize","Activate","Tick","Shutdown","GetABI","GetVersion","GetStatus"]} <= exports if args.unified else len(exports)==7
    imports={x.dll.decode().lower() for x in dll.DIRECTORY_ENTRY_IMPORT}
    assert imports==({"kernel32.dll","msvcrt.dll","bcrypt.dll","winhttp.dll","winmm.dll","shell32.dll"} if args.unified else {"kernel32.dll","msvcrt.dll","bcrypt.dll","winhttp.dll"})
    assert dll.OPTIONAL_HEADER.DllCharacteristics&0x140==0x140 # ASLR + NX
    assert dll.DIRECTORY_ENTRY_EXCEPTION # Win64 compiler-generated unwind table
    assert all(not(s.Characteristics&0x20000000 and s.Characteristics&0x80000000) for s in dll.sections)
    if args.host:
        assert sha(args.host)=="84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133"
        p=pefile.PE(str(args.host));base=p.OPTIONAL_HEADER.ImageBase
        assert p.get_data(0x1156b0,15)==bytes.fromhex("48895c241848896c2420574883ec60")
        assert p.get_data(0x11574b,8)==bytes.fromhex("4883bbc00000001f")
        assert p.get_data(0x7a2c00,8)==struct.pack("<Q",base+0xc3940)
        # TextInputDialog's exact constructor stores EditBox at this+0x78.
        assert p.get_data(0xc2d2a,5)==bytes.fromhex("498d542478")
    if args.gui:
        assert sha(args.gui)=="f961ea0c483d00e66979d4b0bb63001507b758e86bff1734644d04bb888cefd7"
        p=pefile.PE(str(args.gui));base=p.OPTIONAL_HEADER.ImageBase
        assert p.get_data(0xa5313,12)==bytes.fromhex("488b412048894208488b4128")
        assert struct.unpack("<Q",p.get_data(0x1fae38+17*8,8))[0]==base+0x1159
    print("PASS PE x64 exports/imports, ASLR/NX, unwind, exact host/MyGUI ABI; sha256",sha(args.dll))
if __name__=="__main__":main()
