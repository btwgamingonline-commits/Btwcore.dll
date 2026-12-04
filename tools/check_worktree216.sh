#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "$0")/.."
root=$PWD
check_dir=$(mktemp -d)
fixture=server/data/custom/btwquest_pickups
made_fixture=false
cleanup() {
    if $made_fixture; then unlink "$fixture"; fi
    rm -rf -- "$check_dir"
}
trap cleanup EXIT
if [[ ! -e "$fixture" && ! -L "$fixture" ]]; then
    ln -s ../../../source/quest/server/data/btwquest_pickups "$fixture"
    made_fixture=true
fi

cat > "$check_dir/lua51-load.lua" <<'LUA'
local nativeLoad = load
load = function(input, ...)
    if type(input) == "string" then return loadstring(input, ...) end
    return nativeLoad(input, ...)
end
local script = arg[1]
arg = {arg[2]}
dofile(script)
LUA

for runtime in "${BTW_TEST_LUA51:-lua5.1}" "${BTW_TEST_LUAJIT:-luajit}"; do
    for group in combat_perks68 combat_balance193 skill_update205 auction_reservation210 \
        craft_confirmation192 spellbook_ranks194 quest_drop103 quest_personal100 quest_pickup218 \
        instances217 world_boss98 player_progress220 necromancer75 traps96 smith102 second_life68 spellforge_static221; do
        "$runtime" "server/tests/test_$group.lua" "$root"
    done
    "$runtime" server/tests/test_rc42_stealth_loadout.lua "$root/server/weaponMastery.lua"
    "$runtime" "$check_dir/lua51-load.lua" server/tests/test_drop_targeted58.lua "$root"
done

cc -std=c11 -O2 tests/test_combat_balance193.c -lm -o "$check_dir/combat"
"$check_dir/combat"
cc -std=c11 -O2 source/quest/source/tests/test_head_markers.c -lm -o "$check_dir/quest"
"$check_dir/quest"
python3 tests/test_netsync_replay.py
python3 tests/test_boosty_recovery192.py
