#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
CLANG_BIN="${CLANG_BIN:-$(command -v clang-18 || command -v clang)}"
LINK_BIN="${LINK_BIN:-$(command -v lld-link-18 || command -v lld-link)}"
unset LINK || true
mkdir -p ../../build/netsync ../../client
for lib in kernel32 msvcrt; do "$LINK_BIN" /lib /machine:x64 /def:imports/$lib.def /out:../../build/netsync/$lib.lib; done
flags=(-target x86_64-pc-windows-msvc -O2 -funwind-tables -fasynchronous-unwind-tables -ffreestanding -fno-builtin -fno-math-errno -fno-stack-protector -fno-strict-aliasing -Wno-ignored-attributes -I. -I../bridge)
"$CLANG_BIN" "${flags[@]}" -c BTWNetSync.c -o ../../build/netsync/BTWNetSync.obj
"$CLANG_BIN" "${flags[@]}" -c blend_core.c -o ../../build/netsync/blend_core.obj
"$CLANG_BIN" -target x86_64-pc-windows-msvc -c pose_thunk.s -o ../../build/netsync/pose_thunk.obj
"$LINK_BIN" /dll /machine:x64 /nodefaultlib /entry:DllMain /timestamp:0 /map:../../build/netsync/BTWNetSync.map /out:../../client/BTWNetSync.dll /implib:../../build/netsync/BTWNetSync.lib ../../build/netsync/BTWNetSync.obj ../../build/netsync/blend_core.obj ../../build/netsync/pose_thunk.obj ../../build/netsync/kernel32.lib ../../build/netsync/msvcrt.lib
