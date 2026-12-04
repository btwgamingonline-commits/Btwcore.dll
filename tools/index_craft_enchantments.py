#!/usr/bin/env python3
"""Index effective TES3 equipment for BTW crafting in content-file order."""
import argparse
import json
import struct
import zlib
from pathlib import Path

RECORD = struct.Struct("<4sIII")
FIELD = struct.Struct("<4sI")
GEAR = {
    b"WEAP": ("weapon", b"WPDT", "<i", 4),
    b"ARMO": ("armor", b"AODT", "<i", 8),
    b"CLOT": ("clothing", b"CTDT", "<H", 8),
}
OTHER_ITEMS = {b"BOOK", b"MISC", b"ALCH", b"INGR", b"APPA", b"PROB", b"LOCK", b"REPA", b"LIGH"}
ASCII_LOWER = str.maketrans("ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz")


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


def read_equipment(data, encoding, gear, enchantments):
    def ref(fields, tag):
        return fields.get(tag, b"").split(b"\0", 1)[0].decode(encoding).lower()

    records = blocks(memoryview(data), RECORD)
    if next(records, (None, None))[0] != b"TES3":
        raise ValueError("Expected a TES3 data file")
    for tag, payload in records:
        if tag not in GEAR and tag not in OTHER_ITEMS and tag != b"ENCH":
            continue
        fields = {kind: bytes(value) for kind, value in blocks(payload, FIELD)}
        name = ref(fields, b"NAME")
        if tag == b"ENCH":
            if b"DELE" in fields or len(fields.get(b"ENAM", b"")) != 24:
                enchantments.discard(name)
            else:
                enchantments.add(name)
        elif tag not in GEAR or b"DELE" in fields:
            gear.pop(name, None)
        else:
            kind, block, value_fmt, offset = GEAR[tag]
            if block not in fields:
                raise ValueError(f"Missing {block!r} in equipment record {name!r}")
            raw = fields[block]
            value = max(0, struct.unpack_from(value_fmt, raw, offset)[0])
            subtype = struct.unpack_from("<H", raw, 8)[0] if tag == b"WEAP" else -1
            gear[name] = (value, kind, subtype, ref(fields, b"ENAM"))


def read_content(path, encoding, gear, enchantments):
    data = path.read_bytes()
    try:
        read_equipment(data, encoding, gear, enchantments)
    except (ValueError, struct.error) as exc:
        raise ValueError(f"{path}: {exc}") from exc
    return f"{zlib.crc32(data):08X}"


def load_order(master, crc, plugins, encoding, gear, enchantments, base_items):
    names = {master}
    parts = [f"{master}={crc}"]
    for path in plugins:
        name = path.name.translate(ASCII_LOWER)
        if name in names or any(separator in name for separator in "|\r\n"):
            raise ValueError(f"Duplicate or invalid data filename: {path.name}")
        names.add(name)
        plugin_crc = read_content(path, encoding, gear, enchantments)
        parts.append(f"{name}={plugin_crc}")
    items = {}
    for name, (value, kind, subtype, enchant) in gear.items():
        base = base_items.get(name)
        if base and base[1] == kind:
            value = base[0]
        items[name] = [value, kind, subtype, False, 0, enchant in enchantments]
    return "|".join(parts), {
        "items": items,
        "enchantments": dict.fromkeys(sorted(enchantments), True),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("catalog", type=Path)
    parser.add_argument("masters", type=Path, nargs="+")
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--encoding", default="cp1251")
    parser.add_argument("--plugin", type=Path, action="append", default=[],
                        help="Additional ESM/ESP, repeat in client load order after Morrowind.esm")
    args = parser.parse_args()
    if args.catalog.resolve() == args.output.resolve():
        parser.error("Use a separate --output path")
    if args.plugin and len(args.masters) != 1:
        parser.error("Pass a single Morrowind.esm per ordered plugin profile")
    catalog = json.loads(args.catalog.read_text(encoding="utf-8"))
    if catalog.get("schema") != 1:
        parser.error("Expected BTWCraftCatalog186.json schema 1")
    for path in args.masters:
        gear, enchantments = {}, set()
        try:
            crc = read_content(path, args.encoding, gear, enchantments)
            if crc not in catalog["masters"]:
                parser.error(f"{path.name}: CRC {crc} is absent from the catalogue")
            master_set = catalog["masters"][crc]
            items = master_set["items"]
            master_set["enchantments"] = dict.fromkeys(sorted(enchantments), True)
            for item, row in items.items():
                record = gear.get(item)
                row[5:6] = [record is not None and record[1] == row[1] and record[3] in enchantments]
            print(f"{crc}: {sum(row[5] for row in items.values())} enchanted equipment records")
            if args.plugin:
                master = path.name.translate(ASCII_LOWER)
                if master != "morrowind.esm":
                    parser.error("Use the original Morrowind.esm filename to index a load order")
                key, profile = load_order(master, crc, args.plugin, args.encoding, gear, enchantments, items)
                catalog.setdefault("loadOrders", {})[key] = profile
                count = sum(row[5] for row in profile["items"].values())
                print(f"{key}: {count} enchanted equipment records")
        except (OSError, ValueError) as exc:
            parser.error(str(exc))
    args.output.write_text(json.dumps(catalog, separators=(",", ":"), ensure_ascii=False), encoding="utf-8")


if __name__ == "__main__":
    main()
