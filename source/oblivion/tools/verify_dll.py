#!/usr/bin/env python3
"""PE contract verification; no claim of executing this DLL under Windows."""
import hashlib
import json
from pathlib import Path
import sys
import pefile

path = Path(sys.argv[1])
raw = path.read_bytes()
pe = pefile.PE(data=raw)
assert pe.FILE_HEADER.Machine == 0x8664 and pe.FILE_HEADER.Characteristics & 0x2000
assert pe.OPTIONAL_HEADER.DllCharacteristics & 0x40, "ASLR"
assert pe.OPTIONAL_HEADER.DllCharacteristics & 0x100, "DEP"
assert not any(s.Characteristics & 0x20000000 and s.Characteristics & 0x80000000 for s in pe.sections)
assert not any(s.Name.startswith(b".debug") for s in pe.sections)
assert hasattr(pe, "DIRECTORY_ENTRY_EXCEPTION"), "Win64 unwind metadata"
assert len(raw) < 98304 and pe.OPTIONAL_HEADER.SizeOfImage <= 98304
exports = {s.name.decode(): s.address for s in pe.DIRECTORY_ENTRY_EXPORT.symbols if s.name}
assert set(exports) == {"Oblivion_" + name for name in (
    "GetVersion", "GetBuild", "GetCapabilities", "GetStatus", "GetDropStatus",
    "Initialize", "Activate", "Tick", "Shutdown")}
imports = {d.dll.decode().lower(): [(i.name or b"").decode() for i in d.imports]
           for d in pe.DIRECTORY_ENTRY_IMPORT}
assert set(imports) == {"kernel32.dll", "bcrypt.dll", "msvcrt.dll"}
forbidden = {"CreateThread", "GetAsyncKeyState", "GetKeyboardState", "Sleep",
             "LoadLibraryW", "send", "recv", "socket", "WSASend"}
assert not forbidden.intersection(sum(imports.values(), []))
result = {"file": path.name, "sha256": hashlib.sha256(raw).hexdigest(),
          "file_bytes": len(raw), "image_bytes": pe.OPTIONAL_HEADER.SizeOfImage,
          "architecture": "AMD64", "aslr": True, "dep": True,
          "unwind_metadata": True, "writable_executable_sections": False,
          "exports": sorted(exports), "imports": imports}
if len(sys.argv) > 2:
    Path(sys.argv[2]).write_text(json.dumps(result, indent=2) + "\n")
print(json.dumps(result, indent=2))
