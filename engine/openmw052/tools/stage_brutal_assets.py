"""Prepare a Publisher update from a local Brutal Morrowind 0.4.4 import."""

import argparse
import json
from pathlib import Path
import shutil
import tempfile


RECIPE = 45
# The same order as Misc::DarkMessiahData::sParts. Later mounts win in OpenMW.
PARTS = (
    "kick-data", "npc-data", "firstperson-data", "effects-data",
    "slide-data", "clinch-data", "body-data", "creature-data",
)
REQUIRED = (
    "animations/brutal_npc/brutal_hit.kf",
    "animations/brutal_fp/brutal_blockhit1.kf",
    "sound/brutal_dm/armor_heavy_01.wav",
    "animations/xbase_anim/brutal_kick.kf",
    "animations/xbase_anim.1st/brutal_kick.kf",
    "animations/brutal_fp/brutal_clinch.kf",
    "animations/brutal_fp/brutal_clinch_lose.kf",
    "animations/brutal_fp/brutal_clinch_win.kf",
    "scripts/brutal_assets/clinch_head.lua",
)


def collect_resources(import_root):
    marker = json.loads((import_root / "dm-import-ready.json").read_text(encoding="utf-8-sig"))
    if not isinstance(marker, dict) or marker.get("recipe") != RECIPE:
        raise ValueError(f"Expected a completed Brutal Morrowind import with recipe {RECIPE}")

    folders = {".": Path()}
    resources = {}
    source_count = 0
    for part in PARTS:
        layer = import_root / part
        if not layer.is_dir() or layer.is_symlink():
            raise ValueError(f"Missing import directory {part}")
        for path in sorted(layer.rglob("*"), key=lambda entry: entry.as_posix().casefold()):
            relative = path.relative_to(layer)
            key = relative.as_posix().casefold()
            parent = folders[relative.parent.as_posix().casefold()]
            if path.is_symlink():
                raise ValueError(f"Unexpected link in imported resources {path}")
            if path.is_dir():
                if key in resources:
                    raise ValueError(f"Conflicting file and directory {relative}")
                folders.setdefault(key, parent / relative.name)
            elif path.is_file():
                if key in folders:
                    raise ValueError(f"Conflicting file and directory {relative}")
                previous = resources.get(key)
                target = previous[0] if previous else parent / relative.name
                resources[key] = (target, path)
                source_count += 1

    if marker.get("files") != source_count:
        raise ValueError(f"The import marker lists {marker.get('files')} files and {source_count} were found")
    missing = [key for key in REQUIRED if key not in resources or resources[key][1].stat().st_size == 0]
    if missing:
        raise ValueError("Missing or empty Brutal resources\n" + "\n".join(missing))
    return resources


def stage(import_root, output):
    import_root = import_root.resolve(strict=True)
    output = output.resolve()
    if output.exists() or output.is_relative_to(import_root):
        raise ValueError("Choose a new update directory outside the import")
    resources = collect_resources(import_root)

    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="btw-brutal-", dir=output.parent) as temp:
        staging = Path(temp) / "update"
        data_files = staging / "Data Files"
        for relative, source in resources.values():
            destination = data_files / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, destination)
        if output.exists():
            raise FileExistsError(output)
        staging.rename(output)
    return len(resources)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("import_root", type=Path, help="directory containing dm-import-ready.json and the eight data folders")
    parser.add_argument("output", type=Path, help="new Publisher update directory")
    args = parser.parse_args()
    try:
        count = stage(args.import_root, args.output)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print(f"Prepared {count} files in {args.output / 'Data Files'}")


if __name__ == "__main__":
    main()
