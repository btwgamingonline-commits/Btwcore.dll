-- BTWInventoryAuthority.lua
-- TES3MP 0.8.1 / CoreScripts 0.8.1
-- Server-side inventory authority without changing ID_PLAYER_INVENTORY.
--
-- Design:
--   * ADD is accepted only when the server has issued a short-lived credit.
--   * Container TAKE/DRAG creates that credit from the server-side container state.
--   * Loose-world pickup is handled as a deferred claim because TES3MP 0.8.1 sends
--     PlayerInventory ADD before ObjectDelete. The ADD is not saved server-side until
--     the matching ObjectDelete is accepted.
--   * REMOVE is bounded by the server's authoritative inventory.
--   * Dropped ObjectPlace is reserved against authoritative inventory and is not published
--     until the matching PlayerInventory REMOVE is committed. This blocks memory-edited stacks.
--   * SET may not increase any refId count by default.
--   * There is no periodic full-inventory scan. A timer exists only while a deferred
--     loose-world pickup is waiting for its matching ObjectDelete.

local M = {}
BTWInventoryAuthority = M

local defaults = {
    mode = "enforce", -- "enforce" or "audit"
    maxPacketItems = 128,
    maxPacketStringLength = 128,
    maxContainerChanges = 128,
    maxCreditsPerPlayer = 256,
    maxItemCount = 1000000,
    creditLifetimeMs = 5000,
    resyncCooldownMs = 1500,
    kickAfterViolations = 0, -- 0 = disabled

    allowLossOnlySet = true,
    validateItemUse = true,
    validateEquipment = true,

    allowDeferredWorldPickup = true,
    worldPickupTimeoutMs = 3000,
    dropReservationTimeoutMs = 2500,
    sweepIntervalMs = 500,
    unknownWorldPickupLimit = 1,

    -- Optional count multipliers for container transfers. Usually empty.
    -- Example only if a custom item produces N inventory units per container unit:
    -- countMultiplierByRefId = { ["some_refid"] = 5 },
    countMultiplierByRefId = {},

    -- For loose world objects whose count is not known to CoreScripts 0.8.1.
    -- Keep this conservative. Keys are case-folded refIds.
    worldPickupLimitsByRefId = {},

    logAccepted = false
}

local cfg = {}
for key, value in pairs(defaults) do cfg[key] = value end
if type(config.btwInventoryAuthority) == "table" then
    for key, value in pairs(config.btwInventoryAuthority) do cfg[key] = value end
end
M.config = cfg

M.credits = {}
M.inventoryPlans = {}
M.containerPlans = {}
M.deletePlans = {}
M.pendingWorld = {}
M.pendingDrops = {}
M.consumedObjectDeletes = {}
M.lastResync = {}
M.violations = {}
M.sweepTimerId = nil

local function nowMs()
    return tes3mp.GetMillisecondsSinceServerStart()
end

local function fold(value)
    value = tostring(value or "")
    if BTWIdentity ~= nil and BTWIdentity.Canonicalize ~= nil then
        return BTWIdentity.Canonicalize(value)
    elseif tes3mp.CanonicalizePlayerName ~= nil then
        return tes3mp.CanonicalizePlayerName(value)
    end
    return string.lower(value)
end

local function isFiniteNumber(value)
    return type(value) == "number" and value == value and value ~= math.huge and value ~= -math.huge
end

local function validCount(value)
    return isFiniteNumber(value) and value > 0 and value == math.floor(value) and value <= cfg.maxItemCount
end

local function copyItem(item)
    return {
        refId = tostring(item.refId or ""),
        count = tonumber(item.count) or 0,
        charge = tonumber(item.charge) or -1,
        enchantmentCharge = tonumber(item.enchantmentCharge) or -1,
        soul = tostring(item.soul or "")
    }
end

local function normalizeItem(item)
    local result = copyItem(item)
    result.charge = math.floor(result.charge)
    result.enchantmentCharge = math.floor(result.enchantmentCharge)
    return result
end

local function itemKey(item)
    local n = normalizeItem(item)
    return fold(n.refId) .. "\31" .. tostring(n.charge) .. "\31" ..
        tostring(n.enchantmentCharge) .. "\31" .. fold(n.soul)
end

local function refKey(refId)
    return fold(refId)
end

local function itemIsWellFormed(item)
    if type(item) ~= "table" then return false, "item is not a table" end
    if type(item.refId) ~= "string" or item.refId == "" or #item.refId > cfg.maxPacketStringLength then return false, "invalid refId" end
    if not validCount(tonumber(item.count)) then return false, "invalid count" end
    if not isFiniteNumber(tonumber(item.charge)) then return false, "invalid charge" end
    if not isFiniteNumber(tonumber(item.enchantmentCharge)) then return false, "invalid enchantmentCharge" end
    if type(item.soul) ~= "string" or #item.soul > cfg.maxPacketStringLength then return false, "invalid soul" end
    return true
end

local function getServerCountByKey(pid, key)
    local player = Players[pid]
    if player == nil or type(player.data) ~= "table" or type(player.data.inventory) ~= "table" then return 0 end
    local total = 0
    for _, item in pairs(player.data.inventory) do
        if type(item) == "table" and itemKey(item) == key and tonumber(item.count) ~= nil then
            total = total + math.max(0, math.floor(tonumber(item.count)))
        end
    end
    return total
end

local function getServerCountByRef(pid, refId)
    local player = Players[pid]
    if player == nil or type(player.data) ~= "table" or type(player.data.inventory) ~= "table" then return 0 end
    local wanted = refKey(refId)
    local total = 0
    for _, item in pairs(player.data.inventory) do
        if type(item) == "table" and refKey(item.refId) == wanted and tonumber(item.count) ~= nil then
            total = total + math.max(0, math.floor(tonumber(item.count)))
        end
    end
    return total
end

local function aggregateByKey(items)
    local result = {}
    for _, item in pairs(items or {}) do
        local key = itemKey(item)
        if result[key] == nil then result[key] = { item = normalizeItem(item), count = 0 } end
        result[key].count = result[key].count + item.count
    end
    return result
end

local function aggregateByRef(items)
    local result = {}
    for _, item in pairs(items or {}) do
        local key = refKey(item.refId)
        result[key] = (result[key] or 0) + item.count
    end
    return result
end

local function ensureCreditBucket(pid, key)
    if M.credits[pid] == nil then M.credits[pid] = {} end
    if M.credits[pid][key] == nil then M.credits[pid][key] = {} end
    return M.credits[pid][key]
end

local function pruneCreditQueue(queue, currentTime)
    local kept = {}
    for _, credit in ipairs(queue or {}) do
        if credit.count > 0 and credit.expiresAt >= currentTime then table.insert(kept, credit) end
    end
    return kept
end

local function availableCredit(pid, key)
    if M.credits[pid] == nil or M.credits[pid][key] == nil then return 0 end
    local queue = pruneCreditQueue(M.credits[pid][key], nowMs())
    M.credits[pid][key] = queue
    local total = 0
    for _, credit in ipairs(queue) do total = total + credit.count end
    return total
end

local function consumeCredit(pid, key, count)
    if count <= 0 or M.credits[pid] == nil or M.credits[pid][key] == nil then return end
    local queue = pruneCreditQueue(M.credits[pid][key], nowMs())
    local remaining = count
    for _, credit in ipairs(queue) do
        if remaining <= 0 then break end
        local used = math.min(credit.count, remaining)
        credit.count = credit.count - used
        remaining = remaining - used
    end
    queue = pruneCreditQueue(queue, nowMs())
    if #queue == 0 then M.credits[pid][key] = nil else M.credits[pid][key] = queue end
end

local function log(level, message)
    tes3mp.LogMessage(level, "[BTWInventoryAuthority] " .. message)
end

local function playerLabel(pid)
    if Players[pid] ~= nil then return logicHandler.GetChatName(pid) end
    return "pid " .. tostring(pid)
end

local function noteViolation(pid, reason)
    M.violations[pid] = (M.violations[pid] or 0) + 1
    log(enumerations.log.WARN, playerLabel(pid) .. " rejected: " .. reason ..
        " [violation " .. tostring(M.violations[pid]) .. "]")

    if cfg.kickAfterViolations > 0 and M.violations[pid] >= cfg.kickAfterViolations and Players[pid] ~= nil then
        log(enumerations.log.WARN, "Kicking " .. playerLabel(pid) .. " after inventory violations")
        Players[pid]:Kick()
    end
end

local function sendInventoryDelta(pid, action, items)
    tes3mp.ClearInventoryChanges(pid)
    tes3mp.SetInventoryChangesAction(pid, action)
    for _, item in ipairs(items) do packetBuilder.AddPlayerInventoryItemChange(pid, copyItem(item)) end
    tes3mp.SendInventoryChanges(pid, false, false)
end

function M.Resync(pid, force)
    if Players[pid] == nil or not Players[pid]:IsLoggedIn() then return false end
    local current = nowMs()
    if not force and M.lastResync[pid] ~= nil and current - M.lastResync[pid] < cfg.resyncCooldownMs then
        return false
    end
    M.lastResync[pid] = current
    Players[pid]:LoadInventory()
    return true
end

function M.AuthorizeAdd(pid, item, count, source, ttlMs)
    if Players[pid] == nil or not Players[pid]:IsLoggedIn() then return false end
    local normalized = normalizeItem(item)
    normalized.count = tonumber(count or normalized.count)
    if not validCount(normalized.count) or normalized.refId == "" then return false end

    local key = itemKey(normalized)
    local queue = ensureCreditBucket(pid, key)
    local creditCount = 0
    for _, bucket in pairs(M.credits[pid] or {}) do
        for _, credit in ipairs(bucket) do creditCount = creditCount + 1 end
    end
    if creditCount >= cfg.maxCreditsPerPlayer then return false end
    table.insert(queue, {
        count = normalized.count,
        expiresAt = nowMs() + (ttlMs or cfg.creditLifetimeMs),
        source = tostring(source or "server")
    })
    return true
end

function M.Give(pid, item, count, source)
    if Players[pid] == nil or not Players[pid]:IsLoggedIn() then return false end
    local normalized = normalizeItem(item)
    normalized.count = tonumber(count or normalized.count)
    if not validCount(normalized.count) or normalized.refId == "" then return false end

    Players[pid]:SaveInventory({ action = enumerations.inventory.ADD, inventory = { normalized } })
    sendInventoryDelta(pid, enumerations.inventory.ADD, { normalized })
    if cfg.logAccepted then log(enumerations.log.INFO, "Give " .. normalized.refId .. " x" .. normalized.count ..
        " to " .. playerLabel(pid) .. " source=" .. tostring(source or "server")) end
    return true
end

function M.Take(pid, item, count, source)
    if Players[pid] == nil or not Players[pid]:IsLoggedIn() then return false end
    local normalized = normalizeItem(item)
    normalized.count = tonumber(count or normalized.count)
    if not validCount(normalized.count) or normalized.refId == "" then return false end
    if getServerCountByRef(pid, normalized.refId) < normalized.count then return false end

    Players[pid]:SaveInventory({ action = enumerations.inventory.REMOVE, inventory = { normalized } })
    sendInventoryDelta(pid, enumerations.inventory.REMOVE, { normalized })
    if cfg.logAccepted then log(enumerations.log.INFO, "Take " .. normalized.refId .. " x" .. normalized.count ..
        " from " .. playerLabel(pid) .. " source=" .. tostring(source or "server")) end
    return true
end

local function rejectInventory(pid, reason)
    noteViolation(pid, reason)
    if cfg.mode == "audit" then return nil end
    M.Resync(pid, false)
    local status = customEventHooks.makeEventStatus(false, false)
    status.btwSecurityBlocked = true
    return status
end

local function rejectPlayerInventory(pid, reason)
    M.inventoryPlans[pid] = nil
    return rejectInventory(pid, reason)
end

local function validatePacketShape(pid, playerPacket)
    if type(playerPacket) ~= "table" or type(playerPacket.inventory) ~= "table" then
        return false, "malformed PlayerInventory"
    end
    if playerPacket.action ~= enumerations.inventory.SET and
       playerPacket.action ~= enumerations.inventory.ADD and
       playerPacket.action ~= enumerations.inventory.REMOVE then
        return false, "unknown inventory action " .. tostring(playerPacket.action)
    end
    if tableHelper.getCount(playerPacket.inventory) > cfg.maxPacketItems then
        return false, "too many items in one PlayerInventory packet"
    end
    for _, item in pairs(playerPacket.inventory) do
        local ok, why = itemIsWellFormed(item)
        if not ok then return false, why .. " for " .. tostring(item.refId) end
    end
    return true
end

local function worldPickupLimit(refId)
    local key = refKey(refId)
    local explicit = cfg.worldPickupLimitsByRefId[key]
    if explicit ~= nil then return tonumber(explicit) or 0 end
    return cfg.unknownWorldPickupLimit
end

local function scheduleSweep()
    if M.sweepTimerId ~= nil then return end
    M.sweepTimerId = tes3mp.CreateTimer("BTWInventoryAuthority_OnSweep", cfg.sweepIntervalMs)
    if M.sweepTimerId ~= -1 then tes3mp.StartTimer(M.sweepTimerId) else M.sweepTimerId = nil end
end

local function hasAnyPendingWork()
    for _, list in pairs(M.pendingWorld) do if #list > 0 then return true end end
    for _, list in pairs(M.pendingDrops) do if #list > 0 then return true end end
    return false
end

local function isWorldCandidateReserved(cellDescription, uniqueIndex)
    for _, pending in pairs(M.pendingWorld) do
        for _, claim in ipairs(pending) do
            if claim.cell == cellDescription and claim.uniqueIndex == uniqueIndex then return true end
        end
    end
    return false
end

local function objectDataToItem(data)
    if type(data) ~= "table" or type(data.refId) ~= "string" or data.refId == "" then return nil end
    local count = math.floor(tonumber(data.count) or 1)
    local goldValue = math.floor(tonumber(data.goldValue) or 1)
    if count < 1 then count = 1 end
    if goldValue < 1 then goldValue = 1 end
    return normalizeItem({
        refId = data.refId,
        count = goldValue > 1 and goldValue or count,
        charge = data.charge == nil and -1 or data.charge,
        enchantmentCharge = data.enchantmentCharge == nil and -1 or data.enchantmentCharge,
        soul = data.soul or ""
    })
end

-- Find a concrete server-saved ObjectPlace that can back a larger loose-world pickup.
-- This keeps the hot path O(1) for ordinary x1 static pickups; only larger uncredited ADDs
-- scan the cell's placed-object list.
local function findKnownWorldPickupCandidate(pid, item)
    local cellDescription = tes3mp.GetCell(pid)
    local cell = LoadedCells[cellDescription]
    if cell == nil or cell.data == nil or cell.data.objectData == nil or
       cell.data.packets == nil or type(cell.data.packets.place) ~= "table" then
        return nil
    end

    local wantedKey = itemKey(item)
    for _, uniqueIndex in pairs(cell.data.packets.place) do
        if not isWorldCandidateReserved(cellDescription, uniqueIndex) then
            local data = cell.data.objectData[uniqueIndex]
            local candidate = objectDataToItem(data)
            if candidate ~= nil and itemKey(candidate) == wantedKey and candidate.count >= item.count then
                return uniqueIndex
            end
        end
    end
    return nil
end

local function addDeferredWorldClaim(pid, item, uniqueIndex)
    if M.pendingWorld[pid] == nil then M.pendingWorld[pid] = {} end
    table.insert(M.pendingWorld[pid], {
        item = normalizeItem(item),
        cell = tes3mp.GetCell(pid),
        uniqueIndex = uniqueIndex,
        expiresAt = nowMs() + cfg.worldPickupTimeoutMs
    })
    scheduleSweep()
end


-- BTW CHANGE: ObjectPlace from an inventory drag is sent by the 0.8.x client BEFORE
-- PlayerInventory REMOVE. Never let that client packet create authoritative world state
-- immediately. Reserve only what the server inventory really owns, then publish the object
-- after the matching REMOVE has been accepted and saved.
local function copyLocation(location)
    if type(location) ~= "table" then return nil end
    return {
        posX = location.posX, posY = location.posY, posZ = location.posZ,
        rotX = location.rotX, rotY = location.rotY, rotZ = location.rotZ
    }
end

local function copyPlacedObject(object)
    return {
        refId = tostring(object.refId or ""),
        uniqueIndex = object.uniqueIndex,
        location = copyLocation(object.location),
        count = tonumber(object.count) or 1,
        charge = tonumber(object.charge) or -1,
        enchantmentCharge = tonumber(object.enchantmentCharge) or -1,
        soul = tostring(object.soul or ""),
        goldValue = tonumber(object.goldValue) or 1,
        hasContainer = object.hasContainer == true,
        droppedByPlayer = object.droppedByPlayer == true
    }
end

local function placedObjectQuantity(object)
    local count = math.floor(tonumber(object.count) or 0)
    local goldValue = math.floor(tonumber(object.goldValue) or 1)
    -- TES3MP/OpenMW turns dropped gold stacks into one world ref whose goldValue
    -- carries the real quantity. Non-gold objects normally have goldValue == 1.
    if goldValue > 1 then return goldValue end
    return count
end

local function placedObjectItem(object)
    return normalizeItem({
        refId = object.refId,
        count = placedObjectQuantity(object),
        charge = object.charge,
        enchantmentCharge = object.enchantmentCharge,
        soul = object.soul
    })
end

local function reservedDropCount(pid, key)
    local total = 0
    local current = nowMs()
    for _, pending in ipairs(M.pendingDrops[pid] or {}) do
        if pending.expiresAt >= current and itemKey(pending.item) == key then
            total = total + pending.item.count
        end
    end
    return total
end

local function addPendingDrop(pid, cellDescription, uniqueIndex, object, item)
    if M.pendingDrops[pid] == nil then M.pendingDrops[pid] = {} end
    table.insert(M.pendingDrops[pid], {
        cell = cellDescription,
        uniqueIndex = uniqueIndex,
        object = copyPlacedObject(object),
        item = normalizeItem(item),
        expiresAt = nowMs() + cfg.dropReservationTimeoutMs
    })
    scheduleSweep()
end

local function matchPendingDrops(pid, removeItems)
    local pending = M.pendingDrops[pid]
    if pending == nil or #pending == 0 then return {} end

    local available = {}
    for key, entry in pairs(aggregateByKey(removeItems or {})) do
        available[key] = entry.count
    end

    local matches = {}
    for index, drop in ipairs(pending) do
        local key = itemKey(drop.item)
        if (available[key] or 0) >= drop.item.count then
            available[key] = available[key] - drop.item.count
            table.insert(matches, index)
        end
    end
    return matches
end

local function commitPendingDrops(pid, indexes)
    if indexes == nil or #indexes == 0 then return end
    local pending = M.pendingDrops[pid]
    if pending == nil then return end

    local groups = {}
    for _, index in ipairs(indexes) do
        local drop = pending[index]
        if drop ~= nil and LoadedCells[drop.cell] ~= nil then
            if groups[drop.cell] == nil then groups[drop.cell] = { objects = {}, indexes = {} } end
            groups[drop.cell].objects[drop.uniqueIndex] = drop.object
            table.insert(groups[drop.cell].indexes, drop.uniqueIndex)
        end
    end

    for cellDescription, group in pairs(groups) do
        local cell = LoadedCells[cellDescription]
        cell:SaveObjectsByPacketType("ObjectPlace", group.objects)
        cell:LoadObjectsByPacketType("ObjectPlace", pid, group.objects, group.indexes, true)

        local containerIndexes = {}
        for uniqueIndex, object in pairs(group.objects) do
            if object.hasContainer == true then table.insert(containerIndexes, uniqueIndex) end
        end
        if #containerIndexes > 0 then cell:RequestContainers(pid, containerIndexes) end
    end

    table.sort(indexes, function(a, b) return a > b end)
    for _, index in ipairs(indexes) do table.remove(pending, index) end
    if #pending == 0 then M.pendingDrops[pid] = nil end
end

function M.OnObjectPlaceValidator(eventStatus, pid, cellDescription, objects, targetPlayers)
    if eventStatus.btwRateLimited or eventStatus.validDefaultHandler == false then return eventStatus end
    if cfg.mode == "audit" then return nil end
    if Players[pid] == nil or not Players[pid]:IsLoggedIn() then return nil end
    if LoadedCells[cellDescription] == nil then return nil end

    tes3mp.ReadReceivedObjectList()
    if tes3mp.GetObjectListOrigin() ~= enumerations.packetOrigin.CLIENT_GAMEPLAY then return nil end

    local staged = {}
    local stagedByKey = {}
    for uniqueIndex, object in pairs(objects or {}) do
        if object.droppedByPlayer == true then
            local placed = copyPlacedObject(object)
            if placed.refId == "" or placed.location == nil then
                return rejectInventory(pid, "malformed dropped ObjectPlace")
            end

            local item = placedObjectItem(placed)
            local ok, why = itemIsWellFormed(item)
            if not ok then return rejectInventory(pid, "invalid dropped ObjectPlace: " .. why) end

            local key = itemKey(item)
            local authoritative = getServerCountByKey(pid, key)
            local reserved = reservedDropCount(pid, key) + (stagedByKey[key] or 0)
            if item.count > authoritative - reserved then
                M.Resync(pid, false)
                return rejectInventory(pid, "ObjectPlace exceeds authoritative inventory for " .. item.refId ..
                    ": place=" .. tostring(item.count) .. ", available=" .. tostring(math.max(0, authoritative - reserved)))
            end

            stagedByKey[key] = (stagedByKey[key] or 0) + item.count
            table.insert(staged, { uniqueIndex = uniqueIndex, object = placed, item = item })
        end
    end

    if #staged == 0 then return nil end
    for _, entry in ipairs(staged) do
        addPendingDrop(pid, cellDescription, entry.uniqueIndex, entry.object, entry.item)
    end

    -- Stop the regular ObjectPlace save/broadcast. The client already removed its temporary
    -- local world object and waits for the server reply. We send that reply only after REMOVE.
    return customEventHooks.makeEventStatus(false, true)
end

function M.OnPlayerInventoryValidator(eventStatus, pid, playerPacket)
    M.inventoryPlans[pid] = nil
    if eventStatus.btwRateLimited or eventStatus.validDefaultHandler == false then return eventStatus end

    local ok, why = validatePacketShape(pid, playerPacket)
    if not ok then return rejectPlayerInventory(pid, why) end

    if playerPacket.action == enumerations.inventory.ADD then
        local aggregated = aggregateByKey(playerPacket.inventory)
        local uses = {}
        local allCredited = true
        local distinct = 0
        local soleEntry

        for key, entry in pairs(aggregated) do
            distinct = distinct + 1
            soleEntry = entry
            local available = availableCredit(pid, key)
            if available < entry.count then allCredited = false else table.insert(uses, { key = key, count = entry.count }) end
        end

        if allCredited then
            M.inventoryPlans[pid] = { kind = "accept", creditUses = uses }
            return nil
        end

        if cfg.allowDeferredWorldPickup and distinct == 1 and #playerPacket.inventory == 1 then
            local key = itemKey(soleEntry.item)
            if availableCredit(pid, key) == 0 then
                local candidateUniqueIndex = nil
                local withinUnknownLimit = soleEntry.count <= worldPickupLimit(soleEntry.item.refId)
                if not withinUnknownLimit then
                    candidateUniqueIndex = findKnownWorldPickupCandidate(pid, soleEntry.item)
                end
                if withinUnknownLimit or candidateUniqueIndex ~= nil then
                    M.inventoryPlans[pid] = {
                        kind = "deferredWorld", item = soleEntry.item, uniqueIndex = candidateUniqueIndex
                    }
                    -- Do not let CoreScripts save an unproven ADD. The matching ObjectDelete will commit it.
                    if cfg.mode == "audit" then return nil end
                    return customEventHooks.makeEventStatus(false, true)
                end
            end
        end

        return rejectPlayerInventory(pid, "unauthorized ADD")

    elseif playerPacket.action == enumerations.inventory.REMOVE then
        local byRef = aggregateByRef(playerPacket.inventory)
        for refId, requested in pairs(byRef) do
            if getServerCountByRef(pid, refId) < requested then
                return rejectPlayerInventory(pid, "REMOVE exceeds authoritative count for " .. refId)
            end
        end

        -- If this REMOVE corresponds to a previously reserved dropped ObjectPlace,
        -- publish that world object only after CoreScripts commits this inventory loss.
        M.inventoryPlans[pid] = { kind = "accept", dropCommits = matchPendingDrops(pid, playerPacket.inventory) }
        return nil

    elseif playerPacket.action == enumerations.inventory.SET then
        if not cfg.allowLossOnlySet then return rejectPlayerInventory(pid, "client SET disabled") end

        local incoming = aggregateByRef(playerPacket.inventory)
        local existing = {}
        for _, item in pairs(Players[pid].data.inventory or {}) do
            local key = refKey(item.refId)
            existing[key] = (existing[key] or 0) + math.max(0, tonumber(item.count) or 0)
        end

        for refId, incomingCount in pairs(incoming) do
            if incomingCount > (existing[refId] or 0) then
                return rejectPlayerInventory(pid, "SET increases authoritative count for " .. refId)
            end
        end
        M.inventoryPlans[pid] = { kind = "accept" }
        return nil
    end
end

function M.OnPlayerInventoryHandler(eventStatus, pid, playerPacket)
    local plan = M.inventoryPlans[pid]
    M.inventoryPlans[pid] = nil
    if plan == nil or eventStatus.btwRateLimited then return end

    if plan.kind == "deferredWorld" and cfg.mode ~= "audit" then
        addDeferredWorldClaim(pid, plan.item, plan.uniqueIndex)
        return
    end

    if eventStatus.validDefaultHandler then
        for _, use in ipairs(plan.creditUses or {}) do consumeCredit(pid, use.key, use.count) end
        if playerPacket.action == enumerations.inventory.REMOVE and plan.dropCommits ~= nil then
            commitPendingDrops(pid, plan.dropCommits)
        end
        if cfg.logAccepted and playerPacket.action == enumerations.inventory.ADD then
            log(enumerations.log.INFO, "Accepted credited ADD from " .. playerLabel(pid))
        end
    elseif plan.kind ~= "deferredWorld" and cfg.mode ~= "audit" then
        M.Resync(pid, false)
    end
end

local function getContainerStoredCount(inventory, wanted)
    local key = itemKey(wanted)
    local total = 0
    for _, item in pairs(inventory or {}) do
        if itemKey(item) == key then total = total + math.max(0, tonumber(item.count) or 0) end
    end
    return math.floor(total)
end

function M.OnContainerValidator(eventStatus, pid, cellDescription, objects)
    M.containerPlans[pid] = nil
    if eventStatus.btwRateLimited or eventStatus.validDefaultHandler == false then return eventStatus end
    if Players[pid] == nil or LoadedCells[cellDescription] == nil then return nil end

    tes3mp.ReadReceivedObjectList()
    if tes3mp.GetObjectListAction() ~= enumerations.container.REMOVE then return nil end
    if tes3mp.GetObjectListOrigin() ~= enumerations.packetOrigin.CLIENT_GAMEPLAY then return nil end

    local subAction = tes3mp.GetObjectListContainerSubAction()
    if subAction ~= enumerations.containerSub.DRAG and subAction ~= enumerations.containerSub.TAKE_ALL then
        return nil
    end

    local grants = {}
    if tes3mp.GetObjectListSize() > cfg.maxContainerChanges then
        return rejectInventory(pid, "too many objects in one container packet")
    end
    for objectIndex = 0, tes3mp.GetObjectListSize() - 1 do
        local uniqueIndex = tes3mp.GetObjectRefNum(objectIndex) .. "-" .. tes3mp.GetObjectMpNum(objectIndex)
        local objectData = LoadedCells[cellDescription].data.objectData[uniqueIndex]
        local inventory = objectData ~= nil and objectData.inventory or nil
        local reserved = {}

        if tes3mp.GetContainerChangesSize(objectIndex) > cfg.maxContainerChanges then
            return rejectInventory(pid, "too many container changes")
        end
        for itemIndex = 0, tes3mp.GetContainerChangesSize(objectIndex) - 1 do
            local item = {
                refId = tes3mp.GetContainerItemRefId(objectIndex, itemIndex),
                count = tes3mp.GetContainerItemActionCount(objectIndex, itemIndex),
                charge = tes3mp.GetContainerItemCharge(objectIndex, itemIndex),
                enchantmentCharge = tes3mp.GetContainerItemEnchantmentCharge(objectIndex, itemIndex),
                soul = tes3mp.GetContainerItemSoul(objectIndex, itemIndex)
            }
            local requested = tonumber(item.count) or 0
            if requested > 0 then
                local key = itemKey(item)
                local available = getContainerStoredCount(inventory, item) - (reserved[key] or 0)
                local granted = math.max(0, math.min(requested, available))
                if granted > 0 then
                    reserved[key] = (reserved[key] or 0) + granted
                    local multiplier = tonumber(cfg.countMultiplierByRefId[refKey(item.refId)]) or 1
                    local effective = math.floor(granted * multiplier)
                    if effective > 0 then
                        local grantItem = normalizeItem(item)
                        grantItem.count = effective
                        table.insert(grants, { item = grantItem, source = "container:" .. cellDescription .. ":" .. uniqueIndex })
                    end
                end
            end
        end
    end

    if #grants > 0 then M.containerPlans[pid] = grants end
    return nil
end

function M.OnContainerHandler(eventStatus, pid, cellDescription, objects)
    local grants = M.containerPlans[pid]
    M.containerPlans[pid] = nil
    if grants == nil or not eventStatus.validDefaultHandler then return end
    for _, grant in ipairs(grants) do
        M.AuthorizeAdd(pid, grant.item, grant.item.count, grant.source, cfg.creditLifetimeMs)
    end
end

local function objectKnownPickupLimit(cellDescription, uniqueIndex, refId)
    local configured = worldPickupLimit(refId)
    local cell = LoadedCells[cellDescription]
    if cell == nil or cell.data == nil or cell.data.objectData == nil then return configured end
    local data = cell.data.objectData[uniqueIndex]
    if data == nil then return configured end

    local count = tonumber(data.count) or 1
    local goldValue = tonumber(data.goldValue) or 1
    if count < 1 then count = 1 end
    if goldValue < 1 then goldValue = 1 end
    return math.max(configured, math.floor(count * goldValue))
end

local function variantCompatibleWithObject(claimItem, objectData)
    if objectData == nil then return true end
    if objectData.charge ~= nil and math.floor(tonumber(objectData.charge) or -1) ~= math.floor(claimItem.charge) then return false end
    if objectData.enchantmentCharge ~= nil and math.floor(tonumber(objectData.enchantmentCharge) or -1) ~= math.floor(claimItem.enchantmentCharge) then return false end
    if objectData.soul ~= nil and fold(objectData.soul) ~= fold(claimItem.soul) then return false end
    return true
end

local function wasObjectDeleteConsumed(cellDescription, uniqueIndex)
    local stamp = M.consumedObjectDeletes[cellDescription] and M.consumedObjectDeletes[cellDescription][uniqueIndex]
    return stamp ~= nil and nowMs() - stamp < 30000
end

local function markObjectDeleteConsumed(cellDescription, uniqueIndex)
    if M.consumedObjectDeletes[cellDescription] == nil then M.consumedObjectDeletes[cellDescription] = {} end
    local bucket = M.consumedObjectDeletes[cellDescription]
    bucket[uniqueIndex] = nowMs()
    local count = 0
    for _ in pairs(bucket) do count = count + 1 end
    if count > 2048 then
        -- Keep replay protection bounded even if a hostile client cycles unique
        -- indices in one cell. Expiry remains the normal cleanup path.
        for oldIndex in pairs(bucket) do bucket[oldIndex] = nil; break end
    end
end

function M.OnObjectDeleteValidator(eventStatus, pid, cellDescription, objects, targetPlayers)
    M.deletePlans[pid] = nil
    if eventStatus.btwRateLimited or eventStatus.validDefaultHandler == false then return eventStatus end
    local pending = M.pendingWorld[pid]
    if pending == nil or #pending == 0 then return nil end

    local matches = {}
    local usedClaims = {}
    for uniqueIndex, object in pairs(objects or {}) do
        if wasObjectDeleteConsumed(cellDescription, uniqueIndex) then
            M.Resync(pid, false)
            return rejectInventory(pid, "replayed ObjectDelete for " .. tostring(object.refId) .. " " .. tostring(uniqueIndex))
        end
        for claimIndex, claim in ipairs(pending) do
            local uniqueIndexMatches = claim.uniqueIndex == nil or claim.uniqueIndex == uniqueIndex
            if not usedClaims[claimIndex] and uniqueIndexMatches and claim.cell == cellDescription and
               refKey(claim.item.refId) == refKey(object.refId) then
                local objectData = nil
                if LoadedCells[cellDescription] ~= nil and LoadedCells[cellDescription].data.objectData ~= nil then
                    objectData = LoadedCells[cellDescription].data.objectData[uniqueIndex]
                end
                local limit = objectKnownPickupLimit(cellDescription, uniqueIndex, object.refId)
                if claim.item.count > limit then
                    return rejectInventory(pid, "world pickup claim exceeds known object count for " .. object.refId)
                end
                if not variantCompatibleWithObject(claim.item, objectData) then
                    return rejectInventory(pid, "world pickup variant mismatch for " .. object.refId)
                end
                usedClaims[claimIndex] = true
                table.insert(matches, { claimIndex = claimIndex, item = claim.item })
                break
            end
        end
    end

    if #matches > 0 then M.deletePlans[pid] = matches end
    return nil
end

function M.OnObjectDeleteHandler(eventStatus, pid, cellDescription, objects, targetPlayers)
    local matches = M.deletePlans[pid]
    M.deletePlans[pid] = nil
    if not eventStatus.validDefaultHandler then return end

    for uniqueIndex, _ in pairs(objects or {}) do
        markObjectDeleteConsumed(cellDescription, uniqueIndex)
    end

    if matches == nil then return end
    local pending = M.pendingWorld[pid]
    if pending == nil then return end

    table.sort(matches, function(a, b) return a.claimIndex > b.claimIndex end)
    for _, match in ipairs(matches) do
        local claim = pending[match.claimIndex]
        if claim ~= nil and Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
            -- Commit only to the server. The local client already added the item before ObjectDelete.
            Players[pid]:SaveInventory({ action = enumerations.inventory.ADD, inventory = { claim.item } })
            table.remove(pending, match.claimIndex)
            if cfg.logAccepted then
                log(enumerations.log.INFO, "Confirmed world pickup " .. claim.item.refId .. " x" .. claim.item.count ..
                    " for " .. playerLabel(pid))
            end
        end
    end
    if #pending == 0 then M.pendingWorld[pid] = nil end
end

function M.OnPlayerItemUseValidator(eventStatus, pid, itemRefId)
    if eventStatus.btwRateLimited or eventStatus.validDefaultHandler == false then return eventStatus end
    if not cfg.validateItemUse then return nil end
    local count = tonumber(tes3mp.GetUsedItemCount(pid)) or 1
    if count < 1 then count = 1 end
    if getServerCountByRef(pid, itemRefId) < count then
        return rejectInventory(pid, "item use without authoritative inventory: " .. tostring(itemRefId))
    end
    return nil
end

function M.OnPlayerEquipmentValidator(eventStatus, pid, playerPacket)
    if eventStatus.btwRateLimited or eventStatus.validDefaultHandler == false then return eventStatus end
    if not cfg.validateEquipment or type(playerPacket) ~= "table" or type(playerPacket.equipment) ~= "table" then return nil end
    local needed = {}
    for _, item in pairs(playerPacket.equipment) do
        if type(item) == "table" and type(item.refId) == "string" and item.refId ~= "" then
            local key = refKey(item.refId)
            needed[key] = (needed[key] or 0) + math.max(1, tonumber(item.count) or 1)
        end
    end
    for refId, count in pairs(needed) do
        if getServerCountByRef(pid, refId) < count then
            return rejectInventory(pid, "equipment references unavailable item " .. refId)
        end
    end
    return nil
end

function M.OnSweep()
    local current = nowMs()
    for cellDescription, indexes in pairs(M.consumedObjectDeletes) do
        local count = 0
        for uniqueIndex, stamp in pairs(indexes) do
            if current - stamp >= 30000 then indexes[uniqueIndex] = nil else count = count + 1 end
        end
        if count == 0 then M.consumedObjectDeletes[cellDescription] = nil end
    end
    for pid, pending in pairs(M.pendingWorld) do
        local kept = {}
        local expired = false
        for _, claim in ipairs(pending) do
            if claim.expiresAt < current then
                expired = true
                noteViolation(pid, "unconfirmed loose-world ADD timed out: " .. claim.item.refId .. " x" .. claim.item.count)
            else
                table.insert(kept, claim)
            end
        end
        if #kept > 0 then M.pendingWorld[pid] = kept else M.pendingWorld[pid] = nil end
        if expired and cfg.mode ~= "audit" then M.Resync(pid, true) end
    end

    for pid, pending in pairs(M.pendingDrops) do
        local kept = {}
        local expired = false
        for _, drop in ipairs(pending) do
            if drop.expiresAt < current then
                expired = true
                noteViolation(pid, "ObjectPlace was not followed by authoritative REMOVE: " ..
                    drop.item.refId .. " x" .. drop.item.count)
            else
                table.insert(kept, drop)
            end
        end
        if #kept > 0 then M.pendingDrops[pid] = kept else M.pendingDrops[pid] = nil end
        if expired and cfg.mode ~= "audit" then M.Resync(pid, true) end
    end

    if hasAnyPendingWork() then
        tes3mp.RestartTimer(M.sweepTimerId, cfg.sweepIntervalMs)
    else
        if M.sweepTimerId ~= nil then tes3mp.FreeTimer(M.sweepTimerId) end
        M.sweepTimerId = nil
    end
end

function BTWInventoryAuthority_OnSweep()
    M.OnSweep()
end

local function clearPlayerState(pid)
    M.credits[pid] = nil
    M.inventoryPlans[pid] = nil
    M.containerPlans[pid] = nil
    M.deletePlans[pid] = nil
    M.pendingWorld[pid] = nil
    M.pendingDrops[pid] = nil
    M.lastResync[pid] = nil
    M.violations[pid] = nil
end

customEventHooks.registerValidator("OnPlayerInventory", M.OnPlayerInventoryValidator)
customEventHooks.registerHandler("OnPlayerInventory", M.OnPlayerInventoryHandler)
customEventHooks.registerValidator("OnContainer", M.OnContainerValidator)
customEventHooks.registerHandler("OnContainer", M.OnContainerHandler)
customEventHooks.registerValidator("OnObjectPlace", M.OnObjectPlaceValidator)
customEventHooks.registerValidator("OnObjectDelete", M.OnObjectDeleteValidator)
customEventHooks.registerHandler("OnObjectDelete", M.OnObjectDeleteHandler)
customEventHooks.registerValidator("OnPlayerItemUse", M.OnPlayerItemUseValidator)
customEventHooks.registerValidator("OnPlayerEquipment", M.OnPlayerEquipmentValidator)
customEventHooks.registerHandler("OnPlayerConnect", function(eventStatus, pid) clearPlayerState(pid) end)
customEventHooks.registerHandler("OnPlayerDisconnect", function(eventStatus, pid) clearPlayerState(pid) end)

log(enumerations.log.INFO, "Loaded; mode=" .. tostring(cfg.mode))
return M
