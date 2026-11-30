#!/usr/bin/env python3
"""Add verified enchantment flags to the existing BTW crafting catalogue."""
import argparse
import json
import struct
import zlib
from pathlib import Path

RECORD = struct.Struct("<4sIII")
FIELD = struct.Struct("<4sI")
GEAR = {b"WEAP": "weapon", b"ARMO": "armor", b"CLOT": "clothing"}


def blocks(data, layout):
    offset = 0
    while offset < len(data):
        tag, size, *_ = layout.unpack_from(data, offset)
        start = offset + layout.size
        end = start + size
        if end > len(data):
            raise ValueError(f"Truncated TES3 block {tag!r}")
        yield tag, data[start:end]
        offset = end


def index(data, encoding):
    def ref(fields, tag):
        return fields.get(tag, b"").split(b"\0", 1)[0].decode(encoding).lower()

    records = blocks(memoryview(data), RECORD)
    if next(records, (None, None))[0] != b"TES3":
        raise ValueError("Expected a TES3 master")
    gear, enchantments = {}, set()
    for tag, payload in records:
        if tag not in GEAR and tag != b"ENCH":
            continue
        fields = {kind: bytes(value) for kind, value in blocks(payload, FIELD)}
        name = ref(fields, b"NAME")
        if tag == b"ENCH":
            if b"DELE" in fields or len(fields.get(b"ENAM", b"")) != 24:
                enchantments.discard(name)
            else:
                enchantments.add(name)
        elif b"DELE" in fields:
            gear.pop(name, None)
        else:
            gear[name] = (GEAR[tag], ref(fields, b"ENAM"))
    return {(name, kind) for name, (kind, enchant) in gear.items() if enchant and enchant in enchantments}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("catalog", type=Path)
    parser.add_argument("masters", type=Path, nargs="+")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--encoding", default="cp1251")
    args = parser.parse_args()
    if args.catalog.resolve() == args.output.resolve():
        parser.error("Use a separate --output path")
    catalog = json.loads(args.catalog.read_text(encoding="utf-8"))
    if catalog.get("schema") != 1:
        parser.error("Expected BTWCraftCatalog186.json schema 1")
    for path in args.masters:
        data = path.read_bytes()
        crc = f"{zlib.crc32(data):08X}"
        if crc not in catalog["masters"]:
            parser.error(f"{path.name}: CRC {crc} is absent from the catalogue")
        enchanted = index(data, args.encoding)
        items = catalog["masters"][crc]["items"]
        for item, row in items.items():
            row[5:6] = [(item, row[1]) in enchanted]
        print(f"{crc}: {sum(row[5] for row in items.values())} enchanted equipment records")
    args.output.write_text(json.dumps(catalog, separators=(",", ":"), ensure_ascii=False), encoding="utf-8")


if __name__ == "__main__":
    main()
