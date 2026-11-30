-- RC92: this module emits no runtime diagnostics.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
-- Oblivion authoritative drops / TES3MP 0.8.1 / JSON CoreScripts.
-- Client counts are intent only. No timer, polling, or pre-confirmation debit.
-- Client DLL intercepts a local drop before it mutates the inventory, receives
-- the server SET. Confirm remains hidden until applied-count + server ready;
-- ACK grants no inventory and every confirmed debit is re-counted on the server.
-- Recovery uses one durable debit receipt inside the same player JSON as the
-- inventory and one reserved object index; it never creates a second object.

local questPolicy78=require("custom.btwQuestDropPolicy78")
local previous = rawget(_G, "BTWDropConfirm")
if type(previous) == "table" and previous.version == 0x00020500 then return previous end

local M = { version = 0x00020500, pending = {}, sessions = {}, lastResync = {}, questBusy90 = {}, resyncBusy90 = {} }
M.config = { strictConditionMetadata = type(config and config.btwDropAuthority) == "table"
    and config.btwDropAuthority.strictConditionMetadata == true or false }
BTWDropConfirm = M
local MAX_INT, MAX_TEXT, MAX_MESSAGE = 2147483647, 128, 512
local JOURNAL, RECEIPTS = "btwOblivionDrop", "btwOblivionDropReceipts"
local nextGui, nextEpoch = 1790000000, 0

local alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_"
local decode64 = {}
for index = 1, #alphabet do decode64[alphabet:sub(index, index)] = index - 1 end

local function finite(value)
    return type(value) == "number" and value == value and value ~= math.huge and value ~= -math.huge
end
local function integer(value, minimum, maximum)
    return finite(value) and value == math.floor(value) and value >= minimum and value <= maximum
end
local function parseInteger(value, minimum, maximum)
    if type(value) ~= "string" or not value:match("^%-?%d+$") or #value > 11 then return nil end
    local number = tonumber(value)
    if integer(number, minimum, maximum) then return number end
end
local function validId(value, allowEmpty)
    return type(value) == "string" and #value <= MAX_TEXT and (allowEmpty or value ~= "")
        and not value:find("[%z\1-\31\127]")
end
local function shallow(value)
    local result = {}
    for key, item in pairs(value or {}) do result[key] = item end
    return result
end
local function itemCopy(item, count)
    return { refId = item.refId, count = count or item.count,
        charge = item.charge == nil and -1 or item.charge,
        enchantmentCharge = item.enchantmentCharge == nil and -1 or item.enchantmentCharge,
        soul = item.soul or "" }
end
local function decodeBase64(value, emptyAllowed)
    if value == "-" then return emptyAllowed and "" or nil end
    if type(value) ~= "string" or #value < 2 or #value > 171 or #value % 4 == 1 then return nil end
    local output, bits, available = {}, 0, 0
    for index = 1, #value do
        local digit = decode64[value:sub(index, index)]
        if digit == nil then return nil end
        bits, available = bits * 64 + digit, available + 6
        if available >= 8 then
            available = available - 8
            local divisor = 2 ^ available
            output[#output + 1] = string.char(math.floor(bits / divisor))
            bits = bits % divisor
        end
    end
    if bits ~= 0 then return nil end -- Reject noncanonical trailing padding bits.
    local decoded = table.concat(output)
    if validId(decoded, emptyAllowed) then return decoded end
end
local function decodeFloat(value)
    if type(value) ~= "string" or #value ~= 8 or value:find("[^0-9a-fA-F]") then return nil end
    local bits = tonumber(value, 16)
    local sign = bits >= 2147483648 and -1 or 1
    local exponent = math.floor(bits / 8388608) % 256
    local fraction = bits % 8388608
    if exponent == 255 then return nil end
    if exponent == 0 then return sign * fraction * 2 ^ -149 end
    return sign * (1 + fraction / 8388608) * 2 ^ (exponent - 127)
end
local function roundEven(value)
    local floor = math.floor(value)
    local fraction = value - floor
    if fraction > 0.5 or (fraction == 0.5 and floor % 2 ~= 0) then return floor + 1 end
    return floor
end
local function float32(value)
    -- Lua 5.1 portable round-to-nearest-even, matching the network float32.
    -- Exact rounded equality is shared with the DLL's applied-SET barrier;
    -- tolerances must not merge two different enchanted inventory variants.
    if value == 0 then return 0 end
    local sign = value < 0 and -1 or 1
    local magnitude = math.abs(value)
    if magnitude < 2 ^ -126 then return sign * roundEven(magnitude * 2 ^ 149) * 2 ^ -149 end
    local fraction, exponent = math.frexp(magnitude)
    local mantissa = roundEven((fraction * 2 - 1) * 8388608)
    exponent = exponent - 1
    if mantissa == 8388608 then mantissa, exponent = 0, exponent + 1 end
    if exponent > 127 then return nil end
    return sign * (1 + mantissa / 8388608) * 2 ^ exponent
end
local function sameVariant(left, right)
    local a, b = itemCopy(left), itemCopy(right)
    return a.refId:lower() == b.refId:lower() and a.charge == b.charge
        and a.soul:lower() == b.soul:lower()
        and float32(a.enchantmentCharge) == float32(b.enchantmentCharge)
end
local function serverItemValid(item)
    return type(item) == "table" and validId(item.refId, false)
        and integer(item.count, 1, MAX_INT)
        and integer(item.charge == nil and -1 or item.charge, -1, MAX_INT)
        and finite(item.enchantmentCharge == nil and -1 or item.enchantmentCharge)
        and (item.enchantmentCharge == nil or (item.enchantmentCharge >= -1 and item.enchantmentCharge <= 3.4028234663852886e38))
        and validId(item.soul or "", true)
end
local function equipmentSize()
    local size = tes3mp.GetEquipmentSize and tes3mp.GetEquipmentSize() or 19
    return integer(size, 1, 128) and size or 19
end
local function equipmentKey(item)
    return tostring(item.charge == nil and -1 or item.charge) .. "\31" ..
        string.format("%.9g", float32(item.enchantmentCharge == nil and -1 or item.enchantmentCharge))
end
local function equipmentShape(item)
    return type(item) == "table" and validId(item.refId, false) and integer(item.count, 1, MAX_INT)
        and integer(item.charge == nil and -1 or item.charge, -1, MAX_INT)
        and finite(item.enchantmentCharge == nil and -1 or item.enchantmentCharge)
        and (item.enchantmentCharge == nil or (item.enchantmentCharge >= -1 and item.enchantmentCharge <= 3.4028234663852886e38))
end
local function equipmentIndex(inventory, equipment)
    local wanted, index = {}, {}
    for _, item in pairs(equipment or {}) do
        if equipmentShape(item) then wanted[item.refId:lower()] = true end
    end
    for _, item in pairs(inventory or {}) do
        if type(item) == "table" and type(item.refId) == "string" and wanted[item.refId:lower()]
            and serverItemValid(item) and (item.soul or "") == "" then
            local refId, key = item.refId:lower(), equipmentKey(item)
            local bucket = index[refId]
            if not bucket then bucket = { variants = {}, byKey = {}, originalVariants = {}, originalByKey = {} }; index[refId] = bucket end
            local variant = bucket.byKey[key]
            if not variant then
                variant = { item = itemCopy(item), template = item, available = 0, originalAvailable = 0,
                    originalTaken = 0, incoming = 0 }
                bucket.byKey[key], bucket.variants[#bucket.variants + 1] = variant, variant
                bucket.originalByKey[key], bucket.originalVariants[#bucket.originalVariants + 1] = variant, variant
            end
            variant.available = variant.available + item.count
            variant.originalAvailable = variant.originalAvailable + item.count
        end
    end
    return index
end
local function stageEquipmentConditions(index, oldEquipment, requested)
    if M.config.strictConditionMetadata then return false end
    local changed = false
    for slot = 0, equipmentSize() - 1 do
        local before, after = oldEquipment and oldEquipment[slot], requested[slot]
        if equipmentShape(before) and equipmentShape(after) and before.refId:lower() == after.refId:lower() then
            local bucket = index[before.refId:lower()]
            local source = bucket and bucket.originalByKey[equipmentKey(before)]
            if not source and bucket and #bucket.originalVariants == 1 then source = bucket.originalVariants[1] end
            local charge = after.charge == nil and -1 or after.charge
            local enchantment = float32(after.enchantmentCharge == nil and -1 or after.enchantmentCharge)
            if source and (source.item.charge ~= charge or float32(source.item.enchantmentCharge) ~= enchantment) then
                -- The request can identify fewer units (e.g. vanilla unstack
                -- on wear), but cannot create or move more than the previously
                -- server-equipped quantity and the existing source remainder.
                local units = math.min(before.count, after.count, source.originalAvailable - source.originalTaken)
                if units > 0 then
                    local targetItem = itemCopy(source.item)
                    targetItem.charge, targetItem.enchantmentCharge = charge, enchantment
                    local key = equipmentKey(targetItem)
                    local target = bucket.byKey[key]
                    if not target then
                        target = { item = targetItem, template = source.template, available = 0,
                            originalAvailable = 0, originalTaken = 0, incoming = 0 }
                        bucket.byKey[key], bucket.variants[#bucket.variants + 1] = target, target
                    end
                    source.originalTaken, source.available = source.originalTaken + units, source.available - units
                    target.incoming, target.available = target.incoming + units, target.available + units
                    changed = true
                end
            end
        end
    end
    return changed
end
local function rebuildConditionInventory(inventory, index)
    local result = {}
    for _, bucket in pairs(index) do
        for _, variant in ipairs(bucket.variants) do variant.takeRemaining, variant.incomingInstalled = variant.originalTaken, false end
    end
    for _, item in pairs(inventory) do
        local bucket = type(item) == "table" and type(item.refId) == "string" and index[item.refId:lower()]
        local variant = bucket and (item.soul or "") == "" and serverItemValid(item) and bucket.byKey[equipmentKey(item)]
        if variant then
            local take = math.min(item.count, variant.takeRemaining)
            variant.takeRemaining = variant.takeRemaining - take
            local remaining = item.count - take
            if remaining > 0 then
                local added = not variant.incomingInstalled and math.min(variant.incoming, MAX_INT - remaining) or 0
                local copy = (take > 0 or added > 0) and shallow(item) or item
                if take > 0 or added > 0 then copy.count = remaining + added end
                variant.incoming = variant.incoming - added
                variant.incomingInstalled = variant.incoming == 0
                result[#result + 1] = copy
            end
        else result[#result + 1] = item end
    end
    for _, bucket in pairs(index) do
        for _, variant in ipairs(bucket.variants) do
            if variant.incoming > 0 and not variant.incomingInstalled then
                while variant.incoming > 0 do
                    local item = shallow(variant.template)
                    item.count, item.charge, item.enchantmentCharge = math.min(variant.incoming, MAX_INT),
                        variant.item.charge, variant.item.enchantmentCharge
                    variant.incoming = variant.incoming - item.count
                    -- refId and soul remain the server-owned source identity.
                    result[#result + 1] = item
                end
            end
        end
    end
    return result
end
local function identityKey(item)
    return item.refId:lower() .. "\31" .. (item.soul or ""):lower()
end
local function stageSnapshotConditions(inventory, incoming)
    if M.config.strictConditionMetadata or type(incoming) ~= "table" then return nil end
    local identities, requests, rows = {}, {}, 0
    for _, item in pairs(inventory or {}) do
        if not serverItemValid(item) then return nil end
        local key = identityKey(item)
        local group = identities[key]
        if not group then group = { total = 0, template = item, variants = {} }; identities[key] = group end
        group.total = group.total + item.count
        if group.total > MAX_INT then return nil end
        local variant = equipmentKey(item)
        group.variants[variant] = (group.variants[variant] or 0) + item.count
    end
    for _, item in pairs(incoming) do
        rows = rows + 1
        if rows > 128 or not serverItemValid(item) then return nil end
        local key = identityKey(item)
        if not identities[key] then return nil end -- Never introduce refIds or souls.
        local group = requests[key]
        if not group then group = { total = 0, variants = {} }; requests[key] = group end
        group.total = group.total + item.count
        if group.total > identities[key].total then return nil end
        local variantKey = equipmentKey(item)
        local variant = group.variants[variantKey]
        if not variant then variant = { count = 0, charge = item.charge == nil and -1 or item.charge,
            enchantmentCharge = float32(item.enchantmentCharge == nil and -1 or item.enchantmentCharge) }
            group.variants[variantKey] = variant end
        variant.count = variant.count + item.count
    end
    local changed, omitted = {}, false
    for key, identity in pairs(identities) do
        local requested = requests[key]
        if not requested then omitted = true
        else
            -- Client quantities are distribution hints only after equality to
            -- the existing server-owned identity total has been established.
            -- A shorter/larger snapshot never removes/adds server inventory.
            if requested.total ~= identity.total then return nil end
            for variantKey, amount in pairs(identity.variants) do
                if not requested.variants[variantKey] or requested.variants[variantKey].count ~= amount then changed[key] = true end
            end
            for variantKey in pairs(requested.variants) do if not identity.variants[variantKey] then changed[key] = true end end
        end
    end
    if next(changed) == nil then return { inventory = inventory, changed = false, omitted = omitted } end
    local result, emitted = {}, {}
    for _, item in pairs(inventory) do
        local key = identityKey(item)
        if not changed[key] then result[#result + 1] = item
        elseif not emitted[key] then
            emitted[key] = true
            local remaining = identities[key].total
            for _, condition in pairs(requests[key].variants) do
                local copy = shallow(identities[key].template)
                copy.count = math.min(remaining, condition.count)
                copy.charge, copy.enchantmentCharge = condition.charge, condition.enchantmentCharge
                remaining = remaining - copy.count
                result[#result + 1] = copy
            end
            if remaining ~= 0 then return nil end
        end
    end
    return { inventory = result, changed = true, omitted = omitted }
end
local function selectEquipmentVariant(index, wanted)
    local bucket = index[wanted.refId:lower()]
    if not bucket then return nil end
    local variant = bucket.byKey[equipmentKey(wanted)]
    if variant then return variant.available > 0 and variant or nil end
    if #bucket.variants == 1 then
        variant = bucket.variants[1]
        return variant.available > 0 and variant or nil
    end
end
local function sanitizeEquipment(inventory, equipment, removedVariant, index)
    index = index or equipmentIndex(inventory, equipment)
    local matchingRemaining = 0
    if removedVariant and (removedVariant.soul or "") == "" then
        local bucket = index[removedVariant.refId:lower()]
        local variant = bucket and bucket.byKey[equipmentKey(removedVariant)]
        matchingRemaining = variant and variant.available or 0
    end
    local result = {}
    for slot = 0, equipmentSize() - 1 do
        local item = equipment and equipment[slot]
        if equipmentShape(item) then
            local removed = removedVariant and matchingRemaining == 0 and sameVariant(item, removedVariant)
            local variant = not removed and selectEquipmentVariant(index, item)
            if variant then
                local copy = itemCopy(variant.item, math.min(item.count, variant.available))
                copy.soul = nil -- PlayerEquipment has no soul field.
                variant.available, result[slot] = variant.available - copy.count, copy
            end
        end
    end
    return result
end
M.SanitizeEquipment = sanitizeEquipment

local function loggedPlayer(pid)
    if not integer(pid, 0, 65535) then return nil end
    local player = Players and Players[pid]
    if player and type(player.IsLoggedIn) == "function" and type(player.data) == "table" then
        local ok, logged = pcall(player.IsLoggedIn, player)
        if ok and logged then return player end
    end
end
local function log(message)
    if tes3mp.LogMessage then tes3mp.LogMessage(enumerations.log.WARN or 2, "[OblivionDrop] " .. message) end
end
local function message(pid, text)
    if tes3mp.SendMessage then tes3mp.SendMessage(pid, text .. "\n", false) end
end
local function blocked()
    local status = customEventHooks.makeEventStatus(false, false)
    -- RC2 customEventHooks preserves this marker and suppresses *all* custom
    -- handlers. Ordinary false/false alone is not a handler short circuit.
    status.btwSecurityBlocked = true
    return status
end
local function isBlocked(status)
    return status and (status.btwRateLimited or status.btwSecurityBlocked)
end
local function session(pid)
    local player = loggedPlayer(pid)
    if not player then return nil end
    local state = M.sessions[pid]
    if not state or state.player ~= player or state.account ~= player.accountName then
        nextEpoch = nextEpoch + 1
        state = { player = player, account = player.accountName, epoch = nextEpoch, lastSeq = 0 }
        M.sessions[pid], M.pending[pid] = state, nil
    end
    return state
end
local function allocateGui()
    if nextGui >= MAX_INT then return nil end
    nextGui = nextGui + 1
    return nextGui
end
local function globals(pid, sequence, nonce, count, done, ready, quantity, retry, epoch, destroy)
    if type(tes3mp.ClearClientGlobals) ~= "function" or type(tes3mp.AddClientGlobalInteger) ~= "function"
        or type(tes3mp.SendClientScriptGlobal) ~= "function" then return false end
    tes3mp.ClearClientGlobals()
    local LONG = enumerations.variableType and enumerations.variableType.LONG or 1
    tes3mp.AddClientGlobalInteger("btw_ob_dropseq", sequence or 0, LONG)
    tes3mp.AddClientGlobalInteger("btw_ob_dropnonce", nonce or 0, LONG)
    tes3mp.AddClientGlobalInteger("btw_ob_dropcount", count or 0, LONG)
    tes3mp.AddClientGlobalInteger("btw_ob_dropdone", done or 0, LONG)
    tes3mp.AddClientGlobalInteger("btw_ob_dropready", ready or 0, LONG)
    tes3mp.AddClientGlobalInteger("btw_ob_dropkind", destroy and 1 or 0, LONG)
    tes3mp.AddClientGlobalInteger("btw_ob_dropqty", quantity or 0, LONG)
    tes3mp.AddClientGlobalInteger("btw_ob_droperror", retry or 0, LONG)
    tes3mp.AddClientGlobalInteger("btw_ob_dropepoch", epoch or (M.sessions[pid] and M.sessions[pid].epoch) or 0, LONG)
    tes3mp.SendClientScriptGlobal(pid, false, false)
    return true
end
local function resyncRaw90(pid, force, selector)
    local player = loggedPlayer(pid)
    if not player or not player.LoadInventory then return false end
    local now = tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart() or 0
    if not force and M.lastResync[pid] ~= nil and now >= M.lastResync[pid]
        and now - M.lastResync[pid] < 1500 then return false end
    M.lastResync[pid] = now
    selector = selector or (M.pending[pid] and M.pending[pid].item)
    if selector and type(selector.refId) == "string" and tes3mp.AddItemChange then
        -- 0.8.1 REMOVE operates by refId, ignoring charge/soul. Remove only
        -- this identity locally, then restore ALL server-owned variants of
        -- that identity. Other refIds and their counts are never sent/touched.
        tes3mp.ClearInventoryChanges(pid)
        tes3mp.SetInventoryChangesAction(pid, enumerations.inventory.REMOVE)
        tes3mp.AddItemChange(pid, selector.refId, MAX_INT, -1, -1, "")
        tes3mp.SendInventoryChanges(pid)
        tes3mp.ClearInventoryChanges(pid)
        tes3mp.SetInventoryChangesAction(pid, enumerations.inventory.ADD)
        local rows = 0
        for _, item in pairs(player.data.inventory) do
            if type(item) == "table" and type(item.refId) == "string" and item.refId:lower() == selector.refId:lower() then
                tes3mp.AddItemChange(pid, item.refId, item.count, item.charge == nil and -1 or item.charge,
                    item.enchantmentCharge == nil and -1 or item.enchantmentCharge, item.soul or "")
                rows = rows + 1
            end
        end
        if rows > 0 then tes3mp.SendInventoryChanges(pid) end
        player.data.equipment = sanitizeEquipment(player.data.inventory, player.data.equipment)
        if player.LoadEquipment then player:LoadEquipment() end
        return true
    end
    -- Stock LocalPlayer::setInventory clears the whole store and does not
    -- restore equipment. Restore only server-owned refs after every SET;
    -- LoadEquipment must never recreate an item missing from this inventory.
    player.data.equipment = sanitizeEquipment(player.data.inventory, player.data.equipment)
    player:LoadInventory()
    if player.LoadEquipment then player:LoadEquipment() end
    return true
end
-- A server correction may synchronously reenter custom inventory/equipment
-- callbacks. The latch precedes every send and always clears, including errors.
local function resync(pid, force, selector)
    if not loggedPlayer(pid) or M.resyncBusy90[pid] or M.questBusy90[pid] then return false end
    M.resyncBusy90[pid] = true
    local ok, result = pcall(resyncRaw90, pid, force, selector)
    M.resyncBusy90[pid] = nil
    if not ok then log("inventory correction failed: " .. tostring(result)); return false end
    return result
end
M.Resync = resync
-- The debit is final even if a post-commit packet fails. Retry just this
-- identity on a status request or before the next quest grant.
function M.RetryQuestCorrection(pid, refId)
    local state = M.sessions[pid]
    local correction = state and state.questCorrection
    if not correction or (refId and correction.item.refId:lower() ~= refId:lower()) then return true end
    if not resync(pid, true, correction.item) then return false end
    state.questCorrection = nil
    return true
end
local lastOffhandCorrection = setmetatable({}, {__mode="k"})
local function rejectOffhand(pid,player,why,committed)
    local now = tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart() or os.time()*1000
    local last = lastOffhandCorrection[player]
    if not committed and last and now>=last and now-last<250 then return blocked() end
    lastOffhandCorrection[player] = now
    M.resyncBusy90[pid] = true
    local ok,err = pcall(player.LoadEquipment,player)
    M.resyncBusy90[pid] = nil
    if not ok then log("equipment correction failed: " .. tostring(err)) end
    message(pid,why)
    return blocked()
end
local function terminal(pid, sequence, text)
    M.pending[pid] = nil
    globals(pid, 0, 0, 0, sequence or 0)
    if text then message(pid, text) end
end
local function scan(player, selector)
    if type(player.data.inventory) ~= "table" then return nil, "Инвентарь сервера недоступен." end
    local chosen, total, slots = nil, 0, {}
    for index, item in pairs(player.data.inventory) do
        if type(item) == "table" and validId(item.refId, false) and item.refId:lower() == selector.refId:lower() then
            if not serverItemValid(item) then return nil, "Некорректная запись предмета на сервере." end
            if sameVariant(item, selector) then
                if chosen and not sameVariant(item, chosen) then
                    return nil, "Вариант предмета неоднозначен. Обновите инвентарь и повторите."
                end
                chosen = chosen or itemCopy(item)
                total = total + item.count
                if total > MAX_INT then return nil, "Количество превышает предел TES3MP." end
                slots[#slots + 1] = index
            end
        end
    end
    if not chosen then return nil, "Этот предмет отсутствует в серверном инвентаре." end
    chosen.count = total
    return { item = chosen, available = total, slots = slots }
end
local function jsonWrite(path, data)
    if type(jsonInterface) ~= "table" or type(jsonInterface.quicksave) ~= "function" then return false end
    local ok, result = pcall(jsonInterface.quicksave, path, data)
    return ok and result == true
end
local function playerPath(player)
    if config.databaseType and config.databaseType ~= "json" then return nil end
    if type(player.accountFile) ~= "string" or player.accountFile == "" or not player.hasAccount
        or player.accountFile:find("[/\\%z]") or player.accountFile == "." or player.accountFile == ".." then return nil end
    return "player/" .. player.accountFile
end
local function savePlayer(player, data)
    local path = playerPath(player)
    return path ~= nil and jsonWrite(path, data)
end
local function cellPath(cell)
    if type(cell.entryFile) == "string" and cell.entryFile ~= "" and cell.hasEntry then
        return "cell/" .. cell.entryFile
    end
end
local function saveCell(cell)
    local path = cellPath(cell)
    return path ~= nil and jsonWrite(path, cell.data)
end
local function journal(player)
    return player.data.customVariables and player.data.customVariables[JOURNAL]
end
local function validLocation(location)
    if type(location) ~= "table" then return false end
    for _, key in ipairs({ "posX", "posY", "posZ", "rotX", "rotY", "rotZ" }) do
        if not finite(location[key]) or math.abs(location[key]) > 100000000 then return false end
    end
    return true
end
local function location(pid, player)
    local data = player.data.location or {}
    local cell = data.cell
    if type(cell) ~= "string" or cell == "" or #cell > 256 then return nil end
    local result = { posX = data.posX, posY = data.posY, posZ = data.posZ,
        rotX = data.rotX or 0, rotY = 0, rotZ = data.rotZ or 0 }
    -- The native server position API is newer than the last persisted location;
    -- these are server-received movement coordinates, never ObjectPlace input.
    for key, api in pairs({ posX = "GetPosX", posY = "GetPosY", posZ = "GetPosZ",
        rotX = "GetRotX", rotZ = "GetRotZ" }) do
        if type(tes3mp[api]) == "function" then result[key] = tes3mp[api](pid) end
    end
    if not validLocation(result) then return nil end
    return cell, result
end
local function reserveIndex()
    local world = WorldInstance
    if type(world) ~= "table" or type(world.coreVariables) ~= "table" then return nil end
    local current = world.coreVariables.currentMpNum
    if not integer(current, 0, MAX_INT - 1) then return nil end
    local core = shallow(world.coreVariables)
    core.currentMpNum = current + 1
    local filename = world.coreVariablesFile or "coreVariables.json"
    if not jsonWrite("world/" .. filename, core) then return nil end
    world.coreVariables.currentMpNum = core.currentMpNum
    tes3mp.SetCurrentMpNum(core.currentMpNum)
    return "0-" .. tostring(core.currentMpNum)
end
local function acquireCell(description)
    if LoadedCells[description] == nil then logicHandler.LoadCell(description) end
    local cell = LoadedCells[description]
    if not cell or not cellPath(cell) or type(cell.data) ~= "table" then return nil end
    if type(cell.ContainsPosition) ~= "function" then return nil end
    return cell
end
local function isGenerated(refId)
    return logicHandler.IsGeneratedRecord and logicHandler.IsGeneratedRecord(refId)
end
local function recordStore(refId)
    if not isGenerated(refId) then return nil, true end
    local store = logicHandler.GetRecordStoreByRecordId and logicHandler.GetRecordStoreByRecordId(refId)
    return store, store and type(store.data) == "table" and type(store.data.generatedRecords) == "table"
        and store.data.generatedRecords[refId] ~= nil
end
local function ensureWorldObject(player, receipt)
    if type(receipt) ~= "table" or receipt.version ~= 1 or receipt.account ~= player.accountName
        or not serverItemValid(receipt.item) or not validLocation(receipt.location)
        or type(receipt.cell) ~= "string" or type(receipt.uniqueIndex) ~= "string"
        or not receipt.uniqueIndex:match("^0%-%d+$") or type(receipt.id) ~= "string" then
        return nil, "Повреждён журнал выброса; требуется администратор."
    end
    local cell = acquireCell(receipt.cell)
    if not cell or not cell:ContainsPosition(receipt.location.posX, receipt.location.posY) then
        return nil, "Не удалось открыть ячейку для выброса."
    end
    cell.data[RECEIPTS] = cell.data[RECEIPTS] or {}
    local existing = cell.data[RECEIPTS][receipt.id]
    if existing ~= nil then
        if existing ~= receipt.uniqueIndex then return nil, "Конфликт журнала выброса." end
        -- The receipt survives object pickup/deletion: recovery must not respawn
        -- a successfully published object which another player has already taken.
        return cell
    end
    cell.data.objectData = cell.data.objectData or {}
    if cell.data.objectData[receipt.uniqueIndex] ~= nil then return nil, "Конфликт индекса объекта." end
    local store, valid = recordStore(receipt.item.refId)
    if not valid then return nil, "Сгенерированная запись предмета недоступна." end
    if store then
        if not cell.AddLinkToRecord or type(store.recordstoreFile) ~= "string" then
            return nil, "Не удалось сохранить связь с записью предмета."
        end
        cell:AddLinkToRecord(store.storeType, receipt.item.refId, receipt.uniqueIndex)
        if not jsonWrite("recordstore/" .. store.recordstoreFile, store.data) then
            return nil, "Не удалось сохранить запись предмета."
        end
    end
    local object = itemCopy(receipt.item)
    object.location, object.scale, object.goldValue = shallow(receipt.location), 1, 1
    object.droppedByPlayer = true
    object.btwHousingOwner = receipt.housingItemOwner
    cell.data.objectData[receipt.uniqueIndex] = object
    cell.data.packets = cell.data.packets or {}
    cell.data.packets.place = cell.data.packets.place or {}
    cell.data.packets.place[#cell.data.packets.place + 1] = receipt.uniqueIndex
    cell.data[RECEIPTS][receipt.id] = receipt.uniqueIndex
    if not saveCell(cell) then
        -- Do not allow a failed in-memory insert to masquerade as durable on retry.
        cell.data.objectData[receipt.uniqueIndex] = nil
        for index = #cell.data.packets.place, 1, -1 do
            if cell.data.packets.place[index] == receipt.uniqueIndex then table.remove(cell.data.packets.place, index) end
        end
        cell.data[RECEIPTS][receipt.id] = nil
        return nil, "Сохранение мира не завершено; предмет остаётся в журнале выброса."
    end
    return cell
end
local function clearReceipt(player, receipt)
    local variables = shallow(player.data.customVariables)
    variables[JOURNAL] = nil
    local snapshot = shallow(player.data)
    snapshot.customVariables = variables
    if not savePlayer(player, snapshot) then return false end
    player.data.customVariables = variables
    return true
end
local function publish(pid, player, receipt, cell)
    -- Cleanup is safe only after clearReceipt() has durably removed the debit
    -- journal. Ordinary drops leave no permanent per-drop receipt in the cell.
    -- A failed cleanup keeps the inert receipt in memory as well as on disk.
    local receipts = cell.data[RECEIPTS]
    if receipts then
        local old = receipts[receipt.id]
        receipts[receipt.id] = nil
        if next(receipts) == nil then cell.data[RECEIPTS] = nil end
        if not saveCell(cell) then
            cell.data[RECEIPTS], receipts[receipt.id] = receipts, old
            log("receipt cleanup write failed: " .. receipt.id)
        end
    end
    local object = cell.data.objectData and cell.data.objectData[receipt.uniqueIndex]
    if object then
        local decoration = package.loaded["custom.DecorateScript"]
        local decorate = type(decoration) == "table" and decoration.Decorate
        if decorate and decorate.OnConfirmedDrop then
            local ok, err = pcall(decorate.OnConfirmedDrop, pid, receipt.cell, receipt.uniqueIndex)
            if not ok then log("decoration selection failed: " .. tostring(err)) end
        end
        local store = recordStore(receipt.item.refId)
        if store and store.LoadGeneratedRecords then
            for _, visitor in pairs(cell.visitors or {}) do
                store:LoadGeneratedRecords(visitor, store.data.generatedRecords, { receipt.item.refId })
            end
        end
        cell:LoadObjectsByPacketType("ObjectPlace", pid, cell.data.objectData, { receipt.uniqueIndex }, true)
    end
end
function M.Recover(pid)
    local player = loggedPlayer(pid)
    if not player then return false end
    local receipt = journal(player)
    if receipt == nil then return true end
    local cell, why = ensureWorldObject(player, receipt)
    if not cell then message(pid, why); return false end
    if not clearReceipt(player, receipt) then
        message(pid, "Сохранение выброса не завершено. Повторите вход после восстановления хранилища.")
        return false
    end
    local ok, errorText = pcall(publish, pid, player, receipt, cell)
    if not ok then log("recovered durable drop; broadcast failed: " .. tostring(errorText)) end
    local synced, syncError = pcall(resync, pid, true)
    if not synced then log("recovered durable drop; inventory send failed: " .. tostring(syncError)) end
    log("recovered " .. receipt.id)
    return true
end

local function publishState(pid, request)
    -- The DLL owns the modal and hides Confirm until its applied SET and this
    -- server's ready echo match this exact request/nonce/count.
    return globals(pid, request.sequence, request.nonce, request.available, 0,
        request.phase == "confirm" and request.nonce or 0, request.quantity,
        request.lastError and 1 or 0, request.epoch, request.destroy)
end
local function showWait(pid, request) return publishState(pid, request) end
local function showConfirm(pid, request) return publishState(pid, request) end
local function storageRetry(pid, request, why)
    request.phase, request.lastError = "confirm", why
    if not request.destroy then message(pid, why) end
    resync(pid, true)
    showConfirm(pid, request)
    return false
end
local destroyConfirmed103
local function auctionBusy80(pid)local a=package.loaded['custom.btwAuction'];return a and a.isSynchronizing and a.isSynchronizing(pid)end
function M.Request(pid, marker, sequence, requested, selector)
    if not integer(pid, 0, 65535) or M.questBusy90[pid] or M.resyncBusy90[pid] or auctionBusy80(pid) then return false end
    local state = session(pid)
    if not state or not integer(marker, 0, MAX_INT) or not integer(sequence, 1, MAX_INT) then return false end
    if not M.RetryQuestCorrection(pid) then return false end
    local request = M.pending[pid]
    if request then
        if request.epoch == state.epoch and request.sequence == sequence then
            if request.phase == "confirm" then showConfirm(pid, request) else showWait(pid, request) end
        end
        return false
    end
    if sequence <= state.lastSeq then return false end
    state.lastSeq = sequence
    if not integer(requested, -MAX_INT - 1, MAX_INT) or type(selector) ~= "table"
        or not validId(selector.refId, false) or not validId(selector.soul, true)
        or not integer(selector.charge, -1, MAX_INT) or not finite(selector.enchantmentCharge)
        or selector.enchantmentCharge < -1 then
        terminal(pid, sequence, "Некорректный запрос выброса."); return false
    end
    local player = state.player
    if journal(player) and not M.Recover(pid) then terminal(pid, sequence); return false end
    if not playerPath(player) then terminal(pid, sequence, "Надёжный выброс требует JSON-хранилище персонажа."); return false end
    local result, why = scan(player, selector)
    if not result then resync(pid, true, selector); terminal(pid, sequence, why); return false end
    if questPolicy78.IsBoundAmmo215 and questPolicy78.IsBoundAmmo215(result.item.refId) then
        terminal(pid, sequence, "Стрелы боекомплекта нельзя выбросить.")
        return false
    end
    -- RC103: quest and ordinary drops share the same visible confirmation.
    -- Request/Ready cannot debit inventory; dropkind only changes the warning
    -- and the final action AFTER an explicit matching confirmation.
    local waitGui, confirmGui = allocateGui(), allocateGui()
    if not waitGui or not confirmGui then terminal(pid, sequence, "Исчерпаны идентификаторы окон; требуется перезапуск сервера."); return false end
    local quantity = requested > 0 and math.min(requested, result.available) or result.available
    request = { player = player, epoch = state.epoch, sequence = sequence, marker = marker,
        nonce = confirmGui, waitGui = waitGui, confirmGui = confirmGui, phase = "waiting",
        item = result.item, available = result.available, quantity = quantity, destroy = questPolicy78.IsQuestItem(result.item.refId) }
    M.pending[pid] = request
    -- Publish first, then send the authoritative SET. Either channel may be
    -- delivered first; the client must apply both before acknowledging.
    if not publishState(pid, request) then
        terminal(pid, sequence, "Клиентский канал синхронизации недоступен."); return false
    end
    if not resync(pid, true) then
        request.lastError = "Не удалось отправить количество предмета; подтверждение скрыто."
        publishState(pid, request); log(request.lastError)
        return false
    end
    log("SYNC pid=" .. tostring(pid) .. " seq=" .. sequence .. " nonce=" .. request.nonce .. " serverCount=" .. request.available .. " qty=" .. request.quantity)
    return true
end
function M.Ready(pid, sequence, nonce)
    local state, request = session(pid), M.pending[pid]
    if not state or not request or request.player ~= state.player or request.epoch ~= state.epoch
        or sequence ~= request.sequence or nonce ~= request.nonce then return false end
    if request.phase ~= "waiting" and request.phase ~= "confirm" then return false end
    local result, why = scan(state.player, request.item)
    if not result then resync(pid, true); terminal(pid, sequence, why); return false end
    local destroy = questPolicy78.IsQuestItem(result.item.refId)
    if result.available ~= request.available or destroy ~= request.destroy then
        -- A live quest/trade/pickup may change the count while the GUI waits.
        -- A new nonce revokes any old confirmation and requires a fresh SET.
        local nonce = allocateGui()
        if not nonce then terminal(pid, sequence, "Не удалось обновить проверку количества."); return false end
        request.nonce, request.confirmGui = nonce, nonce
        request.available, request.quantity = result.available, math.min(request.quantity, result.available)
        request.destroy, request.authorized, request.lastError = destroy, nil, nil
        request.phase = "waiting"
        publishState(pid, request); resync(pid, true)
        return false
    end
    request.phase, request.lastError = "confirm", nil
    log("READY pid=" .. tostring(pid) .. " seq=" .. sequence .. " count=" .. request.available)
    return publishState(pid, request)
end
function M.Status(pid, sequence)
    if not integer(sequence, 1, MAX_INT) then return false end
    local state, request = session(pid), M.pending[pid]
    if not state then return false end
    if request and request.player == state.player and request.epoch == state.epoch
        and request.sequence == sequence then
        if journal(state.player) and (not request.lastRecovery or os.time() - request.lastRecovery >= 5) then
            request.lastRecovery = os.time()
            if M.Recover(pid) then terminal(pid, sequence); return true end
        elseif request.authorized and request.lastError and request.phase == "confirm"
            and (not request.lastRecovery or os.time() - request.lastRecovery >= 5) then
            -- The user already pressed Confirm. Retry a failed pre-debit save
            -- without exposing a second button or requiring another consent.
            request.lastRecovery = os.time()
            M.Gui(pid, request.confirmGui, "0")
            if M.pending[pid] ~= request then return true end
        end
        local result, why = scan(state.player, request.item)
        if not result then resync(pid, true); terminal(pid, sequence, why); return false end
        local destroy = questPolicy78.IsQuestItem(result.item.refId)
        if result.available ~= request.available or destroy ~= request.destroy then
            local nonce = allocateGui()
            if not nonce then terminal(pid, sequence); return false end
            request.nonce, request.confirmGui, request.phase = nonce, nonce, "waiting"
            request.available, request.quantity = result.available, math.min(request.quantity, result.available)
            request.destroy, request.authorized, request.lastError = destroy, nil, nil
        end
        local ok = publishState(pid, request)
        -- Recover a missed/applied-wrong SET without ever allowing a timeout to
        -- enable confirmation. The resync helper has its own rate limit.
        if request.phase == "waiting" then resync(pid, false) end
        return ok
    end
    if state.questCorrection and state.questCorrection.sequence == sequence and not M.RetryQuestCorrection(pid) then return false end
    return globals(pid, 0, 0, 0, sequence)
end

local function makeDebit(player, result, quantity)
    local inventory, remaining = {}, quantity
    for _, item in pairs(player.data.inventory) do
        if type(item) ~= "table" then inventory[#inventory + 1] = item
        else
            local copy = shallow(item)
            if remaining > 0 and serverItemValid(item) and sameVariant(item, result.item) then
                local take = math.min(remaining, item.count)
                copy.count, remaining = item.count - take, remaining - take
            end
            -- Preserve unrelated malformed rows; never silently lose resources.
            if not serverItemValid(item) or copy.count > 0 then inventory[#inventory + 1] = copy end
        end
    end
    return remaining == 0 and inventory or nil
end
destroyConfirmed103 = function(pid, state, request, result)
    if M.questBusy90[pid] or loggedPlayer(pid) ~= state.player
        or M.pending[pid] ~= request or request.player ~= state.player
        or request.epoch ~= state.epoch or request.phase ~= "committing"
        or not request.authorized or not request.destroy then return false end
    local player = state.player
    local quantity = math.min(request.quantity, result.available)
    local token = { player = player, sequence = request.sequence }
    M.questBusy90[pid] = token
    local ok, saved = pcall(function()
        local inventory = makeDebit(player, result, quantity)
        if not inventory then return false end
        local equipment = sanitizeEquipment(inventory, player.data.equipment, result.item)
        local snapshot = shallow(player.data)
        snapshot.inventory = inventory
        snapshot.equipment = equipment
        -- One current-account save, not backup/restore or an offline rewrite.
        -- Stock quicksave writes/closes; it promises no fsync/atomic rename.
        if not savePlayer(player, snapshot) then return false end
        player.data.inventory, player.data.equipment = inventory, snapshot.equipment
        return true
    end)
    if M.questBusy90[pid] == token then M.questBusy90[pid] = nil end
    -- A disconnect/PID replacement during storage must not receive old-session
    -- inventory/global packets. The saved debit still belongs to its account.
    if loggedPlayer(pid) == player and M.sessions[pid] == state then
        if ok and saved then
            request.phase = "committed"
            local quest = rawget(_G, "BTWQuest")
            if quest and quest.targets100 and quest.targets100.inventoryDestroyed then
                local cleaned, err = pcall(quest.targets100.inventoryDestroyed, pid, result.item.refId)
                if not cleaned then log("quest pickup lease cleanup failed: " .. tostring(err)) end
            end
            if not resync(pid, true, result.item) then
                state.questCorrection = { sequence = request.sequence, item = result.item }
            end
            if quest and quest.items then quest.items.refresh(pid) end
            if state.questCorrection then
                M.pending[pid] = nil
            else
                terminal(pid, request.sequence)
            end
        else
            storageRetry(pid, request, "Не удалось сохранить уничтожение; предмет сохранён. Ожидание повторного сохранения.")
        end
    end
    if not ok then log("quest destruction failed: " .. tostring(saved)) end
    return ok and saved == true
end
function M.DestroyQuest90(pid, sequence, selector, requested)
    -- Compatibility entry: this opens the same count-gated confirmation. It
    -- never destroys an item on receipt of a request alone.
    return M.Request(pid, 0, sequence, requested or -1, selector)
end
local function confirm(pid, request)
    local state = session(pid)
    if not state or request.player ~= state.player or request.epoch ~= state.epoch then return false end
    local player = state.player
    request.phase = "committing" -- Duplicate GUI responses cannot reenter a debit.
    if journal(player) then
        local ok = M.Recover(pid)
        if ok then terminal(pid, request.sequence)
        else return storageRetry(pid, request, "Хранилище ещё не завершило подтверждённый выброс.") end
        return ok
    end
    local result, why = scan(player, request.item)
    if not result then resync(pid); terminal(pid, request.sequence, why); return false end
    local quantity = math.min(request.quantity, result.available)
    -- One authoritative transaction owns every ground drop. Quest journal
    -- transport readiness is unrelated to a count-verified inventory deletion.
    local destroy=questPolicy78.IsQuestItem(result.item.refId)
    if destroy~=request.destroy or result.available~=request.available then
        local nonce=allocateGui();if not nonce then return storageRetry(pid,request,"Недоступен новый статус операции.")end
        request.destroy,request.nonce,request.confirmGui,request.phase=destroy,nonce,nonce,"waiting"
        request.available,request.quantity=result.available,math.min(request.quantity,result.available)
        request.authorized,request.lastError=nil,nil
        publishState(pid,request);resync(pid,true);return false
    end
    if destroy then
        return destroyConfirmed103(pid, state, request, result)
    end
    local description, position = location(pid, player)
    if not description then terminal(pid, request.sequence, "Местоположение игрока недоступно."); return false end
    local cell = acquireCell(description)
    if not cell or not cell:ContainsPosition(position.posX, position.posY) then
        terminal(pid, request.sequence, "Ячейка не принимает выброс в этой точке."); return false
    end
    local housing = package.loaded["custom.kanaHousing"]
    local housingItemOwner
    if housing and housing.CheckDropPlacement then
        local allowed, ownerOrReason = housing.CheckDropPlacement(pid, description, cell)
        if not allowed then terminal(pid, request.sequence, ownerOrReason); return false end
        housingItemOwner = ownerOrReason
    end
    local _, recordValid = recordStore(result.item.refId)
    if not recordValid then terminal(pid, request.sequence, "Запись предмета недоступна."); return false end
    local inventory = makeDebit(player, result, quantity)
    if not inventory then terminal(pid, request.sequence, "Не удалось подтвердить количество на сервере."); return false end
    local uniqueIndex = request.uniqueIndex or reserveIndex()
    if not uniqueIndex then return storageRetry(pid, request, "Не удалось сохранить индекс объекта.") end
    request.uniqueIndex = uniqueIndex
    local receipt = { version = 1, id = uniqueIndex .. ":" .. player.accountName,
        account = player.accountName, uniqueIndex = uniqueIndex, cell = description,
        item = itemCopy(result.item, quantity), location = position, housingItemOwner = housingItemOwner }
    local variables = shallow(player.data.customVariables)
    variables[JOURNAL] = receipt
    local snapshot = shallow(player.data)
    snapshot.inventory, snapshot.customVariables = inventory, variables
    snapshot.equipment = sanitizeEquipment(inventory, player.data.equipment, result.item)
    -- Debit and receipt occupy one current-account JSON save. Live memory
    -- is changed only when that write reports success; no object exists yet.
    if not savePlayer(player, snapshot) then
        return storageRetry(pid, request, "Сохранение инвентаря не завершено; предмет ещё не создан.")
    end
    player.data.inventory, player.data.customVariables, player.data.equipment = inventory, variables, snapshot.equipment
    local worldCell, failure = ensureWorldObject(player, receipt)
    if not worldCell then return storageRetry(pid, request, failure) end
    if not clearReceipt(player, receipt) then
        return storageRetry(pid, request, "Выброс сохранён в журнале; ожидается завершение хранилища.")
    end
    request.phase = "committed"
    -- Network inventory correction is queued before the world packet. Server
    -- authority does not depend on the client's receipt or on channel ordering.
    local synced, syncError = pcall(resync, pid, true)
    if not synced then log("durable drop; inventory send failed: " .. tostring(syncError)) end
    local published, publishError = pcall(publish, pid, player, receipt, worldCell)
    if not published then log("durable drop; world send failed: " .. tostring(publishError)) end
    terminal(pid, request.sequence)
    log("committed " .. receipt.id .. " count=" .. tostring(quantity))
    return true
end
function M.Gui(pid, guiId, button)
    local state, request = session(pid), M.pending[pid]
    if not state or not request or request.player ~= state.player or request.epoch ~= state.epoch then return false end
    if guiId == request.waitGui and (request.phase == "waiting" or request.phase == "confirm")
        and journal(state.player) == nil then
        if tostring(button) == "0" then
            resync(pid, true)
            terminal(pid, request.sequence, not request.destroy and "Выброс отменён." or nil)
        end
        return true
    end
    if guiId ~= request.confirmGui or request.phase ~= "confirm" then return false end
    if tostring(button) == "0" then
        if auctionBusy80(pid) then return false end
        request.authorized = true
        local ok, why = pcall(confirm, pid, request)
        if not ok then
            log("commit error: " .. tostring(why))
            if request.phase == "committed" then
                terminal(pid, request.sequence, not request.destroy and "Выброс сохранён; отображение обновится при синхронизации ячейки." or nil)
            else storageRetry(pid, request, "Операция ожидает восстановления серверного хранилища.") end
        end
    elseif tostring(button) == "1" or tostring(button) == "-1" then
        if journal(state.player) then
            -- Yes has already durably removed the item. Cancelling the retry
            -- dialog cannot restore it or erase its recovery receipt.
            message(pid, "Выброс уже подтверждён и сохранён в журнале; его завершение будет восстановлено.")
        end
        resync(pid, true)
        terminal(pid, request.sequence, not request.destroy and "Окно выброса закрыто." or nil)
    end
    return true
end

local function chatValidator(status, pid, text)
    if type(text) ~= "string" or text:sub(1, 9) ~= "/btwodrop" then return end
    if isBlocked(status) then return status end
    if #text > MAX_MESSAGE then return blocked() end
    local fields = {}
    for token in text:gmatch("%S+") do fields[#fields + 1] = token; if #fields > 9 then return blocked() end end
    if fields[1] == "/btwodropconfirm" and #fields == 3 then
        local sequence, nonce = parseInteger(fields[2], 1, MAX_INT), parseInteger(fields[3], 1, MAX_INT)
        local state, request = session(pid), M.pending[pid]
        if state and request and request.player == state.player and request.epoch == state.epoch
            and sequence == request.sequence and nonce == request.nonce and request.phase == "confirm" then
            M.Gui(pid, request.confirmGui, "0")
        end
    elseif fields[1] == "/btwodropcancel" and #fields == 2 then
        local sequence = parseInteger(fields[2], 1, MAX_INT)
        local state, request = session(pid), M.pending[pid]
        if state and request and request.player == state.player and request.epoch == state.epoch
            and sequence == request.sequence then
            if request.phase == "waiting" then M.Gui(pid, request.waitGui, "0")
            elseif request.phase == "confirm" then M.Gui(pid, request.confirmGui, "1") end
        end
    elseif fields[1] == "/btwodropstatus" and #fields == 2 then
        M.Status(pid, parseInteger(fields[2], 1, MAX_INT))
    elseif fields[1] == "/btwodropready" and #fields == 3 then
        M.Ready(pid, parseInteger(fields[2], 1, MAX_INT), parseInteger(fields[3], 1, MAX_INT))
    elseif fields[1] == "/btwodrop" and #fields == 8 then
        local marker = parseInteger(fields[2], 0, MAX_INT)
        local sequence = parseInteger(fields[3], 1, MAX_INT)
        local requested = parseInteger(fields[4], -MAX_INT - 1, MAX_INT)
        local charge = parseInteger(fields[5], -1, MAX_INT)
        local enchantment = decodeFloat(fields[6])
        local refId, soul = decodeBase64(fields[7], false), decodeBase64(fields[8], true)
        M.Request(pid, marker, sequence, requested,
            { refId = refId, charge = charge, enchantmentCharge = enchantment, soul = soul })
    end
    return blocked()
end
-- Packet-local checks only: no stale character snapshot and no inventory cap.
-- The native count of an affected stack is signed32; repeated rows must share
-- a virtual budget before ANY mutation. Positive ADD still has no source UID
-- in TES3MP0.8.1, so this is shape/overflow safety, not pickup attestation.
local function deltaSafe118(player,packet)
    if type(packet)~="table" or type(packet.inventory)~="table" then return false end
    local action=packet.action
    if action~=enumerations.inventory.SET and action~=enumerations.inventory.ADD and action~=enumerations.inventory.REMOVE then return false end
    local wanted,wild,rows={},{},0
    for key,item in pairs(packet.inventory)do
        rows=rows+1
        if not integer(key,1,65535) or rows>65535 or not serverItemValid(item) then return false end
        local id=item.refId:lower();wanted[id]=true
        if item.charge==nil or item.enchantmentCharge==nil or item.soul==nil then wild[id]=true end
    end
    if action==enumerations.inventory.SET then return true end
    if type(player.data.inventory)~="table" then return false end
    local variants,refs={},{ }
    local function key(item)
        return identityKey(item).."\31"..tostring(item.charge==nil and -1 or item.charge).."\31"..tostring(math.floor(item.enchantmentCharge==nil and -1 or item.enchantmentCharge))
    end
    for _,item in pairs(player.data.inventory)do
        local id=type(item)=="table" and type(item.refId)=="string" and item.refId:lower()
        if id and wanted[id]then
            if not serverItemValid(item)then return false end
            refs[id]=(refs[id]or 0)+item.count
            local k=key(item);variants[k]=(variants[k]or 0)+item.count
        end
    end
    for _,item in pairs(packet.inventory)do
        local id=item.refId:lower()
        if action==enumerations.inventory.REMOVE then
            local available=refs[id]or 0
            if item.count>available then return false end
            refs[id]=available-item.count
        else
            -- Normal network rows contain all condition fields. Legacy direct
            -- calls with nil wildcards use the refId budget conservatively.
            local map,k=variants,key(item)
            if wild[id]then map,k=refs,id end
            local total=(map[k]or 0)+item.count
            if not integer(total,1,MAX_INT)then return false end
            map[k]=total
        end
    end
    return true
end

local function inventoryValidator(status, pid, packet)
    if isBlocked(status) then return status end
    if M.questBusy90[pid] or M.resyncBusy90[pid] then return blocked() end
    local player = loggedPlayer(pid)
    if not player then return end
    if not deltaSafe118(player,packet) then resync(pid);return blocked()end
    if journal(player) or (M.pending[pid] and packet
        and (packet.action == enumerations.inventory.REMOVE or packet.action == enumerations.inventory.SET)) then
        resync(pid)
        return blocked()
    end
    if packet and packet.action == enumerations.inventory.SET then
        if status.validDefaultHandler == false then resync(pid); return blocked() end
        -- Vanilla uses SET for repairs/recharging even for unequipped items.
        -- Accept only a condition distribution over EXISTING server-owned
        -- refId+soul identities, with exactly the same total for each identity.
        -- Client count can neither add units nor make a loss-only SET delete
        -- items; normal spending/removal still uses validated REMOVE packets.
        local staged = stageSnapshotConditions(player.data.inventory, packet.inventory)
        if not staged then resync(pid); return blocked() end
        if staged.changed then
            local snapshot = shallow(player.data)
            snapshot.inventory = staged.inventory
            snapshot.equipment = sanitizeEquipment(staged.inventory, player.data.equipment)
            if not savePlayer(player, snapshot) then
                resync(pid)
                message(pid, "Не удалось сохранить состояние предметов. Повторите действие.")
                return blocked()
            end
            player.data.inventory, player.data.equipment = snapshot.inventory, snapshot.equipment
        end
        if staged.omitted then resync(pid) end
        -- Own the SET and bypass CoreScripts/Authority handlers, which would
        -- otherwise install the untrusted snapshot and its absolute counts.
        return blocked()
    end
end
local function placeValidator(status, pid)
    if isBlocked(status) then return status end
    if M.questBusy90[pid] or M.resyncBusy90[pid] then return blocked() end
    if not M.pending[pid] then
        local now = os.time()
        if not M.lastMissingClient or not M.lastMissingClient[pid] or now-M.lastMissingClient[pid]>=5 then
            M.lastMissingClient=M.lastMissingClient or {};M.lastMissingClient[pid]=now
            message(pid, "Выброс отменён: клиент не открыл окно BTW. Установите BTWCore.dll и серверные Lua из одной RC59; смотрите Oblivion.log.")
        end
    end
    -- All inbound ObjectPlace requests are untrusted, including a forged
    -- droppedByPlayer=false. The new DLL never emits one. Trusted server
    -- creation (DecorateScript, housing, quests) uses SendObjectPlace and does
    -- not trigger this incoming callback. No client boolean grants permission.
    resync(pid)
    return blocked()
end
local function guiValidator(status, pid, guiId, data)
    if isBlocked(status) then return status end
    -- All IDs in our reserved range are swallowed, including stale responses.
    if integer(guiId, 1790000001, nextGui) then M.Gui(pid, guiId, data); return blocked() end
end
local function equipmentValidator(status, pid, packet)
    if isBlocked(status) or (status and status.validDefaultHandler == false) then return status end
    if M.questBusy90[pid] or M.resyncBusy90[pid] then return blocked() end
    local player = loggedPlayer(pid)
    if not player then return end
    if journal(player) or M.pending[pid] then resync(pid); return blocked() end
    if type(packet) ~= "table" or type(packet.equipment) ~= "table" then return blocked() end
    local proposed, seen = shallow(player.data.equipment), 0
    for slot, item in pairs(packet.equipment) do
        seen = seen + 1
        if seen > equipmentSize() or not integer(slot, 0, equipmentSize() - 1)
            or type(item) ~= "table" or not validId(item.refId, true) then resync(pid); return blocked() end
        if item.refId == "" then proposed[slot] = nil
        else
            -- The shared apply replaces BasePlayer:SaveEquipment, so retain
            -- its server equipment policy before any wear/staging mutation.
            local banned=type(config)=="table" and type(config.bannedEquipmentItems)=="table" and config.bannedEquipmentItems or {}
            for _,refId in pairs(banned)do
                if type(refId)=="string" and refId:lower()==item.refId:lower()then resync(pid);return blocked()end
            end
            if not equipmentShape(item) then resync(pid); return blocked() end
            proposed[slot] = itemCopy(item)
        end
    end
    local mastery=package.loaded["custom.weaponMastery"]
    local holsteredLight
    if type(mastery)=="table" and mastery.CheckOffhand then
        local why,action=mastery.CheckOffhand(player,proposed)
        if action=="unequipLight" then
            proposed[enumerations.equipment.CARRIED_LEFT]=nil
            holsteredLight=why
        elseif why then
            return rejectOffhand(pid,player,why)
        end
    end
    -- One transient O(n + slots) index; no global cache can become stale after
    -- a Give/Take, use, pickup, transfer or confirmed drop.
    local index = equipmentIndex(player.data.inventory, proposed)
    local requested=packet.equipment
    if holsteredLight then
        requested=shallow(requested)
        requested[enumerations.equipment.CARRIED_LEFT]=nil
    end
    local conditionChanged = stageEquipmentConditions(index, player.data.equipment, requested)
    for _, item in pairs(requested) do
        if item.refId ~= "" then
            local variant = selectEquipmentVariant(index, item)
            if not variant or item.count > variant.available then resync(pid); return blocked() end
        end
    end
    proposed = sanitizeEquipment(player.data.inventory, proposed, nil, index)
    local previous = {}
    for slot, item in pairs(proposed) do previous[slot] = shallow(item) end
    if conditionChanged then player.data.inventory = rebuildConditionInventory(player.data.inventory, index) end
    player.data.equipment, player.previousEquipment = proposed, previous
    if holsteredLight then return rejectOffhand(pid,player,holsteredLight,true) end
    -- Own this event and bypass BasePlayer:SaveEquipment. Its client count and
    -- count assignment must not mutate the authoritative quantity. Condition
    -- metadata retains bounded legacy compatibility, with conserved units.
    return blocked()
end
-- Shared production boundary for CoreScripts direct calls as well as hooks.
-- SET is already committed (conditions only) or rejected by this validator;
-- it must NEVER fall through to BasePlayer's absolute replacement branch.
function M.GuardInventorySave118(player,packet)
    if type(player)~="table" or loggedPlayer(player.pid)~=player then return false end
    local status=inventoryValidator(customEventHooks.makeEventStatus(true,true),player.pid,packet)
    return not(status and status.validDefaultHandler==false)
end
function M.GuardEquipmentSave118(player,packet)
    if type(player)~="table" or loggedPlayer(player.pid)~=player then return false end
    local status=equipmentValidator(customEventHooks.makeEventStatus(true,true),player.pid,packet)
    return not(status and status.validDefaultHandler==false)
end
local function installFirstValidators()
    for event, callback in pairs({OnPlayerInventory = inventoryValidator, OnObjectPlace = placeValidator}) do
        local rows = customEventHooks.validators and customEventHooks.validators[event]
        if type(rows) == "table" then
            for i = #rows, 1, -1 do if rows[i] == callback then table.remove(rows, i) end end
            table.insert(rows, 1, callback)
        end
    end
end
M.InstallFirstValidators = installFirstValidators
local function installEquipmentValidator()
    local validators = customEventHooks.validators and customEventHooks.validators.OnPlayerEquipment
    if type(validators) == "table" then
        for index = #validators, 1, -1 do
            if validators[index] == equipmentValidator then table.remove(validators, index) end
        end
    end
    customEventHooks.registerValidator("OnPlayerEquipment", equipmentValidator)
end
local function auth(_, pid)
    if not integer(pid, 0, 65535) then return end
    M.pending[pid], M.sessions[pid], M.lastResync[pid], M.questBusy90[pid], M.resyncBusy90[pid] = nil, nil, nil, nil, nil
    if session(pid) then
        globals(pid, 0, 0, 0, 0)
        M.Recover(pid)
    end
end
customEventHooks.registerValidator("OnPlayerSendMessage", chatValidator)
if customCommandHooks and customCommandHooks.registerCommand then
 for _,name in ipairs({"btwodrop","btwodropready","btwodropconfirm","btwodropcancel","btwodropstatus"}) do
  customCommandHooks.registerCommand(name,function(pid,cmd)
   return chatValidator(customEventHooks.makeEventStatus(true,true),pid,"/"..table.concat(cmd," "))
  end)
 end
end
customEventHooks.registerValidator("OnObjectPlace", placeValidator)
customEventHooks.registerValidator("OnPlayerInventory", inventoryValidator)
customEventHooks.registerValidator("OnGUIAction", guiValidator)
installFirstValidators()
installEquipmentValidator()
-- Existing gameplay validators (e.g. projected spell forms) register during
-- boot. Run the final canonical apply after their allow/deny decisions.
customEventHooks.registerHandler("OnServerPostInit", installFirstValidators)
customEventHooks.registerHandler("OnServerPostInit", installEquipmentValidator)
customEventHooks.registerHandler("OnPlayerAuthentified", auth)
customEventHooks.registerHandler("OnPlayerDisconnect", function(_, pid) if integer(pid, 0, 65535) then M.pending[pid], M.sessions[pid], M.lastResync[pid], M.questBusy90[pid], M.resyncBusy90[pid] = nil, nil, nil, nil, nil end end)
customEventHooks.registerHandler("OnPlayerConnect", function(_, pid) if integer(pid, 0, 65535) then M.pending[pid], M.sessions[pid], M.lastResync[pid], M.questBusy90[pid], M.resyncBusy90[pid] = nil, nil, nil, nil, nil end end)
M._test = { decodeFloat = decodeFloat, decodeBase64 = decodeBase64, scan = scan,
    chat = chatValidator, inventory = inventoryValidator, place = placeValidator,
    gui = guiValidator, auth = auth, confirm = confirm, sameVariant = sameVariant, float32 = float32,
    equipment = equipmentValidator, sanitizeEquipment = sanitizeEquipment }
return M
