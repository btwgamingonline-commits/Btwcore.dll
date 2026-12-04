local clock = require("custom.btwEventClock98")
local M = {}
local spellId, label = "btw_gladiator_time_shift", "Разлом времени"
local active, leases = {}, {}
local lastVeil = setmetatable({}, {__mode="k"})
local revision = math.random(1, 8000000)
local host

local function sendVeil(pid, duration)
    revision = revision % 16000000 + 1
    tes3mp.ClearClientGlobals()
    tes3mp.AddClientGlobalInteger("btw_gladiator_veil_ms", duration * 1000, 1)
    tes3mp.AddClientGlobalInteger("btw_gladiator_veil_seq", revision, 1)
    tes3mp.SendClientScriptGlobal(pid, false, false)
end

local radius = 600
local function spell(duration, magnitude)
    return { [spellId] = {{displayName = label, stackingState = false, effects = {
        {id = 17, arg = 4, magnitude = magnitude, duration = duration, timeLeft = duration}
    }}} }
end

local function changePlayer(pid, player, spells, action)
    player:SaveSpellsActive({spellsActive = spells, action = action})
    packetBuilder.AddPlayerSpellsActive(pid, spells, action)
    tes3mp.SendSpellsActiveChanges(pid, true)
end

local function changeActors(cells, action)
    for name, row in pairs(cells) do
        local cell = LoadedCells[name]
        local authority = cell and cell:GetAuthority()
        if authority and next(row) then
            tes3mp.ClearActorList()
            tes3mp.SetActorListPid(authority)
            tes3mp.SetActorListCell(name)
            for uid, spells in pairs(row) do
                packetBuilder.AddActorSpellsActive(uid, spells, action)
            end
            tes3mp.SendActorSpellsActiveChanges(true, false)
        end
    end
end

local function refreshVeil(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    local source, target = active[pid], leases[player]
    local finish = math.max(source and source.finish or 0, target and target.cast.finish or 0)
    if finish <= os.time() then finish = 0 end
    if finish == (lastVeil[player] or 0) then return end
    lastVeil[player] = finish > 0 and finish or nil
    sendVeil(pid, math.max(0, finish - os.time()))
end

local function removePlayer(target)
    if leases[target.target] ~= target then return end
    leases[target.target] = nil
    local pid, player = target.pid, target.target
    if Players[pid] == player and player:IsLoggedIn() then
        local spells = player.data.spellsActive
        if spells and spells[spellId] then
            changePlayer(pid, player, {[spellId] = spells[spellId]}, enumerations.spellbook.REMOVE)
        end
        refreshVeil(pid)
    end
end

local function clear(key)
    local cast = active[key]
    if not cast then return end
    active[key] = nil
    clock.Cancel("gladiator_time:" .. key)
    local remove, actors = enumerations.spellbook.REMOVE, {}
    for _, t in ipairs(cast.targets) do
        if t.pid then
            removePlayer(t)
        elseif leases[t.target] == t then
            leases[t.target] = nil
            local cell = LoadedCells[t.cell]
            local object = cell and cell.data.objectData[t.uid]
            if object == t.target and object.spellsActive and object.spellsActive[spellId] then
                actors[t.cell] = actors[t.cell] or {}
                actors[t.cell][t.uid] = {[spellId] = object.spellsActive[spellId]}
                object.spellsActive[spellId] = nil
            end
        end
    end
    changeActors(actors, remove)
    if cast.pid and Players[cast.pid] == cast.owner then refreshVeil(cast.pid) end
end

local function playerMagnitude(pid)
    local attribute = 4
    local speed = tes3mp.GetAttributeBase(pid, attribute)
        + tes3mp.GetAttributeModifier(pid, attribute) - tes3mp.GetAttributeDamage(pid, attribute)
    return math.max(1, math.floor(speed * 0.30))
end

local function affectPlayer(cast, pid, duration)
    local player = Players[pid]
    if leases[player] then return end
    local target = {pid = pid, target = player, cast = cast}
    leases[player] = target
    cast.targets[#cast.targets + 1] = target
    changePlayer(pid, player, spell(duration, playerMagnitude(pid)), enumerations.spellbook.ADD)
    refreshVeil(pid)
end

local function scheduleCast(key, cast)
    -- Recheck party immunity only while the effect exists, using the shared event clock.
    clock.After("gladiator_time:" .. key, cast.pid and 1 or cast.finish - os.time(), function()
        if cast.finish <= os.time() then clear(key);return end
        for _, target in ipairs(cast.targets) do
            if target.pid and host.allies(cast.pid, target.pid) then
                removePlayer(target)
            elseif target.cell and leases[target.target] == target then
                local owner = host.actorOwner(target.uid, target.target)
                if owner and host.allies(cast.pid, owner) then
                    local activeSpells = target.target.spellsActive
                    if activeSpells and activeSpells[spellId] then
                        local cell = LoadedCells[target.cell]
                        if cell and cell.data.objectData[target.uid] == target.target then
                            changeActors({[target.cell] = {[target.uid] = {[spellId] = activeSpells[spellId]}}},
                                enumerations.spellbook.REMOVE)
                        end
                        activeSpells[spellId] = nil
                    end
                    leases[target.target] = nil
                end
            end
        end
        scheduleCast(key, cast)
    end)
end

function M.Cast(pid, level, definition)
    local duration = definition.gladiatorSlow and definition.durationLevels[level]
    if not duration or not host.alive(pid) or host.class(pid) ~= 4 then return false, "Умение недоступно." end
    local incoming = leases[Players[pid]]
    if incoming and (not incoming.cast.pid or not host.allies(pid, incoming.cast.pid)) then
        removePlayer(incoming)
        return true, "Вражеское замедление снято."
    end
    if active[pid] then
        if host.grouped(pid) then return false, "Разлом времени уже действует." end
        clear(pid)
        return true, "Разлом времени снят."
    end
    local name = host.cell(pid)
    local x, y, z = host.pos(pid)
    if not name or not x then return false, "Не удалось определить позицию." end
    local ok, left = host.cooldown(pid, definition.id, definition.cooldown)
    if not ok then return false, "Перезарядка: " .. left .. " с." end

    local cast = {owner = Players[pid], pid = pid, finish = os.time() + duration, targets = {}}
    active[pid] = cast
    scheduleCast(pid, cast)
    local add = enumerations.spellbook.ADD
    for _, other in ipairs(host.nearbyPlayers(pid, radius, false, true)) do
        if other ~= pid and not host.allies(pid, other) then affectPlayer(cast, other, duration) end
    end
    local actors, visible = {}, {[name] = true}
    local exterior = name:match("^%-?%d+,%s*%-?%d+$")
    if exterior then
        for _, other in pairs(cast.owner.cellsLoaded or {}) do
            if type(other) == "string" and other:match("^%-?%d+,%s*%-?%d+$") then
                visible[other] = true
            end
        end
    end
    for cellName in pairs(visible) do
        local cell = LoadedCells[cellName]
        if cell and cell:GetAuthority() then
            for uid, object in pairs(cell.data.objectData) do
                local health = object.stats and tonumber(object.stats.healthCurrent)
                local ax, ay, az = host.objectPos(object)
                if not leases[object] and health and health > 0 and not object.cellChangeTo
                    and host.distance2(x, y, z, ax, ay, az) <= radius^2 then
                    local owner = host.actorOwner(uid, object)
                    if not owner or not host.allies(pid, owner) then
                        local effect = spell(duration, 30)
                        object.spellsActive = object.spellsActive or {}
                        object.spellsActive[spellId] = effect[spellId]
                        effect[spellId][1].startTime = os.time()
                        tableHelper.insertValueIfMissing(cell.data.packets.spellsActive, uid)
                        actors[cellName] = actors[cellName] or {}
                        actors[cellName][uid] = effect
                        local target = {cell = cellName, uid = uid, target = object}
                        leases[object] = target
                        cast.targets[#cast.targets + 1] = target
                    end
                end
            end
        end
    end
    changeActors(actors, add)
    refreshVeil(pid)
    return true, label .. " · " .. duration .. " с."
end

-- Called only after the NPC trap path validates the cell authority and hit.
function M.ActorCast(cell, uid, x, y, z, level)
    local loaded = LoadedCells[cell]
    local actor = loaded and loaded.data.objectData[uid]
    if not actor or not level or level ~= host.tierLevel(actor.refId) then return end
    local key = "npc:" .. cell .. "|" .. uid
    if active[key] then return end
    local duration = level + 2
    local cast = {finish = os.time() + duration, targets = {}}
    active[key] = cast
    scheduleCast(key, cast)
    for pid in pairs(Players) do
        if host.alive(pid) and host.cell(pid) == cell then
            local px, py, pz = host.pos(pid)
            if host.distance2(x, y, z, px, py, pz) <= radius^2 then
                affectPlayer(cast, pid, duration)
            end
        end
    end
end

function M.Install(callbacks)
    host = callbacks
    local function ended(status, pid)
        if status and status.validDefaultHandler == false then return end
        local target = Players[pid] and leases[Players[pid]]
        if target then removePlayer(target) end
        clear(pid)
    end
    customEventHooks.registerHandler("OnPlayerDeath", ended)
    customEventHooks.registerHandler("OnPlayerDisconnect", ended)
    customEventHooks.registerHandler("OnPlayerAuthentified", function(_, pid) refreshVeil(pid) end)
    return M
end
return M
