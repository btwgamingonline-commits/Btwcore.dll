local duplicatePlayersFix = {}
local tempNpc = {}
local tempActivate = {}
local playerPositionTrackers = {}
local npcData = {} -- [baseUid] = {fullUid = ..., cell = ...}

function OnObjectActivateTimer(uniqueIndex)
    tempActivate[uniqueIndex] = nil
end

local function GetName(pid)
    if Players[pid] then
        return string.lower(Players[pid].accountName)
    end
end

local function getBaseKey(uid)
    local refNum, mpNum = string.match(uid, "^(%d+)-(%d+)")
    return refNum and mpNum and (refNum .. "-" .. mpNum) or uid
end

local function forceDeleteNpc(fullUid, cellDescription)
    local cell = LoadedCells[cellDescription]
    if not cell then
        logicHandler.LoadCell(cellDescription)
        cell = LoadedCells[cellDescription]
    end
    if cell then
        logicHandler.DeleteObjectForEveryone(cellDescription, fullUid)
        cell:DeleteObjectData(fullUid)
        cell:QuicksaveToDrive()
    end
end

function CheckPlayerPosition(pid)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then
        playerPositionTrackers[pid] = nil
        return
    end
    local x = tes3mp.GetPosX(pid)
    local y = tes3mp.GetPosY(pid)
    local z = tes3mp.GetPosZ(pid)
    local grx = tes3mp.GetRotX(pid)
    local grz = tes3mp.GetRotZ(pid)
    if playerPositionTrackers[pid] and playerPositionTrackers[pid].x then
        local prev = playerPositionTrackers[pid]
        local distance = math.sqrt((x - prev.x)^2 + (y - prev.y)^2 + (z - prev.z)^2)
        local rotXChange = math.abs(grx - prev.grx)
        local rotZChange = math.abs(grz - prev.grz)
        if distance > 5 or rotXChange > 0.5 or rotZChange > 0.5 then
            local playerName = GetName(pid)
            -- Освобождаем всех NPC, занятых этим игроком
           for baseUid, name in pairs(tempNpc) do
                if name == playerName then
                    tempNpc[baseUid] = nil
                    npcData[baseUid] = nil   -- очищаем ячейку
                    break
                end
            end
            if playerPositionTrackers[pid].timer then
                tes3mp.StopTimer(playerPositionTrackers[pid].timer)
                playerPositionTrackers[pid] = nil
            end
            return
        end
    end
    playerPositionTrackers[pid] = {x = x, y = y, z = z, grx = grx, grz = grz}
    playerPositionTrackers[pid].timer = tes3mp.CreateTimerEx("CheckPlayerPosition", time.seconds(1), "i", pid)
    tes3mp.StartTimer(playerPositionTrackers[pid].timer)
end

customEventHooks.registerValidator("OnObjectActivate", function(eventStatus, pid, cellDescription, objects)
    local cell = LoadedCells[cellDescription]
    if not cell then return eventStatus end
    local playerName = GetName(pid)
    local deathList = cell.data.packets.death
    for _, object in pairs(objects) do
        local fullUid = object.uniqueIndex
        if fullUid then
            -- Пропускаем мёртвых NPC
            if not (deathList and tableHelper.containsValue(deathList, fullUid)) then
                local baseUid = getBaseKey(fullUid)
                -- Проверка занятости другим игроком
                if tempNpc[baseUid] and tempNpc[baseUid] ~= playerName then
                    tes3mp.MessageBox(pid, -1, color.Red .. "Этот НПС занят игроком " .. tempNpc[baseUid])
                    return customEventHooks.makeEventStatus(false, false)
                end
                -- Освобождаем предыдущий NPC, с которым общался этот игрок
                for key, name in pairs(tempNpc) do
                    if name == playerName then
                        tempNpc[key] = nil
                        npcData[key] = nil
                        break
                    end
                end
                -- Занимаем нового NPC
                tempNpc[baseUid] = playerName
                npcData[baseUid] = {fullUid = fullUid, cell = cellDescription}
                if not playerPositionTrackers[pid] then
                    local x, y, z = tes3mp.GetPosX(pid), tes3mp.GetPosY(pid), tes3mp.GetPosZ(pid)
                    local grx, grz = tes3mp.GetRotX(pid), tes3mp.GetRotZ(pid)
                    playerPositionTrackers[pid] = {x = x, y = y, z = z, grx = grx, grz = grz}
                    playerPositionTrackers[pid].timer = tes3mp.CreateTimerEx("CheckPlayerPosition", time.seconds(1), "i", pid)
                    tes3mp.StartTimer(playerPositionTrackers[pid].timer)
                end
                -- Защита от двойного клика
                local activateKey = pid .. "_" .. baseUid
                if tempActivate[activateKey] then
                    return customEventHooks.makeEventStatus(false, false)
                end
                tempActivate[activateKey] = true
                tes3mp.StartTimer(tes3mp.CreateTimerEx("OnObjectActivateTimer", time.seconds(1), "s", activateKey))
            end
        end
    end
    return eventStatus
end)

-- При смерти NPC удаляем его и чистим данные
customEventHooks.registerHandler("OnActorDeath", function(eventStatus, pid, cellDescription, actors)
    for uniqueIndex, _ in pairs(actors) do
        local baseUid = getBaseKey(uniqueIndex)
        local data = npcData[baseUid]
        if data then
            forceDeleteNpc(data.fullUid, data.cell)
            tempNpc[baseUid] = nil
            npcData[baseUid] = nil
        end
    end
end)

-- При смерти игрока удаляем всех NPC, с которыми он взаимодействовал
customEventHooks.registerValidator("OnPlayerDeath", function(eventStatus, pid)
    local playerName = GetName(pid)
    local toDelete = {}
    for baseUid, name in pairs(tempNpc) do
        if name == playerName then
            table.insert(toDelete, baseUid)
        end
    end
    for _, baseUid in ipairs(toDelete) do
        local data = npcData[baseUid]
        if data then
            forceDeleteNpc(data.fullUid, data.cell)
        end
        tempNpc[baseUid] = nil
        npcData[baseUid] = nil
    end
end)

-- При дисконнекте освобождаем NPC (не удаляем)
customEventHooks.registerValidator("OnPlayerDisconnect", function(eventStatus, pid)
    local playerName = GetName(pid)
    for baseUid, name in pairs(tempNpc) do
        if name == playerName then
            tempNpc[baseUid] = nil
            npcData[baseUid] = nil
            break
        end
    end
    if playerPositionTrackers[pid] and playerPositionTrackers[pid].timer then
        tes3mp.StopTimer(playerPositionTrackers[pid].timer)
        playerPositionTrackers[pid] = nil
    end
end)
