-- Merchant sales are an intentional item sink. TES3MP 0.8.1
-- ContainerItemModel::copyItem sends ADD/NONE before adding to the merchant
-- locally, and TradeItemModel subsequently removes the player's sold stack.
-- Consume only that ADD: do not debit again, alter gold, or purge old stock.
-- Use with the matching BTW client and ordinary CoreScripts OnContainer.
local M = {}
local sessions = {}

local function integer(n, lo, hi)
    return type(n) == 'number' and n == n and n >= lo and n <= hi and n % 1 == 0
end
local function lower(s)
    if type(s) == 'string' and #s > 0 then return s:lower() end
end
local function allowed(status)
    return type(status) == 'table' and status.validDefaultHandler ~= false
        and not status.btwSecurityBlocked
end
local function player(pid)
    if not integer(pid, 0, 65535) then return end
    local p = Players and Players[pid]
    if type(p) == 'table' and type(p.IsLoggedIn) == 'function' and p:IsLoggedIn()
        and type(p.data) == 'table' then return p end
end
local function actor(name, uid, refId)
    local cell = LoadedCells and LoadedCells[name]
    local data = cell and cell.data
    local obj = data and data.objectData and data.objectData[uid]
    if not obj or lower(obj.refId) ~= lower(refId) or not lower(refId) then return end
    for _, id in pairs(data.packets and data.packets.actorList or {}) do
        if id == uid then return obj end
    end
end
local function currentCell(p, name)
    return type(name) == 'string' and p.data.location and p.data.location.cell == name
end
local function terminal(mixed)
    local s = customEventHooks.makeEventStatus(false, false)
    -- CoreScripts keeps the two standard booleans even if it drops extra flags.
    if mixed then s.btwSecurityBlocked = true end
    return s
end
function M.Clear(_, pid)
    if integer(pid, 0, 65535) then sessions[pid] = nil end
end

-- This is a handler, after the full dialogue validator chain. The callback
-- PID is authenticated by the server; there is no GetObjectListPid API.
function M.OnDialogue(status, pid, name, objects, targetPlayers)
    if not allowed(status) then return end
    if not integer(pid, 0, 65535) then return end
    sessions[pid] = nil
    local p = player(pid)
    if not p or not currentCell(p, name) or type(objects) ~= 'table'
        or tes3mp.GetObjectListOrigin() ~= enumerations.packetOrigin.CLIENT_GAMEPLAY
        or (type(targetPlayers) == 'table' and next(targetPlayers) ~= nil) then return end
    local uid, object = next(objects)
    if not uid or next(objects, uid) ~= nil or type(object) ~= 'table'
        or object.dialogueChoiceType ~= enumerations.dialogueChoice.BARTER
        or not actor(name, uid, object.refId) then return end
    sessions[pid] = { player = p, cell = name, uid = uid, refId = lower(object.refId) }
end
function M.OnActivate(status, pid)
    if allowed(status) then M.Clear(status, pid) end
end
function M.Validate(status, pid, name)
    -- Never revive a blocked auction/drop/quest/container-policy operation.
    if not allowed(status) then return end
    if tes3mp.GetObjectListAction() ~= enumerations.container.ADD
        or tes3mp.GetObjectListOrigin() ~= enumerations.packetOrigin.CLIENT_GAMEPLAY
        or tes3mp.GetObjectListContainerSubAction() ~= enumerations.containerSub.NONE then return end
    local s = sessions[pid]
    if not s then return end
    local p = player(pid)
    if p ~= s.player or name ~= s.cell or not currentCell(p, name)
        or not actor(name, s.uid, s.refId) then
        sessions[pid] = nil
        return
    end
    local count = tes3mp.GetObjectListSize()
    if not integer(count, 1, 256) then return terminal(true) end
    local matches, others = 0, 0
    for i = 0, count - 1 do
        local ref, mp = tes3mp.GetObjectRefNum(i), tes3mp.GetObjectMpNum(i)
        if not integer(ref, 0, 4294967295) or not integer(mp, 0, 4294967295) then
            return terminal(true)
        end
        local uid, refId = ref .. '-' .. mp, lower(tes3mp.GetObjectRefId(i))
        if uid == s.uid and refId == s.refId then matches = matches + 1
        else others = others + 1 end
    end
    if matches > 0 then
        -- Never filter only the Lua object table: SaveContainers reads and
        -- broadcasts the original native packet, so mixed targets are denied.
        return terminal(others > 0)
    end
end
function M.InstallLast()
    local rows = customEventHooks.validators and customEventHooks.validators.OnContainer
    if type(rows) ~= 'table' then
        customEventHooks.registerValidator('OnContainer', M.Validate)
        return
    end
    for i = #rows, 1, -1 do if rows[i] == M.Validate then table.remove(rows, i) end end
    table.insert(rows, M.Validate)
end

M.InstallLast()
customEventHooks.registerHandler('OnObjectDialogueChoice', M.OnDialogue)
customEventHooks.registerHandler('OnObjectActivate', M.OnActivate)
for _, event in ipairs({'OnPlayerCellChange', 'OnPlayerDeath', 'OnPlayerDisconnect', 'OnPlayerAuthentified'}) do
    customEventHooks.registerHandler(event, M.Clear)
end
customEventHooks.registerHandler('OnServerPostInit', M.InstallLast)
return M
