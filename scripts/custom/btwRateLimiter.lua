-- BTW event budget RC1. Lua-side flood protection for expensive TES3MP callbacks.
local M = { version = "RC1", buckets = {}, strikes = {} }
BTWRateLimiter = M
M.config = {
    globalRate = 80, globalBurst = 120,
    events = {
        OnGUIAction = { rate = 20, burst = 30 },
        OnPlayerInventory = { rate = 12, burst = 20 },
        OnPlayerEquipment = { rate = 12, burst = 20 },
        OnPlayerSpellbook = { rate = 8, burst = 12 },
        OnPlayerSpellsActive = { rate = 12, burst = 18 },
        OnPlayerItemUse = { rate = 16, burst = 24 },
        OnContainer = { rate = 10, burst = 16 },
        OnObjectPlace = { rate = 10, burst = 16 },
        OnObjectDelete = { rate = 16, burst = 24 },
        OnObjectActivate = { rate = 20, burst = 30 },
        OnConsoleCommand = { rate = 5, burst = 8 },
        OnPlayerSendMessage = { rate = 8, burst = 12 },
        OnPlayerCellChange = { rate = 6, burst = 10 },
        OnPlayerAttribute = { rate = 12, burst = 20 },
        OnPlayerSkill = { rate = 12, burst = 20 },
        OnPlayerLevel = { rate = 6, burst = 10 },
        OnPlayerShapeshift = { rate = 8, burst = 12 },
        OnPlayerCooldowns = { rate = 8, burst = 12 },
        OnPlayerQuickKeys = { rate = 8, burst = 12 },
        OnPlayerBook = { rate = 8, burst = 12 },
        OnPlayerBounty = { rate = 8, burst = 12 },
        OnPlayerReputation = { rate = 8, burst = 12 },
        OnPlayerFaction = { rate = 8, burst = 12 },
        OnPlayerTopic = { rate = 8, burst = 12 },
        OnPlayerJournal = { rate = 8, burst = 12 },
        OnPlayerSelectedSpell = { rate = 8, burst = 12 },
        OnPlayerMarkLocation = { rate = 8, burst = 12 },
    }
}
if type(config.btwRateLimiter) == "table" then
    for k, v in pairs(config.btwRateLimiter) do
        if k ~= "events" then M.config[k] = v end
    end
    if type(config.btwRateLimiter.events) == "table" then
        for k, v in pairs(config.btwRateLimiter.events) do M.config.events[k] = v end
    end
end
local function nowMs()
    if tes3mp and tes3mp.GetMillisecondsSinceServerStart then return tes3mp.GetMillisecondsSinceServerStart() end
    return math.floor(os.clock() * 1000)
end
local function reject(status, pid, eventName)
    M.strikes[pid] = (M.strikes[pid] or 0) + 1
    if M.strikes[pid] == 1 or M.strikes[pid] % 25 == 0 then
        if tes3mp and tes3mp.LogMessage then
            tes3mp.LogMessage(enumerations.log.WARN, "[BTWRateLimiter] event budget exceeded pid=" .. tostring(pid) .. " event=" .. eventName)
        end
    end
    status.validDefaultHandler = false
    status.validCustomHandlers = false
    status.btwRateLimited = true
    return status
end
local function allow(status, pid, eventName)
    if status.validDefaultHandler == false then return status end
    if not Players or not Players[pid] then return status end
    local t = nowMs()
    local cfg = M.config.events[eventName] or { rate = M.config.globalRate, burst = M.config.globalBurst }
    M.buckets[pid] = M.buckets[pid] or {}
    local b = M.buckets[pid][eventName]
    if not b then b = { tokens = cfg.burst, at = t }; M.buckets[pid][eventName] = b end
    local elapsed = math.max(0, t - b.at) / 1000
    b.at = t
    b.tokens = math.min(cfg.burst, b.tokens + elapsed * cfg.rate)
    if b.tokens < 1 then return reject(status, pid, eventName) end
    b.tokens = b.tokens - 1
    return status
end
for eventName in pairs(M.config.events) do
    local guardedEvent = eventName
    customEventHooks.registerValidator(guardedEvent, function(status, pid) return allow(status, pid, guardedEvent) end)
end
customEventHooks.registerHandler("OnPlayerDisconnect", function(_, pid)
    M.buckets[pid] = nil; M.strikes[pid] = nil
end)
return M
