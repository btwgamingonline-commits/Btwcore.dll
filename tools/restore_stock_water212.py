"""Restore stock TES3MP shaders if the optional BTW 208/209 patches were installed."""
import argparse
import hashlib
import os
from pathlib import Path
from tempfile import TemporaryDirectory


STOCK = Path(__file__).resolve().parent / "stock_shaders212"
BACKUP = ".btw-water208-original"
SHADERS = {
    "terrain_fragment.glsl": (
        "79b553963af527dc45f86eabbbdb584c3ae5cf8aa86c7b80eebb3df3519bff2d",
        "51372d0566a9d0d144cc72b1a4fd2c29c0cf484228d40465fcbc8a3d2e62c5fc"),
    "objects_fragment.glsl": (
        "1ff9e614aede8639d39cb7cb0b2eb0965895352d58d53a3f0f5172ff75652961",
        "8e9e79366a72be0d1ebab80ec63b7bba52a8716024f7475a8f5aa33197578cf4"),
    "water_fragment.glsl": (
        "846415470f747a9b79c2e683b39078b3c5d3dd3423e88a5850d1a4181ddf2b71",
        "32f126b6c89a79b445991af12445b869e724aabf35570482935df1147e044983"),
}
INCLUDES = {
    "underwater208.glsl": "937c0744fcf180c9efef8af61b9b68b8c780914b00c1254e4f8857be506aba94",
    "water_surface209.glsl": "7f966b4648cbd74719038434a0d12c0c621753f8758349a8a31b9eab27586634",
}


def digest(data):
    return hashlib.sha256(data.replace(b"\r\n", b"\n")).hexdigest()


def restore(directory):
    if not directory.is_dir():
        raise ValueError(f"Shader directory not found: {directory}")
    changes = []
    remaining = set()
    for name, (stock_hash, patched_hash) in SHADERS.items():
        path = directory / name
        if not path.is_file():
            continue
        current = path.read_bytes()
        if digest(current) == patched_hash:
            saved = directory / BACKUP / name
            original = saved.read_bytes() if saved.is_file() else (STOCK / name).read_bytes()
            if digest(original) != stock_hash:
                raise ValueError(f"Original shader checksum is invalid: {name}")
            changes.append((path, current, original))
        else:
            for include in INCLUDES:
                if include.encode() in current:
                    remaining.add(include)
    for name, expected in INCLUDES.items():
        path = directory / name
        if path.is_file() and name not in remaining:
            current = path.read_bytes()
            if digest(current) == expected:
                changes.append((path, current, None))

    if not changes:
        return 0
    with TemporaryDirectory(dir=directory) as staging:
        staging = Path(staging)
        for i, (_, old, new) in enumerate(changes):
            (staging / f"old{i}").write_bytes(old)
            if new is not None:
                (staging / f"new{i}").write_bytes(new)
        applied = []
        try:
            for i, (path, old, new) in enumerate(changes):
                if path.read_bytes() != old:
                    raise ValueError(f"Shader changed during restoration: {path}")
                if new is None:
                    path.unlink()
                else:
                    os.replace(staging / f"new{i}", path)
                applied.append((i, path))
        except (OSError, ValueError):
            for i, path in reversed(applied):
                os.replace(staging / f"old{i}", path)
            raise
    return len(changes)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("shaders", type=Path, help="TES3MP resources/shaders directory")
    args = parser.parse_args()
    try:
        print(f"Restored or removed {restore(args.shaders)} tracked shader files.")
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
