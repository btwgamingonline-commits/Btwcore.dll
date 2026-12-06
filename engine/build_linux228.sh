#!/usr/bin/env bash
# Full source-level compiler check; not a replacement for the Windows BTW host.
set -euo pipefail
repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
engine_source="$repo/engine/tes3mp"
engine_job_dir="${1:?Specify a dedicated build directory outside the source tree}"
mkdir -p "$engine_job_dir"
engine_job_dir="$(cd "$engine_job_dir" && pwd)"
if [[ "$engine_job_dir" = "$engine_source" || "$engine_job_dir" = "$repo" ]]; then
  echo 'Refuse an in-source build' >&2
  exit 1
fi
crabnet_pin=19e66190e83f53bcdcbcd6513238ed2e54878a21
crabnet_src="$engine_job_dir/crabnet-src"
crabnet_prefix="$engine_job_dir/crabnet-install"
build_dir="$engine_job_dir/build"
if [[ ! -e "$crabnet_src" ]]; then
  git init -q "$crabnet_src"
  git -C "$crabnet_src" remote add origin https://github.com/TES3MP/CrabNet.git
  git -C "$crabnet_src" fetch --depth=1 --no-tags origin "$crabnet_pin"
  git -C "$crabnet_src" checkout --detach FETCH_HEAD
fi
[[ "$(git -C "$crabnet_src" rev-parse HEAD)" = "$crabnet_pin" ]]
cmake -S "$crabnet_src" -B "$engine_job_dir/crabnet-build" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$crabnet_prefix" \
  -DCRABNET_ENABLE_DLL=OFF -DCRABNET_ENABLE_STATIC=ON -DCRABNET_ENABLE_SAMPLES=OFF
cmake --build "$engine_job_dir/crabnet-build" --parallel 2
cmake --install "$engine_job_dir/crabnet-build"
export RAKNET_ROOT="$crabnet_prefix"
test -f "$crabnet_prefix/lib/libRakNetLibStatic.a"
cmake -S "$engine_source" -B "$build_dir" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  -DBUILD_OPENMW=ON -DBUILD_OPENMW_MP=OFF -DBUILD_BROWSER=OFF -DBUILD_MASTER=OFF \
  -DBUILD_LAUNCHER=OFF -DBUILD_WIZARD=OFF -DBUILD_OPENCS=OFF \
  -DBUILD_MWINIIMPORTER=OFF -DBUILD_ESSIMPORTER=OFF -DBUILD_BSATOOL=OFF \
  -DBUILD_ESMTOOL=OFF -DBUILD_NIFTEST=OFF -DBUILD_UNITTESTS=OFF -DBUILD_BENCHMARKS=OFF \
  -DUSE_SYSTEM_TINYXML=ON -DOPENMW_USE_SYSTEM_BULLET=OFF -DBULLET_STATIC=ON \
  -DOPENMW_USE_SYSTEM_MYGUI=ON -DOPENMW_USE_SYSTEM_OSG=ON \
  -DOPENMW_USE_SYSTEM_RECASTNAVIGATION=OFF -DOPENMW_UNITY_BUILD=OFF \
  -DBTW_CORPSE229_TESTS="${BTW_CORPSE229_TESTS:-OFF}" \
  -DBTW_TES3MP_PROFILE="${BTW_TES3MP_PROFILE:-ON}" \
  -DBTW_CONTAINER_SDK_DIR="${BTW_CONTAINER_SDK_DIR:-}" \
  -DRakNet_INCLUDES="$crabnet_prefix/include" \
  -DRakNet_LIBRARY_RELEASE="$crabnet_prefix/lib/libRakNetLibStatic.a" \
  -DRakNet_LIBRARY_DEBUG="$crabnet_prefix/lib/libRakNetLibStatic.a"
# Compile the actual modified engine translation units first, using their
# generated CMake targets and official headers rather than a mock engine.
python3 "$repo/engine/check_translation_units228.py" "$build_dir"
if [[ "${BTW_CORPSE229_TESTS:-OFF}" = ON ]]; then
  cmake --build "$build_dir" --target btw_corpse229_test --parallel 2
  test_binary="$(find "$build_dir" -type f -name btw_corpse229_test -perm -111 -print -quit)"
  test -n "$test_binary" && test -f "$test_binary"
  "$test_binary"
fi
if [[ "${BTW228_FULL_BUILD:-1}" = 1 ]]; then
  cmake --build "$build_dir" --target tes3mp --parallel 2
  mkdir -p "$engine_job_dir/artifact"
  executable="$(find "$build_dir" -type f -name tes3mp -perm -111 -print -quit)"
  test -n "$executable" && test -f "$executable"
  cp "$executable" "$engine_job_dir/artifact/tes3mp"
  (cd "$engine_job_dir/artifact" && sha256sum tes3mp > SHA256SUMS.txt)
  git -C "$repo" rev-parse HEAD > "$engine_job_dir/artifact/SOURCE_COMMIT.txt"
  echo 'PASS full upstream-based Linux executable linked (not ClassicGrid Win64)'
fi
