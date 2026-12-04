#!/usr/bin/env bash
# Reference dedicated server from the pinned TES3MP 0.8.1 source tree.
# It is NOT the existing custom version-labelled BTW production executable.
set -euo pipefail
repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
src="$repo/engine/tes3mp"
out="${1:?Specify an out-of-source build directory}"
mkdir -p "$out"
out="$(cd "$out" && pwd)"
case "$out/" in "$src/"*|"$repo/") echo 'Refuse an in-source build' >&2;exit 1;;esac
crabnet_pin=19e66190e83f53bcdcbcd6513238ed2e54878a21
if [[ ! -e "$out/crabnet" ]]; then
  git init -q "$out/crabnet"
  git -C "$out/crabnet" remote add origin https://github.com/TES3MP/CrabNet.git
  git -C "$out/crabnet" fetch --no-tags --depth=1 origin "$crabnet_pin"
  git -C "$out/crabnet" checkout --detach FETCH_HEAD
fi
[[ "$(git -C "$out/crabnet" rev-parse HEAD)" = "$crabnet_pin" ]]
prefix="$out/crabnet-install"
cmake -S "$out/crabnet" -B "$out/crabnet-build" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$prefix" \
  -DCRABNET_ENABLE_DLL=OFF -DCRABNET_ENABLE_STATIC=ON -DCRABNET_ENABLE_SAMPLES=OFF
cmake --build "$out/crabnet-build" --parallel 2
cmake --install "$out/crabnet-build"
export RAKNET_ROOT="$prefix"
test -f "$prefix/lib/libRakNetLibStatic.a"
cmake -S "$src" -B "$out/build" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DBUILD_OPENMW=OFF -DBUILD_OPENMW_MP=ON -DBUILD_WITH_LUA=ON -DENABLE_BREAKPAD=OFF \
  -DBUILD_BROWSER=OFF -DBUILD_MASTER=OFF -DBUILD_LAUNCHER=OFF -DBUILD_WIZARD=OFF \
  -DBUILD_OPENCS=OFF -DBUILD_MWINIIMPORTER=OFF -DBUILD_ESSIMPORTER=OFF \
  -DBUILD_BSATOOL=OFF -DBUILD_ESMTOOL=OFF -DBUILD_NIFTEST=OFF -DBUILD_UNITTESTS=OFF \
  -DBUILD_BENCHMARKS=OFF -DUSE_SYSTEM_TINYXML=ON -DOPENMW_UNITY_BUILD=OFF \
  -DRakNet_INCLUDES="$prefix/include" \
  -DRakNet_LIBRARY_RELEASE="$prefix/lib/libRakNetLibStatic.a" \
  -DRakNet_LIBRARY_DEBUG="$prefix/lib/libRakNetLibStatic.a"
cmake --build "$out/build" --target tes3mp-server --parallel 2
server="$(find "$out/build" -type f -name tes3mp-server -perm -111 -print -quit)"
test -n "$server" && test -f "$server"
python3 "$repo/engine/test_server_timers230.py" "$server" "$out/build/resources"
mkdir -p "$out/artifact"
cp "$server" "$out/artifact/tes3mp-server"
if [[ -d "$out/build/resources" ]]; then
  # The normal generated engine version file, not the user's game assets.
  if [[ -f "$out/build/resources/version" ]]; then
    mkdir -p "$out/artifact/resources"
    cp "$out/build/resources/version" "$out/artifact/resources/version"
  fi
fi
git -C "$repo" rev-parse HEAD > "$out/artifact/SOURCE_COMMIT.txt"
(cd "$out/artifact" && sha256sum tes3mp-server > SHA256SUMS.txt && ldd tes3mp-server > DEPENDENCIES.txt)
echo 'PASS compiled and loopback-tested TES3MP dedicated server reference'
