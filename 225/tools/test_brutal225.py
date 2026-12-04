#!/usr/bin/env python3
"""Run the BrutalCombat source integration tests on the complete BTWCore tree.

Host requirements: a C11 compiler, Python 3, lupa 2.8 (Lua 5.1 and LuaJIT),
and the same ziglang 0.13.0 used by the production build. Not a game test.
"""
import argparse
import importlib
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--zig", type=Path, help="Use an existing Zig 0.13.0 executable")
args = parser.parse_args()
cc = shlex.split(os.environ.get("CC", "cc"))
zig = [str(args.zig.resolve())] if args.zig else [sys.executable, "-m", "ziglang"]


def run(command, cwd=ROOT):
    subprocess.run([str(x) for x in command], cwd=cwd, check=True)


print("=== C module and production adapter (mock host) ===", flush=True)
with tempfile.TemporaryDirectory(prefix="btw-brutal225-") as temp:
    out = Path(temp)
    for test in ("test_brutal_combat225", "test_brutal_runtime225"):
        run(cc + ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-pedantic",
                  ROOT / "tests" / (test + ".c"), ROOT / "source/brutalcombat/BTWBrutalCombat.c",
                  "-lm", "-o", out / test])
        run([out / test])

    print("=== Existing native 223/224 regressions ===", flush=True)
    for test in ("test_combat_balance193", "test_projectile210", "test_spellbook_runtime",
                 "test_door_motion", "test_door_runtime", "test_enchantment_context223"):
        run(cc + ["-std=c11", "-O2", "-fno-builtin", "-fshort-wchar", "-ffunction-sections",
                  "-fdata-sections", "-Wl,--gc-sections", "-w", ROOT / "tests" / (test + ".c"),
                  "-lm", "-o", out / test])
        run([out / test])

    print("=== Server Lua 5.1 / LuaJIT actual modules ===", flush=True)
    for module in ("lupa.lua51", "lupa.luajit21"):
        implementation = importlib.import_module(module)
        for test in ("server/tests/test_spellbook_ranks194.lua", "server/tests/test_combat_balance193.lua",
                     "tests/test_gladiator_slow.lua", "tests/test_bleed223.lua", "server/tests/test_reanimate73.lua"):
            print(module, test, flush=True)
            lua = implementation.LuaRuntime(unpack_returned_tuples=True)
            lua.globals().arg = lua.table_from({1: str(ROOT)})
            lua.execute((ROOT / test).read_text(encoding="utf-8"))

    print("=== Actual modified Windows x64 translation units ===", flush=True)
    version = subprocess.check_output(zig + ["version"], text=True).strip()
    assert version == "0.13.0", version
    flags = ["-target", "x86_64-windows-msvc", "-O2", "-g0", "-ffreestanding", "-fno-builtin",
             "-fno-math-errno", "-fno-stack-protector", "-fno-strict-aliasing", "-funwind-tables",
             "-fasynchronous-unwind-tables", "-Wno-ignored-attributes", "-DBTW_CORE_PRIVATE",
             "-include", "integration/module_api.h"]
    for src, extra in (("core.c", []), ("skills/BTWSkills_native.c", []),
                       ("combat_loader.c", ["-DBTW_COMBAT_EMBEDDED"]),
                       ("brutalcombat/BTWBrutalCombat.c", [])):
        result = out / (Path(src).stem + ".obj")
        run(zig + ["cc"] + flags + extra + ["-c", src, "-o", result], ROOT / "source")
        assert result.stat().st_size > 0
        print("PASS Win64", src, result.stat().st_size, "bytes", flush=True)

assert (ROOT / "server/btwSkills.lua").read_bytes() == (ROOT / "server_install/scripts/custom/btwSkills.lua").read_bytes()
print("PASS all BrutalCombat 225 source gates; full link and real client/server execution are separate release tests", flush=True)
