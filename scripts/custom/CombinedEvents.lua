-- CombinedEvents.lua (RC107)
-- Полная переработка логики:
--  * все интервалы вынесены в константы;
--  * каждое событие имеет гарантированное завершение (success / timeout);
--  * награда выдаётся при любом исходе (×N за победу, ×3 за участие при таймауте);
--  * nil-safe на всех уровнях;
--  * эксклюзивность rat / nebula / crystal / pvp.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
local worldBoss97=require("custom.btwWorldBoss97")
local eventClock98=require("custom.btwEventClock98")
local CombinedEvents={}

-- =====================================================================
--  КОНСТАНТЫ ВРЕМЕНИ
-- =====================================================================
local PVP_DURATION_SEC        = 1200

local RAT_WAVE_COUNT          = 10
local RAT_WAVE_INTERVAL_SEC   = 60
local RAT_BOSS_BUDGET_SEC     = 600
local RAT_HARD_TIMEOUT_SEC    = RAT_WAVE_COUNT * RAT_WAVE_INTERVAL_SEC + RAT_BOSS_BUDGET_SEC  -- 1200

local NEBULA_WAVE_COUNT       = 6
local NEBULA_WAVE_INTERVAL_SEC = 40
local NEBULA_KING_REVEAL_SEC  = 11
local NEBULA_BOSS_BUDGET_SEC  = 600
local NEBULA_HARD_TIMEOUT_SEC = NEBULA_WAVE_COUNT * NEBULA_WAVE_INTERVAL_SEC + NEBULA_KING_REVEAL_SEC + NEBULA_BOSS_BUDGET_SEC  -- 851

local CRYSTAL_WAVE_COUNT      = 10
local CRYSTAL_WAVE_INTERVAL_SEC = 60
local CRYSTAL_BOSS_BUDGET_SEC = 600
local CRYSTAL_HARD_TIMEOUT_SEC = CRYSTAL_WAVE_COUNT * CRYSTAL_WAVE_INTERVAL_SEC + CRYSTAL_BOSS_BUDGET_SEC  -- 1200
local CRYSTAL_SPAWN_GRACE_SEC = 300  -- сколько ждём первого игрока, если ячейка не загружена

-- =====================================================================
--  СОСТОЯНИЕ СОБЫТИЙ
-- =====================================================================
local ratEventActive      = false
local nebulaEventActive   = false
local crystalEventActive  = false
local crystalEventPhase   = 0
local crystalPendingSpawn = false
local pvpEventActive      = false

local crystalParticipants = {}   -- [pid] = {score, dead}
local crystalObjectUID    = nil
local crystalBossUID      = nil
local meridiaUID          = nil
local meridiaQuoteTimer   = nil
local nebulaKingAnimUID   = nil
local nebulaKingBossUID   = nil
local nebulaKingQuoteTimer= nil
local pvpLeaderboard      = {}
local pvpLastDamageTime   = 0
local waveActors          = {}

-- =====================================================================
--  ТОЧКИ И КОНСТАНТЫ КАРТ
-- =====================================================================
local pvpSpawnPoint        = { posX=0,     posY=0,    posZ=0,     rotX=0, rotY=0, rotZ=0 }
local wavebreakerSpawnPoint= { posX=15271, posY=1572, posZ=801,   rotX=0, rotY=0, rotZ=205 }
local crystalSpawnPoint    = { posX=1600,  posY=3292, posZ=6541,  rotX=0, rotY=0, rotZ=212 }
local meridiaBossLoc       = { posX=18281, posY=5022, posZ=611,   rotX=180, rotY=0, rotZ=0 }
local crystalObjectLoc     = { posX=1620,  posY=3270, posZ=6562,  rotX=0, rotY=0, rotZ=0 }
local crystalOgreBossLoc   = { posX=1958,  posY=672,  posZ=6458,  rotX=0, rotY=0, rotZ=166 }

local COLORED_ROOMS_CELL = "Обливион, Цветные Комнаты"
local CRYSTAL_CELL       = "Elsweyr, Oasis"
local PVP_CELL           = "Vivec, Arena Pit"
local CALDERA_CELL       = "Caldera"

local NEBULA_CELL        = "Sanctuary of Bone, Worldstone Chamber"
local NEBULA_PLAYER_SPAWN= { posX=-17280, posY=384,  posZ=10496, rotX=0, rotY=0, rotZ=0 }
local NEBULA_WAVE_SPAWN  = { posX=-17280, posY=384,  posZ=10496, rotX=0, rotY=0, rotZ=0 }
local NEBULA_KING_LOC    = { posX=-17280, posY=1472, posZ=10432, rotX=0, rotY=0, rotZ=0 }
local NEBULA_KING_STATIC_ID = "o_skeleton_king_1"
local NEBULA_KING_ANIM_ID   = "o_skeleton_king_2"
local NEBULA_KING_BOSS_ID   = "tier_5_RB_skeleton_king"
local NEBULA_KING_APPEAR_SOUND = "levelup.wav"
local NEBULA_WAVE_MOBS = {
    { "x32_Und_AshenHusk", "x32_Und_AshenHusk" },
    { "x32_Skeleton_Hammer01", "x32_Skeleton_Hammer01", "x32_Skeleton_Hammer01" },
    { "Бледнолицый", "Бледнолицый", "Бледнолицый" },
    { "Мумия", "Мумия", "Мумия" },
    { "Неупокоенный", "Неупокоенный", "Неупокоенный" },
    { "Павший герой3", "Павший герой3", "Павший герой3", "Павший герой3" },
}

-- =====================================================================
--  ТАБЛИЦЫ РЕПЛИК (компактно)
-- =====================================================================
local function buildQuotes(prefix, from, to, sep)
    sep = sep or " "
    local t = {}
    for i = from, to do t[#t+1] = prefix .. sep .. "(" .. i .. ").mp3" end
    return t
end
local meridiaAliveQuotes = {}
for _, p in ipairs({"g1","g2"}) do
    for i = 1, 10 do meridiaAliveQuotes[#meridiaAliveQuotes+1] = "!CLASSES\\CR\\meridia\\"..p.." ("..i..").mp3" end
end
local meridiaKillQuotes   = buildQuotes("!CLASSES\\CR\\meridia\\a",   1, 6,  "")
local meridiaDeathQuotes  = buildQuotes("!CLASSES\\CR\\meridia\\d1",  1, 8)
local skeletonWaveQuotes  = buildQuotes("!CLASSES\\CR\\skeleton\\d3", 1, 10)
local skeletonAppearQuotes= buildQuotes("!CLASSES\\CR\\skeleton\\d2", 1, 6)
local skeletonDeathQuotes = buildQuotes("!CLASSES\\CR\\skeleton\\d1", 1, 8)
local skeletonAliveQuotes = buildQuotes("!CLASSES\\CR\\skeleton\\d4", 1, 34)
local KillOgr = {
    "!CLASSES\\CR\\ogr\\m1 (1).wav","!CLASSES\\CR\\ogr\\m1 (2).wav","!CLASSES\\CR\\ogr\\m1 (3).wav",
    "!CLASSES\\CR\\ogr\\m1 (4).wav","!CLASSES\\CR\\ogr\\m1 (9).wav",
}
local pvpDeathSounds = {}
for i = 1, 10 do pvpDeathSounds[i] = "sound"..i..".wav" end

-- =====================================================================
--  ТАЙМЕРЫ
-- =====================================================================
local eventTimers97, eventNames97, eventSeq97 = {}, {}, 0
function BTWCombinedTimer97(token)
    local e = eventTimers97[token]
    if not e or eventNames97[e.name] ~= token then return end
    eventTimers97[token] = nil; eventNames97[e.name] = nil
    local fn = _G[e.name]
    if type(fn) == "function" then
        local ok, err = pcall(fn)
        if not ok then
            tes3mp.LogMessage(enumerations.log.ERROR, "[CombinedEvents] timer '"..e.name.."': "..tostring(err))
        end
    end
end
local function createSafeTimer(name, delayMs)
    if type(name) ~= "string" or name == "" then return nil end
    if type(delayMs) ~= "number" or delayMs < 0 then delayMs = 0 end
    local old = eventNames97[name]
    if old then
        eventTimers97[old] = nil
        eventClock98.Cancel("combined97:"..name)
    end
    eventSeq97 = eventSeq97 % 8388607 + 1
    local token = eventSeq97
    eventTimers97[token] = { name=name, id=token, due=os.time()+delayMs/1000 }
    eventNames97[name] = token
    eventClock98.After("combined97:"..name, delayMs/1000, function() BTWCombinedTimer97(token) end)
    return token
end
local function cancelEventTimers97(kind)
    for token, e in pairs(eventTimers97) do
        local n = e.name
        local hit = (kind == "all")
            or (kind == "pvp"     and n:match('^PvP'))
            or (kind == "rat"     and (n:match('^Rat')     or n:match('^Meridia')))
            or (kind == "nebula"  and (n:match('^Nebula')  or n:match('^Skeleton')))
            or (kind == "crystal" and n:match('^Crystal'))
        if hit then
            eventClock98.Cancel("combined97:"..n)
            eventNames97[n] = nil
            eventTimers97[token] = nil
        end
    end
end

-- =====================================================================
--  ОБЩИЕ ХЕЛПЕРЫ
-- =====================================================================
function CombinedEvents:BroadcastChat(message)
    for pid, player in pairs(Players) do
        if player and player:IsLoggedIn() then
            tes3mp.SendMessage(pid, message.."\n", false)
        end
    end
end
local function anyPvEActive()  return ratEventActive or nebulaEventActive or crystalEventActive end
local function anyEventActive() return pvpEventActive or anyPvEActive() end

local function isPlayerInCell(pid, cell)
    local p = Players[pid]
    return p and p:IsLoggedIn() and tes3mp.GetCell(pid) == cell
end
local function isPlayerInNebulaCell(pid)  return isPlayerInCell(pid, NEBULA_CELL) end
local function isPlayerInCrystalCell(pid) return isPlayerInCell(pid, CRYSTAL_CELL) end
local function isPlayerInPvPCell(pid)     return isPlayerInCell(pid, PVP_CELL) end
local function isPlayerInColoredRooms(pid) return isPlayerInCell(pid, COLORED_ROOMS_CELL) end
local function playerInCell(cell)
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and tes3mp.GetCell(pid) == cell then return pid end
    end
    return nil
end
local function canJoin(evt)
    if evt == "rat"     then return not (crystalEventActive or nebulaEventActive or pvpEventActive) end
    if evt == "nebula"  then return not (crystalEventActive or ratEventActive   or pvpEventActive) end
    if evt == "pvp"     then return not (crystalEventActive or ratEventActive   or nebulaEventActive) end
    if evt == "crystal" then return not (ratEventActive    or nebulaEventActive or pvpEventActive) end
end
local function safeDeleteObject(desc, uid)
    if not desc or not uid then return false end
    local cell = LoadedCells[desc]
    if not cell then return false end
    local ok = pcall(logicHandler.DeleteObjectForEveryone, desc, uid)
    if cell.DeleteObjectData then pcall(cell.DeleteObjectData, cell, uid) end
    if cell.QuicksaveToDrive then pcall(cell.QuicksaveToDrive, cell) end
    return ok
end
local function loadCellSafe(desc)
    local cell = LoadedCells[desc]
    if cell then return cell end
    pcall(logicHandler.LoadCell, desc)
    return LoadedCells[desc]
end

-- =====================================================================
--  ДРОП СФЕР
-- =====================================================================
local sphereDropSpells = {
    ["o_s_sphere_1"]=5,["o_s_sphere_2"]=10,["o_s_sphere_3"]=15,["o_s_sphere_4"]=20,["o_s_sphere_5"]=25,
    ["o_s_sphere_6"]=30,["o_s_sphere_7"]=35,["o_s_sphere_8"]=40,["o_s_sphere_9"]=45,["o_s_sphere_10"]=50,
}
local function getSphereDropBonus(pid)
    local p = Players[pid]
    if not p or not p.data or not p.data.spellbook then return 0 end
    local maxBonus = 0
    for spellId, bonus in pairs(sphereDropSpells) do
        if tableHelper and tableHelper.containsValue(p.data.spellbook, spellId) and bonus > maxBonus then maxBonus = bonus end
    end
    return maxBonus
end

-- =====================================================================
--  НАГРАДА
-- =====================================================================
local function logBossRewardError(pid, stage, detail)
    pcall(tes3mp.LogAppend, enumerations.log.ERROR,
        "[CombinedEvents] Boss reward for pid " .. pid .. " (" .. stage .. "): " .. tostring(detail))
end

local function saveBossReward(player)
    -- CoreScripts' JSON QuicksaveToDrive does not return the writer's result.
    if player.hasAccount and type(player.accountFile) == "string" then
        return jsonInterface.quicksave("player/" .. player.accountFile, player.data)
    end
    return player:QuicksaveToDrive()
end

local function applyInventoryReward(pid, player, inventory, changes, worldSerial)
    local oldInventory = player.data.inventory
    local oldSerial = player.data.btwWorldBossAwardSerial97
    player.data.inventory = inventory
    if worldSerial then player.data.btwWorldBossAwardSerial97 = worldSerial end
    local saved, saveResult = pcall(saveBossReward, player)
    if not saved or saveResult == false then
        player.data.inventory = oldInventory
        player.data.btwWorldBossAwardSerial97 = oldSerial
        logBossRewardError(pid, "save", saveResult)
        return false
    end

    local sent, sendResult = pcall(player.LoadItemChanges, player, changes, enumerations.inventory.ADD)
    if not sent or sendResult == false then
        logBossRewardError(pid, "inventory changes", sendResult)
        local ok, result = pcall(player.LoadInventory, player)
        if not ok or result == false then
            logBossRewardError(pid, "inventory sync", result)
            return false
        end
    end
    return true
end

local function GrantBossReward(pid, multiplier, silent, worldSerial, bonusSpheres)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    local oldSerial = player.data.btwWorldBossAwardSerial97
    if worldSerial and (tonumber(oldSerial) or 0) >= worldSerial then
        -- The award is already saved. Only retry inventory synchronization.
        if player.LoadInventory then
            local ok, result = pcall(player.LoadInventory, player)
            if not ok or result == false then
                logBossRewardError(pid, "inventory sync", result)
                return
            end
        end
        return {}
    end
    local obtained, changes = {}, {}
    local inventory = tableHelper.deepCopy(player.data.inventory or {})
    local names = {
        ["gold_001"]="Дрейков", ["clas_pieces"]="Обрывков двемеров",
        ["w_wave_orb"]="Золотых сфер", ["arm_orb"]="Кристалл магии",
        ["aaa_nerevar_fallen_39_2"]="Сфер испытаний",
    }
    local drops = {
        { id="gold_001",                baseMin=10, baseMax=100, chance=100 },
        { id="clas_pieces",             baseMin=1,  baseMax=2,   chance=100 },
        { id="w_wave_orb",              baseMin=1,  baseMax=1,   chance=100 },
        { id="aaa_nerevar_fallen_39_2", baseMin=1,  baseMax=1,   chance=100 },
        { id="arm_orb",                 baseMin=1,  baseMax=1,   chance=100 },
    }
    for _, c in ipairs(drops) do
        local chance = c.id ~= "gold_001" and math.min(95, 100) or 100
        local rolled = math.random(100) <= chance
        local amount = rolled and math.random(c.baseMin, c.baseMax) * multiplier or 0
        if c.id == "w_wave_orb" then amount = amount + (bonusSpheres or 0) end
        if amount > 0 then
            local ok, err = pcall(inventoryHelper.addItem, inventory, c.id, amount)
            if not ok or err == false then
                logBossRewardError(pid, "inventory update", err)
                return
            end
            changes[#changes + 1] = { refId=c.id, count=amount, charge=-1, enchantmentCharge=-1, soul="" }
            obtained[#obtained + 1] = amount.." "..(names[c.id] or c.id)
        end
    end

    if not applyInventoryReward(pid, player, inventory, changes, worldSerial) then return end
    if not silent then pcall(tes3mp.PlaySpeech, pid, "levelup.wav") end
    return obtained
end

local function grantWaveSpheres(pid, player, count)
    local item = {refId="w_wave_orb", count=count, charge=-1, enchantmentCharge=-1, soul=""}
    local inventory = tableHelper.deepCopy(player.data.inventory or {})
    local ok, result = pcall(inventoryHelper.addItem, inventory, item.refId, count, -1, -1, "")
    if not ok or result == false then
        logBossRewardError(pid, "wave inventory update", result)
        return
    end
    if applyInventoryReward(pid, player, inventory, {item}) then
        pcall(tes3mp.MessageBox, pid, -1, "Золотые сферы: +" .. count)
    end
end

local function readWaveDeathPositions(cellDescription, deaths)
    if not tes3mp.ReadCellActorList or not tes3mp.ReadReceivedActorList then return end
    -- ActorDeath carries no position. Read the authority's cache once per packet.
    pcall(function()
        tes3mp.ReadCellActorList(cellDescription)
        for index = 0, tes3mp.GetActorListSize() - 1 do
            local uid = tes3mp.GetActorRefNum(index) .. "-" .. tes3mp.GetActorMpNum(index)
            if deaths[uid] ~= nil and tes3mp.DoesActorHavePosition(index) then
                deaths[uid] = {
                    posX=tes3mp.GetActorPosX(index), posY=tes3mp.GetActorPosY(index), posZ=tes3mp.GetActorPosZ(index)
                }
            end
        end
    end)
    tes3mp.ReadReceivedActorList()
end

local function rewardWaveDeaths(cellDescription, actors)
    local cell = LoadedCells[cellDescription]
    if not cell or not cell.data or not cell.data.objectData then return end
    local deaths = {}
    for uid, actor in pairs(actors) do
        local object = cell.data.objectData[uid]
        if waveActors[uid] == cellDescription and object and not object.summon
            and object.refId:lower() == (actor.refId or ""):lower() then
            -- A repeated death notification must not award a second sphere.
            waveActors[uid] = nil
            deaths[uid] = object.location or false
        end
    end
    if not next(deaths) then return end
    readWaveDeathPositions(cellDescription, deaths)

    for pid, player in pairs(Players) do
        if isPlayerInCell(pid, cellDescription) then
            local x, y, z = tes3mp.GetPosX(pid), tes3mp.GetPosY(pid), tes3mp.GetPosZ(pid)
            if x and y and z then
                local count, bonus = 0, getSphereDropBonus(pid)
                for _, location in pairs(deaths) do
                    if location and location.posX and location.posY and location.posZ
                        and (x-location.posX)^2 + (y-location.posY)^2 + (z-location.posZ)^2 <= 2000^2 then
                        count = count + 1
                        if bonus > 0 and math.random(100) <= bonus then count = count + 1 end
                    end
                end
                if count > 0 then grantWaveSpheres(pid, player, count) end
            end
        end
    end
end

worldBoss97.Install(GrantBossReward,
    function(text) CombinedEvents:BroadcastChat(text) end,
    function() DailyPvEAnnounce() end)

-- =====================================================================
--  СМЕРТЬ АКТОРОВ: ПРОВЕРКА HP ПОСЛЕ ТАЙМАУТА
-- =====================================================================
local function objectAlive(cell, uid)
    local od = cell and cell.data and cell.data.objectData and cell.data.objectData[uid]
    if not od then return false end
    local hp = od.stats and od.stats.healthCurrent
    return hp == nil or hp > 0
end

local function bossDeathRecorded(cellDescription, uid)
    local cell = uid and LoadedCells[cellDescription]
    local object = cell and cell.data and cell.data.objectData and cell.data.objectData[uid]
    if not object then return false end
    local deathState = object.deathState
    return (type(deathState) == "number" and deathState >= 0 and deathState <= 4294967295 and
        deathState == math.floor(deathState)) or not objectAlive(cell, uid)
end

-- =====================================================================
--  ЦВЕТНЫЕ КОМНАТЫ (rat)
-- =====================================================================
local harpySpawnPoints = {
    { posX=15044, posY=3225, posZ=1441 },
    { posX=16355, posY=3345, posZ=1340 },
    { posX=16752, posY=1861, posZ=1314 },
}
local function spawnHarpies(refId, count, healthBonus)
    local cell = loadCellSafe(COLORED_ROOMS_CELL)
    if not cell or not cell.data or not cell.data.objectData then return end
    for _ = 1, count do
        local sp = harpySpawnPoints[math.random(#harpySpawnPoints)]
        local loc = { posX=sp.posX+math.random(-50,50), posY=sp.posY+math.random(-50,50),
                      posZ=sp.posZ, rotX=0, rotY=0, rotZ=0 }
        local ok, uid = pcall(logicHandler.CreateObjectAtLocation, COLORED_ROOMS_CELL, loc,
            { refId=refId, count=1, charge=-1, enchantmentCharge=-1, soul=-1 }, "spawn")
        if ok and uid and cell.data.objectData[uid] then
            waveActors[uid] = COLORED_ROOMS_CELL
            if healthBonus > 0 then
                local base = cell.data.objectData[uid].stats and cell.data.objectData[uid].stats.healthBase or 50
                cell.data.objectData[uid].stats = { healthCurrent=base+healthBonus, healthBase=base+healthBonus }
            end
            pcall(cell.QuicksaveToDrive, cell)
        end
    end
end
function RatAttackWave1()  CombinedEvents:BroadcastChat("[Ивент] впереди стая!"); spawnHarpies("W_tier_0", 3, 0) end
function RatAttackWave2()  spawnHarpies("W_tier_0", 3, 0) end
function RatAttackWave3()  spawnHarpies("W_tier_0", 3, 0) end
function RatAttackWave4()  CombinedEvents:BroadcastChat("[Ивент] Гарпии атакуют!"); spawnHarpies("W_tier_1_4", 3, 50) end
function RatAttackWave5()  spawnHarpies("W_tier_1_4", 3, 50) end
function RatAttackWave6()  CombinedEvents:BroadcastChat("[Ивент] Аврорианцы на горизонте!"); spawnHarpies("W_tier_3_2", 3, 50) end
function RatAttackWave7()  spawnHarpies("W_tier_3_2", 3, 100) end
function RatAttackWave8()  CombinedEvents:BroadcastChat("[Ивент] Сокрушители!"); spawnHarpies("W_tier_5_1", 3, 100) end
function RatAttackWave9()  CombinedEvents:BroadcastChat("[Ивент] Умарил Бесчувственный!"); spawnHarpies("W_tier_5_3", 3, 100) end
function RatAttackWave10()
    CombinedEvents:BroadcastChat(color.Red.."[Ивент] Явилась Меридия!")
    local cell = loadCellSafe(COLORED_ROOMS_CELL)
    if cell then
        local ok, uid = pcall(logicHandler.CreateObjectAtLocation, COLORED_ROOMS_CELL, meridiaBossLoc,
            { refId="Tier_5_bs_meridia_bs1", count=1, charge=-1, enchantmentCharge=-1, soul=-1 }, "spawn")
        if ok and uid then
            meridiaUID = uid
            if cell.data and cell.data.objectData and cell.data.objectData[uid] then
                cell.data.objectData[uid].stats = { healthCurrent=150000, healthBase=150000 }
            end
            pcall(cell.QuicksaveToDrive, cell)
            meridiaQuoteTimer = createSafeTimer("MeridiaAliveQuote", time.seconds(20))
        end
    end
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and isPlayerInColoredRooms(pid) then pcall(tes3mp.PlaySpeech, pid, "levelup.wav") end
    end
end

function MeridiaAliveQuote()
    if not ratEventActive then meridiaQuoteTimer = nil; return end
    local cell = LoadedCells[COLORED_ROOMS_CELL]
    if not cell or not meridiaUID or not cell.data or not cell.data.objectData then meridiaQuoteTimer = nil; return end
    if not objectAlive(cell, meridiaUID) then meridiaQuoteTimer = nil; return end
    local inside = {}
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and isPlayerInColoredRooms(pid) then inside[#inside+1] = pid end
    end
    if #inside == 0 then meridiaQuoteTimer = nil; return end
    local q = meridiaAliveQuotes[math.random(#meridiaAliveQuotes)]
    for _, pid in ipairs(inside) do pcall(tes3mp.PlaySpeech, pid, q) end
    meridiaQuoteTimer = createSafeTimer("MeridiaAliveQuote", time.seconds(20))
end

local function finishRatEvent(success)
    if not ratEventActive then return end
    ratEventActive = false
    waveActors = {}
    cancelEventTimers97("rat")
    if meridiaQuoteTimer then meridiaQuoteTimer = nil end

    -- убрать Меридию, если ещё жива (таймаут)
    if meridiaUID then
        safeDeleteObject(COLORED_ROOMS_CELL, meridiaUID)
        meridiaUID = nil
    end

    if success then
        for pid, p in pairs(Players) do
            if p and p:IsLoggedIn() and isPlayerInColoredRooms(pid) then
                pcall(tes3mp.PlaySpeech, pid, meridiaDeathQuotes[math.random(#meridiaDeathQuotes)])
                local r = GrantBossReward(pid, 10)
                if r and #r > 0 then
                    pcall(tes3mp.MessageBox, pid, -1, "Вы победили Меридию!\n"..table.concat(r, "\n"))
                end
            end
        end
        CombinedEvents:BroadcastChat(color.Gold.."[Ивент] Сражение в цветных комнатах завершено!")
    else
        for pid, p in pairs(Players) do
            if p and p:IsLoggedIn() and isPlayerInColoredRooms(pid) then
                local r = GrantBossReward(pid, 3, true)
                if r and #r > 0 then
                    pcall(tes3mp.MessageBox, pid, -1, "Время вышло. Награда за участие:\n"..table.concat(r, "\n"))
                end
            end
        end
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] Меридия не была повержена за отведённое время.")
    end

    -- телепорт всех участников обратно
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and isPlayerInColoredRooms(pid) then
            tes3mp.SetCell(pid, CALDERA_CELL); tes3mp.SendCell(pid)
            tes3mp.SendMessage(pid, "Вы возвращены в Кальдеру.\n", false)
        end
    end

    worldBoss97.EventEnd("rat")
end

function RatEventEnd() finishRatEvent(bossDeathRecorded(COLORED_ROOMS_CELL, meridiaUID)) end

-- =====================================================================
--  САД ГРЁЗ (nebula)
-- =====================================================================
local function removeObjectByRefId(desc, refId)
    local cell = LoadedCells[desc]
    if not cell or not cell.data or not cell.data.objectData then return end
    local toRemove = {}
    for uid, obj in pairs(cell.data.objectData) do
        if obj and obj.refId and obj.refId:lower() == refId:lower() then toRemove[#toRemove+1] = uid end
    end
    for _, uid in ipairs(toRemove) do safeDeleteObject(desc, uid) end
end

local function startNebulaWave(n)
    if not nebulaEventActive then return end
    local cell = loadCellSafe(NEBULA_CELL)
    if not cell then return end
    local q = skeletonWaveQuotes[math.random(#skeletonWaveQuotes)]
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and isPlayerInNebulaCell(pid) then pcall(tes3mp.PlaySpeech, pid, q) end
    end
    local pool = NEBULA_WAVE_MOBS[n] or NEBULA_WAVE_MOBS[1]
    for _ = 1, 2 + n do
        local loc = {
            posX = NEBULA_WAVE_SPAWN.posX + math.random(-200,200),
            posY = NEBULA_WAVE_SPAWN.posY + math.random(-200,200),
            posZ = NEBULA_WAVE_SPAWN.posZ, rotX=0, rotY=0, rotZ=0,
        }
        local ok, uid = pcall(logicHandler.CreateObjectAtLocation, NEBULA_CELL, loc,
            { refId=pool[math.random(#pool)], count=1, charge=-1, enchantmentCharge=-1, soul=-1 }, "spawn")
        if ok and uid then waveActors[uid] = NEBULA_CELL end
    end
    pcall(cell.QuicksaveToDrive, cell)
    CombinedEvents:BroadcastChat(string.format("[Сад Грёз] Волна %d из %d!", n, NEBULA_WAVE_COUNT))
    if n < NEBULA_WAVE_COUNT then
        createSafeTimer("NebulaWave"..(n+1), time.seconds(NEBULA_WAVE_INTERVAL_SEC))
    else
        createSafeTimer("NebulaKingSpawn", time.seconds(NEBULA_WAVE_INTERVAL_SEC))
    end
end
function NebulaWave1() startNebulaWave(1) end
function NebulaWave2() startNebulaWave(2) end
function NebulaWave3() startNebulaWave(3) end
function NebulaWave4() startNebulaWave(4) end
function NebulaWave5() startNebulaWave(5) end
function NebulaWave6() startNebulaWave(6) end

function NebulaKingSpawn()
    if not nebulaEventActive then return end
    local cell = loadCellSafe(NEBULA_CELL)
    if not cell then return end
    removeObjectByRefId(NEBULA_CELL, NEBULA_KING_STATIC_ID)
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and isPlayerInNebulaCell(pid) then pcall(tes3mp.PlaySpeech, pid, NEBULA_KING_APPEAR_SOUND) end
    end
    local q = skeletonAppearQuotes[math.random(#skeletonAppearQuotes)]
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and isPlayerInNebulaCell(pid) then pcall(tes3mp.PlaySpeech, pid, q) end
    end
    local ok, uid = pcall(logicHandler.CreateObjectAtLocation, NEBULA_CELL, NEBULA_KING_LOC,
        { refId=NEBULA_KING_ANIM_ID, count=1, charge=-1, enchantmentCharge=-1, soul=-1 }, "spawn")
    if not ok or not uid then
        CombinedEvents:BroadcastChat(color.Red.."[Сад Грёз] Ошибка: не удалось создать анимированный статик.")
        return
    end
    nebulaKingAnimUID = uid
    if cell.data and cell.data.objectData and cell.data.objectData[uid] then
        cell.data.objectData[uid].stats = { healthCurrent=99999, healthBase=99999 }
    end
    pcall(cell.QuicksaveToDrive, cell)
    createSafeTimer("NebulaKingSwap", time.seconds(NEBULA_KING_REVEAL_SEC))
end

function NebulaKingSwap()
    if not nebulaEventActive then return end
    if nebulaKingAnimUID then
        safeDeleteObject(NEBULA_CELL, nebulaKingAnimUID)
        nebulaKingAnimUID = nil
    end
    local ok, uid = pcall(logicHandler.CreateObjectAtLocation, NEBULA_CELL, NEBULA_KING_LOC,
        { refId=NEBULA_KING_BOSS_ID, count=1, charge=-1, enchantmentCharge=-1, soul=-1 }, "spawn")
    if not ok or not uid then
        CombinedEvents:BroadcastChat(color.Red.."[Сад Грёз] Ошибка: не удалось создать Короля ("..NEBULA_KING_BOSS_ID..").")
        return
    end
    nebulaKingBossUID = uid
    local cell = LoadedCells[NEBULA_CELL]
    if cell and cell.data and cell.data.objectData and cell.data.objectData[uid] then
        cell.data.objectData[uid].stats = { healthCurrent=150000, healthBase=150000 }
    end
    if cell and cell.QuicksaveToDrive then pcall(cell.QuicksaveToDrive, cell) end
    nebulaKingQuoteTimer = createSafeTimer("SkeletonKingAliveQuote", time.seconds(20))
    CombinedEvents:BroadcastChat(color.Red.."[Сад Грёз] Король Скелетов пробудился!")
end

function SkeletonKingAliveQuote()
    if not nebulaEventActive or not nebulaKingBossUID then nebulaKingQuoteTimer = nil; return end
    local cell = LoadedCells[NEBULA_CELL]
    if not cell or not cell.data or not cell.data.objectData then nebulaKingQuoteTimer = nil; return end
    if not objectAlive(cell, nebulaKingBossUID) then nebulaKingQuoteTimer = nil; return end
    local inside = {}
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and isPlayerInNebulaCell(pid) then inside[#inside+1] = pid end
    end
    if #inside == 0 then nebulaKingQuoteTimer = nil; return end
    local q = skeletonAliveQuotes[math.random(#skeletonAliveQuotes)]
    for _, pid in ipairs(inside) do pcall(tes3mp.PlaySpeech, pid, q) end
    nebulaKingQuoteTimer = createSafeTimer("SkeletonKingAliveQuote", time.seconds(20))
end

local function finishNebulaEvent(success)
    if not nebulaEventActive then return end
    nebulaEventActive = false
    waveActors = {}
    cancelEventTimers97("nebula")
    if nebulaKingQuoteTimer then nebulaKingQuoteTimer = nil end

    if nebulaKingAnimUID then
        safeDeleteObject(NEBULA_CELL, nebulaKingAnimUID)
        nebulaKingAnimUID = nil
    end
    if nebulaKingBossUID then
        safeDeleteObject(NEBULA_CELL, nebulaKingBossUID)
        nebulaKingBossUID = nil
    end
    removeObjectByRefId(NEBULA_CELL, NEBULA_KING_STATIC_ID)

    if success then
        for pid, p in pairs(Players) do
            if p and p:IsLoggedIn() and isPlayerInNebulaCell(pid) then
                pcall(tes3mp.PlaySpeech, pid, skeletonDeathQuotes[math.random(#skeletonDeathQuotes)])
                local r = GrantBossReward(pid, 10, true)
                if r and #r > 0 then
                    pcall(tes3mp.MessageBox, pid, -1, "Вы победили Короля Скелетов!\n"..table.concat(r, "\n"))
                end
            end
        end
        CombinedEvents:BroadcastChat(color.Gold.."[Сад Грёз] Король Скелетов повержен!")
    else
        for pid, p in pairs(Players) do
            if p and p:IsLoggedIn() and isPlayerInNebulaCell(pid) then
                local r = GrantBossReward(pid, 3, true)
                if r and #r > 0 then
                    pcall(tes3mp.MessageBox, pid, -1, "Время вышло. Награда за участие:\n"..table.concat(r, "\n"))
                end
            end
        end
        CombinedEvents:BroadcastChat(color.Red.."[Сад Грёз] Король не был повержен за отведённое время.")
    end

    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and isPlayerInNebulaCell(pid) then
            tes3mp.SetCell(pid, CALDERA_CELL); tes3mp.SendCell(pid)
            tes3mp.SendMessage(pid, "Сад Грёз закрылся. Вы возвращены в Кальдеру.\n", false)
        end
    end

    worldBoss97.EventEnd("nebula")
end

function NebulaEventEnd() finishNebulaEvent(bossDeathRecorded(NEBULA_CELL, nebulaKingBossUID)) end

-- =====================================================================
--  ЗАЩИТА КРИСТАЛЛА (crystal)
-- =====================================================================
local function AnnounceCrystalLeader()
    local bestPid, bestScore = nil, -1
    for pid, data in pairs(crystalParticipants) do
        if isPlayerInCrystalCell(pid) and not data.dead and data.score > bestScore then
            bestScore, bestPid = data.score, pid
        end
    end
    if bestPid then
        CombinedEvents:BroadcastChat(color.Gold..string.format("[Ивент] Лидер: %s (%d очков)", Players[bestPid].accountName, bestScore))
    else
        CombinedEvents:BroadcastChat(color.Gold.."[Ивент] Нет лидера.")
    end
end

local function spawnCrystal()
    if crystalObjectUID then return true end
    local cell = loadCellSafe(CRYSTAL_CELL)
    if not cell then
        crystalPendingSpawn = true
        return false, "cell-not-loaded"
    end
    local ok, uid = pcall(logicHandler.CreateObjectAtLocation, CRYSTAL_CELL, crystalObjectLoc,
        { refId="instance_cryst", count=1, charge=-1, enchantmentCharge=-1, soul=-1 }, "spawn")
    if not ok or not uid then
        crystalPendingSpawn = false
        tes3mp.LogMessage(enumerations.log.ERROR, "[Ивент] spawnCrystal: CreateObjectAtLocation(instance_cryst) вернул nil")
        return false, "spawn-failed"
    end
    crystalObjectUID = uid
    crystalPendingSpawn = false
    if cell.data and cell.data.objectData and cell.data.objectData[uid] then
        cell.data.objectData[uid].stats = { healthCurrent=5000, healthBase=5000 }
    end
    if cell.QuicksaveToDrive then pcall(cell.QuicksaveToDrive, cell) end
    return true
end

local function destroyCrystal()
    if not crystalObjectUID then return end
    safeDeleteObject(CRYSTAL_CELL, crystalObjectUID)
    crystalObjectUID = nil
end

local function resetCrystalEvent()
    cancelEventTimers97("crystal")
    crystalEventActive  = false
    crystalEventPhase   = 0
    crystalPendingSpawn = false
    crystalParticipants = {}
    destroyCrystal()
    crystalBossUID = nil
end

local function armCrystalTimers()
    createSafeTimer("CrystalWave1", time.seconds(CRYSTAL_WAVE_INTERVAL_SEC))
    createSafeTimer("CrystalEventTimeout", time.seconds(CRYSTAL_HARD_TIMEOUT_SEC))
end

function CrystalSpawnRetry()
    if not crystalEventActive or not crystalPendingSpawn then return end
    if not playerInCell(CRYSTAL_CELL) then
        createSafeTimer("CrystalSpawnRetry", time.seconds(2))
        return
    end
    local ok = spawnCrystal()
    if ok then
        CombinedEvents:BroadcastChat(color.Gold.."[Ивент] Кристалл появился! Защищайте его.")
        armCrystalTimers()
    elseif crystalPendingSpawn then
        createSafeTimer("CrystalSpawnRetry", time.seconds(2))
    end
end

function CrystalSpawnAbort()
    if not crystalEventActive or not crystalPendingSpawn then return end
    CombinedEvents:BroadcastChat(color.Red.."[Защита кристалла] Кристалл так и не появился. Событие отменено.")
    resetCrystalEvent()
    worldBoss97.EventEnd("crystal")
end

local function spawnCrystalWave(wave)
    if not crystalEventActive or crystalEventPhase ~= wave then return end
    if not crystalObjectUID then
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] Кристалл отсутствует, событие прерывается.")
        finishCrystalEvent(false)
        return
    end
    local cell = LoadedCells[CRYSTAL_CELL]
    if cell and cell.data and cell.data.objectData and not objectAlive(cell, crystalObjectUID) then
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] Кристалл уничтожен!")
        finishCrystalEvent(false)
        return
    end
    crystalEventPhase = wave + 1
    AnnounceCrystalLeader()
    cell = loadCellSafe(CRYSTAL_CELL)
    if not cell or not cell.data or not cell.data.objectData then return end
    local spawnPoints = { {2194,1096,6136}, {1454,457,6136}, {978,1693,6180} }
    local authPid = playerInCell(CRYSTAL_CELL)
    local count = 3 + wave
    for _ = 1, count do
        local sp = spawnPoints[math.random(#spawnPoints)]
        local loc = { posX=sp[1]+math.random(-100,100), posY=sp[2]+math.random(-100,100),
                      posZ=sp[3], rotX=0, rotY=0, rotZ=0 }
        local ok, uid = pcall(logicHandler.CreateObjectAtLocation, CRYSTAL_CELL, loc,
            { refId="instance_Ogre", count=1, charge=-1, enchantmentCharge=-1, soul=-1 }, "spawn")
        if ok and uid then
            waveActors[uid] = CRYSTAL_CELL
            if cell.data.objectData[uid] then
                local base = cell.data.objectData[uid].stats and cell.data.objectData[uid].stats.healthBase or 100
                local bonus = wave * 500
                cell.data.objectData[uid].stats = { healthCurrent=base+bonus, healthBase=base+bonus }
            end
            pcall(cell.QuicksaveToDrive, cell)
            if authPid and crystalObjectUID then
                pcall(logicHandler.RunConsoleCommandOnObject, authPid,
                    'startcombat "instance_cryst"', CRYSTAL_CELL, uid, true)
            end
        end
    end
    CombinedEvents:BroadcastChat(string.format("[Ивент] Волна %d из %d!", wave, CRYSTAL_WAVE_COUNT))
    if wave < CRYSTAL_WAVE_COUNT then
        createSafeTimer("CrystalWave"..(wave+1), time.seconds(CRYSTAL_WAVE_INTERVAL_SEC))
    else
        crystalEventPhase = 11
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] ЯВЛЯЕТСЯ ОГР!")
        local ok, uid = pcall(logicHandler.CreateObjectAtLocation, CRYSTAL_CELL, crystalOgreBossLoc,
            { refId="Tier_5_INTA_Ogre_Armored", count=1, charge=-1, enchantmentCharge=-1, soul=-1 }, "spawn")
        if ok and uid then
            crystalBossUID = uid
            if cell.data.objectData[uid] then
                cell.data.objectData[uid].stats = { healthCurrent=150000, healthBase=150000 }
            end
            pcall(cell.QuicksaveToDrive, cell)
            if authPid and crystalObjectUID then
                pcall(logicHandler.RunConsoleCommandOnObject, authPid,
                    'startcombat "instance_cryst"', CRYSTAL_CELL, uid, true)
            end
            for pid, p in pairs(Players) do
                if p and p:IsLoggedIn() and isPlayerInCrystalCell(pid) then pcall(tes3mp.PlaySpeech, pid, "levelup.wav") end
            end
        else
            CombinedEvents:BroadcastChat(color.Red.."[Защита кристалла] Не удалось создать босса.")
        end
    end
end

function CrystalEventTimeout()
    if not crystalEventActive then return end
    finishCrystalEvent(bossDeathRecorded(CRYSTAL_CELL, crystalBossUID))
end

function finishCrystalEvent(success)
    if not crystalEventActive then return end
    cancelEventTimers97("crystal")
    crystalEventActive  = false
    waveActors = {}
    crystalEventPhase   = 0
    crystalPendingSpawn = false

    if success then
        local bestPid, bestScore = nil, -1
        for pid, data in pairs(crystalParticipants) do
            if isPlayerInCrystalCell(pid) and not data.dead and data.score > bestScore then
                bestScore, bestPid = data.score, pid
            end
        end
        if bestPid then
            CombinedEvents:BroadcastChat(color.Gold..string.format("Лучший защитник: %s (%d очков)!", Players[bestPid].accountName, bestScore))
        else
            CombinedEvents:BroadcastChat(color.Red.."Защитников не осталось.")
        end
        for pid, p in pairs(Players) do
            if p and p:IsLoggedIn() and isPlayerInCrystalCell(pid) then
                local reward = GrantBossReward(pid, 3, false, nil, pid == bestPid and 5 or 0)
                local s = crystalParticipants[pid] and crystalParticipants[pid].score or 0
                local message = string.format("Ваш счёт: %d очков.", s)
                if reward then
                    message = message .. "\nНаграда:\n" .. table.concat(reward, "\n")
                    if pid == bestPid then message = message .. "\nБонус лучшего защитника: 5 золотых сфер." end
                end
                pcall(tes3mp.MessageBox, pid, -1, message)
            end
        end
    else
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] Кристалл разрушен или время вышло.")
        for pid, p in pairs(Players) do
            if p and p:IsLoggedIn() and isPlayerInCrystalCell(pid) then
                local r = GrantBossReward(pid, 1, true)
                if r and #r > 0 then
                    pcall(tes3mp.MessageBox, pid, -1, "Награда за участие:\n"..table.concat(r, "\n"))
                end
            end
        end
    end

    -- убрать босса, если жив
    if crystalBossUID then
        safeDeleteObject(CRYSTAL_CELL, crystalBossUID)
        crystalBossUID = nil
    end
    destroyCrystal()
    crystalParticipants = {}
    worldBoss97.EventEnd("crystal")
end

local function startCrystalEvent()
    if anyPvEActive() then return false, "active" end
    worldBoss97.EventStart("crystal")
    waveActors = {}
    crystalEventActive  = true
    crystalEventPhase   = 1
    crystalPendingSpawn = false
    crystalParticipants = {}

    local ok, why = spawnCrystal()
    if ok then
        CombinedEvents:BroadcastChat("[Защита кристалла] Приготовьтесь! Первая волна через 60 секунд.")
        armCrystalTimers()
    elseif why == "cell-not-loaded" then
        CombinedEvents:BroadcastChat("[Защита кристалла] Кристалл появится, как только защитник войдёт в оазис.")
        createSafeTimer("CrystalSpawnRetry", time.seconds(2))
        createSafeTimer("CrystalSpawnAbort", time.seconds(CRYSTAL_SPAWN_GRACE_SEC))
    else
        crystalEventActive  = false
        crystalEventPhase   = 0
        crystalPendingSpawn = false
        worldBoss97.EventEnd("crystal")
        CombinedEvents:BroadcastChat(color.Red.."[Защита кристалла] Не удалось создать кристалл; событие отменено.")
        return false, why
    end

    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() then
            pcall(tes3mp.CustomMessageBox, pid, -4, "Защита кристалла! Телепортироваться к кристаллу?", "Да;Нет")
        end
    end
    return true
end

function CrystalWave1()  spawnCrystalWave(1)  end
function CrystalWave2()  spawnCrystalWave(2)  end
function CrystalWave3()  spawnCrystalWave(3)  end
function CrystalWave4()  spawnCrystalWave(4)  end
function CrystalWave5()  spawnCrystalWave(5)  end
function CrystalWave6()  spawnCrystalWave(6)  end
function CrystalWave7()  spawnCrystalWave(7)  end
function CrystalWave8()  spawnCrystalWave(8)  end
function CrystalWave9()  spawnCrystalWave(9)  end
function CrystalWave10() spawnCrystalWave(10) end

-- =====================================================================
--  PVP АРЕНА
-- =====================================================================
local function startPvPEvent()
    if anyEventActive() then
        CombinedEvents:BroadcastChat("[Арена] ПвП отложено: активно другое событие. Повтор через 5 мин.")
        createSafeTimer("PvPEventStart", time.seconds(300))
        return
    end
    worldBoss97.PvPStart()
    pvpEventActive    = true
    pvpLeaderboard    = {}
    pvpLastDamageTime = os.time()
    CombinedEvents:BroadcastChat("[Арена] PvP-событие началось! Длится 20 минут.")
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and not isPlayerInPvPCell(pid) then
            pcall(tes3mp.CustomMessageBox, pid, -3, "PvP-Арена начинается! Телепортироваться?", "Да;Нет")
        end
    end
    createSafeTimer("PvPEventEnd", time.seconds(PVP_DURATION_SEC))
    createSafeTimer("PvPDisapprovalCheck", time.seconds(15))
end

local function finishPvPEvent()
    pvpEventActive = false
    CombinedEvents:BroadcastChat("[Арена] Событие завершено! Подведение итогов...")

    local sorted = {}
    for pid, kills in pairs(pvpLeaderboard) do
        local p = Players[pid]
        if p and p:IsLoggedIn() then sorted[#sorted+1] = { pid=pid, kills=kills } end
    end
    if #sorted == 0 then CombinedEvents:BroadcastChat("[Арена] Не было участников."); return end
    table.sort(sorted, function(a, b) return a.kills > b.kills end)

    for i = 1, math.min(3, #sorted) do
        local name = Players[sorted[i].pid] and Players[sorted[i].pid].accountName or "?"
        CombinedEvents:BroadcastChat(color.Gold..string.format("[Топ-%d] %s — %d убийств", i, name, sorted[i].kills))
    end
    local leaderPid = sorted[1].pid

    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and pvpLeaderboard[pid] then
            local isLeader = (pid == leaderPid)
            local items = isLeader
                and { {refId="w_wave_orb",count=5}, {refId="aaa_nerevar_fallen_39_2",count=5}, {refId="clas_pieces",count=25} }
                or  { {refId="w_wave_orb",count=1}, {refId="aaa_nerevar_fallen_39_2",count=1}, {refId="clas_pieces",count=5} }
            for _, it in ipairs(items) do
                pcall(inventoryHelper.addItem, p.data.inventory, it.refId, it.count, -1, -1, "")
                pcall(p.LoadItemChanges, p,
                    {{ refId=it.refId, count=it.count, charge=-1, enchantmentCharge=-1, soul="" }},
                    enumerations.inventory.ADD)
            end
            tes3mp.SendMessage(pid,
                isLeader and "Вы победили на арене!\n" or "Вы получаете награду за участие в арене.\n",
                false)
        end
    end
    pvpLeaderboard = {}
end

function PvPDisapprovalCheck()
    if not pvpEventActive then return end
    if os.time() - pvpLastDamageTime > 15 then
        for pid, p in pairs(Players) do
            if p and p:IsLoggedIn() and isPlayerInPvPCell(pid) then
                pcall(tes3mp.PlaySpeech, pid, "Arena/boo.wav")
            end
        end
    end
    createSafeTimer("PvPDisapprovalCheck", time.seconds(15))
end

function PvPEventStart() startPvPEvent() end
function PvPEventEnd()
    if not pvpEventActive then return end
    finishPvPEvent()
    worldBoss97.AfterPvP()
end

-- =====================================================================
--  АНОНСЫ RAT (GUI -1 использует существующий RatAttackStart)
-- =====================================================================
function RatAttackAnnounce()
    CombinedEvents:BroadcastChat("[Ивент] Сражение в Цветных Комнатах начнётся через 10 секунд!")
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() then pcall(tes3mp.PlaySpeech, pid, "war.mp3") end
    end
end
function RatAttackAnnounce1()
    CombinedEvents:BroadcastChat("[Ивент] Сражение в Цветных Комнатах через 1 минуту!")
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() then
            pcall(tes3mp.CustomMessageBox, pid, -1,
                "Внимание! Сражение начнется через 1 минуту. Готовы?", "Да;Нет")
        end
    end
end

function RatAttackStart()
    if ratEventActive then return end
    if crystalEventActive or nebulaEventActive or pvpEventActive then
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] Нельзя запустить: активно другое событие.")
        return
    end
    worldBoss97.EventStart("rat")
    waveActors = {}
    ratEventActive = true
    meridiaUID = nil
    CombinedEvents:BroadcastChat("[Ивент] Сражение началось!")
    for i = 1, RAT_WAVE_COUNT do
        createSafeTimer("RatAttackWave"..i, time.seconds(RAT_WAVE_INTERVAL_SEC * i))
    end
    createSafeTimer("RatEventEnd", time.seconds(RAT_HARD_TIMEOUT_SEC))
end
function RatAttackStartDelayed() RatAttackStart() end

-- =====================================================================
--  АНОНСЫ NEBULA
-- =====================================================================
function NebulaEventAnnounce()
    CombinedEvents:BroadcastChat("[Ивент] Сад Грёз распахнётся через 10 секунд!")
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() then pcall(tes3mp.PlaySpeech, pid, "war_1.WAV") end
    end
end
function NebulaEventAnnounce1()
    if crystalEventActive or ratEventActive or pvpEventActive then
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] Нельзя запустить: активно другое событие.")
        return
    end
    worldBoss97.EventStart("nebula")
    waveActors = {}
    CombinedEvents:BroadcastChat("[Ивент] Сад Грёз начинается! Нажмите 'Участвовать', чтобы телепортироваться.")
    nebulaEventActive = true
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() then
            pcall(tes3mp.CustomMessageBox, pid, -2, "Событие 'Сад Грёз'! Хотите участвовать?", "Участвовать;Отказаться")
        end
    end
    createSafeTimer("NebulaWave1", time.seconds(NEBULA_WAVE_INTERVAL_SEC))
    createSafeTimer("NebulaEventEnd", time.seconds(NEBULA_HARD_TIMEOUT_SEC))
end

-- =====================================================================
--  СМЕРТЬ АКТОРОВ (единый обработчик)
-- =====================================================================
customEventHooks.registerHandler("OnActorDeath", function(eventStatus, pid, cellDescription, actors)
    if eventStatus and (eventStatus.validDefaultHandler == false or eventStatus.validCustomHandlers == false) then return end
    local ok, err = pcall(function()
        if (ratEventActive and cellDescription == COLORED_ROOMS_CELL)
            or (nebulaEventActive and cellDescription == NEBULA_CELL)
            or (crystalEventActive and cellDescription == CRYSTAL_CELL) then
            rewardWaveDeaths(cellDescription, actors)
        end

        -- Цветные Комнаты
        if ratEventActive and cellDescription == COLORED_ROOMS_CELL then
            local isMeridiaKilled = false
            for uid, actor in pairs(actors) do
                if uid == meridiaUID then
                    isMeridiaKilled = true
                elseif (actor.refId or ""):lower():sub(1, 7) == "w_tier_" then
                    safeDeleteObject(cellDescription, uid)
                end
            end
            if isMeridiaKilled then finishRatEvent(true) end
        end

        -- Сад Грёз
        if nebulaEventActive and cellDescription == NEBULA_CELL then
            local bossKilled = nebulaKingBossUID and actors[nebulaKingBossUID]
            for uid in pairs(actors) do
                if uid ~= nebulaKingBossUID then safeDeleteObject(cellDescription, uid) end
            end
            if bossKilled then finishNebulaEvent(true) end
        end

        -- Защита кристалла
        if crystalEventActive and cellDescription == CRYSTAL_CELL then
            local bossKilled = crystalBossUID ~= nil and actors[crystalBossUID] ~= nil
            local crystalLost = crystalObjectUID ~= nil and actors[crystalObjectUID] ~= nil
            for uid, actor in pairs(actors) do
                if uid ~= crystalObjectUID and uid ~= crystalBossUID then
                    local killerPid = actor.killer and actor.killer.pid
                    if not killerPid and actor.killer and actor.killer.uniqueIndex then
                        local cell = LoadedCells[cellDescription]
                        local ko = cell and cell.data and cell.data.objectData and cell.data.objectData[actor.killer.uniqueIndex]
                        if ko and ko.summon and ko.summon.summoner and ko.summon.summoner.playerName then
                            local op = logicHandler.GetPlayerByName(ko.summon.summoner.playerName)
                            if op and op.pid then killerPid = op.pid end
                        end
                    end
                    if killerPid and isPlayerInCrystalCell(killerPid) then
                        crystalParticipants[killerPid] = crystalParticipants[killerPid] or { score=0, dead=false }
                        if not crystalParticipants[killerPid].dead then
                            crystalParticipants[killerPid].score = crystalParticipants[killerPid].score + 1
                            pcall(tes3mp.MessageBox, killerPid, -1,
                                string.format("Вы получаете очко! Ваш счёт: %d", crystalParticipants[killerPid].score))
                        end
                    end
                    safeDeleteObject(cellDescription, uid)
                end
            end
            if bossKilled or crystalLost then finishCrystalEvent(bossKilled) end
        end

        -- PvP арена
        if pvpEventActive and cellDescription == PVP_CELL then
            for uid, actor in pairs(actors) do
                local cell = LoadedCells[cellDescription]
                local od = cell and cell.data and cell.data.objectData and cell.data.objectData[uid]
                if not (od and od.summon) and actor.killer and actor.killer.pid and actor.killer.pid ~= uid then
                    local kp = actor.killer.pid
                    pvpLeaderboard[kp] = (pvpLeaderboard[kp] or 0) + 1
                    local kn = Players[kp] and Players[kp].accountName or "?"
                    local vn = Players[uid] and Players[uid].accountName or "?"
                    for pid2, p2 in pairs(Players) do
                        if p2 and p2:IsLoggedIn() and isPlayerInPvPCell(pid2) then
                            tes3mp.SendMessage(pid2,
                                color.Yellow..string.format("[Арена] %s убил %s! У %s теперь %d убийств.", kn, vn, kn, pvpLeaderboard[kp]).."\n",
                                false)
                            pcall(tes3mp.PlaySpeech, pid2, pvpDeathSounds[math.random(#pvpDeathSounds)])
                        end
                    end
                end
            end
        end
    end)
    if not ok then tes3mp.LogAppend(enumerations.log.ERROR, "[CombinedEvents] OnActorDeath: "..tostring(err)) end
end)

customEventHooks.registerHandler("OnObjectHit", function(_, pid, cellDescription)
    if pvpEventActive and cellDescription == PVP_CELL then
        pvpLastDamageTime = os.time()
        if math.random(100) <= 20 then pcall(tes3mp.PlaySpeech, pid, "sound1.wav") end
    end
end)

customEventHooks.registerHandler("OnPlayerDeath", function(_, pid)
    if isPlayerInColoredRooms(pid) then
        pcall(tes3mp.PlaySpeech, pid, meridiaKillQuotes[math.random(#meridiaKillQuotes)])
    end
    if pvpEventActive and isPlayerInPvPCell(pid) then
        pcall(tes3mp.PlaySpeech, pid, pvpDeathSounds[math.random(#pvpDeathSounds)])
        local kp = tes3mp.GetPlayerKillerPid(pid)
        if kp and kp ~= pid then pvpLeaderboard[kp] = (pvpLeaderboard[kp] or 0) + 1 end
        tes3mp.SetCell(pid, PVP_CELL); tes3mp.SendCell(pid)
    end
    if crystalEventActive and isPlayerInCrystalCell(pid) then
        if crystalParticipants[pid] then crystalParticipants[pid].dead = true end
    end
end)

-- =====================================================================
--  ДНЕВНОЕ PvE
-- =====================================================================
local selectedPvEEvent = nil

function DailyPvEAnnounce()
    if anyEventActive() then
        CombinedEvents:BroadcastChat("[Ивент] Пропуск: активно другое событие. Повтор через 10 мин.")
        createSafeTimer("DailyPvEAnnounce", time.seconds(600))
        return
    end
    selectedPvEEvent = math.random(1, 3)
    if selectedPvEEvent == 1 then
        RatAttackAnnounce()
    elseif selectedPvEEvent == 2 then
        NebulaEventAnnounce()
    else
        CombinedEvents:BroadcastChat("[Ивент] Защита кристалла начнётся через 10 секунд!")
        for pid, p in pairs(Players) do
            if p and p:IsLoggedIn() then pcall(tes3mp.PlaySpeech, pid, "war_3.wav") end
        end
    end
    createSafeTimer("DailyPvEStart", time.seconds(10))
end

function DailyPvEStart()
    if not selectedPvEEvent then return end
    if anyEventActive() then
        CombinedEvents:BroadcastChat("[Ивент] Пропуск: активно другое событие. Повтор через 10 мин.")
        selectedPvEEvent = nil
        createSafeTimer("DailyPvEAnnounce", time.seconds(600))
        return
    end
    if selectedPvEEvent == 1 then
        RatAttackAnnounce1()
        createSafeTimer("RatAttackStartDelayed", time.seconds(60))
    elseif selectedPvEEvent == 2 then
        NebulaEventAnnounce1()
    elseif selectedPvEEvent == 3 then
        startCrystalEvent()
    end
    selectedPvEEvent = nil
end

-- =====================================================================
--  ИНИЦИАЛИЗАЦИЯ
-- =====================================================================
local serverInitialized = false
customEventHooks.registerHandler("OnServerPostInit", function()
    if serverInitialized then return customEventHooks.makeEventStatus(false, false) end
    serverInitialized = true
    math.randomseed(os.time())
    createSafeTimer("PvPEventStart", time.seconds(worldBoss97.Config.firstPvPSeconds or 7200))
    for pid, p in pairs(Players) do
        if p and p:IsLoggedIn() and (isPlayerInNebulaCell(pid) or isPlayerInCrystalCell(pid)
            or isPlayerInPvPCell(pid) or isPlayerInColoredRooms(pid)) then
            tes3mp.SetCell(pid, CALDERA_CELL); tes3mp.SendCell(pid)
            tes3mp.SendMessage(pid, "Вы возвращены в Кальдеру.\n", false)
        end
    end
end)

-- =====================================================================
--  GUI
-- =====================================================================
customEventHooks.registerHandler("OnGUIAction", function(_, pid, idGui, data)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return customEventHooks.makeEventStatus(false, false) end
    if tonumber(data) ~= 0 then return customEventHooks.makeEventStatus(false, false) end

    if idGui == -1 then
        if not canJoin("rat") then
            tes3mp.SendMessage(pid, color.Red.."Нельзя: активно другое событие.\n", false)
            return customEventHooks.makeEventStatus(false, false)
        end
        tes3mp.SetCell(pid, COLORED_ROOMS_CELL); tes3mp.SendCell(pid)
        tes3mp.SetPos(pid, wavebreakerSpawnPoint.posX, wavebreakerSpawnPoint.posY, wavebreakerSpawnPoint.posZ)
        tes3mp.SetRot(pid, wavebreakerSpawnPoint.rotX, wavebreakerSpawnPoint.rotZ)
        tes3mp.SendPos(pid)
        pcall(tes3mp.PlaySpeech, pid, "Forest.mp3")
        if not ratEventActive then RatAttackStart() end
    elseif idGui == -2 then
        if not nebulaEventActive or not canJoin("nebula") then
            return customEventHooks.makeEventStatus(false, false)
        end
        tes3mp.SetCell(pid, NEBULA_CELL); tes3mp.SendCell(pid)
        tes3mp.SetPos(pid, NEBULA_PLAYER_SPAWN.posX, NEBULA_PLAYER_SPAWN.posY, NEBULA_PLAYER_SPAWN.posZ)
        tes3mp.SetRot(pid, NEBULA_PLAYER_SPAWN.rotX, NEBULA_PLAYER_SPAWN.rotZ)
        tes3mp.SendPos(pid)
        pcall(tes3mp.PlaySpeech, pid, "SadGrez.mp3")
    elseif idGui == -3 then
        if not pvpEventActive or not canJoin("pvp") then
            return customEventHooks.makeEventStatus(false, false)
        end
        tes3mp.SetCell(pid, PVP_CELL); tes3mp.SendCell(pid)
        tes3mp.SetPos(pid, pvpSpawnPoint.posX, pvpSpawnPoint.posY, pvpSpawnPoint.posZ)
        tes3mp.SetRot(pid, pvpSpawnPoint.rotX, pvpSpawnPoint.rotZ)
        tes3mp.SendPos(pid)
        pvpLeaderboard[pid] = pvpLeaderboard[pid] or 0
    elseif idGui == -4 then
        if not crystalEventActive or not canJoin("crystal") then
            return customEventHooks.makeEventStatus(false, false)
        end
        tes3mp.SetCell(pid, CRYSTAL_CELL); tes3mp.SendCell(pid)
        tes3mp.SetPos(pid, crystalSpawnPoint.posX, crystalSpawnPoint.posY, crystalSpawnPoint.posZ)
        tes3mp.SetRot(pid, crystalSpawnPoint.rotX, crystalSpawnPoint.rotZ)
        tes3mp.SendPos(pid)
        pcall(tes3mp.PlaySpeech, pid, "Varant.mp3")
    end
    return customEventHooks.makeEventStatus(false, false)
end)

-- =====================================================================
--  АДМИН /event
-- =====================================================================
local function isModerator(pid)
    local p = Players[pid]; if not p then return false end
    return p:IsServerOwner() or p:IsAdmin() or p:IsModerator()
end
local function stopEventByName(name)
    cancelEventTimers97(name)
    selectedPvEEvent = nil
    if name == "pvp" then
        pvpEventActive = false; pvpLeaderboard = {}
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] ПвП остановлено вручную.")
    elseif name == "rat" then
        finishRatEvent(false)
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] Цветные комнаты остановлены вручную.")
    elseif name == "nebula" then
        finishNebulaEvent(false)
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] Сад Грёз остановлен вручную.")
    elseif name == "crystal" then
        finishCrystalEvent(false)
        CombinedEvents:BroadcastChat(color.Red.."[Ивент] Защита кристалла остановлена вручную.")
    end
end
function CombinedEvents.Status103()
    local s = worldBoss97.Status103(); s.events = {}
    for _, t in pairs(eventTimers97) do s.events[#s.events+1] = { name=t.name, due=t.due } end
    table.sort(s.events, function(a, b) return a.due < b.due end)
    return s
end
local bossCommandErrors = {
    ['unknown-boss-variant']="Такого босса нет в списке variants.",
    ['invalid-boss-refId']="Список variants не содержит допустимых ID босса.",
    ['no-enabled-spawn-points']="Включите корректную точку в spawnPoints.",
    ['storage-blocked']="Хранилище мирового босса недоступно.",
    ['boss-cleanup-pending']="Прежний босс ещё удаляется.",
    ['boss-already-alive']="Мировой босс уже на карте.",
    ['no-boss-alive']="Сейчас нет живого мирового босса.",
    ['cell-not-loaded']="Ячейку спавна не удалось загрузить.",
    ['spawn-failed']="Создание босса не завершилось. Проверьте ID и ячейку спавна.",
}
customCommandHooks.registerCommand("event", function(pid, cmd)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    if not isModerator(pid) then
        tes3mp.SendMessage(pid, color.Red.."[Система]: нет прав.\n", false)
        return
    end
    local arg = cmd[2] and string.lower(cmd[2]) or nil
    if not arg then
        tes3mp.SendMessage(pid, color.Yellow.."Использование: /event <status|boss|pvp|rat|nebula|crystal|stop>\n", false)
        return
    end
    local senderName = Players[pid].accountName
    if arg == "status" then
        local s = CombinedEvents.Status103()
        local lines = {
            "[BTW Events RC107] CombinedEvents.lua загружен.",
            "Таймер Clock98: "..(s.clockStarted and "запущен" or "НЕ запущен").."; задач: "..s.clockJobs,
            "Фаза босса: "..tostring(s.phase).."; точек: "..s.validPoints,
            "Маркер карты: "..(s.mapPublished and "публикуется" or (s.live and "ожидает координат" or "нет живого босса")),
        }
        if s.validPoints == 0 then
            lines[#lines+1] = "Босс не появится: заполните spawnPoints в btwWorldBossConfig97.lua."
        end
        if s.blocked then lines[#lines+1] = "Хранилище world_boss97.json заблокировано." end
        if s.spawnError then lines[#lines+1] = "Причина отсутствия босса: "..s.spawnError end
        if s.live then lines[#lines+1] = "Босс: "..s.live.refId.." UID="..s.live.uid.."; ячейка="..s.live.cell end
        for _, e in ipairs(s.events) do
            lines[#lines+1] = e.name..": через "..math.max(0, math.ceil(e.due - os.time())).." с"
        end
        tes3mp.SendMessage(pid, table.concat(lines, "\n").."\n", false)
    elseif arg == "boss" or arg == "worldboss" then
        local first = cmd[3] and cmd[3]:lower() == "spawn" and 4 or 3
        local ref = cmd[first] and table.concat(cmd, " ", first)
        local ok, why = worldBoss97.ForceSpawn(ref)
        if not ok then tes3mp.SendMessage(pid, (bossCommandErrors[why] or why).."\n", false) end
    elseif arg == "pvp" then
        if pvpEventActive then tes3mp.SendMessage(pid, color.Red.."ПвП уже активно.\n", false); return end
        if anyPvEActive() then tes3mp.SendMessage(pid, color.Red.."Идёт PvE-событие.\n", false); return end
        CombinedEvents:BroadcastChat(color.Gold.."[Ивент] "..senderName.." запустил ПвП-арену!")
        startPvPEvent()
    elseif arg == "rat" then
        if ratEventActive then tes3mp.SendMessage(pid, color.Red.."Цветные комнаты уже активны.\n", false); return end
        if anyEventActive() then tes3mp.SendMessage(pid, color.Red.."Активно другое событие.\n", false); return end
        CombinedEvents:BroadcastChat(color.Gold.."[Ивент] "..senderName.." запустил Цветные комнаты!")
        RatAttackAnnounce1()
        createSafeTimer("RatAttackStartDelayed", time.seconds(60))
    elseif arg == "nebula" then
        if nebulaEventActive then tes3mp.SendMessage(pid, color.Red.."Сад Грёз уже активен.\n", false); return end
        if anyEventActive() then tes3mp.SendMessage(pid, color.Red.."Активно другое событие.\n", false); return end
        CombinedEvents:BroadcastChat(color.Gold.."[Ивент] "..senderName.." запустил Сад Грёз!")
        NebulaEventAnnounce1()
    elseif arg == "crystal" then
        if crystalEventActive then tes3mp.SendMessage(pid, color.Red.."Защита кристалла уже активна.\n", false); return end
        if anyEventActive() then tes3mp.SendMessage(pid, color.Red.."Активно другое событие.\n", false); return end
        CombinedEvents:BroadcastChat(color.Gold.."[Ивент] "..senderName.." запустил Защиту кристалла!")
        startCrystalEvent()
    elseif arg == "stop" then
        local target = cmd[3] and string.lower(cmd[3]) or nil
        if target == "boss" or target == "worldboss" then
            local ok, why = worldBoss97.ForceDespawn()
            tes3mp.SendMessage(pid, (ok and "Мировой босс убран." or (bossCommandErrors[why] or why)).."\n", false)
        elseif target == "all" then
            cancelEventTimers97("all"); worldBoss97.StopAll()
            stopEventByName("pvp"); stopEventByName("rat"); stopEventByName("nebula"); stopEventByName("crystal")
            CombinedEvents:BroadcastChat(color.Gold.."[Ивент] "..senderName.." остановил все события.")
        elseif target == "pvp" or target == "rat" or target == "nebula" or target == "crystal" then
            stopEventByName(target)
            CombinedEvents:BroadcastChat(color.Gold.."[Ивент] "..senderName.." остановил: "..target)
        else
            tes3mp.SendMessage(pid, color.Red.."Укажите: /event stop <pvp|rat|nebula|crystal|boss|all>.\n", false)
        end
    else
        tes3mp.SendMessage(pid, color.Red.."Неизвестное событие: "..arg..".\n", false)
    end
end)

CombinedEvents.WorldBoss97 = worldBoss97
CombinedEvents.TimerState97 = function() return eventTimers97, eventNames97 end
return CombinedEvents
