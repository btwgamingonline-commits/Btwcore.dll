-- RC97: non-auction diagnostics disabled; original event/reward content retained.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
local worldBoss97=require("custom.btwWorldBoss97")
-- CombinedEvents.lua (ПОЛНЫЙ, оптимизированный)
local CombinedEvents = {}
local eventClock98=require("custom.btwEventClock98")

-- Флаги активности
local nebulaEventActive = false
local ratEventActive = false
local crystalEventActive = false
local crystalEventPhase = 0
local pvpEventActive = false

-- Данные событий
local crystalParticipants = {}       -- [pid] = {score, dead}
local crystalObjectUID = nil
local crystalBossUID = nil
local pvpLeaderboard = {}            -- [pid] = kills
local pvpLastDamageTime = 0

-- Точки телепортации
local pvpSpawnPoint = { posX = 0, posY = 0, posZ = 0, rotX = 0,  rotY = 0, rotZ = 0 }
local wavebreakerSpawnPoint = { posX = 15271, posY = 1572, posZ = 801, rotX = 0, rotY = 0, rotZ = 205 }
local crystalSpawnPoint = { posX = 1600, posY = 3292, posZ = 6541, rotX = 0, rotY = 0, rotZ = 212 }
local meridiaBossLoc = {posX = 18281, posY = 5022, posZ = 611, rotX = 180, rotY = 0, rotZ = 0}

-- ====================== НАСТРОЙКИ САДА ГРЁЗ ======================
local NEBULA_CELL             = "Sanctuary of Bone, Worldstone Chamber"
local NEBULA_PLAYER_SPAWN     = { posX = -17280, posY = 384, posZ = 10496, rotX = 0, rotY = 0, rotZ = 0 }
local NEBULA_WAVE_SPAWN       = { posX = -17280, posY = 384, posZ = 10496, rotX = 0, rotY = 0, rotZ = 0 }
local NEBULA_KING_LOC         = { posX = -17280, posY = 1472, posZ = 10432, rotX = 0, rotY = 0, rotZ = 0 }
local NEBULA_WAVE_COUNT       = 6
local NEBULA_WAVE_INTERVAL    = 25
local NEBULA_WAVE_MOBS = {
    { "x32_Und_AshenHusk", "x32_Und_AshenHusk" },
    { "x32_Skeleton_Hammer01", "x32_Skeleton_Hammer01", "x32_Skeleton_Hammer01" },
    { "Бледнолицый", "Бледнолицый", "Бледнолицый" },
    { "Мумия", "Мумия", "Мумия" },
    { "Неупокоенный", "Неупокоенный", "Неупокоенный" },
    { "Павший герой3", "Павший герой3", "Павший герой3", "Павший герой3" },
}
local NEBULA_KING_STATIC_ID   = "o_skeleton_king_1"
local NEBULA_KING_ANIM_ID     = "o_skeleton_king_2"
local NEBULA_KING_BOSS_ID     = "RB_skeleton_king"
local NEBULA_KING_REVEAL_DELAY = 11.0
local NEBULA_KING_REWARD_XP    = 1000
local NEBULA_KING_APPEAR_SOUND = "levelup.wav"

local nebulaKingAnimUID = nil
local nebulaKingBossUID = nil
local nebulaKingDead    = false

-- Случайные звуки смерти на арене
local pvpDeathSounds = { "sound1.wav", "sound2.wav", "sound3.wav", "sound4.wav", "sound5.wav", "sound6.wav", "sound7.wav", "sound8.wav", "sound9.wav", "sound10.wav" }

-- ====================== Реплики Меридии ======================
local meridiaAliveQuotes = {
    "!CLASSES\\CR\\meridia\\g1 (1).mp3", "!CLASSES\\CR\\meridia\\g1 (2).mp3",
    "!CLASSES\\CR\\meridia\\g1 (3).mp3", "!CLASSES\\CR\\meridia\\g1 (4).mp3",
    "!CLASSES\\CR\\meridia\\g1 (5).mp3", "!CLASSES\\CR\\meridia\\g1 (6).mp3",
    "!CLASSES\\CR\\meridia\\g1 (7).mp3", "!CLASSES\\CR\\meridia\\g1 (8).mp3",
    "!CLASSES\\CR\\meridia\\g1 (9).mp3", "!CLASSES\\CR\\meridia\\g1 (10).mp3",
    "!CLASSES\\CR\\meridia\\g2 (1).mp3", "!CLASSES\\CR\\meridia\\g2 (2).mp3",
    "!CLASSES\\CR\\meridia\\g2 (3).mp3", "!CLASSES\\CR\\meridia\\g2 (4).mp3",
    "!CLASSES\\CR\\meridia\\g2 (5).mp3", "!CLASSES\\CR\\meridia\\g2 (6).mp3",
    "!CLASSES\\CR\\meridia\\g2 (7).mp3", "!CLASSES\\CR\\meridia\\g2 (8).mp3",
    "!CLASSES\\CR\\meridia\\g2 (9).mp3", "!CLASSES\\CR\\meridia\\g2 (10).mp3"
}
local meridiaKillQuotes = {
    "!CLASSES\\CR\\meridia\\a(1).mp3", "!CLASSES\\CR\\meridia\\a(2).mp3",
    "!CLASSES\\CR\\meridia\\a(3).mp3", "!CLASSES\\CR\\meridia\\a(4).mp3",
    "!CLASSES\\CR\\meridia\\a(5).mp3", "!CLASSES\\CR\\meridia\\a(6).mp3"
}
local meridiaDeathQuote = {
    "!CLASSES\\CR\\meridia\\d1 (1).mp3", "!CLASSES\\CR\\meridia\\d1 (2).mp3",
    "!CLASSES\\CR\\meridia\\d1 (3).mp3", "!CLASSES\\CR\\meridia\\d1 (4).mp3",
    "!CLASSES\\CR\\meridia\\d1 (5).mp3", "!CLASSES\\CR\\meridia\\d1 (6).mp3",
    "!CLASSES\\CR\\meridia\\d1 (7).mp3", "!CLASSES\\CR\\meridia\\d1 (8).mp3"
}

-- ====================== РЕПЛИКИ КОРОЛЯ СКЕЛЕТОВ ======================
local skeletonWaveQuotes = {
    "!CLASSES\\CR\\skeleton\\d3 (1).mp3", "!CLASSES\\CR\\skeleton\\d3 (2).mp3",
    "!CLASSES\\CR\\skeleton\\d3 (3).mp3", "!CLASSES\\CR\\skeleton\\d3 (4).mp3",
    "!CLASSES\\CR\\skeleton\\d3 (5).mp3", "!CLASSES\\CR\\skeleton\\d3 (6).mp3",
    "!CLASSES\\CR\\skeleton\\d3 (7).mp3", "!CLASSES\\CR\\skeleton\\d3 (8).mp3",
    "!CLASSES\\CR\\skeleton\\d3 (9).mp3", "!CLASSES\\CR\\skeleton\\d3 (10).mp3",
}
local skeletonAppearQuotes = {
    "!CLASSES\\CR\\skeleton\\d2 (1).mp3", "!CLASSES\\CR\\skeleton\\d2 (2).mp3",
    "!CLASSES\\CR\\skeleton\\d2 (3).mp3", "!CLASSES\\CR\\skeleton\\d2 (4).mp3",
    "!CLASSES\\CR\\skeleton\\d2 (5).mp3", "!CLASSES\\CR\\skeleton\\d2 (6).mp3",
}
local skeletonDeathQuotes = {
    "!CLASSES\\CR\\skeleton\\d1 (1).mp3", "!CLASSES\\CR\\skeleton\\d1 (2).mp3",
    "!CLASSES\\CR\\skeleton\\d1 (3).mp3", "!CLASSES\\CR\\skeleton\\d1 (4).mp3",
    "!CLASSES\\CR\\skeleton\\d1 (5).mp3", "!CLASSES\\CR\\skeleton\\d1 (6).mp3",
    "!CLASSES\\CR\\skeleton\\d1 (7).mp3", "!CLASSES\\CR\\skeleton\\d1 (8).mp3",
}
local skeletonAliveQuotes = {
    "!CLASSES\\CR\\skeleton\\d4 (1).mp3", "!CLASSES\\CR\\skeleton\\d4 (2).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (3).mp3", "!CLASSES\\CR\\skeleton\\d4 (4).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (5).mp3", "!CLASSES\\CR\\skeleton\\d4 (6).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (7).mp3", "!CLASSES\\CR\\skeleton\\d4 (8).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (9).mp3", "!CLASSES\\CR\\skeleton\\d4 (10).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (11).mp3", "!CLASSES\\CR\\skeleton\\d4 (12).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (13).mp3", "!CLASSES\\CR\\skeleton\\d4 (14).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (15).mp3", "!CLASSES\\CR\\skeleton\\d4 (16).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (17).mp3", "!CLASSES\\CR\\skeleton\\d4 (18).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (19).mp3", "!CLASSES\\CR\\skeleton\\d4 (20).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (21).mp3", "!CLASSES\\CR\\skeleton\\d4 (22).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (23).mp3", "!CLASSES\\CR\\skeleton\\d4 (24).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (25).mp3", "!CLASSES\\CR\\skeleton\\d4 (26).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (27).mp3", "!CLASSES\\CR\\skeleton\\d4 (28).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (29).mp3", "!CLASSES\\CR\\skeleton\\d4 (30).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (31).mp3", "!CLASSES\\CR\\skeleton\\d4 (32).mp3",
    "!CLASSES\\CR\\skeleton\\d4 (33).mp3", "!CLASSES\\CR\\skeleton\\d4 (34).mp3",
}
local nebulaKingQuoteTimer = nil
local KillOgr = {
    "!CLASSES\\CR\\ogr\\m1 (1).wav", "!CLASSES\\CR\\ogr\\m1 (2).wav", "!CLASSES\\CR\\ogr\\m1 (3).wav", "!CLASSES\\CR\\ogr\\m1 (4).wav", "!CLASSES\\CR\\ogr\\m1 (9).wav"
}

local meridiaUID = nil
local meridiaAlive = false
local meridiaSpawnLocation = nil
local meridiaQuoteTimer = nil
local serverInitialized = false
local selectedPvEEvent = nil

-- ====================== УПРАВЛЕНИЕ ТАЙМЕРАМИ ======================
-- [OPT] Убрана таблица activeTimers — она росла бесконечно и нигде не читалась.
--       При рестарте сервера все таймеры движка обнуляются сами.
local eventTimers97,eventNames97={},{}
local eventSeq97=0
function BTWCombinedTimer97(token)
    local e=eventTimers97[token];if not e or eventNames97[e.name]~=token then return end
    eventTimers97[token]=nil;eventNames97[e.name]=nil
    local fn=_G[e.name];if type(fn)=="function"then fn()end
end
local function createSafeTimer(name,delay)
    local old=eventNames97[name]
    if old then local e=eventTimers97[old];eventTimers97[old]=nil;if e then eventClock98.Cancel("combined97:"..name)end end
    eventSeq97=eventSeq97%8388607+1
    local token=eventSeq97
    eventTimers97[token]={name=name,id=token,due=os.time()+delay/1000};eventNames97[name]=token
    eventClock98.After("combined97:"..name,delay/1000,function()BTWCombinedTimer97(token)end)
    return token
end
local function cancelEventTimers97(kind)
    for token,e in pairs(eventTimers97)do
        local hit=kind=="all"or(kind=="pvp"and e.name:match('^PvP'))or(kind=="rat"and(e.name:match('^Rat')or e.name:match('^Meridia')))
            or(kind=="nebula"and(e.name:match('^Nebula')or e.name:match('^Skeleton')))
            or(kind=="crystal"and e.name:match('^Crystal'))or e.name:match('^DailyPvE')
        if hit then eventClock98.Cancel("combined97:"..e.name);eventNames97[e.name]=nil;eventTimers97[token]=nil end
    end
end

-- ====================== ОБЩИЕ ФУНКЦИИ ======================
function CombinedEvents:BroadcastChat(message)
    for pid, player in pairs(Players) do
        if player and player:IsLoggedIn() then
            tes3mp.SendMessage(pid, message .. "\n", false)
        end
    end
end

-- ====================== ПРОВЕРКИ ЛОКАЦИЙ ======================
local function isPlayerInNebulaCell(pid)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return false end
    return tes3mp.GetCell(pid) == NEBULA_CELL
end
local function isPlayerInCrystalCell(pid) return Players[pid] and Players[pid]:IsLoggedIn() and tes3mp.GetCell(pid) == "Elsweyr, Oasis" end
local function isPlayerInPvPCell(pid) return Players[pid] and Players[pid]:IsLoggedIn() and tes3mp.GetCell(pid) == "Vivec, Arena Pit" end
local function isPlayerInColoredRooms(pid) return Players[pid] and Players[pid]:IsLoggedIn() and tes3mp.GetCell(pid) == "Обливион, Цветные Комнаты" end

-- ====================== ШАНС ДРОПА СФЕР ======================
local sphereDropSpells = {
    ["o_s_sphere_1"] = 5, ["o_s_sphere_2"] = 10, ["o_s_sphere_3"] = 15,
    ["o_s_sphere_4"] = 20, ["o_s_sphere_5"] = 25, ["o_s_sphere_6"] = 30,
    ["o_s_sphere_7"] = 35, ["o_s_sphere_8"] = 40, ["o_s_sphere_9"] = 45,
    ["o_s_sphere_10"] = 50,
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

-- ====================== НАГРАДА ЗА БОССА ======================
local function GrantBossReward(pid, multiplier, silent, worldSerial)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    if worldSerial and (tonumber(player.data.btwWorldBossAwardSerial97) or 0) >= worldSerial then return {} end
    local obtained = {}
    local currencyNames = {
        ["gold_001"]                  = "Дрейков",
        ["clas_pieces"]               = "Обрывков двемеров",
        ["w_wave_orb"]                = "Золотых сфер",
        ["arm_orb"]                   = "Кристалл магии",
        ["aaa_nerevar_fallen_39_2"]   = "Сфер испытаний",
    }
    local salvageCurrencies = {
        { id = "gold_001",                baseMin = 10, baseMax = 100, chance = 100 },
        { id = "clas_pieces",             baseMin = 1,  baseMax = 2,   chance = 100 },
        { id = "w_wave_orb",              baseMin = 1,  baseMax = 1,   chance = 100 },
        { id = "aaa_nerevar_fallen_39_2", baseMin = 1,  baseMax = 1,   chance = 100 },
        { id = "arm_orb",                 baseMin = 1,  baseMax = 1,   chance = 100 },
    }
    local rows={}
    for _, c in ipairs(salvageCurrencies) do
        local chance = 100
        if c.id ~= "gold_001" then chance = math.min(95, 100) end
        if math.random(100) <= chance then
            local amount = math.random(c.baseMin, c.baseMax) * multiplier
            local entry={refId=c.id,count=amount,charge=-1,enchantmentCharge=-1,soul=""}
            rows[#rows+1]=entry
            if not worldSerial then
                inventoryHelper.addItem(player.data.inventory, c.id, amount)
                player:LoadItemChanges({entry}, enumerations.inventory.ADD)
            end
            table.insert(obtained, amount .. " " .. (currencyNames[c.id] or c.id))
        end
    end
    if worldSerial then
        local previous,oldSerial=player.data.inventory,player.data.btwWorldBossAwardSerial97
        local inventory=tableHelper.deepCopy(previous or {})
        for _,item in ipairs(rows) do inventoryHelper.addItem(inventory,item.refId,item.count) end
        player.data.inventory,player.data.btwWorldBossAwardSerial97=inventory,worldSerial
        local saved,result=pcall(player.QuicksaveToDrive,player)
        if not saved or result==false then
            player.data.inventory,player.data.btwWorldBossAwardSerial97=previous,oldSerial
            return nil
        end
        local sent=pcall(player.LoadItemChanges,player,rows,enumerations.inventory.ADD)
        if not sent and player.LoadInventory then pcall(player.LoadInventory,player) end
    end
    if not silent then tes3mp.PlaySpeech(pid, "levelup.wav") end
    if not worldSerial then player:QuicksaveToDrive() end
    return obtained
end

worldBoss97.Install(GrantBossReward,function(text)CombinedEvents:BroadcastChat(text)end,function()DailyPvEAnnounce()end)

-- ====================== ЦВЕТНЫЕ КОМНАТЫ ======================
local harpySpawnPoints = {
    {posX = 15044, posY = 3225, posZ = 1441},
    {posX = 16355, posY = 3345, posZ = 1340},
    {posX = 16752, posY = 1861, posZ = 1314},
}

local function isWithinRadius(pid, x, y, z, radius)
    local px, py, pz = tes3mp.GetPosX(pid), tes3mp.GetPosY(pid), tes3mp.GetPosZ(pid)
    local dx = math.abs(px - x)
    local dy = math.abs(py - y)
    local dz = math.abs(pz - z)
    return math.sqrt(dx*dx + dy*dy + dz*dz) <= radius
end

local function spawnHarpies(refId, count, healthBonus)
    local cellDescription = "Обливион, Цветные Комнаты"
    local cell = LoadedCells[cellDescription]
    if not cell then
        cell = logicHandler.LoadCell(cellDescription)
        if not cell then return end
    end
    if not cell.data or not cell.data.objectData then return end
    for i = 1, count do
        local sp = harpySpawnPoints[math.random(#harpySpawnPoints)]
        local loc = {
            posX = sp.posX + math.random(-50, 50),
            posY = sp.posY + math.random(-50, 50),
            posZ = sp.posZ,
            rotX = 0, rotY = 0, rotZ = 0
        }
        local uid = logicHandler.CreateObjectAtLocation(cellDescription, loc,
            {refId = refId, count = 1, charge = -1, enchantmentCharge = -1, soul = -1}, "spawn")
        if uid and healthBonus > 0 then
            local obj = cell.data.objectData[uid]
            if obj then
                local baseHealth = obj.stats and obj.stats.healthBase or 50
                obj.stats = { healthCurrent = baseHealth + healthBonus, healthBase = baseHealth + healthBonus }
            end
        end
        if uid then cell:QuicksaveToDrive() end
    end
end

function RatAttackWave1()
    CombinedEvents:BroadcastChat("[Ивент] впереди стая!")
    spawnHarpies("W_tier_0", 3, 0)
end
function RatAttackWave2() spawnHarpies("W_tier_0", 3, 0) end
function RatAttackWave3() spawnHarpies("W_tier_0", 3, 0) end
function RatAttackWave4()
    CombinedEvents:BroadcastChat("[Ивент] Гарпии атакуют!")
    spawnHarpies("W_tier_1_4", 3, 50)
end
function RatAttackWave5() spawnHarpies("W_tier_1_4", 3, 50) end
function RatAttackWave6()
    CombinedEvents:BroadcastChat("[Ивент] Аврорианцы на горизонте!")
    spawnHarpies("W_tier_3_2", 3, 50)
end
function RatAttackWave7() spawnHarpies("W_tier_3_2", 3, 100) end
function RatAttackWave8()
    CombinedEvents:BroadcastChat("[Ивент] Сокрушители!")
    spawnHarpies("W_tier_5_1", 3, 100)
end
function RatAttackWave9()
    CombinedEvents:BroadcastChat("[Ивент] Умарил Бесчувственный!")
    spawnHarpies("W_tier_5_3", 3, 100)
end

function MeridiaAliveQuote()
    if not ratEventActive then return end
    local cellDescription = "Обливион, Цветные Комнаты"
    local cell = LoadedCells[cellDescription]
    if not cell or not meridiaUID or not cell.data.objectData[meridiaUID] then return end
    local objData = cell.data.objectData[meridiaUID]
    if objData.stats and objData.stats.healthCurrent and objData.stats.healthCurrent <= 0 then return end
    local playersInCell = {}
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and isPlayerInColoredRooms(pid) then
            table.insert(playersInCell, pid)
        end
    end
    if #playersInCell == 0 then
        meridiaQuoteTimer = nil
        return
    end
    local quote = meridiaAliveQuotes[math.random(#meridiaAliveQuotes)]
    for _, pid in ipairs(playersInCell) do
        tes3mp.PlaySpeech(pid, quote)
    end
    meridiaQuoteTimer = createSafeTimer("MeridiaAliveQuote", time.seconds(20))
end

function RatAttackWave10()
    CombinedEvents:BroadcastChat(color.Red .. "[Ивент] Явилась Меридия!")
    local cellDescription = "Обливион, Цветные Комнаты"
    local cell = LoadedCells[cellDescription]
    if cell then
        local uid = logicHandler.CreateObjectAtLocation(cellDescription, meridiaBossLoc, {refId = "bs_meridia_bs1", count = 1, charge = -1, enchantmentCharge = -1, soul = -1}, "spawn")
        if uid then
            meridiaUID = uid
            meridiaQuoteTimer = createSafeTimer("MeridiaAliveQuote", time.seconds(20))
            if cell.data.objectData[uid] then
                cell.data.objectData[uid].stats = {healthCurrent = 150000, healthBase = 150000}
            end
            cell:QuicksaveToDrive()
        end
    end
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and isPlayerInColoredRooms(pid) then
            tes3mp.PlaySpeech(pid, "levelup.wav")
        end
    end
end

-- ====================== ЗАЩИТА КРИСТАЛЛА ======================
local function AnnounceCrystalLeader()
    local bestPid = nil
    local bestScore = -1
    for pid, data in pairs(crystalParticipants) do
        if Players[pid] and Players[pid]:IsLoggedIn() and isPlayerInCrystalCell(pid) and not data.dead then
            if data.score > bestScore then
                bestScore = data.score
                bestPid = pid
            end
        end
    end
    if bestPid then
        local name = Players[bestPid].accountName
        CombinedEvents:BroadcastChat(color.Gold .. string.format("[Ивент] Лидер: %s (%d очков)", name, bestScore))
    else
        CombinedEvents:BroadcastChat(color.Gold .. "[Ивент] Нет лидера.")
    end
end

local function spawnCrystal()
    local cell = LoadedCells["Elsweyr, Oasis"]
    if not cell then
        cell = logicHandler.LoadCell("Elsweyr, Oasis")
        if not cell then
            tes3mp.LogMessage(enumerations.log.ERROR, "[Ивент] Не удалось загрузить ячейку Elsweyr, Oasis")
            return nil
        end
    end
    local uid = logicHandler.CreateObjectAtLocation("Elsweyr, Oasis",
        {posX=1620, posY=3270, posZ=6562, rotX=0, rotY=0, rotZ=0},
        {refId="instance_cryst", count=1, charge=-1, enchantmentCharge=-1, soul=-1}, "spawn")
    if uid then
        crystalObjectUID = uid
        if cell.data and cell.data.objectData and cell.data.objectData[uid] then
            cell.data.objectData[uid].stats = {healthCurrent=5000, healthBase=5000}
            cell:QuicksaveToDrive()
        else
            tes3mp.LogMessage(enumerations.log.ERROR, "[Ивент] Объект кристалла не найден в данных ячейки")
        end
    end
    return uid
end

local function destroyCrystal()
    if crystalObjectUID then
        local cell = LoadedCells["Elsweyr, Oasis"]
        if cell then
            logicHandler.DeleteObjectForEveryone("Elsweyr, Oasis", crystalObjectUID)
            cell:DeleteObjectData(crystalObjectUID)
            crystalObjectUID = nil
        end
    end
end

local function resetCrystalEvent()
    crystalEventActive = false
    crystalEventPhase = 0
    crystalParticipants = {}
    destroyCrystal()
    crystalBossUID = nil
end

local function spawnCrystalWave(wave)
    if not crystalEventActive or crystalEventPhase ~= wave then return end
    if crystalObjectUID then
       local cell = LoadedCells["Elsweyr, Oasis"]
       if cell and cell.data and cell.data.objectData then
           local objData = cell.data.objectData[crystalObjectUID]
           if objData and objData.stats and objData.stats.healthCurrent
              and objData.stats.healthCurrent <= 0 then
               CombinedEvents:BroadcastChat(color.Red .. "[Ивент] Кристалл уничтожен!")
               resetCrystalEvent()
               return
           end
       end
    end
    crystalEventPhase = wave + 1
    AnnounceCrystalLeader()
    local cellDescription = "Elsweyr, Oasis"
    local cell = LoadedCells[cellDescription]
    if not cell then
        cell = logicHandler.LoadCell(cellDescription)
        if not cell then return end
    end
    if not cell.data or not cell.data.objectData then return end

    local spawnPoints = { {2194, 1096, 6136}, {1454, 457, 6136}, {978, 1693, 6180} }
    local authPid = nil
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and tes3mp.GetCell(pid) == cellDescription then
            authPid = pid
            break
        end
    end
    local count = 3 + wave
    for i = 1, count do
        local sp = spawnPoints[math.random(#spawnPoints)]
        local x = sp[1] + math.random(-100, 100)
        local y = sp[2] + math.random(-100, 100)
        local z = sp[3]
        local loc = {posX = x, posY = y, posZ = z, rotX = 0, rotY = 0, rotZ = 0}
        local uid = logicHandler.CreateObjectAtLocation(cellDescription, loc, {refId="instance_Ogre", count=1, charge=-1, enchantmentCharge=-1, soul=-1}, "spawn")
        if uid then
            if cell.data.objectData[uid] then
                local baseHealth = cell.data.objectData[uid].stats and cell.data.objectData[uid].stats.healthBase or 100
                local bonusHealth = wave * 500
                cell.data.objectData[uid].stats = {
                    healthCurrent = baseHealth + bonusHealth,
                    healthBase = baseHealth + bonusHealth
                }
            end
            cell:QuicksaveToDrive()
            if authPid and crystalObjectUID then
                logicHandler.RunConsoleCommandOnObject(authPid, 'startcombat "instance_cryst"', cellDescription, uid, true)
            end
        end
    end
    CombinedEvents:BroadcastChat(string.format("[Ивент] Волна %d из 10!", wave))
    if wave < 10 then
        createSafeTimer("CrystalWave"..(wave+1), time.seconds(5))
    else
        crystalEventPhase = 7
        CombinedEvents:BroadcastChat(color.Red .. "[Ивент] ЯВЛЯЕТСЯ ОГР!")
        local bossLoc = {posX=1958, posY=672, posZ=6458, rotX=0, rotY=0, rotZ=166}
        local uid = logicHandler.CreateObjectAtLocation(cellDescription, bossLoc,
            {refId="INTA_Ogre_Armored", count=1, charge=-1, enchantmentCharge=-1, soul=-1}, "spawn")
        if uid then
            crystalBossUID = uid
            if cell.data.objectData[uid] then
                cell.data.objectData[uid].stats = {healthCurrent = 150000, healthBase = 150000}
            end
            cell:QuicksaveToDrive()
            if authPid and crystalObjectUID then
                logicHandler.RunConsoleCommandOnObject(authPid, 'startcombat "instance_cryst"', cellDescription, uid, true)
            end
            for pid, player in pairs(Players) do
                if player:IsLoggedIn() and isPlayerInCrystalCell(pid) then
                    tes3mp.PlaySpeech(pid, "levelup.wav")
                end
            end
        end
    end
end

local function finishCrystalEvent(success)
    worldBoss97.EventEnd("crystal")
    if success then
        local bestPlayerPid = nil
        local bestScore = -1
        for pid, data in pairs(crystalParticipants) do
            if Players[pid] and Players[pid]:IsLoggedIn() and isPlayerInCrystalCell(pid) and not data.dead then
                if data.score > bestScore then
                    bestScore = data.score
                    bestPlayerPid = pid
                end
            end
        end
        if bestPlayerPid then
            local winnerName = Players[bestPlayerPid].accountName
            CombinedEvents:BroadcastChat(color.Gold .. string.format( "Лучший защитник: %s (очков: %d)!", winnerName, bestScore))
        else
            CombinedEvents:BroadcastChat(color.Red .. "Защитников не осталось.")
        end
        for pid, player in pairs(Players) do
            if player:IsLoggedIn() and isPlayerInCrystalCell(pid) then
                GrantBossReward(pid, 3)
                if pid == bestPlayerPid then
                    inventoryHelper.addItem(player.data.inventory, "w_wave_orb", 5, -1, -1, "")
                    player:LoadItemChanges({{ refId = "w_wave_orb", count = 5, charge = -1 }}, enumerations.inventory.ADD)
                    tes3mp.MessageBox(pid, -1, "Вы лучший защитник! Дополнительная награда: 5 золотых сфер.")
                end
                local myScore = crystalParticipants[pid] and crystalParticipants[pid].score or 0
                tes3mp.MessageBox(pid, -1, string.format("Ваш счёт: %d очков.", myScore))
            end
        end
    else
        CombinedEvents:BroadcastChat(color.Red .."[Ивент] Кристалл разрушен!")
        for pid, player in pairs(Players) do
            if player:IsLoggedIn() and isPlayerInCrystalCell(pid) then
                local myScore = crystalParticipants[pid] and crystalParticipants[pid].score or 0
                tes3mp.MessageBox(pid, -1, string.format("Ваш счёт: %d очков.", myScore))
            end
        end
    end
    resetCrystalEvent()
end

-- ====================== PVP АРЕНА ======================
local function startPvPEvent()
    worldBoss97.PvPStart()
    pvpEventActive = true
    pvpLeaderboard = {}
    pvpLastDamageTime = os.time()
    CombinedEvents:BroadcastChat("[Арена] PvP-событие началось! Длится 60 секунд.")
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and not isPlayerInPvPCell(pid) then
            tes3mp.CustomMessageBox(pid, -3, "PvP-Арена начинается! Телепортироваться?", "Да;Нет")
        end
    end
    createSafeTimer("PvPEventEnd", time.seconds(60))
    createSafeTimer("PvPDisapprovalCheck", time.seconds(15))
end

local function finishPvPEvent()
    pvpEventActive = false
    CombinedEvents:BroadcastChat("[Арена] Событие завершено! Подведение итогов...")
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and isPlayerInPvPCell(pid) then
            pvpLeaderboard[pid] = pvpLeaderboard[pid] or 0
        end
    end
    local sorted = {}
    for pid, kills in pairs(pvpLeaderboard) do
        if isPlayerInPvPCell(pid) then
            table.insert(sorted, {pid=pid, kills=kills})
        end
    end
    if #sorted == 0 then
        CombinedEvents:BroadcastChat("[Арена] Не было участников.")
        return
    end
    table.sort(sorted, function(a,b) return a.kills > b.kills end)
    local maxLeaders = math.min(3, #sorted)
    for i = 1, maxLeaders do
        local name = Players[sorted[i].pid] and Players[sorted[i].pid].accountName or "Неизвестный"
        CombinedEvents:BroadcastChat(color.Gold .. string.format("[Топ-%d] %s - %d убийств", i, name, sorted[i].kills))
    end
    local leader = sorted[1]
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and isPlayerInPvPCell(pid) then
            if pid == leader.pid then
                local items = {
                    {refId="w_wave_orb", count=5},
                    {refId="aaa_nerevar_fallen_39_2", count=5},
                    {refId="clas_pieces", count=25},
                }
                for _, item in ipairs(items) do
                    inventoryHelper.addItem(player.data.inventory, item.refId, item.count, -1, -1, "")
                    player:LoadItemChanges({{ refId=item.refId, count=item.count, charge=-1, enchantmentCharge=-1, soul="" }}, enumerations.inventory.ADD)
                end
                tes3mp.SendMessage(pid, "Вы победили на арене!.\n", false)
            else
                local items = {
                    {refId="w_wave_orb", count=1},
                    {refId="aaa_nerevar_fallen_39_2", count=1},
                    {refId="clas_pieces", count=5},
                }
                for _, item in ipairs(items) do
                    inventoryHelper.addItem(player.data.inventory, item.refId, item.count, -1, -1, "")
                    player:LoadItemChanges({{ refId=item.refId, count=item.count, charge=-1, enchantmentCharge=-1, soul="" }}, enumerations.inventory.ADD)
                end
                tes3mp.SendMessage(pid, "Вы получаете награду за участие в арене.\n", false)
            end
        end
    end
    pvpLeaderboard = {}
end

function PvPDisapprovalCheck()
    if not pvpEventActive then return end
    if os.time() - pvpLastDamageTime > 15 then
        for pid, player in pairs(Players) do
            if isPlayerInPvPCell(pid) then tes3mp.PlaySpeech(pid, "Arena/boo.wav") end
        end
    end
    createSafeTimer("PvPDisapprovalCheck", time.seconds(15))
end

-- ====================== САД ГРЁЗ ======================
local function removeObjectByRefId(cellDescription, refId)
    local cell = LoadedCells[cellDescription]
    if not cell or not cell.data or not cell.data.objectData then return end
    local toRemove = {}
    for uid, obj in pairs(cell.data.objectData) do
        if obj.refId and string.lower(obj.refId) == string.lower(refId) then
            table.insert(toRemove, uid)
        end
    end
    for _, uid in ipairs(toRemove) do
        logicHandler.DeleteObjectForEveryone(cellDescription, uid)
        cell:DeleteObjectData(uid)
    end
    if #toRemove > 0 then cell:QuicksaveToDrive() end
end

local function startNebulaWave(n)
    if not nebulaEventActive then return end
    local cell = LoadedCells[NEBULA_CELL]
    if not cell then
        cell = logicHandler.LoadCell(NEBULA_CELL)
        if not cell then return end
    end
    local waveQuote = skeletonWaveQuotes[math.random(#skeletonWaveQuotes)]
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and isPlayerInNebulaCell(pid) then
            tes3mp.PlaySpeech(pid, waveQuote)
        end
    end
    local pool = NEBULA_WAVE_MOBS[n] or NEBULA_WAVE_MOBS[1]
    local count = 2 + n
    for _ = 1, count do
        local refId = pool[math.random(#pool)]
        local loc = {
            posX = NEBULA_WAVE_SPAWN.posX + math.random(-200, 200),
            posY = NEBULA_WAVE_SPAWN.posY + math.random(-200, 200),
            posZ = NEBULA_WAVE_SPAWN.posZ,
            rotX = 0, rotY = 0, rotZ = 0
        }
        logicHandler.CreateObjectAtLocation(NEBULA_CELL, loc, { refId = refId, count = 1, charge = -1, enchantmentCharge = -1, soul = -1 }, "spawn")
    end
    cell:QuicksaveToDrive()
    CombinedEvents:BroadcastChat(string.format("[Сад Грёз] Волна %d из %d!", n, NEBULA_WAVE_COUNT))
    if n < NEBULA_WAVE_COUNT then
        createSafeTimer("NebulaWave" .. (n + 1), time.seconds(NEBULA_WAVE_INTERVAL))
    else
        createSafeTimer("NebulaKingSpawn", time.seconds(NEBULA_WAVE_INTERVAL))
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
    local cell = LoadedCells[NEBULA_CELL]
    if not cell then
        cell = logicHandler.LoadCell(NEBULA_CELL)
        if not cell then return end
    end
    removeObjectByRefId(NEBULA_CELL, NEBULA_KING_STATIC_ID)
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and isPlayerInNebulaCell(pid) then
            tes3mp.PlaySpeech(pid, NEBULA_KING_APPEAR_SOUND)
        end
    end
    local appearQuote = skeletonAppearQuotes[math.random(#skeletonAppearQuotes)]
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and isPlayerInNebulaCell(pid) then
            tes3mp.PlaySpeech(pid, appearQuote)
        end
    end
    local animUID = logicHandler.CreateObjectAtLocation(NEBULA_CELL, NEBULA_KING_LOC,
        { refId = NEBULA_KING_ANIM_ID, count = 1, charge = -1, enchantmentCharge = -1, soul = -1 }, "spawn")
    if not animUID then
        CombinedEvents:BroadcastChat(color.Red .. "[Сад Грёз] Ошибка: не удалось создать анимированный статик.")
        return
    end
    nebulaKingAnimUID = animUID
    if cell.data and cell.data.objectData and cell.data.objectData[animUID] then
        cell.data.objectData[animUID].stats = { healthCurrent = 99999, healthBase = 99999 }
    end
    cell:QuicksaveToDrive()
    createSafeTimer("NebulaKingSwap", time.seconds(NEBULA_KING_REVEAL_DELAY))
end

function NebulaKingSwap()
    if not nebulaEventActive then return end
    local cell = LoadedCells[NEBULA_CELL]
    if not cell then return end
    if nebulaKingAnimUID then
        logicHandler.DeleteObjectForEveryone(NEBULA_CELL, nebulaKingAnimUID)
        cell:DeleteObjectData(nebulaKingAnimUID)
        nebulaKingAnimUID = nil
    end
    local bossUID = logicHandler.CreateObjectAtLocation(NEBULA_CELL, NEBULA_KING_LOC,
        { refId = NEBULA_KING_BOSS_ID, count = 1, charge = -1, enchantmentCharge = -1, soul = -1 }, "spawn")
    if not bossUID then
        CombinedEvents:BroadcastChat(color.Red .. "[Сад Грёз] Ошибка: не удалось создать босса (" .. tostring(NEBULA_KING_BOSS_ID) .. ").")
        return
    end
    nebulaKingBossUID = bossUID
    if cell.data and cell.data.objectData and cell.data.objectData[bossUID] then
        cell.data.objectData[bossUID].stats = { healthCurrent = 150000, healthBase = 150000 }
    end
    cell:QuicksaveToDrive()
    if nebulaKingQuoteTimer then
        pcall(function()eventClock98.Cancel("combined97:SkeletonKingAliveQuote");eventTimers97[nebulaKingQuoteTimer]=nil;eventNames97.SkeletonKingAliveQuote=nil end)
        nebulaKingQuoteTimer = nil
    end
    nebulaKingQuoteTimer = createSafeTimer("SkeletonKingAliveQuote", time.seconds(20))

    CombinedEvents:BroadcastChat(color.Red .. "[Сад Грёз] Король Скелетов пробудился!")
end

function SkeletonKingAliveQuote()
    if not nebulaEventActive then return end
    if not nebulaKingBossUID then
        nebulaKingQuoteTimer = nil
        return
    end
    local cell = LoadedCells[NEBULA_CELL]
    if not cell or not cell.data.objectData[nebulaKingBossUID] then
        nebulaKingQuoteTimer = nil
        return
    end
    local objData = cell.data.objectData[nebulaKingBossUID]
    if objData.stats and objData.stats.healthCurrent and objData.stats.healthCurrent <= 0 then
        nebulaKingQuoteTimer = nil
        return
    end
    local playersInCell = {}
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and isPlayerInNebulaCell(pid) then
            table.insert(playersInCell, pid)
        end
    end
    if #playersInCell == 0 then
        nebulaKingQuoteTimer = nil
        return
    end
    local quote = skeletonAliveQuotes[math.random(#skeletonAliveQuotes)]
    for _, pid in ipairs(playersInCell) do
        tes3mp.PlaySpeech(pid, quote)
    end
    nebulaKingQuoteTimer = createSafeTimer("SkeletonKingAliveQuote", time.seconds(20))
end

-- ====================== ОБРАБОТЧИК СМЕРТИ АКТОРОВ ======================
-- [OPT] Весь обработчик обёрнут в pcall — любой nil/ошибка в данных ячейки не уронит сервер.
-- [OPT] Для каждой ячейки список живых игроков собирается ОДИН РАЗ, а не для каждого актора.
customEventHooks.registerHandler("OnActorDeath", function(eventStatus, pid, cellDescription, actors)
    local ok, err = pcall(function()
        -- ===================== ЦВЕТНЫЕ КОМНАТЫ ======================
        if ratEventActive and cellDescription == "Обливион, Цветные Комнаты" then
            -- Собираем игроков в ячейке заранее
            local playersInCell = {}
            for pid2, player in pairs(Players) do
                if player:IsLoggedIn() and isPlayerInColoredRooms(pid2) then
                    playersInCell[pid2] = { x = tes3mp.GetPosX(pid2), y = tes3mp.GetPosY(pid2), z = tes3mp.GetPosZ(pid2) }
                end
            end
            for uid, actor in pairs(actors) do
                local refId = actor.refId or ""
                local deathX, deathY, deathZ = 0, 0, 0
                local cellRef = LoadedCells[cellDescription]
                local objData = cellRef and cellRef.data and cellRef.data.objectData and cellRef.data.objectData[uid]
                if objData and objData.location then
                    deathX = objData.location.posX or 0
                    deathY = objData.location.posY or 0
                    deathZ = objData.location.posZ or 0
                end
                if refId == "bs_meridia_bs1" then
                    for pid2, pos in pairs(playersInCell) do
                        local dx, dy, dz = pos.x - deathX, pos.y - deathY, pos.z - deathZ
                        if math.sqrt(dx*dx + dy*dy + dz*dz) <= 2000 then
                            local rewards = GrantBossReward(pid2, 10)
                            if rewards and #rewards > 0 then
                                tes3mp.MessageBox(pid2, -1, "Вы получаете награду:\n" .. table.concat(rewards, "\n"))
                            end
                        end
                    end
                    if meridiaQuoteTimer then
                        pcall(function()eventClock98.Cancel("combined97:MeridiaAliveQuote");eventTimers97[meridiaQuoteTimer]=nil;eventNames97.MeridiaAliveQuote=nil end)
                        meridiaQuoteTimer = nil
                    end
                    meridiaUID = nil
                    meridiaAlive = false
                    ratEventActive = false
                    worldBoss97.EventEnd("rat")
                    CombinedEvents:BroadcastChat(color.Gold .. "[Ивент] Сражение в цветных комнатах завершено!")
                    for pid2, _ in pairs(playersInCell) do
                        local deathQuote = meridiaDeathQuote[math.random(#meridiaDeathQuote)]
                        tes3mp.PlaySpeech(pid2, deathQuote)
                    end
                elseif string.sub(string.lower(refId), 1, 7) == "w_tier_" then
                    for pid2, pos in pairs(playersInCell) do
                        local dx, dy, dz = pos.x - deathX, pos.y - deathY, pos.z - deathZ
                        if math.sqrt(dx*dx + dy*dy + dz*dz) <= 2000 then
                            local baseChance = 25
                            local bonus = getSphereDropBonus(pid2)
                            local chance = baseChance + bonus
                            if math.random(100) <= chance then
                                local player = Players[pid2]
                                inventoryHelper.addItem(player.data.inventory, "w_wave_orb", 1, -1, -1, "")
                                player:LoadItemChanges({{ refId="w_wave_orb", count=1, charge=-1 }}, enumerations.inventory.ADD)
                                tes3mp.MessageBox(pid2, -1, "Вы получаете золотую сферу!")
                            end
                        end
                    end
                end
                local cell = LoadedCells[cellDescription]
                if cell then
                    logicHandler.DeleteObjectForEveryone(cellDescription, uid)
                    cell:DeleteObjectData(uid)
                    cell:QuicksaveToDrive()
                end
            end
        end
        -- ====================== САД ГРЁЗ ======================
        if nebulaEventActive and cellDescription == NEBULA_CELL then
            -- Собираем игроков в ячейке заранее
            local playersInCell = {}
            for pid2, player in pairs(Players) do
                if player:IsLoggedIn() and isPlayerInNebulaCell(pid2) then
                    playersInCell[pid2] = { x = tes3mp.GetPosX(pid2), y = tes3mp.GetPosY(pid2), z = tes3mp.GetPosZ(pid2) }
                end
            end
            for uid, actor in pairs(actors) do
                local refId = actor.refId or ""
                local deathX, deathY, deathZ = 0, 0, 0
                local cellRef = LoadedCells[cellDescription]
                local objData = cellRef and cellRef.data and cellRef.data.objectData and cellRef.data.objectData[uid]
                if objData and objData.location then
                    deathX = objData.location.posX or 0
                    deathY = objData.location.posY or 0
                    deathZ = objData.location.posZ or 0
                end
                if nebulaKingBossUID and uid == nebulaKingBossUID and not nebulaKingDead then
                    -- ===== СМЕРТЬ КОРОЛЯ СКЕЛЕТОВ =====
                    nebulaKingDead = true
                    if nebulaKingQuoteTimer then
                        pcall(function()eventClock98.Cancel("combined97:SkeletonKingAliveQuote");eventTimers97[nebulaKingQuoteTimer]=nil;eventNames97.SkeletonKingAliveQuote=nil end)
                        nebulaKingQuoteTimer = nil
                    end
                    local deathQuote = skeletonDeathQuotes[math.random(#skeletonDeathQuotes)]
                    for pid2, _ in pairs(playersInCell) do
                        tes3mp.PlaySpeech(pid2, deathQuote)
                    end
                    for pid2, pos in pairs(playersInCell) do
                        local dx, dy, dz = pos.x - deathX, pos.y - deathY, pos.z - deathZ
                        if math.sqrt(dx*dx + dy*dy + dz*dz) <= 2000 then
                            local rewards = GrantBossReward(pid2, 10, true)
                            if rewards and #rewards > 0 then
                                tes3mp.MessageBox(pid2, -1, "Вы победили Короля Скелетов!\n" .. table.concat(rewards, "\n"))
                            end
                        end
                    end
                    CombinedEvents:BroadcastChat(color.Gold .. "[Сад Грёз] Король Скелет повержен!")
                    nebulaKingBossUID = nil
                else
                    -- ===== ОБЫЧНЫЙ МОБ =====
                    if not (objData and objData.summon) then
                        for pid2, pos in pairs(playersInCell) do
                            local dx, dy, dz = pos.x - deathX, pos.y - deathY, pos.z - deathZ
                            if math.sqrt(dx*dx + dy*dy + dz*dz) <= 2000 then
                                local baseChance = 25
                                local bonus = getSphereDropBonus(pid2)
                                local chance = baseChance + bonus
                                if math.random(100) <= chance then
                                    local player = Players[pid2]
                                    inventoryHelper.addItem(player.data.inventory, "w_wave_orb", 1, -1, -1, "")
                                    player:LoadItemChanges({{ refId="w_wave_orb", count=1, charge=-1 }}, enumerations.inventory.ADD)
                                    tes3mp.MessageBox(pid2, -1, "Вы получаете золотую сферу!")
                                end
                            end
                        end
                    end
                end
                local cell = LoadedCells[cellDescription]
                if cell then
                    logicHandler.DeleteObjectForEveryone(cellDescription, uid)
                    cell:DeleteObjectData(uid)
                    cell:QuicksaveToDrive()
                end
            end
        end
        -- ====================== ЗАЩИТА КРИСТАЛЛА ======================
        if crystalEventActive and cellDescription == "Elsweyr, Oasis" then
            -- Собираем игроков в ячейке заранее
            local playersInCell = {}
            for pid2, player in pairs(Players) do
                if player:IsLoggedIn() and isPlayerInCrystalCell(pid2) then
                    playersInCell[pid2] = true
                end
            end

            for uid, actor in pairs(actors) do
                if uid == crystalObjectUID then
                    finishCrystalEvent(false)
                    return
                end
                if uid == crystalBossUID then
                    local cell = LoadedCells["Elsweyr, Oasis"]
                    if crystalObjectUID and cell and cell.data.objectData[crystalObjectUID] then
                        finishCrystalEvent(true)
                    else
                        finishCrystalEvent(false)
                    end
                    return
                end
                local killerPid = nil
                if actor.killer and actor.killer.pid then
                    killerPid = actor.killer.pid
                elseif actor.killer and actor.killer.uniqueIndex then
                    local cellRef = LoadedCells[cellDescription]
                    local killerObj = cellRef and cellRef.data and cellRef.data.objectData and cellRef.data.objectData[actor.killer.uniqueIndex]
                    if killerObj then
                        if killerObj.summon and killerObj.summon.summoner and killerObj.summon.summoner.playerName then
                            local ownerPlayer = logicHandler.GetPlayerByName(killerObj.summon.summoner.playerName)
                            if ownerPlayer and ownerPlayer.pid then killerPid = ownerPlayer.pid end
                        elseif killerObj.ai and killerObj.ai.action == enumerations.ai.FOLLOW and killerObj.ai.targetPlayer then
                            local targetPlayer = logicHandler.GetPlayerByName(killerObj.ai.targetPlayer)
                            if targetPlayer and targetPlayer.pid then killerPid = targetPlayer.pid end
                        end
                    end
                end
                if killerPid and playersInCell[killerPid] then
                    if not crystalParticipants[killerPid] then
                        crystalParticipants[killerPid] = {score=0, dead=false}
                    end
                    if not crystalParticipants[killerPid].dead then
                        crystalParticipants[killerPid].score = crystalParticipants[killerPid].score + 1
                        tes3mp.MessageBox(killerPid, -1, string.format("Вы получаете очко! Ваш счёт: %d", crystalParticipants[killerPid].score))
                        local Ogrivent = KillOgr[math.random(#KillOgr)]
                        for pid2, _ in pairs(playersInCell) do
                            tes3mp.PlaySpeech(pid2, Ogrivent)
                        end
                    end
                end
                local cell = LoadedCells[cellDescription]
                if cell then
                    logicHandler.DeleteObjectForEveryone(cellDescription, uid)
                    cell:DeleteObjectData(uid)
                    cell:QuicksaveToDrive()
                end
            end
        end

        -- ====================== PVP АРЕНА ======================
        if pvpEventActive and cellDescription == "Vivec, Arena Pit" then
            -- Собираем игроков в ячейке заранее
            local playersInCell = {}
            for pid2, player in pairs(Players) do
                if player:IsLoggedIn() and isPlayerInPvPCell(pid2) then
                    playersInCell[pid2] = true
                end
            end

            for uid, actor in pairs(actors) do
                local cellRef = LoadedCells[cellDescription]
                local objData = cellRef and cellRef.data and cellRef.data.objectData and cellRef.data.objectData[uid]
                if objData and objData.summon then
                    -- призванных пропускаем
                else
                    if actor.killer.pid and actor.killer.pid ~= uid then
                        local killerPid = actor.killer.pid
                        pvpLeaderboard[killerPid] = (pvpLeaderboard[killerPid] or 0) + 1
                        local killerName = Players[killerPid].accountName
                        local victimName = Players[uid] and Players[uid].accountName or "Unknown"
                        local kills = pvpLeaderboard[killerPid]
                        local sound = pvpDeathSounds[math.random(#pvpDeathSounds)]
                        for pid2, _ in pairs(playersInCell) do
                            tes3mp.SendMessage(pid2, color.Yellow .. string.format("[Арена] %s убил %s! У %s теперь %d убийств.", killerName, victimName, killerName, kills) .. "\n", false)
                            tes3mp.PlaySpeech(pid2, sound)
                        end
                    end
                end
            end
        end

    end)
    if not ok then
        tes3mp.LogMessage(enumerations.log.ERROR, "[CombinedEvents] OnActorDeath error: " .. tostring(err))
    end
end)

customEventHooks.registerHandler("OnObjectHit", function(eventStatus, pid, cellDescription, objects, targetPlayers)
    if pvpEventActive and cellDescription == "Vivec, Arena Pit" then
        pvpLastDamageTime = os.time()
        if math.random(100) <= 20 then tes3mp.PlaySpeech(pid, "sound1.wav") end
    end
end)

customEventHooks.registerHandler("OnPlayerDeath", function(eventStatus, pid)
    if isPlayerInColoredRooms(pid) then
        local quote = meridiaKillQuotes[math.random(#meridiaKillQuotes)]
        tes3mp.PlaySpeech(pid, quote)
    end
    if pvpEventActive and isPlayerInPvPCell(pid) then
        local sound = pvpDeathSounds[math.random(#pvpDeathSounds)]
        tes3mp.PlaySpeech(pid, sound)
        local killerPid = tes3mp.GetPlayerKillerPid(pid)
        if killerPid and killerPid ~= pid then
            pvpLeaderboard[killerPid] = (pvpLeaderboard[killerPid] or 0) + 1
        end
        tes3mp.SetCell(pid, "Vivec, Arena Pit"); tes3mp.SendCell(pid)
    end
    if crystalEventActive and isPlayerInCrystalCell(pid) then
        if crystalParticipants[pid] then crystalParticipants[pid].dead = true end
    end
end)

-- ====================== ИНИЦИАЛИЗАЦИЯ СЕРВЕРА ======================
customEventHooks.registerHandler("OnServerPostInit", function(eventStatus)
    if serverInitialized then return customEventHooks.makeEventStatus(false, false) end
    serverInitialized = true
    math.randomseed(os.time())
    createSafeTimer("PvPEventStart",time.seconds(worldBoss97.Config.firstPvPSeconds or 7200))
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() then
            if isPlayerInNebulaCell(pid) or isPlayerInCrystalCell(pid) or isPlayerInPvPCell(pid) or isPlayerInColoredRooms(pid) then
                tes3mp.SetCell(pid, "Caldera"); tes3mp.SendCell(pid)
                tes3mp.SendMessage(pid, "Вы возвращены в Кальдеру.\n", false)
            end
        end
    end
end)

-- ====================== ФУНКЦИИ ТАЙМЕРОВ ======================
function RatAttackAnnounce()
    CombinedEvents:BroadcastChat("[Ивент] Сражение в Цветных Комнатах начнётся через 10 секунд!")
    for pid, player in pairs(Players) do if player:IsLoggedIn() then tes3mp.PlaySpeech(pid, "war.mp3") end end
end
function RatAttackAnnounce1()
    CombinedEvents:BroadcastChat("[Ивент] Сражение в Цветных Комнатах через 1 минуту!")
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() then
            tes3mp.CustomMessageBox(pid, -1, "Внимание! Сражение начнется через 1 минуту. Готовы к сражению?", "Да;Нет")
        end
    end
end
function RatAttackStart()
    if ratEventActive then return end
    worldBoss97.EventStart("rat")
    ratEventActive = true
    meridiaAlive = true
    CombinedEvents:BroadcastChat("[Ивент] Сражение началось!")
    createSafeTimer("RatAttackWave1", time.seconds(5))
    createSafeTimer("RatAttackWave2", time.seconds(10))
    createSafeTimer("RatAttackWave3", time.seconds(15))
    createSafeTimer("RatAttackWave4", time.seconds(20))
    createSafeTimer("RatAttackWave5", time.seconds(25))
    createSafeTimer("RatAttackWave6", time.seconds(30))
    createSafeTimer("RatAttackWave7", time.seconds(35))
    createSafeTimer("RatAttackWave8", time.seconds(40))
    createSafeTimer("RatAttackWave9", time.seconds(45))
    createSafeTimer("RatAttackWave10", time.seconds(50))
end

function NebulaEventAnnounce()
    CombinedEvents:BroadcastChat("[Ивент] Сад Грёз распахнётся через 10 секунд!")
    for pid, player in pairs(Players) do if player:IsLoggedIn() then tes3mp.PlaySpeech(pid, "war_1.WAV") end end
end
function NebulaEventAnnounce1()
    worldBoss97.EventStart("nebula")
    CombinedEvents:BroadcastChat("[Ивент] Сад Грёз начинается! Нажмите 'Участвовать', чтобы телепортироваться.")
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() then
            tes3mp.CustomMessageBox(pid, -2, "Событие 'Сад Грёз'! Хотите участвовать?", "Участвовать;Отказаться")
        end
    end
    nebulaEventActive = true
    createSafeTimer("NebulaEventEnd", time.seconds(60 * NEBULA_WAVE_COUNT))
end
function NebulaEventEnd()
    worldBoss97.EventEnd("nebula")
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() and isPlayerInNebulaCell(pid) then
            tes3mp.SetCell(pid, "Caldera"); tes3mp.SendCell(pid)
            tes3mp.SendMessage(pid, "Сад Грёз закрылся. Вы возвращены в Кальдеру.\n", false)
            tes3mp.PlaySpeech(pid, "war_1.WAV")
        end
    end
    nebulaEventActive = false
    if nebulaKingQuoteTimer then
        pcall(function()eventClock98.Cancel("combined97:SkeletonKingAliveQuote");eventTimers97[nebulaKingQuoteTimer]=nil;eventNames97.SkeletonKingAliveQuote=nil end)
        nebulaKingQuoteTimer = nil
    end
    if nebulaKingAnimUID then
        local cell = LoadedCells[NEBULA_CELL]
        if cell then
            logicHandler.DeleteObjectForEveryone(NEBULA_CELL, nebulaKingAnimUID)
            cell:DeleteObjectData(nebulaKingAnimUID)
        end
        nebulaKingAnimUID = nil
    end
    if nebulaKingBossUID then
        local cell = LoadedCells[NEBULA_CELL]
        if cell then
            logicHandler.DeleteObjectForEveryone(NEBULA_CELL, nebulaKingBossUID)
            cell:DeleteObjectData(nebulaKingBossUID)
        end
        nebulaKingBossUID = nil
    end
    -- [OPT] Подчищаем по refId всё, что могло остаться, даже если ячейка перезагружалась
    removeObjectByRefId(NEBULA_CELL, NEBULA_KING_STATIC_ID)

    nebulaKingDead = false
end

-- ====================== ЕЖЕДНЕВНЫЙ ВЫБОР PvE ======================
function DailyPvEAnnounce()
    selectedPvEEvent = math.random(1,3)
    if selectedPvEEvent == 1 then
        RatAttackAnnounce()
    elseif selectedPvEEvent == 2 then
        NebulaEventAnnounce()
    else
        CombinedEvents:BroadcastChat("[Ивент] Защита кристалла начнётся через 10 секунд!")
        for pid, player in pairs(Players) do if player:IsLoggedIn() then tes3mp.PlaySpeech(pid, "war_3.wav") end end
    end
    createSafeTimer("DailyPvEStart", time.seconds(10))
end

function DailyPvEStart()
    if not selectedPvEEvent then return end
    worldBoss97.EventStart(({"rat","nebula","crystal"})[selectedPvEEvent])
    if selectedPvEEvent == 1 then
        RatAttackAnnounce1()
        createSafeTimer("RatAttackStartDelayed", time.seconds(60))
    elseif selectedPvEEvent == 2 then
        NebulaEventAnnounce1()
    elseif selectedPvEEvent == 3 then
        worldBoss97.EventStart("crystal")
        crystalEventActive = true
        crystalEventPhase = 1
        spawnCrystal()
        CombinedEvents:BroadcastChat("[Защита кристалла] Приготовьтесь! Первая волна через 10 секунд.")
        createSafeTimer("CrystalWave1", time.seconds(10))
        for pid, player in pairs(Players) do
            if player:IsLoggedIn() then
                tes3mp.CustomMessageBox(pid, -4, "Защита кристалла! Телепортироваться к кристаллу?", "Да;Нет")
            end
        end
    else
        selectedPvEEvent = nil
    end
end

-- ====================== GUI ======================
customEventHooks.registerHandler("OnGUIAction", function(eventStatus, pid, idGui, data)
    if idGui == -1 then -- Цветные комнаты
        if tonumber(data) == 0 and Players[pid] and Players[pid]:IsLoggedIn() then
            tes3mp.SetCell(pid, "Обливион, Цветные Комнаты")
            tes3mp.SendCell(pid)
            tes3mp.SetPos(pid, wavebreakerSpawnPoint.posX, wavebreakerSpawnPoint.posY, wavebreakerSpawnPoint.posZ)
            tes3mp.SetRot(pid, wavebreakerSpawnPoint.rotX, wavebreakerSpawnPoint.rotZ)
            tes3mp.SendPos(pid)
            tes3mp.PlaySpeech(pid, "Forest.mp3")
            if not ratEventActive then RatAttackStart() end
        end
    elseif idGui == -2 then -- Сад Грёз
        if tonumber(data) == 0 and Players[pid] and Players[pid]:IsLoggedIn() then
            tes3mp.SetCell(pid, NEBULA_CELL)
            tes3mp.SendCell(pid)
            tes3mp.SetPos(pid, NEBULA_PLAYER_SPAWN.posX, NEBULA_PLAYER_SPAWN.posY, NEBULA_PLAYER_SPAWN.posZ)
            tes3mp.SetRot(pid, NEBULA_PLAYER_SPAWN.rotX, NEBULA_PLAYER_SPAWN.rotZ)
            tes3mp.SendPos(pid)
            tes3mp.PlaySpeech(pid, "SadGrez.mp3")
            if nebulaEventActive and not nebulaKingDead then
                nebulaKingDead = false
                createSafeTimer("NebulaWave1", time.seconds(5))
            end
        end
    elseif idGui == -3 then -- ПвП Арена
        if tonumber(data) == 0 and Players[pid] and Players[pid]:IsLoggedIn() then
            tes3mp.SetCell(pid, "Vivec, Arena Pit")
            tes3mp.SendCell(pid)
            tes3mp.SetPos(pid, pvpSpawnPoint.posX, pvpSpawnPoint.posY, pvpSpawnPoint.posZ)
            tes3mp.SetRot(pid, pvpSpawnPoint.rotX, pvpSpawnPoint.rotZ)
            tes3mp.SendPos(pid)
            pvpLeaderboard[pid] = pvpLeaderboard[pid] or 0
        end
    elseif idGui == -4 then -- Защита кристалла
        if tonumber(data) == 0 and Players[pid] and Players[pid]:IsLoggedIn() then
            tes3mp.SetCell(pid, "Elsweyr, Oasis")
            tes3mp.SendCell(pid)
            tes3mp.SetPos(pid, crystalSpawnPoint.posX, crystalSpawnPoint.posY, crystalSpawnPoint.posZ)
            tes3mp.SetRot(pid, crystalSpawnPoint.rotX, crystalSpawnPoint.rotZ)
            tes3mp.SendPos(pid)
            tes3mp.PlaySpeech(pid, "Varant.mp3")
        end
    end
    return customEventHooks.makeEventStatus(false, false)
end)

-- Глобальные обёртки для таймеров Кристалла
function CrystalWave1() spawnCrystalWave(1) end
function CrystalWave2() spawnCrystalWave(2) end
function CrystalWave3() spawnCrystalWave(3) end
function CrystalWave4() spawnCrystalWave(4) end
function CrystalWave5() spawnCrystalWave(5) end
function CrystalWave6() spawnCrystalWave(6) end
function CrystalWave7() spawnCrystalWave(7) end
function CrystalWave8() spawnCrystalWave(8) end
function CrystalWave9() spawnCrystalWave(9) end
function CrystalWave10() spawnCrystalWave(10) end

-- Глобальные обёртки для таймеров PvP арены
function RatAttackStartDelayed() RatAttackStart() end
function PvPEventStart() startPvPEvent() end
function PvPEventEnd()
    if not pvpEventActive then return end
    finishPvPEvent()
    worldBoss97.AfterPvP()
end

-- ====================== АДМИН-КОМАНДА /event ======================
local function isModerator(pid)
    if not Players[pid] then return false end
    if Players[pid]:IsServerOwner() then return true end
    if Players[pid]:IsAdmin() then return true end
    if Players[pid]:IsModerator() then return true end
    return false
end

local function stopEventByName(name)
    cancelEventTimers97(name);selectedPvEEvent=nil
    worldBoss97.EventEnd(name)
    if name == "pvp" then
        pvpEventActive = false
        pvpLeaderboard = {}
        CombinedEvents:BroadcastChat(color.Red .. "[Ивент] ПвП-событие остановлено вручную.")
    elseif name == "rat" then
        ratEventActive = false
        if meridiaQuoteTimer then
            pcall(function()eventClock98.Cancel("combined97:MeridiaAliveQuote");eventTimers97[meridiaQuoteTimer]=nil;eventNames97.MeridiaAliveQuote=nil end)
            meridiaQuoteTimer = nil
        end
        meridiaUID = nil
        CombinedEvents:BroadcastChat(color.Red .. "[Ивент] Цветные комнаты остановлены вручную.")
    elseif name == "nebula" then
        NebulaEventEnd()
        CombinedEvents:BroadcastChat(color.Red .. "[Ивент] Сад Грёз остановлен вручную.")
    elseif name == "crystal" then
        resetCrystalEvent()
        CombinedEvents:BroadcastChat(color.Red .. "[Ивент] Защита кристалла остановлена вручную.")
    end
end

-- Read-only operator status: no timer, spawn, reward or client request added.
function CombinedEvents.Status103()
    local s=worldBoss97.Status103();s.events={}
    for _,t in pairs(eventTimers97)do s.events[#s.events+1]={name=t.name,due=t.due}end
    table.sort(s.events,function(a,b)return a.due<b.due end)
    return s
end
local bossCommandErrors={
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
        tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "У вас нет прав для запуска событий.\n", false)
        return
    end
    local arg = cmd[2] and string.lower(cmd[2]) or nil
    if not arg then
        tes3mp.SendMessage(pid, color.Yellow ..
            "Использование: /event <status|boss|pvp|rat|nebula|crystal|stop>\n" ..
            "  status  — расписание, таймер, точки и маркер босса\n" ..
            "  boss [refId] — вызвать босса из списка variants\n" ..
            "  pvp     — ПвП-арена\n" ..
            "  rat     — Цветные комнаты\n" ..
            "  nebula  — Сад Грёз\n" ..
            "  crystal — Защита кристалла\n" ..
            "  stop <name|boss|all> — остановить событие или убрать босса\n", false)
        return
    end
    local senderName = Players[pid].accountName
    if arg == "status" then
        local s=CombinedEvents.Status103()
        local lines={"[BTW Events RC103] CombinedEvents.lua загружен.",
            "Таймер Clock98: "..(s.clockStarted and "запущен"or "НЕ запущен").."; задач: "..s.clockJobs,
            "Фаза босса: "..tostring(s.phase).."; допустимых включённых точек: "..s.validPoints,
            "Маркер карты: "..(s.mapPublished and "публикуется"or (s.live and "ожидает координат"or "нет живого босса"))}
        if s.validPoints==0 then lines[#lines+1]="Босс не появится: заполните spawnPoints в scripts/custom/btwWorldBossConfig97.lua и включите enabled=true. После правки перезапустите сервер."end
        if s.blocked then lines[#lines+1]="Хранилище world_boss97.json заблокировано; проверьте доступ и содержимое, не удаляйте журнал живого босса."end
        if s.spawnError then lines[#lines+1]="Причина отсутствия босса: "..s.spawnError end
        if s.live then lines[#lines+1]="Босс: "..s.live.refId.." UID="..s.live.uid.."; ячейка="..s.live.cell end
        for _,e in ipairs(s.events)do lines[#lines+1]=e.name..": через "..math.max(0,math.ceil(e.due-os.time())).." с"end
        if s.due and s.phase~='idle'and s.phase~='pvp'and s.phase~='pve'then lines[#lines+1]="Следующий этап босса: через "..math.max(0,math.ceil(s.due-os.time())).." с"end
        if #s.configWarnings>0 then lines[#lines+1]="Некорректные параметры заменены стандартными: "..table.concat(s.configWarnings,", ")end
        tes3mp.SendMessage(pid,table.concat(lines,"\n").."\n",false)
        return
    elseif arg == "boss" or arg == "worldboss" then
        local first=cmd[3] and cmd[3]:lower()=="spawn" and 4 or 3
        local ref=cmd[first] and table.concat(cmd," ",first)
        local ok,why=worldBoss97.ForceSpawn(ref)
        if not ok then tes3mp.SendMessage(pid,(bossCommandErrors[why] or why).."\n",false) end
    elseif arg == "pvp" then
        if pvpEventActive then
            tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " ПвП-событие уже активно.\n", false)
            return
        end
        CombinedEvents:BroadcastChat(color.Gold .. "[Ивент] " .. senderName .. " запустил ПвП-арену!")
        startPvPEvent()
    elseif arg == "rat" then
        if ratEventActive then
            tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Цветные комнаты уже активны.\n", false)
            return
        end
        CombinedEvents:BroadcastChat(color.Gold .. "[Ивент] " .. senderName .. " запустил Цветные комнаты!")
        RatAttackAnnounce1()
        createSafeTimer("RatAttackStartDelayed", time.seconds(60))
    elseif arg == "nebula" then
        if nebulaEventActive then
            tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Сад Грёз уже активен.\n", false)
            return
        end
        CombinedEvents:BroadcastChat(color.Gold .. "[Ивент] " .. senderName .. " запустил Сад Грёз!")
        NebulaEventAnnounce1()
    elseif arg == "crystal" then
        if crystalEventActive then
            tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Защита кристалла уже активна.\n", false)
            return
        end
        CombinedEvents:BroadcastChat(color.Gold .. "[Ивент] " .. senderName .. " запустил Защиту кристалла!")
        worldBoss97.EventStart("crystal")
        crystalEventActive = true
        crystalEventPhase = 1
        spawnCrystal()
        CombinedEvents:BroadcastChat("[Защита кристалла] Приготовьтесь! Первая волна через 10 секунд.")
        createSafeTimer("CrystalWave1", time.seconds(10))
        for targetPid, player in pairs(Players) do
            if player:IsLoggedIn() then
                tes3mp.CustomMessageBox(targetPid, -4, "Защита кристалла! Телепортироваться к кристаллу?", "Да;Нет")
            end
        end
    elseif arg == "stop" then
        local target = cmd[3] and string.lower(cmd[3]) or nil
        if target == "boss" or target == "worldboss" then
            local ok,why=worldBoss97.ForceDespawn()
            tes3mp.SendMessage(pid,(ok and "Мировой босс убран."or (bossCommandErrors[why] or why)).."\n",false)
        elseif target == "all" then
            cancelEventTimers97("all");worldBoss97.StopAll()
            stopEventByName("pvp")
            stopEventByName("rat")
            stopEventByName("nebula")
            stopEventByName("crystal")
            CombinedEvents:BroadcastChat(color.Gold .. "[Ивент] " .. senderName .. " остановил все события.")
        elseif target == "pvp" or target == "rat" or target == "nebula" or target == "crystal" then
            stopEventByName(target)
            CombinedEvents:BroadcastChat(color.Gold .. "[Ивент] " .. senderName .. " остановил событие: " .. target)
        else
            tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Укажите имя события: /event stop <pvp|rat|nebula|crystal|boss|all>.\n", false)
        end
    else
        tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Неизвестное событие: " .. arg .. ". Используйте /event без аргументов.\n", false)
    end
end)

CombinedEvents.WorldBoss97=worldBoss97
CombinedEvents.TimerState97=function()return eventTimers97,eventNames97 end
return CombinedEvents
