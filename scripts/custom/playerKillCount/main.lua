local PlayerProgress = {}
local teamGroup = require("custom.teamGroup")

-- ======================== НАСТРОЙКИ ========================
local cfg = {
    killRadius = 2000,        -- радиус для зачёта убийств союзникам
    xpRadius = 2000,          -- радиус для выдачи опыта
    levelMax = 50,
    levelHealthGain = 10,
    capSoulBase = 2500,
    capSoulGrowth = 2,
    attrGain = 1,
    -- ===== XP калибровка =====
    -- Обычные мобы: кривая от healthBase, асимптота xpRegularMax, никогда > xpRegularMax.
    xpRegularMax = 500,
    -- Tier-элита: tier_N_M или w_tier_N_M → N * xpTierBase (tier_1=1000, tier_5=5000).
    xpTierBase = 1000,
    -- Знаменатель кривой: XP = xpRegularMax * hp / (hp + C). C=800 → hp=800 даёт 500 XP.
    xpCurveConstant = 250,
    -- true → печатать в лог каждое убийство (для отладки).
    xpDebugLog = false,
}

local attributesToIncrease = {
    "Strength", "Endurance", "Agility", "Intelligence",
    "Willpower", "Luck", "Personality"
}

local journalState = {}

local limitedRefIds = {}
pcall(function()
    limitedRefIds = require("custom.playerKillCount.limitedRefIds")
end)

-- ======================== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ========================
local function getPidByName(name)
    for pid, playerData in pairs(Players) do
        if string.lower(playerData.accountName) == string.lower(name) then
            return pid
        end
    end
    return nil
end

local function isPlayerAuthentified(pid)
    return Players[pid] ~= nil and Players[pid].authentified
end

local function isInRadius(pid, allyPid, radius)
    local dx = math.abs(tes3mp.GetPosX(allyPid) - tes3mp.GetPosX(pid))
    local dy = math.abs(tes3mp.GetPosY(allyPid) - tes3mp.GetPosY(pid))
    local dz = math.abs(tes3mp.GetPosZ(allyPid) - tes3mp.GetPosZ(pid))
    return math.sqrt(dx*dx + dy*dy + dz*dz) <= radius
end

local function isKillEligible(pid, pidCellDescription, allyPid)
    if tes3mp.IsInExterior(pid) ~= tes3mp.IsInExterior(allyPid) then return false end
    if not tes3mp.IsInExterior(pid) and pidCellDescription ~= tes3mp.GetCell(allyPid) then return false end
    return isInRadius(pid, allyPid, cfg.killRadius)
end

-- ======================== ИНИЦИАЛИЗАЦИЯ ДАННЫХ ИГРОКА ========================
local function initPlayerData(pid)
    local player = Players[pid]
    if not player then return end
    if player.data.kills == nil then player.data.kills = {} end
    if not player.data.customVariables then player.data.customVariables = {} end
    if not player.data.customVariables.playerLevel then
        player.data.customVariables.playerLevel = {
            soul = 0,
            levelSoul = 1,
            capSoul = cfg.capSoulBase
        }
    end
end

-- ======================== ЗАЧЁТ УБИЙСТВ ========================
local function saveKill(pid, refId)
    local kills = Players[pid].data.kills
    kills[refId] = (kills[refId] or 0) + 1
end

local function loadKillCount(pid, refId)
    local count = limitedRefIds[refId] or Players[pid].data.kills[refId] or 0
    tes3mp.ClearKillChanges(pid)
    tes3mp.AddKill(refId, count)
    tes3mp.SendWorldKillCount(pid, false)
end

local function loadKillCountForEveryone(refId)
    for pid, _ in pairs(Players) do
        if isPlayerAuthentified(pid) then
            loadKillCount(pid, refId)
        end
    end
end

local function loadAllKillCounts(pid)
    tes3mp.ClearKillChanges(pid)
    for refId, count in pairs(Players[pid].data.kills) do
        tes3mp.AddKill(refId, limitedRefIds[refId] or count)
    end
    tes3mp.SendWorldKillCount(pid, false)
end

-- ======================== ОПЫТ И УРОВНИ ========================
local function checkLevelUp(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    local levelData = player.data.customVariables.playerLevel
    if not levelData then return end

    if player.data.stats.level >= cfg.levelMax then
        levelData.soul = 0
        player:QuicksaveToDrive()
        return
    end

    if levelData.soul >= levelData.capSoul then
        player.data.stats.level = player.data.stats.level + 1
        local currentHealthBase = player.data.stats.healthBase or 0
        tes3mp.SetHealthBase(pid, currentHealthBase + cfg.levelHealthGain)
        for _, attrName in ipairs(attributesToIncrease) do
            local attrId = tes3mp.GetAttributeId(attrName)
            if attrId then
                local currentBase = player.data.attributes[attrName].base or 0
                tes3mp.SetAttributeBase(pid, attrId, currentBase + cfg.attrGain)
            end
        end
        player:LoadLevel()
        player:SaveStatsDynamic(packetReader.GetPlayerPacketTables(pid, "PlayerStatsDynamic"))
        tes3mp.SendStatsDynamic(pid)
        player:SaveAttributes(packetReader.GetPlayerPacketTables(pid, "PlayerAttribute"))
        tes3mp.SendAttributes(pid)
        player:QuicksaveToDrive()
        levelData.levelSoul = levelData.levelSoul + 1
        levelData.soul = 0
        levelData.capSoul = math.floor(levelData.capSoul * cfg.capSoulGrowth)
        tes3mp.PlaySpeech(pid, "level_Triumph.mp3")
        tes3mp.MessageBox(pid, -1, string.format(
            "Поздравляем! Вы достигли уровня %d!\nЗдоровье повышено на %d.\nАтрибуты повышены на %d.",
            player.data.stats.level, cfg.levelHealthGain, cfg.attrGain
        ))
    end
end

local function addXpInternal(pid, amount)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    initPlayerData(pid)
    local levelData = player.data.customVariables.playerLevel
    levelData.soul = levelData.soul + (amount or 0)
    player:QuicksaveToDrive()
    checkLevelUp(pid)
end

function PlayerProgress.AddXp(pid, amount)
    addXpInternal(pid, amount)
end

local function getXpProgress(pid)
    local player = Players[pid]
    if not player or not player.data.customVariables.playerLevel then
        return 0, 0
    end
    local levelData = player.data.customVariables.playerLevel
    return levelData.soul, levelData.capSoul
end

local function giveXpToNearbyPlayers(cellDescription, x, y, z, amount)
    for pid, player in pairs(Players) do
        if player and player:IsLoggedIn() and tes3mp.GetCell(pid) == cellDescription then
            local dx = math.abs(tes3mp.GetPosX(pid) - x)
            local dy = math.abs(tes3mp.GetPosY(pid) - y)
            local dz = math.abs(tes3mp.GetPosZ(pid) - z)
            if math.sqrt(dx*dx + dy*dy + dz*dz) <= cfg.xpRadius then
                addXpInternal(pid, amount)
                local soul, capSoul = getXpProgress(pid)
                tes3mp.MessageBox(pid, -1, string.format(
                    "Получено опыта: %d\nПрогресс: %d / %d", amount, soul, capSoul
                ))
            end
        end
    end
end

-- ======================== КАЛЬКУЛЯЦИЯ ОПЫТА ========================
-- ЕДИНСТВЕННЫЙ источник XP. Ни в onActorDeath, ни где-либо ещё это значение
-- не перезаписывается. Если хотите изменить XP — меняйте только эту функцию
-- или cfg.xpRegularMax / cfg.xpTierBase / cfg.xpCurveConstant.
local function computeXpAmount(refIdLower, objData)
    -- tier-элита по шаблону refId: tier_N_M или w_tier_N_M
    local tier = refIdLower:match("^w?_?tier_(%d+)_%d")
    if tier then
        tier = tonumber(tier)
        if tier and tier >= 1 then
            if tier > 5 then tier = 5 end
            return tier * cfg.xpTierBase
        end
    end
    -- Обычный моб: кривая от healthBase. Асимптота — cfg.xpRegularMax.
    local health = (objData and objData.stats and objData.stats.healthBase) or 0
    if health <= 0 then return math.floor(cfg.xpRegularMax / 4) end
    local xp = math.floor(cfg.xpRegularMax * health / (health + cfg.xpCurveConstant))
    if xp < 1 then xp = 1 end
    if xp > cfg.xpRegularMax then xp = cfg.xpRegularMax end
    return xp
end

-- ======================== ОБРАБОТЧИК СМЕРТИ АКТЁРА ========================
local function onActorDeath(eventStatus, pid, cellDescription, actors)
    for uniqueIndex, actor in pairs(actors) do
        local cellObj = LoadedCells[cellDescription]
        local objData = cellObj and cellObj.data and cellObj.data.objectData
            and cellObj.data.objectData[uniqueIndex]
        if not (objData and objData.summon) and type(actor.refId) == "string" then
            local refIdLower = string.lower(actor.refId)

            -- 1) Зачёт убийств
            if actor.killer and actor.killer.pid and isPlayerAuthentified(actor.killer.pid) then
                local killerPids = { actor.killer.pid }
                local partyMembers = teamGroup and teamGroup.getGroupData
                    and teamGroup.getGroupData(actor.killer.pid) or {}
                for allyName, _ in pairs(partyMembers) do
                    local allyPid = getPidByName(allyName)
                    if allyPid and isPlayerAuthentified(allyPid)
                        and isKillEligible(actor.killer.pid, cellDescription, allyPid) then
                        if allyPid ~= actor.killer.pid then
                            table.insert(killerPids, allyPid)
                        end
                    end
                end
                for _, killerPid in ipairs(killerPids) do
                    initPlayerData(killerPid)
                    saveKill(killerPid, refIdLower)
                end
            end
            loadKillCountForEveryone(refIdLower)

            -- 2) ОПЫТ: единственный вызов computeXpAmount, без перезаписи.
            local xpAmount = computeXpAmount(refIdLower, objData)
            xpAmount = math.floor(xpAmount)
            if xpAmount < 1 then xpAmount = 1 end

            if cfg.xpDebugLog then
                tes3mp.LogMessage(enumerations.log.INFO, string.format(
                    "[PlayerProgress] kill refId=%s healthBase=%s xp=%d",
                    tostring(refIdLower),
                    tostring(objData and objData.stats and objData.stats.healthBase),
                    xpAmount
                ))
            end

            -- 3) Координаты смерти для радиуса выдачи XP
            local x, y, z = 0, 0, 0
            if objData and objData.location then
                x = objData.location.posX or 0
                y = objData.location.posY or 0
                z = objData.location.posZ or 0
            elseif actor.killer and actor.killer.pid then
                x = tes3mp.GetPosX(actor.killer.pid)
                y = tes3mp.GetPosY(actor.killer.pid)
                z = tes3mp.GetPosZ(actor.killer.pid)
            else
                for somePid, player in pairs(Players) do
                    if player:IsLoggedIn() and tes3mp.GetCell(somePid) == cellDescription then
                        x = tes3mp.GetPosX(somePid)
                        y = tes3mp.GetPosY(somePid)
                        z = tes3mp.GetPosZ(somePid)
                        break
                    end
                end
            end
            giveXpToNearbyPlayers(cellDescription, x, y, z, xpAmount)
        end
    end
end

-- ======================== РЕГИСТРАЦИЯ СОБЫТИЙ ========================
customEventHooks.registerHandler("OnServerPostInit", function()
    if next(WorldInstance.data.kills) then
        WorldInstance.data.kills = {}
        WorldInstance:QuicksaveToDrive()
    end
    tes3mp.LogMessage(enumerations.log.INFO, "[PlayerProgress] Running...")
end)

customEventHooks.registerHandler("OnPlayerAuthentified", function(eventStatus, pid)
    initPlayerData(pid)
    Players[pid].authentified = true
    loadAllKillCounts(pid)
    journalState[pid] = nil
end)

customEventHooks.registerHandler("OnPlayerDisconnect", function(eventStatus, pid)
    journalState[pid] = nil
end)

customEventHooks.registerValidator("OnWorldKillCount", function(eventStatus, pid)
    return customEventHooks.makeEventStatus(false, false)
end)

customEventHooks.registerHandler("OnActorDeath", onActorDeath)

return PlayerProgress