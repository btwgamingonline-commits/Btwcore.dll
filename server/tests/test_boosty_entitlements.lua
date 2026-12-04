-- Lua 5.4/texlua test for the RC12.27 Boosty entitlement path.
-- Usage: texlua test_boosty_entitlements.lua ../btwshop.lua ../boosty.lua
local shopPath = assert(arg[1], "missing btwshop.lua")
local boostyPath = assert(arg[2], "missing boosty.lua")

local db, handlers, commands = {}, {}, {}
local now = 2000000000
local online = true
os.time = function() return now end

enumerations = {log = {INFO = 1, WARN = 2, ERROR = 3}, inventory = {ADD = 1, REMOVE = 2}}
Players = {
    [1] = {
        accountName = "AccountA",
        data = {inventory = {}},
        IsLoggedIn = function() return online end,
        LoadItemChanges = function(self, items, action) self.lastItems = items; self.lastAction = action end,
        QuicksaveToDrive = function() return true end,
        LoadInventory = function() end,
    }
}
jsonInterface = {
    load = function(path) return db[path] end,
    save = function(path, value) db[path] = value; return true end,
}
tes3mp = {
    LogMessage = function() end,
    GetName = function() return "CharacterA" end,
    SendMessage = function() end,
    InputDialog = function() end,
    CustomMessageBox = function() end,
    MessageBox = function() end,
    CreateTimer = function() return {} end,
    StartTimer = function() end,
}
customCommandHooks = {registerCommand = function(name, fn) commands[name] = fn end}
customEventHooks = {registerHandler = function(name, fn) handlers[name] = fn end}

local shop = dofile(shopPath)
local token = string.rep("A", 64)
shop.command(1, {"btwshop", token})
handlers.OnGUIAction({}, 1, 25180, "player@example.com")
handlers.OnGUIAction({}, 1, 25181, "0")
local session = assert(db["custom/btwshop_sessions.json"][token], "shop session missing")
local claim = assert(db["custom/btwshop_claims.json"][session.claimCode], "claim missing")
assert(claim.account == "AccountA" and claim.usedAt == nil)

BTWBoostyVerifyEvent = function(event, canonical)
    return event.signature == "valid-signature-123456" and canonical:find(event.event_id, 1, true) ~= nil
end
local boost = dofile(boostyPath)

local function event(id, kind, sub, user, tier, startAt, endAt, extra)
    local e = {
        schema_version = 1,
        event_id = id,
        provider = "boosty",
        source = "btw-gateway",
        verified = true,
        signature = "valid-signature-123456",
        signature_verified = true,
        event_type = kind,
        provider_user_id = user,
        subscription_id = sub,
        tier_id = tier,
        period_start = startAt,
        period_end = endAt,
        grace_until = endAt + 7 * 86400,
        occurred_at = now,
    }
    for k, v in pairs(extra or {}) do e[k] = v end
    return e
end

local firstStart, firstEnd = now - 60, now + 30 * 86400
db["custom/boosty_events.json"] = {event("evt-initial-0001", "initial", "sub-1", "boosty-user-1", "Адепт", firstStart, firstEnd, {claim_code = session.claimCode})}
boost.CheckBoosts()
local function count(id)
    local total = 0
    for _, item in ipairs(Players[1].data.inventory) do if item.refId == id then total = total + item.count end end
    return total
end
assert(count("w_wave_orb") == 10, "initial main-skill reward not granted")
assert(count("aaa_nerevar_fallen_39_2") == 5, "initial challenge reward not granted")
local entitlement = assert(boost.GetEntitlement("AccountA"))
assert(entitlement.status == "active" and entitlement.tierId == "adept" and entitlement.activeUntil == firstEnd)

-- Replay of the exact event and a repeated timer must not duplicate the month.
boost.CheckBoosts()
assert(count("w_wave_orb") == 10 and count("aaa_nerevar_fallen_39_2") == 5, "duplicate event granted a second bundle")

-- Renewal produces a new period key and the exact Expert tier amounts.
local secondStart, secondEnd = firstEnd, firstEnd + 30 * 86400
db["custom/boosty_events.json"][2] = event("evt-renewal-0002", "renewal", "sub-1", "boosty-user-1", "Эксперт", secondStart, secondEnd)
boost.CheckBoosts()
assert(count("w_wave_orb") == 30 and count("aaa_nerevar_fallen_39_2") == 15, "renewal tier reward incorrect")
entitlement = assert(boost.GetEntitlement("AccountA"))
assert(entitlement.tierId == "expert" and entitlement.activeUntil == secondEnd and entitlement.storageCapacity == 230000)

-- Cancellation preserves access until period_end; it must not mint a reward.
db["custom/boosty_events.json"][3] = event("evt-cancel-0003", "cancel", "sub-1", "boosty-user-1", "expert", secondStart, secondEnd)
boost.CheckBoosts()
entitlement = assert(boost.GetEntitlement("AccountA"))
assert(entitlement.status == "cancelled" and entitlement.activeUntil == secondEnd)

-- A provider state change after the period ends expires the entitlement.
now = secondEnd + 1
db["custom/boosty_events.json"][4] = event("evt-expire-0004", "expire", "sub-1", "boosty-user-1", "expert", secondStart, secondEnd)
boost.CheckBoosts()
entitlement = assert(boost.GetEntitlement("AccountA"))
assert(entitlement.status == "expired")

-- Unverified/unknown tier input is held and never changes inventory.
local before = count("w_wave_orb")
db["custom/boosty_events.json"][5] = event("evt-bad-0005", "initial", "sub-bad", "boosty-user-bad", "UnknownTier", now, now + 86400)
db["custom/boosty_events.json"][5].verified = false
boost.CheckBoosts()
assert(count("w_wave_orb") == before, "unverified/unknown event granted a reward")
assert(db["custom/boosty_event_ledger.json"]["evt-bad-0005"].status == "manual_review")

-- Offline delivery: event is committed to the outbox, then reconciled on login.
local offlineStart, offlineEnd = now, now + 30 * 86400
db["custom/boosty_events.json"][6] = event("evt-offline-0006", "initial", "sub-2", "boosty-user-1", "Мастер", offlineStart, offlineEnd)
online = false
boost.CheckBoosts()
local pendingKey = "boosty|sub-2|" .. tostring(offlineStart) .. "|1"
assert(db["custom/btw_reward_outbox.json"][pendingKey].state == "pending", "offline reward was not queued")
local beforeOffline = count("w_wave_orb")
online = true
handlers.OnPlayerAuthentified({}, 1)
assert(count("w_wave_orb") == beforeOffline + 25, "offline reward was not reconciled at login")
assert(db["custom/btw_reward_outbox.json"][pendingKey].state == "committed", "offline outbox not committed")

print("PASS: Boosty claim binding, exact Adept/Expert/Master rewards, monthly idempotency, cancel/expire, fail-closed verification and offline reconcile")
