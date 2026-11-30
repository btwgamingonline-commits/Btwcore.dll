-- RC56 compatibility API for the drop-only inventory integration.
-- No global inventory scanner, pickup-credit enforcement, authentication
-- normalization or automatic punishment is registered. Live handlers belong
-- exclusively to btwDropConfirm, installed by btwInventoryDrop.
-- Historical helpers remain under _test for retained legacy regressions.

local M = {}
M.Config = {
    -- No gameplay stack or total-inventory cap is imposed here. A player may
    -- own 100000 (or more) when that exact amount is present on the server.
    -- Lua 5.1 stores numbers as doubles, so only the exact integer range is a
    -- protocol safety boundary.
    maxExactInteger = 9007199254740991, -- 2^53 - 1
    maxPacketItems = 256,
    pickupCreditSeconds = 5,
    maxViolationsBeforeKick = 4,
    auditFile = "inventory_guard_audit.json",
    maxAuditEntries = 1000,
}

local pendingPlaces = {}
local pendingCorrections = {}
local pickupCredits = {}
local violations = {}

local function maxExactInteger()
    return M.Config.maxExactInteger or 9007199254740991
end

local function lower(value)
    return type(value) == "string" and string.lower(value) or ""
end

local function now()
    return os.time()
end

local function invAction(name, fallback)
    local inv = enumerations and enumerations.inventory
    return inv and inv[name] or fallback
end

local function ACTION_SET() return invAction("SET", 0) end
local function ACTION_ADD() return invAction("ADD", 1) end
local function ACTION_REMOVE() return invAction("REMOVE", 2) end

local function validInteger(value, minimum, maximum)
    local n = tonumber(value)
    if not n or n ~= n or n == math.huge or n == -math.huge or n ~= math.floor(n) then return nil end
    if n < minimum or n > maximum then return nil end
    return math.floor(n)
end

local function safeAdd(a, b)
    if a < 0 or b < 0 or a > maxExactInteger() - b then return nil end
    return a + b
end

local function copyItem(item, count)
    return {
        refId = item.refId,
        count = count,
        charge = item.charge == nil and -1 or item.charge,
        enchantmentCharge = item.enchantmentCharge == nil and -1 or item.enchantmentCharge,
        soul = item.soul == nil and "" or item.soul,
    }
end

local function normalizeMeta(item)
    if type(item) ~= "table" then return item end
    if item.charge == nil then item.charge = -1 end
    if item.enchantmentCharge == nil then item.enchantmentCharge = -1 end
    if item.soul == nil then item.soul = "" end
    return item
end

local function sameMeta(a, b)
    if b.charge ~= nil and (a.charge == nil and -1 or a.charge) ~= (b.charge == nil and -1 or b.charge) then return false end
    if b.enchantmentCharge ~= nil and (a.enchantmentCharge == nil and -1 or a.enchantmentCharge) ~= (b.enchantmentCharge == nil and -1 or b.enchantmentCharge) then return false end
    if b.soul ~= nil and tostring(a.soul or "") ~= tostring(b.soul or "") then return false end
    return true
end

local function sameRef(a, b)
    return lower(a and a.refId) ~= "" and lower(a and a.refId) == lower(b and b.refId)
end

local function player(pid)
    local p = Players and Players[pid]
    return p and p.data and p:IsLoggedIn() and p or nil
end

local function message(pid, text)
    if tes3mp and tes3mp.SendMessage then tes3mp.SendMessage(pid, "[InventoryGuard] " .. text .. "\n", false) end
end

local function log(level, text)
    if tes3mp and tes3mp.LogMessage then
        tes3mp.LogMessage(level or (enumerations and enumerations.log and enumerations.log.WARN) or 2,
            "[InventoryGuard] " .. tostring(text))
    end
end

local function audit(kind, pid, refId, requested, accepted)
    local entry = {
        time = now(), kind = kind, pid = tonumber(pid), refId = tostring(refId or ""),
        requested = tonumber(requested) or 0, accepted = tonumber(accepted) or 0,
    }
    if jsonInterface and jsonInterface.load and jsonInterface.save then
        local ok, list = pcall(jsonInterface.load, M.Config.auditFile)
        list = ok and type(list) == "table" and list or {}
        list[#list + 1] = entry
        while #list > M.Config.maxAuditEntries do table.remove(list, 1) end
        pcall(jsonInterface.save, M.Config.auditFile, list)
    end
end

local function violation(pid, reason, severe)
    violations[pid] = (violations[pid] or 0) + (severe and 2 or 1)
    audit("reject", pid, reason, 0, 0)
    log(enumerations and enumerations.log and enumerations.log.WARN,
        "pid=" .. tostring(pid) .. " " .. tostring(reason) .. " strike=" .. tostring(violations[pid]))
    if violations[pid] >= M.Config.maxViolationsBeforeKick then
        message(pid, "Обнаружены повторные недопустимые изменения инвентаря. Подключение отклонено.")
        local p = Players and Players[pid]
        if p and p.Kick then p:Kick() elseif tes3mp and tes3mp.Kick then tes3mp.Kick(pid) end
    else
        message(pid, "Изменение инвентаря отклонено и исправлено сервером.")
    end
end

local function deny()
    return customEventHooks.makeEventStatus(false, false)
end

local function inventoryRecordType(storeType)
    local t = lower(storeType)
    return t == "weapon" or t == "armor" or t == "clothing" or t == "book"
        or t == "ingredient" or t == "miscellaneous" or t == "misc"
        or t == "apparatus" or t == "potion" or t == "probe" or t == "lockpick"
        or t == "repair" or t == "alchemy" or t == "leveleditem"
end

local function findRecord(refId)
    local stores = RecordStores or {}
    local sawStore = false
    for storeType, store in pairs(stores) do
        if store and store.data then
            sawStore = true
            local permanent = store.data.permanentRecords or {}
            local generated = store.data.generatedRecords or {}
            if (permanent[refId] or generated[refId]) and inventoryRecordType(storeType) then return true end
        end
    end
    -- A stripped unit test or a very early startup can have no record stores.
    -- Do not destroy a valid save merely because the records are not loaded yet.
    return not sawStore and type(refId) == "string" and #refId > 0 and #refId <= 128
end

local function known(refId)
    return type(refId) == "string" and #refId > 0 and #refId <= 128 and not refId:find("[%z/\\]")
        and findRecord(refId)
end

local function inventoryCount(p, wanted)
    local total = 0
    for _, item in pairs((p.data and p.data.inventory) or {}) do
        if type(item) == "table" and sameRef(item, wanted) and sameMeta(item, wanted) then
            local count = validInteger(item.count, 0, maxExactInteger()) or 0
            total = safeAdd(total, count) or maxExactInteger()
        end
    end
    return total
end

local function totalInventory(p)
    local total = 0
    for _, item in pairs((p.data and p.data.inventory) or {}) do
        if type(item) == "table" then
            local count = validInteger(item.count, 0, maxExactInteger()) or 0
            total = safeAdd(total, count) or maxExactInteger()
        end
    end
    return total
end

local function cleanInventory(inv)
    if tableHelper and tableHelper.cleanNils then
        tableHelper.cleanNils(inv)
        return
    end
    for index, item in pairs(inv or {}) do if item == nil then inv[index] = nil end end
end

local function removeItems(p, requested)
    local removed = {}
    local inv = p.data.inventory or {}
    -- Preflight the complete transaction before mutating any entry. This
    -- prevents a stale/concurrent packet from causing a partial debit.
    for _, wanted in ipairs(requested) do
        if inventoryCount(p, wanted) < wanted.count then return false, {} end
    end
    for _, wanted in ipairs(requested) do
        local need = wanted.count
        for index, item in pairs(inv) do
            if need <= 0 then break end
            if type(item) == "table" and sameRef(item, wanted) and sameMeta(item, wanted) then
                local have = validInteger(item.count, 0, maxExactInteger()) or 0
                local take = math.min(need, have)
                if take > 0 then
                    removed[#removed + 1] = copyItem(item, take)
                    item.count = have - take
                    if item.count <= 0 then inv[index] = nil end
                    need = need - take
                end
            end
        end
        if need > 0 then return false, removed end
    end
    cleanInventory(inv)
    p.data.inventory = inv
    return true, removed
end

local function addItems(p, items)
    p.data.inventory = p.data.inventory or {}
    for _, item in ipairs(items or {}) do
        local merged = false
        for _, current in pairs(p.data.inventory) do
            if type(current) == "table" and sameRef(current, item) and sameMeta(current, item) then
                current.count = safeAdd(validInteger(current.count, 0, maxExactInteger()) or 0, item.count)
                if not current.count then return false end
                merged = true
                break
            end
        end
        if not merged then p.data.inventory[#p.data.inventory + 1] = copyItem(item, item.count) end
    end
    return true
end

local function applyDelta(p, items, action)
    if items and #items > 0 and p.LoadItemChanges then p:LoadItemChanges(items, action) end
    if p.QuicksaveToDrive then p:QuicksaveToDrive() end
end

local function reload(p, force)
    local drop = rawget(_G, "BTWDropConfirm")
    if p and p.pid and type(drop) == "table" and type(drop.Resync) == "function" then
        return drop.Resync(p.pid, force)
    end
    if p and p.LoadInventory then p:LoadInventory(); return true end
    return false
end

local function packetItems(packet)
    local result = {}
    if type(packet) ~= "table" or type(packet.inventory) ~= "table" then return nil end
    for _, item in pairs(packet.inventory) do
        if type(item) ~= "table" then return nil end
        normalizeMeta(item)
        local count = validInteger(item.count, 1, maxExactInteger())
        if not count or not known(item.refId) then return nil end
        result[#result + 1] = {source = item, item = item, count = count}
        if #result > M.Config.maxPacketItems then return nil end
    end
    return result
end

local function snapshotMap(items)
    local result = {}
    for _, item in pairs(items or {}) do
        if type(item) == "table" then
            local key = lower(item.refId) .. "|" .. tostring(item.charge == nil and -1 or item.charge)
                .. "|" .. tostring(item.enchantmentCharge == nil and -1 or item.enchantmentCharge)
                .. "|" .. tostring(item.soul or "")
            result[key] = safeAdd(result[key] or 0,
                validInteger(item.count, 0, maxExactInteger()) or 0) or maxExactInteger()
        end
    end
    return result
end

local function mapsEqual(a, b)
    for key, value in pairs(a) do if (b[key] or 0) ~= value then return false end end
    for key, value in pairs(b) do if (a[key] or 0) ~= value then return false end end
    return true
end

local function expireCredits(pid)
    local list = pickupCredits[pid] or {}
    local current = now()
    for index = #list, 1, -1 do if list[index].expires < current or list[index].count <= 0 then table.remove(list, index) end end
    pickupCredits[pid] = list
end

local function metaMatchesCredit(credit, item)
    return sameRef(credit.item, item) and sameMeta(credit.item, item)
end

local function creditAvailable(pid, item)
    expireCredits(pid)
    local total = 0
    for _, credit in ipairs(pickupCredits[pid] or {}) do
        if metaMatchesCredit(credit, item) then
            total = safeAdd(total, credit.count) or maxExactInteger()
        end
    end
    return total
end

local function consumeCredits(pid, items)
    expireCredits(pid)
    local needed = {}
    for _, row in ipairs(items) do
        local key = lower(row.item.refId) .. "|" .. tostring(row.item.charge == nil and -1 or row.item.charge)
            .. "|" .. tostring(row.item.enchantmentCharge == nil and -1 or row.item.enchantmentCharge)
            .. "|" .. tostring(row.item.soul or "")
        needed[key] = safeAdd(needed[key] or 0, row.count)
        if not needed[key] then return false end
        if creditAvailable(pid, row.item) < needed[key] then return false end
    end
    for _, row in ipairs(items) do
        local need = row.count
        for _, credit in ipairs(pickupCredits[pid] or {}) do
            if need > 0 and metaMatchesCredit(credit, row.item) then
                local take = math.min(need, credit.count)
                credit.count = credit.count - take
                need = need - take
            end
        end
    end
    expireCredits(pid)
    return true
end

local function grantCredit(pid, item, source)
    local count = validInteger(item and item.count or 1, 1, maxExactInteger())
    if not count or not known(item.refId) then return false end
    pickupCredits[pid] = pickupCredits[pid] or {}
    pickupCredits[pid][#pickupCredits[pid] + 1] = {
        item = copyItem(item, count), count = count, source = source, expires = now() + M.Config.pickupCreditSeconds,
    }
    return true
end

local function normalize(pid)
    local p = player(pid)
    if not p then return false end
    p.data.inventory = p.data.inventory or {}
    local changed, total = false, 0
    local indices = {}
    for index in pairs(p.data.inventory) do indices[#indices + 1] = index end
    table.sort(indices, function(a, b)
        if type(a) == "number" and type(b) == "number" then return a < b end
        return tostring(a) < tostring(b)
    end)
    for _, index in ipairs(indices) do
        local item = p.data.inventory[index]
        if type(item) ~= "table" or not known(item.refId) then
            p.data.inventory[index] = nil
            changed = true
        else
            local count = validInteger(item.count, 1, maxExactInteger())
            if not count then
                p.data.inventory[index] = nil
                changed = true
            end
            if p.data.inventory[index] ~= nil then
                item.count = count
                total = safeAdd(total, item.count) or maxExactInteger()
            end
        end
    end
    cleanInventory(p.data.inventory)
    if changed then
        if p.QuicksaveToDrive then p:QuicksaveToDrive() end
        reload(p)
        audit("normalize", pid, "inventory", total, total)
    end
    return changed
end

local function validateInventory(status, pid, packet)
    if not status.validDefaultHandler then return status end
    local p = player(pid)
    local rows = packetItems(packet)
    local action = packet and packet.action
    if not p or not rows or (#rows == 0 and action ~= ACTION_SET()) then
        violation(pid, "malformed PlayerInventory packet", true)
        if p then reload(p) end
        return deny()
    end
    if action == ACTION_SET() then
        if not mapsEqual(snapshotMap(packet.inventory), snapshotMap(p.data.inventory)) then
            violation(pid, "forged absolute inventory snapshot", true)
            reload(p)
            return deny()
        end
        return status
    elseif action == ACTION_REMOVE() then
        local virtual, corrected = {}, false
        for _, row in ipairs(rows) do
            local key = lower(row.item.refId) .. "|" .. tostring(row.item.charge == nil and -1 or row.item.charge)
                .. "|" .. tostring(row.item.enchantmentCharge == nil and -1 or row.item.enchantmentCharge)
                .. "|" .. tostring(row.item.soul or "")
            local available = virtual[key]
            if available == nil then available = inventoryCount(p, row.item) end
            local accepted = math.min(row.count, available)
            if accepted <= 0 then
                violation(pid, "remove exceeds authoritative inventory", true)
                reload(p)
                return deny()
            end
            virtual[key] = available - accepted
            if accepted ~= row.count then
                row.item.count = accepted
                corrected = true
                audit("clamp_remove", pid, row.item.refId, row.count, accepted)
            end
        end
        if corrected then pendingCorrections[pid] = true end
        return status
    elseif action == ACTION_ADD() then
        local virtual, corrected = {}, false
        for _, row in ipairs(rows) do
            local key = lower(row.item.refId) .. "|" .. tostring(row.item.charge == nil and -1 or row.item.charge)
                .. "|" .. tostring(row.item.enchantmentCharge == nil and -1 or row.item.enchantmentCharge)
                .. "|" .. tostring(row.item.soul or "")
            local available = virtual[key]
            if available == nil then available = creditAvailable(pid, row.item) end
            local accepted = math.min(row.count, available)
            if accepted <= 0 then
                violation(pid, "ADD exceeds server-authorized pickup credit", true)
                reload(p)
                return deny()
            end
            virtual[key] = available - accepted
            if accepted ~= row.count then
                audit("clamp_add", pid, row.item.refId, row.count, accepted)
                row.item.count = accepted
                row.count = accepted
                corrected = true
            end
        end
        if not consumeCredits(pid, rows) then
            violation(pid, "ADD has no server-authorized pickup credit", true)
            reload(p)
            return deny()
        end
        if corrected then pendingCorrections[pid] = true end
        return status
    end

    violation(pid, "unknown inventory action", true)
    reload(p)
    return deny()
end

local function validatePlace(status, pid, cellDescription, objects)
    if not status.validDefaultHandler then return status end
    local p = player(pid)
    if not p or type(objects) ~= "table" then return deny() end
    local keys = {}
    for key, object in pairs(objects) do
        if type(object) ~= "table" or not known(object.refId) then
            violation(pid, "ObjectPlace contains unknown item", true)
            reload(p)
            return deny()
        end
        normalizeMeta(object)
        local requested = validInteger(object.count, 1, maxExactInteger())
        if not requested then
            violation(pid, "ObjectPlace contains invalid count", true)
            reload(p)
            return deny()
        end
        keys[#keys + 1] = key
    end
    table.sort(keys, function(a, b) return tostring(a) < tostring(b) end)

    local virtual, requests, corrected = {}, {}, false
    for _, key in ipairs(keys) do
        local object = objects[key]
        local signature = lower(object.refId) .. "|" .. tostring(object.charge == nil and -1 or object.charge)
            .. "|" .. tostring(object.enchantmentCharge == nil and -1 or object.enchantmentCharge)
            .. "|" .. tostring(object.soul or "")
        local available = virtual[signature]
        if available == nil then available = inventoryCount(p, object) end
        local accepted = math.min(object.count, available)
        if accepted <= 0 then
            violation(pid, "ObjectPlace exceeds authoritative inventory", true)
            reload(p)
            return deny()
        end
        virtual[signature] = available - accepted
        if accepted ~= object.count then
            audit("clamp_place", pid, object.refId, object.count, accepted)
            object.count = accepted
            corrected = true
        end
        requests[#requests + 1] = copyItem(object, accepted)
    end

    local ok, removed = removeItems(p, requests)
    if not ok then
        violation(pid, "ObjectPlace reservation raced authoritative inventory", true)
        reload(p)
        return deny()
    end
    pendingPlaces[pid] = {removed = removed, corrected = corrected, cell = cellDescription}
    applyDelta(p, removed, ACTION_REMOVE())
    if corrected then pendingCorrections[pid] = true end
    return status
end

local function finishPlace(status, pid)
    local transaction = pendingPlaces[pid]
    pendingPlaces[pid] = nil
    if transaction and not status.validDefaultHandler then
        local p = player(pid)
        if p then
            addItems(p, transaction.removed)
            applyDelta(p, transaction.removed, ACTION_ADD())
            reload(p)
        end
    end
    return status
end

local function onObjectActivate(status, pid, cellDescription, objects)
    if not status.validDefaultHandler then return status end
    for uniqueIndex, object in pairs(objects or {}) do
        if type(object) == "table" and object.hasContainer ~= true and object.isPlayer ~= true
            and known(object.refId) then
            normalizeMeta(object)
            grantCredit(pid, object, tostring(cellDescription) .. ":" .. tostring(uniqueIndex))
        end
    end
    return status
end

local function onInventoryAfter(status, pid)
    if pendingCorrections[pid] then
        pendingCorrections[pid] = nil
        local p = player(pid)
        if p then reload(p) end
    end
    return status
end

local function onDisconnect(_, pid)
    pendingPlaces[pid] = nil
    pendingCorrections[pid] = nil
    pickupCredits[pid] = nil
    violations[pid] = nil
end

-- RC56: the former whole-inventory policy is retained below only as testable
-- legacy helpers. It is NOT registered on live events: ordinary quest/trade/
-- scripted ADDs have no pickup credit and must never cause a kick or ban.
M.Config.mode = "drop-only"
M.config = M.Config
M.installed = true
M.__btwIntegratedGuard = true
M.Resync = function(pid, force)
    local p = player(pid)
    if not p then return false end
    return reload(p, force)
end
M.Normalize = function() return true end
M.GetCount = function(pid, refId)
    local p = player(pid)
    return p and inventoryCount(p, {refId = refId}) or 0
end
M.AuthorizeServerAdd = function() return true end -- Compatibility; no credit requirement.
M._test = {validateInventory = validateInventory, validatePlace = validatePlace, onObjectActivate = onObjectActivate}

return M
