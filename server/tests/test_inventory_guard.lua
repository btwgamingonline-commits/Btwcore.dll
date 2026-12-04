-- Contract tests for the server-authoritative inventory guard.
-- Run with: texlua server/tests/test_inventory_guard.lua server/inventoryGuard.lua
local path = arg[1] or "../inventoryGuard.lua"

local registered = {}
local notices, reloads, deltas = {}, 0, {}

enumerations = {
    inventory = {SET = 0, ADD = 1, REMOVE = 2},
    log = {WARN = 2},
}
RecordStores = {}
jsonInterface = {
    load = function() return {} end,
    save = function() return true end,
}
tes3mp = {
    SendMessage = function(_, message) notices[#notices + 1] = message end,
    LogMessage = function() end,
}
customEventHooks = {
    makeEventStatus = function(valid, default) return {validDefaultHandler = valid, valid = valid, default = default} end,
    registerValidator = function(name, callback) registered[name .. ":validator"] = callback end,
    registerHandler = function(name, callback) registered[name .. ":handler"] = callback end,
}

local p = {data = {inventory = {}}}
function p:IsLoggedIn() return true end
function p:LoadInventory() reloads = reloads + 1 end
function p:LoadItemChanges(items, action)
    deltas[#deltas + 1] = {items = items, action = action}
end
function p:QuicksaveToDrive() end
function p:Kick() error("unexpected kick in deterministic contract test") end
Players = {[1] = p}

local guard = dofile(path)
guard.Config.maxViolationsBeforeKick = 99
local function status() return {validDefaultHandler = true, valid = true} end
local function item(refId, count)
    return {refId = refId, count = count, charge = -1, enchantmentCharge = -1, soul = ""}
end
local function assertTrue(value, message)
    assert(value, message)
end

p.data.inventory = {item("iron_ingot", 10)}
assertTrue(guard.GetCount(1, "iron_ingot") == 10, "initial authoritative count missing")

-- A forged world-drop count is clamped to the server-owned amount, and only
-- that amount is reserved from the player inventory.
local object = {drop = item("iron_ingot", 100000)}
local placeStatus = guard._test.validatePlace(status(), 1, "Balmora", object)
assertTrue(placeStatus.validDefaultHandler == true, "valid clamped ObjectPlace was rejected")
assertTrue(object.drop.count == 10, "ObjectPlace count was not clamped to authoritative remainder")
assertTrue(guard.GetCount(1, "iron_ingot") == 0, "forged ObjectPlace did not reserve only server-owned items")
assertTrue(#deltas == 1 and deltas[1].action == enumerations.inventory.REMOVE,
    "ObjectPlace did not persist the authoritative reservation")

-- There is no gameplay stack cap: if the server owns 100000, the same
-- 100000-unit ObjectPlace is accepted unchanged.
p.data.inventory = {[3] = item("iron_ingot", 100000)}
local legitimateLargeObject = {drop = item("iron_ingot", 100000)}
local largeStatus = guard._test.validatePlace(status(), 1, "Balmora", legitimateLargeObject)
assertTrue(largeStatus.validDefaultHandler == true and legitimateLargeObject.drop.count == 100000,
    "legitimate 100000-unit ObjectPlace was changed")
assertTrue(guard.GetCount(1, "iron_ingot") == 0, "large authoritative ObjectPlace was not debited")

-- A forged pickup cannot mint the dropped amount: the pickup credit is only
-- ten units, so a 100000-unit ADD is corrected to ten before default handling.
guard._test.onObjectActivate(status(), 1, "Balmora", {drop = object.drop})
p.data.inventory = {}
local forgedAddPacket = {
    action = enumerations.inventory.ADD, inventory = {item("iron_ingot", 100000)},
}
local forgedAdd = guard._test.validateInventory(status(), 1, forgedAddPacket)
assertTrue(forgedAdd.validDefaultHandler == true, "correctable forged ADD was rejected")
assertTrue(forgedAdd.valid == true, "correctable forged ADD was marked invalid")
assertTrue(forgedAddPacket.inventory[1].count == 10 and guard.GetCount(1, "iron_ingot") == 0,
    "authoritative ADD correction was not applied")
local repeatedAdd = guard._test.validateInventory(status(), 1, {
    action = enumerations.inventory.ADD, inventory = {item("iron_ingot", 1)},
})
assertTrue(repeatedAdd.validDefaultHandler == false, "pickup credit was replayable")

-- SET is an assertion of the server snapshot, never a client-selected count.
p.data.inventory = {item("iron_ingot", 10)}
local forgedSet = guard._test.validateInventory(status(), 1, {
    action = enumerations.inventory.SET, inventory = {item("iron_ingot", 100000)},
})
assertTrue(forgedSet.validDefaultHandler == false, "forged SET snapshot was accepted")
p.data.inventory = {}
local emptySet = guard._test.validateInventory(status(), 1, {
    action = enumerations.inventory.SET, inventory = {},
})
assertTrue(emptySet.validDefaultHandler == true, "legitimate empty SET snapshot was rejected")

-- REMOVE is clamped in-place before TES3MP's default handler consumes it.
 p.data.inventory = {item("iron_ingot", 10)}
local removePacket = {action = enumerations.inventory.REMOVE, inventory = {item("iron_ingot", 100000)}}
local removeStatus = guard._test.validateInventory(status(), 1, removePacket)
assertTrue(removeStatus.validDefaultHandler == true, "oversized REMOVE was rejected instead of corrected")
assertTrue(removePacket.inventory[1].count == 10, "REMOVE quantity was not corrected")

local unknown = guard._test.validateInventory(status(), 1, {
    action = enumerations.inventory.REMOVE, inventory = {item("does_not_exist", 1)},
})
assertTrue(unknown.validDefaultHandler == false, "unknown item was accepted")
local negative = guard._test.validateInventory(status(), 1, {
    action = enumerations.inventory.REMOVE, inventory = {item("iron_ingot", -1)},
})
assertTrue(negative.validDefaultHandler == false, "negative count was accepted")

-- RC56 disables login normalization and all live legacy validators.
p.data.inventory = {[5] = item("iron_ingot", 100000), [7] = item("iron_ingot", 1.5)}
assertTrue(guard.Normalize(1) == true, "malformed save entry was not normalized")
assertTrue(p.data.inventory[5].count == 100000 and p.data.inventory[7].count == 1.5, "passive login API rewrote a save")
assertTrue(next(registered) == nil and guard.config.mode == "drop-only", "legacy punitive policy is still live")
assertTrue(reloads > 0, "legacy direct helper tests did not exercise resync")

print("PASS InventoryGuard: authoritative clamp, pickup credit, SET/ADD/REMOVE validation, replay helpers; RC56 live policy disabled")
