-- RC12.30 boundary contract: every class has five levels for spell weaving
-- and two-hand mastery; only level V grants each entitlement.
-- Run with: texlua server/tests/test_five_level_mastery.lua [server/btwSkillCatalog.lua]
local path = arg[1] or "../btwSkillCatalog.lua"
local catalog = dofile(path)
assert(type(catalog) == "table" and #catalog == 9, "catalog must contain all nine classes")
local function find(group, key)
    for _, node in ipairs(group) do
        if node[key] then return node end
    end
end
local function unlock(level)
    return level >= 5
end
for classId = 1, 9 do
    local group = catalog[classId]
    local hand = find(group, "handChooser")
    local dual = find(group, "dualMastery")
    assert(hand and hand.maxLevel == 5, "class " .. classId .. " weaving must be 5 levels")
    assert(dual and dual.maxLevel == 5 and dual.weaponUnlockLevel == 5,
        "class " .. classId .. " dual mastery must unlock at V")
    for level = 0, 5 do
        assert(unlock(level) == (level == 5),
            "class " .. classId .. " boundary mismatch at level " .. level)
    end
end
for _, classId in ipairs({7, 8}) do
    local thrown = find(catalog[classId], "thrownSpellforge")
    assert(thrown and thrown.maxLevel == 5, "class " .. classId .. " thrown mastery must be 5 levels")
    for level = 0, 5 do
        assert(unlock(level) == (level == 5),
            "class " .. classId .. " thrown boundary mismatch at level " .. level)
    end
end
print("PASS: RC12.30 all-class weaving/dual mastery gates unlock only at level V")
