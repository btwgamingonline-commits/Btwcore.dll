local InstanceDungeon = {}
local pendingBuff = {}        -- [instancedCell] = { buffs = ..., pid = ... }
local teamGroup = require("custom.teamGroup")
local summonedCreatures = {}
local playerInstanceInfo = {}   -- [pid] = { instanceId, groupKey, instancedCell } музыка
local invitationTimers = {}   -- [targetPid] = timerId
local invitationTokens230 = {}
local timerSerial230=0
local function nextTimerToken230()
    timerSerial230=timerSerial230%2147483646+1
    return timerSerial230
end
local function retireTimer230(id)
    if id==nil then return end
    local timers=rawget(_G,"BTWTimerCompat230")
    if timers then timers.Retire(id) elseif tes3mp.StopTimer then pcall(tes3mp.StopTimer,id) end
end
local function startTimer230(callback,delay,types,...)
    local id=tes3mp.CreateTimerEx(callback,delay,types,...)
    if type(id)~="number" or id<0 then return nil end
    tes3mp.StartTimer(id);return id
end
local function onceTimer230(callback,delay,types,...)
    local timers=rawget(_G,"BTWTimerCompat230")
    if timers and timers.installed then
        local id=timers.Once(callback,delay,types,...)
        return type(id)=="number" and id>=0 and id or nil
    end
    return startTimer230(callback,delay,types,...)
end
local function liveOwner230(pid,owner)
    return owner~=nil and Players[pid]==owner and owner:IsLoggedIn()
end
local function captureOwners230(participants)
    local owners={}
    for pid in pairs(participants or {}) do if Players[pid] then owners[pid]=Players[pid] end end
    return owners
end
local sphereDropSpells = {    -- Шанс дропа сфер с обычных мобов
    ["o_s_sphere_1"] = 5,     -- +5%
    ["o_s_sphere_2"] = 10,
    ["o_s_sphere_3"] = 15,
    ["o_s_sphere_4"] = 20,
    ["o_s_sphere_5"] = 25,
    ["o_s_sphere_6"] = 30,
    ["o_s_sphere_7"] = 35,
    ["o_s_sphere_8"] = 40,
    ["o_s_sphere_9"] = 45,
    ["o_s_sphere_10"] = 50  -- +50%
}

local function getSphereDropBonus(pid)
    local player = Players[pid]
    if not player or not player.data.spellbook then return 0 end
    local maxBonus = 0
    for spellId, bonus in pairs(sphereDropSpells) do
        if tableHelper.containsValue(player.data.spellbook, spellId) and bonus > maxBonus then
            maxBonus = bonus
        end
    end
    return maxBonus
end

-- ========== ТАБЛИЦЫ ВАЛЮТ (из Craft.lua) ==========
local currencyNames = {
    ["gold_001"]                  = "Дрейков",
    ["clas_pieces"]               = "Обрывков двемеров",
    ["w_wave_orb"]                = "Золотых сфер",
    ["arm_orb"]                   = "Кристалл магии",
    ["aaa_nerevar_fallen_39_2"]   = "Сфер испытаний",
    ["aaa_nerevar_fallen_life_2"] = "Сфера кулачного боя",
    ["aaa_nerevar_fallen_2_2"]    = "Сфера защиты",
    ["aaa_nerevar_fallen_3_2"]    = "Сфера изменения",
    ["aaa_nerevar_fallen_4_2"]    = "Сфера акробатики",
    ["aaa_nerevar_fallen_5_2"]    = "Сфера лёгкой брони",
    ["aaa_nerevar_fallen_6_2"]    = "Сфера коротких клинков",
    ["aaa_nerevar_fallen_7_2"]    = "Сфера меткости",
    ["aaa_nerevar_fallen_8_2"]    = "Сфера торговли",
    ["aaa_nerevar_fallen_9_2"]    = "Сфера красноречия",
    ["aaa_nerevar_fallen_20_2"]   = "Сфера кузнечного дела",
    ["aaa_nerevar_fallen_21_2"]   = "Сфера средней брони",
    ["aaa_nerevar_fallen_22_2"]   = "Сфера тяжёлой брони",
    ["aaa_nerevar_fallen_23_2"]   = "Сфера дробящего оружия",
    ["aaa_nerevar_fallen_24_2"]   = "Сфера длинных клинков",
    ["aaa_nerevar_fallen_25_2"]   = "Сфера секир",
    ["aaa_nerevar_fallen_26_2"]   = "Сфера копья",
    ["aaa_nerevar_fallen_27_2"]   = "Сфера атлетики",
    ["aaa_nerevar_fallen_28_2"]   = "Сфера зачарования",
    ["aaa_nerevar_fallen_29_2"]   = "Сфера разрушения",
    ["aaa_nerevar_fallen_30_2"]   = "Сфера иллюзии",
    ["aaa_nerevar_fallen_31_2"]   = "Сфера колдовства",
    ["aaa_nerevar_fallen_32_2"]   = "Сфера мистицизма",
    ["aaa_nerevar_fallen_33_2"]   = "Сфера восстановления",
    ["aaa_nerevar_fallen_34_2"]   = "Сфера алхимии",
    ["aaa_nerevar_fallen_35_2"]   = "Сфера бездоспешного боя",
    ["aaa_nerevar_fallen_36_2"]   = "Сфера взлома",
    ["aaa_nerevar_fallen_38_2"]   = "Сфера скрытности"
}

local salvageCurrencies = {
    { id = "gold_001",                baseMin = 10, baseMax = 100, skillDiv = 50,  maxBonus = 50, chance = 100, baseChance = 100, chancePerSkill = 0 },
    { id = "clas_pieces",             baseMin = 1,  baseMax = 2,   skillDiv = 200, maxBonus = 2,  chance = 100, baseChance = 2,   chancePerSkill = 0.015 },
    { id = "w_wave_orb",              baseMin = 1,  baseMax = 1,   skillDiv = 400, maxBonus = 1,  chance = 100, baseChance = 1,   chancePerSkill = 0.008 },
    { id = "aaa_nerevar_fallen_39_2", baseMin = 1,  baseMax = 1,   skillDiv = 500, maxBonus = 1,  chance = 100, baseChance = 0.5, chancePerSkill = 0.004 },
    { id = "arm_orb",                 baseMin = 1,  baseMax = 1,   skillDiv = 500, maxBonus = 1,  chance = 100, baseChance = 0.5, chancePerSkill = 0.001 },
    -- малые сферы (перечислены для выдачи)
    { id = "aaa_nerevar_fallen_life_2", baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_2_2",   baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_3_2",   baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_4_2",   baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_5_2",   baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_6_2",   baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_7_2",   baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_8_2",   baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_9_2",   baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_20_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_21_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_22_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_23_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_24_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_25_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_26_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_27_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_28_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_29_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_30_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_31_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_32_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_33_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_34_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_35_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_36_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
    { id = "aaa_nerevar_fallen_38_2",  baseMin = 1, baseMax = 1, skillDiv = 9999, maxBonus = 0, chance = 100, baseChance = 2, chancePerSkill = 0.01 },
}


-- ========== УСИЛЕНИЕ МОНСТРОВ ==========
local buffLevels = {
    [0] = nil,
    [1] = {
        { id = 3,   magnitude = 200,    duration = 999 },  --- щит
		{ id = 42,  magnitude = 50,     duration = 999 },  --- светоч
		{ id = 117, magnitude = 50,     duration = 999 },  --- атак
        { id = 80,  magnitude = 5000,   duration = 999 },  --- хп
        { id = 75,  magnitude = 20,     duration = 999 },  --- рег
		{ id = 10,  magnitude = 20,     duration = 999 },  --- lev
		{ id = 40,  magnitude = 30,     duration = 999 },  --- ham
        { id = 99,  magnitude = 50,     duration = 999 },  --- paralyz
		{ id = 90,  magnitude =  90,    duration = 999 },  --- fire
		{ id = 91,  magnitude =  90,    duration = 999 },  --- frost
        { id = 92,  magnitude =  90,    duration = 999 },  --- light
		{ id = 97,  magnitude =  90,    duration = 999 },  --- pois
		{ id = 93,  magnitude =  30,    duration = 999 },  --- mag res
    },
    [5] = {
        { id = 3,   magnitude =  800,  duration = 999 },  --- щит
		{ id = 42,  magnitude =  90,    duration = 999 },  --- светоч
		{ id = 117, magnitude =  100,   duration = 999 },  --- атак
        { id = 80,  magnitude =  50000, duration = 999 },  --- хп
        { id = 75,  magnitude =  60,    duration = 999 },  --- рег
		{ id = 10,  magnitude =  60,    duration = 999 },  --- lev
		{ id = 40,  magnitude =  50,    duration = 999 },  --- ham
        { id = 99,  magnitude =  80,    duration = 999 },  --- paralyz
		{ id = 90,  magnitude =  150,   duration = 999 },  --- fire
		{ id = 91,  magnitude =  150,   duration = 999 },  --- frost
        { id = 92,  magnitude =  150,   duration = 999 },  --- light
		{ id = 97,  magnitude =  150,   duration = 999 },  --- pois
		{ id = 93,  magnitude =  40,    duration = 999 },  --- mag res
    },
    [10] = {
        { id = 3,   magnitude = 2000,   duration = 999 },  --- щит
		{ id = 42,  magnitude = 200,    duration = 999 },  --- светоч
		{ id = 117, magnitude = 200,    duration = 999 },  --- атак
        { id = 80,  magnitude = 180000, duration = 999 },  --- хп
        { id = 75,  magnitude = 200,    duration = 999 },  --- рег
		{ id = 10,  magnitude = 200,    duration = 999 },  --- lev
		{ id = 40,  magnitude = 200,    duration = 999 },  --- ham
        { id = 99,  magnitude = 95,     duration = 999 },  --- paralyz
		{ id = 90,  magnitude =  150,   duration = 999 },  --- fire
		{ id = 91,  magnitude =  150,   duration = 999 },  --- frost
        { id = 92,  magnitude =  150,   duration = 999 },  --- light
		{ id = 97,  magnitude =  150,   duration = 999 },  --- pois
		{ id = 93,  magnitude =  60,    duration = 999 },  --- mag res
    },
}

-- Функция добавления эффектов актору (скопируйте из NecromancerSummons.lua)
local function addEffectToActor(pid, cellDescription, uniqueIndex, effectArray)
    if (pid == nil or (Players[pid] and Players[pid]:IsLoggedIn())) and uniqueIndex and effectArray then
        local cell = LoadedCells[cellDescription]
        if cell then
            local obj = cell.data.objectData[uniqueIndex]
            if obj then
                if not obj.spellsActive then obj.spellsActive = {} end
                for sid, sdata in pairs(effectArray) do obj.spellsActive[sid] = sdata end
                local auth = cell:GetAuthority() or pid
                if type(auth) ~= "number" then return end
                tes3mp.ClearActorList()
                tes3mp.SetActorListPid(auth)
                tes3mp.SetActorListCell(cellDescription)
                local parts = uniqueIndex:split("-")
                tes3mp.SetActorRefNum(parts[1])
                tes3mp.SetActorMpNum(parts[2])
                local copy = tableHelper.deepCopy(effectArray)
                packetBuilder.AddActorSpellsActive(uniqueIndex, copy, enumerations.spellbook.ADD)
                tes3mp.SendActorSpellsActiveChanges()
                tableHelper.insertValueIfMissing(cell.data.packets.spellsActive, uniqueIndex)
            end
        end
    end
end

local function BuffAllNPCsInCell(cell, buffs, pid)
    if not buffs or not cell or not cell.data.objectData then return end
    for uid, obj in pairs(cell.data.objectData) do
        -- Применяем ко всем объектам, которые являются акторами
        -- Вместо сложной проверки можно использовать obj.actor == true, но если поля нет,
        -- попробуйте obj.refId и тип объекта. Для простоты применяем ко всем.
        local effectArray = {}
        for _, buff in ipairs(buffs) do
            table.insert(effectArray, {
                id = buff.id, magnitude = buff.magnitude,
                duration = buff.duration, timeLeft = buff.duration, arg = -1
            })
        end
        addEffectToActor(pid, cell.description, uid,
            { ["instance_buff"] = {{ displayName = "InstanceBuff", stackingState = true, effects = effectArray }} })
    end
end

-- ========== ОПРЕДЕЛЕНИЕ УРОВНЯ СИЛЫ ==========
-- Теперь берётся МИНИМАЛЬНОЕ здоровье среди участников
local function GetGroupPowerLevel(participants)
    local minHealth = math.huge
    for pid in pairs(participants) do
        if Players[pid] and Players[pid]:IsLoggedIn() then
            local base = tes3mp.GetHealthBase(pid) or 0
            if base < minHealth then minHealth = base end
        end
    end
    if minHealth == math.huge then return 0 end
    if minHealth <= 100 then return 0
    elseif minHealth <= 200 then return 1
    elseif minHealth <= 500 then return 5
    else return 10 end
end

-- ========== КОНФИГУРАЦИЯ ИНСТАНСОВ ==========
local instances = {
    [1] = {
        name = "Аддамасартус",
        entranceRefId = "!instance_entrance_1",
        cells = { "Addamasartus" },
        startCell = "Addamasartus",
        spawnPoint = { posX = 1280, posY = 992, posZ = 3493, rotX = 0, rotZ = 0 },
        bossRefId = "instance_boss_1",
        radius = 80
    }
}

-- Хранилище групп для каждого инстанса: instanceId -> { groupKey = { members, groupKey } }
local instanceGroups = {}   -- [instanceId] = { [groupKey] = { members = {}, groupKey = groupKey } }
local instanceCells = {}    -- [instanceId][groupKey][baseCell] = instancedCell
local pendingEnter = {}
local invitationData = {}
local pendingTeleport = {}

local function GetName(pid)
    return Players[pid] and string.lower(Players[pid].accountName) or ""
end

local function GetNearbyPlayers(pid, radius)
    local nearby = {}
    local px, py, pz = tes3mp.GetPosX(pid), tes3mp.GetPosY(pid), tes3mp.GetPosZ(pid)
    for targetPid, player in pairs(Players) do
        if targetPid ~= pid and player:IsLoggedIn() then
            local dist = math.sqrt((px-tes3mp.GetPosX(targetPid))^2 +
                (py-tes3mp.GetPosY(targetPid))^2 +
                (pz-tes3mp.GetPosZ(targetPid))^2)
            if dist <= radius then table.insert(nearby, targetPid) end
        end
    end
    return nearby
end

local function CreateInstancedCell(instanceId, baseCell, groupKey)
    local instancedCell = baseCell .. " - Instance for " .. groupKey
    for pid in pairs(instanceGroups[instanceId][groupKey].members) do
        if Players[pid] and Players[pid]:IsLoggedIn() then
            tes3mp.ClearRecords()
            tes3mp.SetRecordType(enumerations.recordType["CELL"])
            packetBuilder.AddCellRecord(instancedCell, { baseId = baseCell })
            tes3mp.SendRecordDynamic(pid, false, false)
        end
    end
    return instancedCell
end

local function GetInstancedCell(instanceId, baseCell, groupKey)
    if not instanceCells[instanceId][groupKey] then
        instanceCells[instanceId][groupKey] = {}
    end
    if not instanceCells[instanceId][groupKey][baseCell] then
        instanceCells[instanceId][groupKey][baseCell] =
            CreateInstancedCell(instanceId, baseCell, groupKey)
    end
    return instanceCells[instanceId][groupKey][baseCell]
end

-- ========== ТЕЛЕПОРТАЦИЯ ==========
local function TeleportParticipants(instanceId, participants)
    local inst = instances[instanceId]
    if not inst then return end
    local finalParticipants = {}     -- Фильтруем только онлайн-игроков
    for pid in pairs(participants) do
        if Players[pid] and Players[pid]:IsLoggedIn() then
            finalParticipants[pid] = true
        end
    end
    if next(finalParticipants) == nil then return end -- нет валидных игроков
    local firstPid = next(finalParticipants)
    local count = 0
    for _ in pairs(finalParticipants) do count = count + 1 end
    if teamGroup.CreateGroup then     -- Создание реальной группы (все участники объединяются)
        teamGroup.CreateGroup(firstPid)
    end
    if count > 1 then
        for pid in pairs(finalParticipants) do
            if pid ~= firstPid then
                if teamGroup.RegisterGroup then
                    teamGroup.RegisterGroup(firstPid, pid)
                end
            end
        end
    end
    local groupKey = GetName(firstPid) .. "-" .. os.time()
    if not instanceGroups[instanceId] then instanceGroups[instanceId] = {} end
    instanceGroups[instanceId][groupKey] = { members = {}, groupKey = groupKey }
    if not instanceCells[instanceId] then instanceCells[instanceId] = {} end
    if not instanceCells[instanceId][groupKey] then instanceCells[instanceId][groupKey] = {} end
    for pid in pairs(finalParticipants) do
        if Players[pid] and Players[pid]:IsLoggedIn() then
            instanceGroups[instanceId][groupKey].members[pid] = true
        end
    end
    local instancedCell = GetInstancedCell(instanceId, inst.startCell, groupKey)
    local powerLevel = GetGroupPowerLevel(finalParticipants)
    if pendingTeleport[firstPid] then retireTimer230(pendingTeleport[firstPid].timer) end
    pendingTeleport[firstPid] = {
        instanceId = instanceId,
        participants = tableHelper.deepCopy(finalParticipants),
        instancedCell = instancedCell,
        pos = inst.spawnPoint,
        powerLevel = powerLevel,
        buffs = buffLevels[powerLevel],
        groupKey = groupKey,
        owner=Players[firstPid],owners=captureOwners230(finalParticipants),
        token=nextTimerToken230()
    }
    local entry=pendingTeleport[firstPid]
    entry.timer=onceTimer230("DelayedInstanceTeleport",time.seconds(3),"ii",firstPid,entry.token)
    if not entry.timer then pendingTeleport[firstPid]=nil;return end
    for pid in pairs(finalParticipants) do
        if Players[pid] and Players[pid]:IsLoggedIn() then
            tes3mp.SendMessage(pid, "Вы войдете через 3 секунды...\n", false)
        end
    end
end

-- ========== ОБРАБОТЧИКИ ПРИГЛАШЕНИЙ ==========
local function stopInvitationTimer(targetPid)
    if invitationTimers[targetPid] then
        retireTimer230(invitationTimers[targetPid])
        invitationTimers[targetPid] = nil
    end
    invitationTokens230[targetPid]=nil
end

local function checkInvitationCompletion(inviterPid)
    local invData = invitationData[inviterPid]
    if not invData then return end
    if not liveOwner230(inviterPid,invData.owner) then
        for targetPid in pairs(invData.pending)do stopInvitationTimer(targetPid)end
        invitationData[inviterPid]=nil;return
    end
    for pid in pairs(invData.participants) do     -- Убираем из participants вышедших игроков
        if not liveOwner230(pid,invData.owners[pid]) then
            invData.participants[pid] = nil
            invData.owners[pid]=nil
        end
    end
    local acceptedCount = 0     -- Считаем согласившихся
    for pid in pairs(invData.participants) do
        if Players[pid] and Players[pid]:IsLoggedIn() then
            acceptedCount = acceptedCount + 1
        end
    end
    if acceptedCount >= 4 then     -- Если набралось 4 согласия, телепортируем немедленно
        for targetPid in pairs(invData.pending) do         -- Останавливаем все таймеры приглашений
            stopInvitationTimer(targetPid)
        end
        local finalParticipants = {}
        for pid in pairs(invData.participants) do
            if Players[pid] and Players[pid]:IsLoggedIn() then
                finalParticipants[pid] = true
            end
        end
        TeleportParticipants(invData.instanceId, finalParticipants)
        invitationData[inviterPid] = nil
    else
        if not next(invData.pending) then         -- Если все приглашения обработаны (pending пуст) и есть хоть один участник
            if acceptedCount > 0 then
                local finalParticipants = {}
                for pid in pairs(invData.participants) do
                    if Players[pid] and Players[pid]:IsLoggedIn() then
                        finalParticipants[pid] = true
                    end
                end
                TeleportParticipants(invData.instanceId, finalParticipants)
            end
            invitationData[inviterPid] = nil
        end
    end
end

function InvitationTimeoutTarget(inviterPid, targetPid, token) -- Таймер таймаута для конкретного приглашения
    local invData = invitationData[inviterPid]
    if not invData or not invData.pending[targetPid] or invitationTokens230[targetPid]~=token then return end
    invData.pending[targetPid] = nil
    stopInvitationTimer(targetPid)
    checkInvitationCompletion(inviterPid)     -- Проверяем, не завершилась ли обработка
end

function BuffInstanceRetry(pid, instancedCell, token)
    local data = pendingBuff[instancedCell]
    if not data or data.token~=token or data.pid~=pid then return end
    if not liveOwner230(pid,data.owner) or data.attempts>=15 then
        pendingBuff[instancedCell]=nil;retireTimer230(data.timer);return
    end
    if LoadedCells[instancedCell] then
        pendingBuff[instancedCell] = nil
        retireTimer230(data.timer)
        BuffAllNPCsInCell(LoadedCells[instancedCell], data.buffs, data.pid)
    else         -- Повторная попытка через секунду
        data.attempts=data.attempts+1
        tes3mp.RestartTimer(data.timer,time.seconds(1))
    end
end

function DelayedInstanceTeleport(pid,token)
    local data = pendingTeleport[pid]
    if not data or data.token~=token then return end
    pendingTeleport[pid] = nil
    retireTimer230(data.timer)
    if not liveOwner230(pid,data.owner) then return end
    local firstPid = pid
    local participants = data.participants
    local instancedCell = data.instancedCell
    local pos = data.pos
    local powerLevel = data.powerLevel
    local buffs = data.buffs
    local groupKey = data.groupKey
    if Players[firstPid] and Players[firstPid]:IsLoggedIn() then     -- Телепортируем лидера
        tes3mp.SetCell(firstPid, instancedCell)
        tes3mp.SendCell(firstPid)
        tes3mp.SetPos(firstPid, pos.posX, pos.posY, pos.posZ)
        tes3mp.SetRot(firstPid, pos.rotX, pos.rotZ)
        tes3mp.SendPos(firstPid)
    end
    for targetPid in pairs(participants) do     -- Остальных к лидеру
        if targetPid ~= firstPid and liveOwner230(targetPid,data.owners[targetPid]) then
            logicHandler.TeleportToPlayer(targetPid, targetPid, firstPid)
        end
    end
    if LoadedCells[instancedCell] then
        BuffAllNPCsInCell(LoadedCells[instancedCell], buffs, firstPid)
    else
        if pendingBuff[instancedCell] then retireTimer230(pendingBuff[instancedCell].timer) end
        local pending={buffs=buffs,pid=firstPid,owner=data.owner,attempts=0,token=nextTimerToken230()}
        pendingBuff[instancedCell]=pending
        pending.timer=startTimer230("BuffInstanceRetry",time.seconds(1),"isi",firstPid,instancedCell,pending.token)
        if not pending.timer then pendingBuff[instancedCell]=nil end
    end
    for targetPid in pairs(participants) do
        if liveOwner230(targetPid,data.owners[targetPid]) then
		    tes3mp.PlaySpeech(targetPid, "doorw1.wav")
		    tes3mp.SendMessage(targetPid, color.Red .. string.format("Сила монстров: %d.\n", powerLevel), false)
        end
    end
end

-- Присоединение к существующему инстансу
local function JoinExistingInstance(pid, instanceId, groupKey)
    local inst = instances[instanceId]
    local group = instanceGroups[instanceId] and instanceGroups[instanceId][groupKey]
    if not inst or not group then return end
    local leaderPid = nil                      -- Найдём лидера (первого, кто сейчас в группе и онлайн)
    for memberPid in pairs(group.members) do
        if Players[memberPid] and Players[memberPid]:IsLoggedIn() then
            leaderPid = memberPid
            break
        end
    end
    if not leaderPid then return end
    local baseCell = inst.startCell                        -- Отправляем запись ячейки
    local instancedCell = GetInstancedCell(instanceId, baseCell, groupKey)
    tes3mp.ClearRecords()
    tes3mp.SetRecordType(enumerations.recordType["CELL"])
    packetBuilder.AddCellRecord(instancedCell, { baseId = baseCell })
    tes3mp.SendRecordDynamic(pid, false, false)
    logicHandler.TeleportToPlayer(pid, pid, leaderPid)     -- Телепортируем к лидеру
    group.members[pid] = true
    local currentPowerLevel = GetGroupPowerLevel(group.members)
    local currentBuffs = buffLevels[currentPowerLevel]
    if LoadedCells[instancedCell] then
        BuffAllNPCsInCell(LoadedCells[instancedCell], currentBuffs, leaderPid)
    end
    tes3mp.SendMessage(pid, string.format("Вы присоединились к инстансу \"%s\".\n", inst.name), false)
end

-- ========== НАГРАДЫ ==========
local function GrantBossReward(pid, multiplier)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    local obtained = {}
    local maxOtherItems = 4 * multiplier
    for _, c in ipairs(salvageCurrencies) do
        local chance = c.chance
        if c.id ~= "gold_001" then
            chance = math.min(95, c.baseChance + 1000 * c.chancePerSkill)
        end
        if math.random(100) <= chance then
            local amount = math.random(c.baseMin, c.baseMax) * multiplier
            inventoryHelper.addItem(player.data.inventory, c.id, amount)
            player:LoadItemChanges({{ refId = c.id, count = amount, charge = -1 }}, enumerations.inventory.ADD)
            table.insert(obtained, { name = currencyNames[c.id] or c.id, amount = amount })
        end
    end
    player:QuicksaveToDrive()
    if #obtained > 0 then
        local msg = ""
        for _, o in ipairs(obtained) do
            msg = msg .. o.amount .. " " .. o.name .. " - в вашем рюкзаке.\n"
        end
        tes3mp.MessageBox(pid, -1, msg)
    end
end

local function GrantTrashMobReward(pid, count)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    local spheres = {}
    for id in pairs(currencyNames) do
        if string.find(id, "^aaa_nerevar_fallen_") and id ~= "aaa_nerevar_fallen_39_2" then
            table.insert(spheres, id)
        end
    end
    local obtained = {}  -- для хранения названий
    for i = 1, count do
        local refId = spheres[math.random(#spheres)]
        local newItem = { refId = refId, count = 1, charge = -1, enchantmentCharge = -1, soul = "" }
        table.insert(player.data.inventory, newItem)
        player:LoadItemChanges({newItem}, enumerations.inventory.ADD)
        table.insert(obtained, currencyNames[refId] or refId)
    end
    player:QuicksaveToDrive()
    if #obtained > 0 then
        local msg = "Вы получаете: " .. table.concat(obtained, ", ") .. ".\n"
        tes3mp.MessageBox(pid, -1, msg)
    end
    tes3mp.PlaySpeech(pid, "levelup.wav")
end

-- ========== АКТИВАЦИЯ ВХОДА ==========
customEventHooks.registerValidator("OnObjectActivate", function(eventStatus, pid, cellDescription, objects, players)
    for _, obj in pairs(objects) do
        for instanceId, inst in pairs(instances) do
            if obj.refId == inst.entranceRefId then     -- Проверка, не находится ли уже в инстансе
                local currentCell = tes3mp.GetCell(pid)
                for groupKey, group in pairs(instanceGroups[instanceId] or {}) do
                    if group.members[pid] and instanceCells[instanceId] and instanceCells[instanceId][groupKey] then
                        for _, instCell in pairs(instanceCells[instanceId][groupKey]) do
                            if currentCell == instCell then
                                tes3mp.MessageBox(pid, -1, "Вы уже находитесь в этом инстансе.\n")
                                return customEventHooks.makeEventStatus(false, false)
                            end
                        end
                    end
                end
                local participants = { [pid] = true }  -- Определяем участников из реальной группы
                local group = teamGroup.getGroupData and teamGroup.getGroupData(pid) or {}
                if group and next(group) ~= nil then
                    for memberName in pairs(group) do
                        for p, pl in pairs(Players) do
                            if string.lower(pl.accountName) == string.lower(memberName) and pl:IsLoggedIn() then
                                participants[p] = true
                                break
                            end
                        end
                    end
                end
                if tableHelper.getCount(participants) > 1 then
                    pendingEnter[pid] = { instanceId = instanceId, participants = participants, mode = "group",owner=Players[pid],owners=captureOwners230(participants) }
                    tes3mp.CustomMessageBox(pid, 100000 + instanceId,
                        string.format("Войти в инстанс \"%s\" вместе с группой?", inst.name),
                        "Да;Нет")
                else
                    pendingEnter[pid] = { instanceId = instanceId, participants = participants, mode = "solo",owner=Players[pid] }
                    tes3mp.CustomMessageBox(pid, 100000 + instanceId,
                        string.format("Войти в инстанс \"%s\"? Хотите позвать авантюристов рядом?", inst.name),
                        "Идти одному;Позвать авантюристов;Отказаться")
                end
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end
    return eventStatus
end)

-- ========== GUI ==========
customEventHooks.registerHandler("OnGUIAction", function(eventStatus, pid, idGui, data)
    if idGui >= 100001 and idGui <= 100003 then
        local pending = pendingEnter[pid]
        if not pending or not liveOwner230(pid,pending.owner) then pendingEnter[pid]=nil;return customEventHooks.makeEventStatus(false,false) end
        pendingEnter[pid] = nil
        local choice = tonumber(data)
        if pending.mode == "solo" then
            if choice == 0 then
                TeleportParticipants(pending.instanceId, { [pid] = true })
            elseif choice == 1 then
                local nearby = GetNearbyPlayers(pid, instances[pending.instanceId].radius)
                if #nearby == 0 then
                    tes3mp.SendMessage(pid, color.Red .. "Рядом нет игроков.\n", false)
                    TeleportParticipants(pending.instanceId, { [pid] = true })
                else
                    if invitationData[pid] then
                        for targetPid in pairs(invitationData[pid].pending) do stopInvitationTimer(targetPid) end
                    end
                    invitationData[pid] = {
                        instanceId = pending.instanceId,
                        participants = { [pid] = true },
                        pending = {},owner=Players[pid],owners={[pid]=Players[pid]}
                    }
                    -- Отправляем приглашения не более чем 3 игрокам (чтобы итог ≤4)
                    for i, targetPid in ipairs(nearby) do
                        if i > 3 then break end
                        if not invitationTimers[targetPid] and Players[targetPid] and Players[targetPid]:IsLoggedIn() then
                        local token=nextTimerToken230()
                        local timerId=onceTimer230("InvitationTimeoutTarget",time.seconds(10),"iii",pid,targetPid,token)
                        if timerId then
                        invitationData[pid].pending[targetPid] = Players[targetPid]
                        invitationTimers[targetPid]=timerId;invitationTokens230[targetPid]=token
                        tes3mp.SendMessage(targetPid, color.Blue .. string.format("%s приглашает вас в инстанс \"%s\".", Players[pid].accountName, instances[pending.instanceId].name) .. "\n", false)
                        tes3mp.CustomMessageBox(targetPid, 200000 + pid, "Принять приглашение?", "Да;Нет")
                        -- Запускаем таймер таймаута на 10 секунд
                        end
                        end
                    end
                    checkInvitationCompletion(pid)
                    tes3mp.SendMessage(pid, color.Blue .. "Приглашения разосланы. Ожидание...\n")
                end
            end
        elseif pending.mode == "group" then
            if choice == 0 then
                local participants={}
                for targetPid in pairs(pending.participants or {})do
                    if liveOwner230(targetPid,pending.owners[targetPid])then participants[targetPid]=true end
                end
                if next(participants)then TeleportParticipants(pending.instanceId,participants)end
            end
        end
        return customEventHooks.makeEventStatus(false, false)
    end
    if idGui >= 200000 and idGui <= 299999 then    -- Обработка ответа на приглашение
        local inviterPid = idGui - 200000
        local invData = invitationData[inviterPid]
        if invData and liveOwner230(inviterPid,invData.owner) and
            liveOwner230(pid,invData.pending[pid]) then
            stopInvitationTimer(pid)               -- Останавливаем таймер этого приглашения
            invData.pending[pid] = nil
            if tonumber(data) == 0 then
                invData.participants[pid] = true
                invData.owners[pid]=Players[pid]
            end
            checkInvitationCompletion(inviterPid)  -- Проверяем, не завершилась ли обработка (достигнуто 4 согласия или все ответили)
        end
        return customEventHooks.makeEventStatus(false, false)
    end
end)

-- Обработка смерти NPC
customEventHooks.registerHandler("OnActorDeath", function(eventStatus, pid, cellDescription, actors)
    for instanceId, groups in pairs(instanceGroups) do
        for groupKey, group in pairs(groups) do
            if instanceCells[instanceId] and instanceCells[instanceId][groupKey] then
                local isInstanceCell = false
                for _, instCell in pairs(instanceCells[instanceId][groupKey]) do
                    if instCell == cellDescription then isInstanceCell = true break end
                end
                if isInstanceCell then
                    local inst = instances[instanceId]
                    for uid, actor in pairs(actors) do
                        local refId = actor.refId or ""
                        local isInstanceMob = (refId:sub(1, 9) == "instance_") or (refId == inst.bossRefId)
                        if isInstanceMob then
                            if refId == inst.bossRefId then
                                -- Награда за босса (всем участникам)
                                local powerLevel = GetGroupPowerLevel(group.members)
                                local multiplier = 1
                                if powerLevel == 5 then multiplier = 2
                                elseif powerLevel == 10 then multiplier = 3 end
                                for memberPid in pairs(group.members) do
                                    if Players[memberPid] and Players[memberPid]:IsLoggedIn() then
                                        GrantBossReward(memberPid, multiplier)
                                    end
                                end
                             else
                                -- Награда за обычного моба (всем в ячейке, с учётом бонуса от заклинаний)
                                local powerLevel = GetGroupPowerLevel(group.members)
                                local sphereCount = 2
                                if powerLevel == 5 then sphereCount = 4
                                elseif powerLevel == 10 then sphereCount = 5 end
                                for memberPid in pairs(group.members) do
                                        if Players[memberPid] and Players[memberPid]:IsLoggedIn() 
                                           and tes3mp.GetCell(memberPid) == cellDescription then
                                            local baseChance = 25
                                            local bonus = getSphereDropBonus(memberPid)
                                            local chance = baseChance + bonus
                                            if math.random(100) <= chance then
                                                GrantTrashMobReward(memberPid, sphereCount)
                                            end
                                         end
                                 end
                            end
                        end
                        -- Удаляем тело в любом случае
                        local cell = LoadedCells[cellDescription]
                        if cell then
                            logicHandler.DeleteObjectForEveryone(cellDescription, uid)
                            cell:DeleteObjectData(uid)
                            cell:QuicksaveToDrive()
                        end
                    end
                end
            end
        end
    end
end)
-- ========== ОБРАБОТКА СМЕНЫ МУЗЫКИ ==========
customEventHooks.registerHandler("OnPlayerCellChange", function(eventStatus, pid, playerPacket, previousCellDescription)
    local info = playerInstanceInfo[pid]
    if not info then return end

    local currentCell = playerPacket.location.cell
    local isStillInInstance = false

    if instanceCells[info.instanceId] and instanceCells[info.instanceId][info.groupKey] then
        for _, instCell in pairs(instanceCells[info.instanceId][info.groupKey]) do
            if currentCell == instCell then
                isStillInInstance = true
                break
            end
        end
    end

    if not isStillInInstance then
        StopMusic(pid)
        playerInstanceInfo[pid] = nil
    end
end)
-- ========== ОБРАБОТКА ВЫХОДА ИГРОКА ==========
customEventHooks.registerHandler("OnPlayerDisconnect", function(eventStatus, pid)
    if invitationData[pid] then                                 -- Если игрок был инициатором приглашений
        for targetPid in pairs(invitationData[pid].pending) do  -- Отменяем все его таймеры и приглашения
            stopInvitationTimer(targetPid)
        end
        invitationData[pid] = nil
    end
    for inviterPid, invData in pairs(invitationData) do         -- Если игрок был в списке pending у какого-то инициатора
        invData.participants[pid]=nil;invData.owners[pid]=nil
        if invData.pending[pid] then
            stopInvitationTimer(pid)
            invData.pending[pid] = nil
            checkInvitationCompletion(inviterPid)
        end
    end
    pendingEnter[pid] = nil        -- Если игрок был в pendingEnter
    if pendingTeleport[pid]then retireTimer230(pendingTeleport[pid].timer);pendingTeleport[pid]=nil end
    for cell,data in pairs(pendingBuff)do
        if data.pid==pid then retireTimer230(data.timer);pendingBuff[cell]=nil end
    end
    playerInstanceInfo[pid]=nil
    for _,groups in pairs(instanceGroups)do
        for _,group in pairs(groups)do group.members[pid]=nil end
    end
end)

-- Инициализация
for instanceId in pairs(instances) do
    instanceGroups[instanceId] = {}
    instanceCells[instanceId] = {}
end

return InstanceDungeon
