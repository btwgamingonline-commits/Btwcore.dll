--[[author: Nkfree mode by GoogleRa]]

local script = {}
script.resurrectTimes = {}
script.refIdGroupPairs = {}
script.actorsToResurrect = {}

-- Время воскрешения для каждой группы (в секундах)
script.resurrectTimes["A"] = 900   -- 15 минут
script.resurrectTimes["B"] = 7200  -- 2 часа
script.resurrectTimes["C"] = 3600  -- 1 час

-- Время удаления трупа после смерти (секунды)
script.corpseRemovalDelay = 30

-- ======================== ТАБЛИЦА ГРУПП ========================
-- Группа "A":
script.refIdGroupPairs["alit"] = "A"
script.refIdGroupPairs["alit_blighted"] = "A"
script.refIdGroupPairs["alit_diseased"] = "A"
script.refIdGroupPairs["ancestor_ghost"] = "A"
script.refIdGroupPairs["ascended_sleeper"] = "A"
script.refIdGroupPairs["ash_ghoul"] = "A"
script.refIdGroupPairs["ash_slave"] = "A"
script.refIdGroupPairs["ash_zombie"] = "A"
script.refIdGroupPairs["ash_zombie_fgaz"] = "A"
script.refIdGroupPairs["atronach_flame"] = "A"
script.refIdGroupPairs["atronach_flame_az"] = "A"
script.refIdGroupPairs["atronach_flame_ttmk"] = "A"
script.refIdGroupPairs["atronach_frost"] = "A"
script.refIdGroupPairs["atronach_frost_ttmk"] = "A"
script.refIdGroupPairs["atronach_storm"] = "A"
script.refIdGroupPairs["atronach_storm_az"] = "A"
script.refIdGroupPairs["atronach_storm_ttmk"] = "A"
script.refIdGroupPairs["balyn omavel"] = "A"
script.refIdGroupPairs["bonelord"] = "A"
script.refIdGroupPairs["bonewalker"] = "A"
script.refIdGroupPairs["bonewalker_greater"] = "A"
script.refIdGroupPairs["bonewalker_weak"] = "A"
script.refIdGroupPairs["centurion_shock_baladas"] = "A"
script.refIdGroupPairs["centurion_sphere"] = "A"
script.refIdGroupPairs["centurion_sphere_hts2"] = "A"
script.refIdGroupPairs["centurion_sphere_nchur"] = "A"
script.refIdGroupPairs["centurion_spider_nchur"] = "A"
script.refIdGroupPairs["centurion_steam"] = "A"
script.refIdGroupPairs["centurion_steam_exhibit"] = "A"
script.refIdGroupPairs["centurion_steam_hts"] = "A"
script.refIdGroupPairs["centurion_steam_nchur"] = "A"
script.refIdGroupPairs["clannfear"] = "A"
script.refIdGroupPairs["cliff racer"] = "A"
script.refIdGroupPairs["cliff racer_blighted"] = "A"
script.refIdGroupPairs["cliff racer_diseased"] = "A"
script.refIdGroupPairs["corprus_lame"] = "A"
script.refIdGroupPairs["corprus_stalker"] = "A"
script.refIdGroupPairs["daedroth"] = "A"
script.refIdGroupPairs["daedroth_az"] = "A"
script.refIdGroupPairs["daedroth_baladas"] = "A"
script.refIdGroupPairs["dreugh"] = "A"
script.refIdGroupPairs["dwarven ghost"] = "A"
script.refIdGroupPairs["guar"] = "A"
script.refIdGroupPairs["guar_feral"] = "A"
script.refIdGroupPairs["hunger"] = "A"
script.refIdGroupPairs["hunger_az_01"] = "A"
script.refIdGroupPairs["hunger_az_02"] = "A"
script.refIdGroupPairs["kagouti"] = "A"
script.refIdGroupPairs["kagouti_blighted"] = "A"
script.refIdGroupPairs["kagouti_diseased"] = "A"
script.refIdGroupPairs["kwama forager blighted"] = "A"
script.refIdGroupPairs["kwama forager"] = "A"
script.refIdGroupPairs["kwama forager_tb"] = "A"
script.refIdGroupPairs["kwama queen_abaesen"] = "A"
script.refIdGroupPairs["kwama queen_ahanibi"] = "A"
script.refIdGroupPairs["kwama queen_akimaes"] = "A"
script.refIdGroupPairs["kwama queen_eluba"] = "A"
script.refIdGroupPairs["kwama queen_eretammus"] = "A"
script.refIdGroupPairs["kwama queen_gnisis"] = "A"
script.refIdGroupPairs["kwama queen_hairat"] = "A"
script.refIdGroupPairs["kwama queen_hhem"] = "A"
script.refIdGroupPairs["kwama queen_madas"] = "A"
script.refIdGroupPairs["kwama queen_maesa"] = "A"
script.refIdGroupPairs["kwama queen_matus"] = "A"
script.refIdGroupPairs["kwama queen_panabanit"] = "A"
script.refIdGroupPairs["kwama queen_sarimisun"] = "A"
script.refIdGroupPairs["kwama queen_shurdan"] = "A"
script.refIdGroupPairs["kwama queen_sinamusa"] = "A"
script.refIdGroupPairs["kwama queen_zalkin"] = "A"
script.refIdGroupPairs["kwama warrior blighted"] = "A"
script.refIdGroupPairs["kwama warrior shurdan"] = "A"
script.refIdGroupPairs["kwama warrior"] = "A"
script.refIdGroupPairs["kwama worker blighted"] = "A"
script.refIdGroupPairs["kwama worker diseased"] = "A"
script.refIdGroupPairs["kwama worker entrance"] = "A"
script.refIdGroupPairs["kwama worker"] = "A"
script.refIdGroupPairs["mudcrab"] = "A"
script.refIdGroupPairs["mudcrab-diseased"] = "A"
script.refIdGroupPairs["mudcrab_hrmudcrabnest"] = "A"
script.refIdGroupPairs["netch_betty"] = "A"
script.refIdGroupPairs["netch_betty_ranched"] = "A"
script.refIdGroupPairs["netch_bull"] = "A"
script.refIdGroupPairs["netch_bull_ranched"] = "A"
script.refIdGroupPairs["nix-hound blighted"] = "A"
script.refIdGroupPairs["nix-hound"] = "A"
script.refIdGroupPairs["nix-hound_dampworm"] = "A"
script.refIdGroupPairs["ogrim titan"] = "A"
script.refIdGroupPairs["ogrim"] = "A"
script.refIdGroupPairs["ogrim_az"] = "A"
script.refIdGroupPairs["rat"] = "A"
script.refIdGroupPairs["rat_blighted"] = "A"
script.refIdGroupPairs["rat_diseased"] = "A"
script.refIdGroupPairs["scamp"] = "A"
script.refIdGroupPairs["scrib blighted"] = "A"
script.refIdGroupPairs["scrib diseased"] = "A"
script.refIdGroupPairs["scrib"] = "A"
script.refIdGroupPairs["shalk"] = "A"
script.refIdGroupPairs["shalk_blighted"] = "A"
script.refIdGroupPairs["shalk_diseased"] = "A"
script.refIdGroupPairs["skeleton archer"] = "A"
script.refIdGroupPairs["skeleton champion"] = "A"
script.refIdGroupPairs["skeleton warrior"] = "A"
script.refIdGroupPairs["skeleton"] = "A"
script.refIdGroupPairs["skeleton_weak"] = "A"
script.refIdGroupPairs["slaughterfish"] = "A"
script.refIdGroupPairs["slaughterfish_small"] = "A"
script.refIdGroupPairs["winged twilight"] = "A"
script.refIdGroupPairs["dremora"] = "B"
script.refIdGroupPairs["dremora_lord"] = "A"
script.refIdGroupPairs["golden saint"] = "A"
script.refIdGroupPairs["heart_akulakhan"] = "A"
script.refIdGroupPairs["dagoth_ur_2"] = "A"
script.refIdGroupPairs["dagoth_ur_1"] = "A"
script.refIdGroupPairs["dagoth_ur_2"] = "A"
script.refIdGroupPairs["bolvyn venim"] = "A"
script.refIdGroupPairs["calvario"] = "A"
script.refIdGroupPairs["x32_cre_kagiounalpha_q2"] = "A"
script.refIdGroupPairs["navil ienith"] = "A"
script.refIdGroupPairs["ranes ienith"] = "A"

-- Группа "B":
script.refIdGroupPairs["golden_saint_staada"] = "B"
script.refIdGroupPairs["RB_tier_1_8"] = "B"
script.refIdGroupPairs["Rb_tier_1_3"] = "B"
script.refIdGroupPairs["Rb_tier_1_15"] = "B"
script.refIdGroupPairs["RB_tier_1_14"] = "B"
script.refIdGroupPairs["RB_tier_1_11"] = "B"
script.refIdGroupPairs["RB_tier_1_10"] = "B"
script.refIdGroupPairs["RB_Dae_Cre_Devourer_01"] = "B"
script.refIdGroupPairs["RB_tier_1_13"] = "B"
script.refIdGroupPairs["RB_tier_1_12"] = "B"
script.refIdGroupPairs["Rb_tier_1_Seyda"] = "B"
script.refIdGroupPairs["RB_tier_2"] = "B"
script.refIdGroupPairs["RB_Tier_1_kwama warrio"] = "B"
script.refIdGroupPairs["draugr_aesliip"] = "B"
script.refIdGroupPairs["lich_barilzar"] = "B"
script.refIdGroupPairs["tr_m1_cr_i2_drekhva"] = "B"

-- Группа "C":
-- script.refIdGroupPairs["trebonius artorius"] = "C"
script.refIdGroupPairs["arsyn salas"] = "C"
script.refIdGroupPairs["gragull lleran"] = "C"
script.refIdGroupPairs["kwama worker_01"] = "C"
script.refIdGroupPairs["inganar"] = "C"
script.refIdGroupPairs["dro'zhirr"] = "C"

-- ======================== ФУНКЦИИ ========================

-- Создание записи о начальном положении актора
function script.CreateInitalActorEntry(initialCellDescription, uniqueIndex, refId, location)
    if script.actorsToResurrect[uniqueIndex] ~= nil then
        return
    end
    script.actorsToResurrect[uniqueIndex] = {
        deathCellDescription = nil,
        refId = string.lower(refId),
        resurrectCellDescription = initialCellDescription,
        resurrectLocation = tableHelper.deepCopy(location)
    }
end

-- Пометка ячейки смерти
function script.MarkActorDeathCell(cellDescription, uniqueIndex)
    script.actorsToResurrect[uniqueIndex].deathCellDescription = cellDescription
end

-- Получение времени воскрешения по refId
function script.GetActorResurrectTime(refId)
    local group = script.refIdGroupPairs[refId]
    return script.resurrectTimes[group]
end

-- Удаление трупа через заданный интервал
function script.RemoveDeadBody(uniqueIndex)
    local actorData = script.actorsToResurrect[uniqueIndex]
    if not actorData or not actorData.deathCellDescription then
        return
    end

    local deathCellDescription = actorData.deathCellDescription
    local cell = LoadedCells[deathCellDescription]
    if not cell then
        -- ячейка уже выгружена, труп исчез вместе с выгрузкой
        return
    end

    if not cell.data.objectData[uniqueIndex] then
        return
    end

    logicHandler.DeleteObjectForEveryone(deathCellDescription, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.death, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.actorList, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.container, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.equipment, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.position, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.spawn, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.statsDynamic, uniqueIndex)
    cell.data.objectData[uniqueIndex] = nil

    if #cell.visitors == 0 and deathCellDescription ~= actorData.resurrectCellDescription then
        logicHandler.UnloadCell(deathCellDescription)
    end
end

-- Воскрешение актора
function ResurrectActor(uniqueIndex)
    if logicHandler.GetConnectedPlayerCount() < 1 then return end
    local actorData = script.actorsToResurrect[uniqueIndex]
    if actorData == nil then return end
    local deathCellDescription = actorData.deathCellDescription
    if type(deathCellDescription) ~= "string" then
        script.actorsToResurrect[uniqueIndex] = nil
        return
    end
    local refId = actorData.refId
    local resurrectCellDescription = actorData.resurrectCellDescription
    local resurrectLocation = actorData.resurrectLocation
    local cell = LoadedCells[deathCellDescription] or logicHandler.LoadCell(deathCellDescription) or LoadedCells[deathCellDescription]
    logicHandler.DeleteObjectForEveryone(deathCellDescription, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.death, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.actorList, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.container, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.equipment, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.position, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.spawn, uniqueIndex)
    tableHelper.removeValue(cell.data.packets.statsDynamic, uniqueIndex)
    cell.data.objectData[uniqueIndex] = nil
    if deathCellDescription ~= resurrectCellDescription and #cell.visitors == 0 then
        logicHandler.UnloadCell(deathCellDescription)
    end
    cell = LoadedCells[resurrectCellDescription] or logicHandler.LoadCell(resurrectCellDescription) or LoadedCells[resurrectCellDescription]
    local newUniqueIndex = logicHandler.CreateObjectAtLocation(resurrectCellDescription, resurrectLocation, dataTableBuilder.BuildObjectData(refId), "spawn")
    script.CreateInitalActorEntry(resurrectCellDescription, newUniqueIndex, refId, resurrectLocation)
    script.actorsToResurrect[uniqueIndex] = nil
    if #cell.visitors == 0 then
        logicHandler.UnloadCell(deathCellDescription)
    end
end

-- Сохранение начальных позиций акторов при загрузке ячейки
function SaveInitialActorPositions(cellDescription)
    if type(cellDescription) ~= "string" or cellDescription == "" then return end
    local cell = LoadedCells[cellDescription] or logicHandler.LoadCell(cellDescription) or LoadedCells[cellDescription]
    cell:SaveActorPositions()
    local objectData = cell.data.objectData
    for _, uniqueIndex in ipairs(cell.data.packets.actorList) do
        if objectData[uniqueIndex] ~= nil and objectData[uniqueIndex].refId ~= nil and
            objectData[uniqueIndex].location ~= nil then
            script.CreateInitalActorEntry(cellDescription, uniqueIndex, objectData[uniqueIndex].refId,
                objectData[uniqueIndex].location)
        end
    end
    if #cell.visitors == 0 then
        logicHandler.UnloadCell(cellDescription)
    end
end

-- ======================== ОБРАБОТЧИКИ ========================

function script.OnServerPostInitHandler(eventStatus)
    script.actorsToResurrect = {}
end

function script.OnActorListHandler(eventStatus, pid, cellDescription, actors)
    tes3mp.StartTimer(tes3mp.CreateTimerEx("SaveInitialActorPositions", time.seconds(1), "s", cellDescription))
end

function script.OnPlayerAuthentifiedHandler(eventStatus, pid)
    if logicHandler.GetConnectedPlayerCount() > 1 then
        return
    end
    for uniqueIndex, actorData in pairs(script.actorsToResurrect) do
        if actorData.deathCellDescription ~= nil then
            local resurrectTime = script.GetActorResurrectTime(actorData.refId)
            tes3mp.StartTimer(tes3mp.CreateTimerEx("ResurrectActor", time.seconds(resurrectTime), "s", uniqueIndex))
        end
    end
end

function script.OnObjectSpawnHandler(eventStatus, pid, cellDescription, objects)
    for uniqueIndex, object in pairs(objects) do
        if object.summon == nil then
            script.CreateInitalActorEntry(cellDescription, uniqueIndex, object.refId, object.location)
        end
    end
end

function script.OnActorDeathHandler(eventStatus, pid, cellDescription, actors)
    local cell = LoadedCells[cellDescription]
    local unloadAtEnd = false
    if cell == nil then
        unloadAtEnd = true
        logicHandler.LoadCell(cellDescription)
        cell = LoadedCells[cellDescription]
    end
    for uniqueIndex, _ in pairs(actors) do
        local actorData = script.actorsToResurrect[uniqueIndex]
        if actorData ~= nil and actorData.deathCellDescription == nil and actorData.refId ~= nil then
            local resurrectTime = script.GetActorResurrectTime(actorData.refId)
            if resurrectTime ~= nil then
                script.MarkActorDeathCell(cellDescription, uniqueIndex)
                -- Запускаем таймер воскрешения
                tes3mp.StartTimer(tes3mp.CreateTimerEx("ResurrectActor", time.seconds(resurrectTime), "s", uniqueIndex))
                -- Запускаем таймер удаления трупа через 30 секунд
                tes3mp.StartTimer(tes3mp.CreateTimerEx("RemoveDeadBody", time.seconds(script.corpseRemovalDelay), "s", uniqueIndex))
            end
        end
    end
    if unloadAtEnd then
        logicHandler.UnloadCell(cellDescription)
    end
end

-- ======================== РЕГИСТРАЦИЯ СОБЫТИЙ ========================
customEventHooks.registerHandler("OnPlayerAuthentified", script.OnPlayerAuthentifiedHandler)
customEventHooks.registerHandler("OnServerPostInit", script.OnServerPostInitHandler)
customEventHooks.registerHandler("OnObjectSpawn", script.OnObjectSpawnHandler)
customEventHooks.registerHandler("OnActorDeath", script.OnActorDeathHandler)
customEventHooks.registerHandler("OnActorList", script.OnActorListHandler)