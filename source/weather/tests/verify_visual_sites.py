#!/usr/bin/env python3
"""Verify all nine exact-image visual callsites and their native targets.

This is machine-code/source correspondence checking, not an in-game test.
Requires pefile and capstone. The game executable is intentionally not shipped.
"""
import argparse
import hashlib
from pathlib import Path
import capstone
import pefile

SHA256 = "84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133"
SITES = [
    ("blood", 0x2727BF, "e89cfadcff", 0x042260, "call"),
    ("snapshot_add", 0x3DE1DA, "e9a1daffff", 0x3DBC80, "jmp"),
    ("snapshot_gfx", 0x3DBD71, "e87a2f0300", 0x40ECF0, "call"),
    ("glow_0", 0x34C406, "e8b5f1cfff", 0x04B5C0, "call"),
    ("glow_1", 0x3921A3, "e81894cbff", 0x04B5C0, "call"),
    ("glow_2", 0x3923B2, "e80992cbff", 0x04B5C0, "call"),
    ("glow_3", 0x397523, "e89840cbff", 0x04B5C0, "call"),
    ("left_hands", 0x4658BD, "e82e43beff", 0x049BF0, "call"),
    ("right_hands", 0x465A3C, "e8af41beff", 0x049BF0, "call"),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    args = parser.parse_args()
    assert hashlib.sha256(args.executable.read_bytes()).hexdigest() == SHA256, "unsupported executable"
    pe = pefile.PE(str(args.executable))
    assert pe.FILE_HEADER.Machine == 0x8664
    base = pe.OPTIONAL_HEADER.ImageBase
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    functions = [(entry.struct.BeginAddress, entry.struct.EndAddress)
                 for entry in pe.DIRECTORY_ENTRY_EXCEPTION]
    for name, rva, exact, target, mnemonic in SITES:
        code = pe.get_data(rva, 5)
        assert code.hex() == exact, (name, "signature changed")
        instructions = list(md.disasm(code, base+rva))
        assert len(instructions) == 1 and instructions[0].size == 5
        assert instructions[0].mnemonic == mnemonic
        assert int(instructions[0].op_str, 16) == base+target
        assert any(start <= rva and rva+5 <= end for start, end in functions), name
        if target == 0x042260:
            # Leaf RenderingManager::spawnEffect forwarding thunk, with no
            # stack adjustment: MSVC legitimately emits no .pdata entry.
            assert pe.get_data(target, 21).hex() == "0fb6442430488b89e000000088442430e9ebe90200"
            assert any(start == 0x070C60 for start, end in functions)
        else:
            assert any(start == target for start, end in functions), (name, "target is not native function start")
    # The custom BetterCombat entry hook occupies 21 bytes. The blood site
    # is inside the native body, 2106 bytes beyond that hook's end.
    assert 0x2727BF >= 0x271F70+21
    assert pe.get_data(0x271F70, 21).hex() == "48895c24205556574154415541564157488d6c24b0"
    # DedicatedPlayer constructor's vtable RTTI identifies the remote-player
    # family independently of nearby DedicatedActor methods with similar code.
    lea_rva = 0x3DB706
    lea = pe.get_data(lea_rva, 7)
    assert lea[:3] == b"\x48\x8d\x05"
    vtable = lea_rva+7+int.from_bytes(lea[3:], "little", signed=True)
    col = int.from_bytes(pe.get_data(vtable-8, 8), "little")-base
    descriptor = int.from_bytes(pe.get_data(col+12, 4), "little")
    assert pe.get_data(descriptor+16, 128).split(b"\0", 1)[0] == b".?AVDedicatedPlayer@mwmp@@"
    print("PASS: exact SHA-256, AMD64, nine complete E8/E9 instructions/targets, native unwind ranges/leaf thunk, BetterCombat entry separation, DedicatedPlayer RTTI.")


if __name__ == "__main__":
    main()
