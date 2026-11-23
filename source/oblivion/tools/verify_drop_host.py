#!/usr/bin/env python3
"""Verify every native ABI assumption used by drop_native.h against exact PE.

Requires pefile and capstone. Does not execute or modify the game executable.
Primary sources: TES3MP/tes3mp tag 0.8.1, apps/openmw/mwgui/{hud.cpp,
draganddrop.cpp,draganddrop.hpp,itemmodel.hpp}, apps/openmw/mwmp/{LocalPlayer.cpp,
processors/player/ProcessorPlayerInventory.hpp}, apps/openmw/mwworld/
{ptr.hpp,livecellref.hpp,cellref.cpp}, components/openmw-mp/Base/BaseStructs.hpp.
Source tag commit: 49be5b6405d6ab427e06ed350cf76c715a1f3bdd.
"""
import argparse
import hashlib
import json
from pathlib import Path

import capstone
import pefile

EXPECTED_SHA256 = "84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133"
SIGNATURES = {
    "HUD::onWorldClicked": (0x1418E0, "488bc4488958104889681848897020"),
    "HUD::mDragAndDrop": (0x14193F, "488b8d80020000"),
    "HUD calls DragAndDrop::drop": (0x1419F5, "488b8d80020000e84f660700"),
    "DragAndDrop::drop reads flags": (0x1B80E6, "f6432c02"),
    "DragAndDrop::drop reads selected Ptr": (0x1B8079, "488b5140"),
    "DragAndDrop::drop reads requested count": (0x1B81CE, "4c634b58"),
    "DragAndDrop::finish(false) entry": (0x1B8330, "48895c2408574883ec20488bf9c60100"),
    "finish gates removal on dl": (0x1B834C, "84db7412"),
    "finish removal only in conditional arm": (0x1B8350, "488b4f10488d57284c634758488b01ff5038"),
    "DragAndDrop::onFrame entry": (0x1B83D0, "40534883ec20803900488bd9"),
    "LocalPlayer::addItems entry": (0x3CFB90, "405356574154"),
    "setInventory invokes addItems": (0x3D677A, "e81194ffff"),
    "Processor inventory action": (0x428D90, "8b8320010000"),
    "Processor SET call": (0x428DB5, "e846d9faff"),
    "setInventory clear then addItems": (0x3D676B, "488b0b488b5140488bcbffd2488bcfe81194ffff"),
    "Item vector begin": (0x3CFC1D, "488b9f08010000"),
    "Item vector end": (0x3CFC24, "488b8710010000"),
    "Item count": (0x3CFD17, "448b4b20"),
    "Item charge": (0x3CFD50, "837b24ff"),
    "Item enchantmentCharge": (0x3CFD6B, "f30f104328"),
    "Item soul": (0x3CFD9F, "488d5330"),
    "Item stride": (0x3CFE41, "4883c350"),
    "Ptr::getCellRef": (0x28F4B0, "488b014883c010c3"),
    "CellRef::getRefIdPtr": (0x300BF0, "488d4118c3"),
    "CellRef::getSoul source": (0x300C09, "488d9180000000"),
    "CellRef::getCharge": (0x300A70, "8b81c4000000c3"),
    "CellRef::getEnchantmentCharge": (0x300AE0, "f30f1081cc000000c3"),
}
HOOKS = (("HUD::onWorldClicked", 0x1418E0, 7),
         ("LocalPlayer::addItems", 0x3CFB90, 6),
         ("DragAndDrop::onFrame", 0x1B83D0, 6))


def verify(path):
    raw = path.read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    assert digest == EXPECTED_SHA256, f"Unsupported executable SHA256: {digest}"
    pe = pefile.PE(data=raw)
    assert pe.FILE_HEADER.Machine == 0x8664, "Expected Win64 executable"
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    decoder.detail = True
    checks = []
    for label, (rva, text) in SIGNATURES.items():
        expected = bytes.fromhex(text)
        actual = pe.get_data(rva, len(expected))
        assert actual == expected, f"{label}: RVA0x{rva:x} expected {text}, found {actual.hex()}"
        checks.append({"name": label, "rva": f"0x{rva:x}", "bytes": text})
    hooks = []
    for name, rva, length in HOOKS:
        instructions = list(decoder.disasm(pe.get_data(rva, length), pe.OPTIONAL_HEADER.ImageBase + rva))
        assert sum(item.size for item in instructions) == length, f"Split instruction: {name}"
        for instruction in instructions:
            assert not any(instruction.group(group) for group in (capstone.CS_GRP_CALL, capstone.CS_GRP_JUMP)), name
            assert not any(operand.type == capstone.x86.X86_OP_MEM and operand.mem.base == capstone.x86.X86_REG_RIP
                           for operand in instruction.operands), name
        hooks.append({"name": name, "rva": f"0x{rva:x}", "stolen": length,
                      "instructions": [f"{i.mnemonic} {i.op_str}" for i in instructions]})
    # Microsoft's standard-layout Win64 ABI under this exact executable:
    # CellRef getters return offsets relative to LiveCellRefBase+0x10.
    return {"host": path.name, "sha256": digest, "architecture": "AMD64", "checks": checks,
            "relocation_free_entry_hooks": hooks,
            "layout": {"HUD.drag": "0x280", "drag.active": "0x0", "drag.itemFlags": "0x2c",
                       "drag.itemPtr": "0x40", "drag.requested": "0x58",
                       "liveRef.refId": "0x28", "liveRef.soul": "0x90",
                       "liveRef.charge": "0xd4", "liveRef.enchantmentCharge": "0xdc",
                       "LocalPlayer.inventoryItems": "0x108", "LocalPlayer.inventoryAction": "0x120",
                       "Item.stride": "0x50", "Item.count": "0x20", "Item.charge": "0x24",
                       "Item.enchantmentCharge": "0x28", "Item.soul": "0x30"}}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host", type=Path)
    parser.add_argument("--json", type=Path)
    args = parser.parse_args()
    result = verify(args.host)
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"PASS: {len(result['checks'])} exact ABI checks; 3 whole-instruction hooks (7/6/6 bytes), no RIP-relative or branch relocation.")
