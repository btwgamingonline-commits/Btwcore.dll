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
    attrGain = 1
}

-- Атрибуты, которые повышаются (все, кроме Speed)
local attributesToIncrease = {
    "Strength", "Endurance", "Agility", "Intelligence",
    "Willpower", "Luck", "Personality"
}

local journalState = {}

-- Попытка загрузить limitedRefIds (если файл есть)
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
    local dist = math.sqrt(dx*dx + dy*dy + dz*dz)
    return dist <= radius
end

local function isKillEligible(pid, pidCellDescription, allyPid)
    if tes3mp.IsInExterior(pid) ~= tes3mp.IsInExterior(allyPid) then
        return false
    end
    if not tes3mp.IsInExterior(pid) and pidCellDescription ~= tes3mp.GetCell(allyPid) then
        return false
    end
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
    if kills[refId] == nil then
        kills[refId] = 1
    else
        kills[refId] = kills[refId] + 1
    end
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
local function saveProgress(player)
    local name = player.accountFile
    if player.hasAccount == false then return false end
    -- CoreScripts' JSON player wrapper drops the boolean returned by quicksave.
    if config and (not config.databaseType or config.databaseType == "json")
        and jsonInterface and jsonInterface.quicksave and name then
        if type(name) ~= "string" or name == "" or name == "." or name == ".." or name:find("[/\\%z]") then return false end
        return jsonInterface.quicksave("player/" .. name, player.data) == true
    end
    return player:QuicksaveToDrive() ~= false
end

local function addXpInternal(pid, amount, fromKill)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    if type(amount) ~= "number" or amount ~= amount or amount == math.huge or amount < 1 then return end
    amount = math.floor(amount)

    initPlayerData(pid)
    local data = player.data
    local oldStats, oldAttributes = data.stats, data.attributes
    local level = tonumber(oldStats.level) or 1
    if level >= cfg.levelMax then
        if fromKill then player:QuicksaveToDrive() end -- The kill counter still advances.
        return 0, "cap"
    end

    local oldProgress = data.customVariables.playerLevel
    local progress = tableHelper.deepCopy(oldProgress)
    local soul, cap = (tonumber(progress.soul) or 0) + amount, tonumber(progress.capSoul) or cfg.capSoulBase
    if cap <= 0 then cap = cfg.capSoulBase end
    local gainedLevels = 0
    while level + gainedLevels < cfg.levelMax and soul >= cap do
        soul, cap = soul - cap, math.floor(cap * cfg.capSoulGrowth)
        gainedLevels = gainedLevels + 1
    end

    local atCap = level + gainedLevels >= cfg.levelMax
    local credited = atCap and math.max(0, amount - soul) or amount
    progress.soul, progress.capSoul = atCap and 0 or soul, cap
    progress.levelSoul = (tonumber(progress.levelSoul) or 1) + gainedLevels
    data.customVariables.playerLevel = progress
    if gainedLevels > 0 then
        data.stats = tableHelper.deepCopy(oldStats)
        data.stats.level = level + gainedLevels
        data.stats.healthBase = (oldStats.healthBase or 0) + cfg.levelHealthGain * gainedLevels
        data.attributes = tableHelper.deepCopy(oldAttributes or {})
        for _, name in ipairs(attributesToIncrease) do
            local attribute = data.attributes[name]
            if type(attribute) == "table" then
                attribute.base = (attribute.base or 0) + cfg.attrGain * gainedLevels
            elseif type(attribute) == "number" then
                data.attributes[name] = attribute + cfg.attrGain * gainedLevels
            end
        end
    end
    local ok, saved = pcall(saveProgress, player)
    if not ok or not saved then
        data.customVariables.playerLevel, data.stats, data.attributes = oldProgress, oldStats, oldAttributes
        tes3mp.LogMessage(enumerations.log.ERROR, "[PlayerProgress] Failed saving XP for PID " .. pid)
        return nil, "save"
    end
    if gainedLevels > 0 and Players[pid] == player and player:IsLoggedIn() then
        player:LoadLevel()
        if not tes3mp.IsWerewolf(pid) then
            tes3mp.SetHealthBase(pid, data.stats.healthBase)
            tes3mp.SendStatsDynamic(pid)
        end
        for _, name in ipairs(attributesToIncrease) do
            local attribute = data.attributes[name]
            local base = type(attribute) == "table" and attribute.base or attribute
            if type(base) == "number" then tes3mp.SetAttributeBase(pid, tes3mp.GetAttributeId(name), base) end
        end
        tes3mp.SendAttributes(pid)
        tes3mp.PlaySpeech(pid, "level_Triumph.mp3")
        tes3mp.MessageBox(pid, -1, string.format(
            "Поздравляем! Вы достигли уровня %d!\nЗдоровье повышено на %d.\nАтрибуты повышены на %d.",
            data.stats.level, cfg.levelHealthGain * gainedLevels, cfg.attrGain * gainedLevels
        ))
    end
    return credited, atCap and "cap" or nil
end

function PlayerProgress.AddXp(pid, amount)
    return addXpInternal(pid, amount)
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
                local credited, status = addXpInternal(pid, amount, true)
                if Players[pid] == player and player:IsLoggedIn() then
                    if credited and credited > 0 then
                        local soul, capSoul = getXpProgress(pid)
                        local progress = status == "cap" and ("Достигнут максимальный уровень " .. cfg.levelMax)
                            or string.format("Прогресс: %d / %d", soul, capSoul)
                        tes3mp.MessageBox(pid, -1, string.format("Получено опыта: %d\n%s", credited, progress))
                    elseif status == "cap" then
                        tes3mp.MessageBox(pid, -1, "Достигнут максимальный уровень " .. cfg.levelMax .. ". Опыт больше не начисляется.")
                    elseif status == "save" then
                        tes3mp.MessageBox(pid, -1, "Не удалось сохранить опыт.")
                    end
                end
            end
        end
    end
end

-- ======================== КАЛЬКУЛЯЦИЯ ОПЫТА ========================
-- Tier-элита: tier_1_M, tier_2_M ... tier_5_M (и W_tier_N_M) → 1000, 2000 ... 5000 XP.
-- Все остальные: плавная гиперболическая кривая от здоровья, асимптота 1000 XP,
-- без скачков и без превышения лимита даже при healthBase = 65000.
local function computeXpAmount(refIdLower, objData)
    local tier = refIdLower:match("^w?_?tier_(%d+)_%d")
    if tier then
        tier = tonumber(tier)
        if tier and tier >= 1 then
            if tier > 5 then tier = 5 end
            return tier * 1000
        end
    end
    local health = (objData and objData.stats and objData.stats.healthBase) or 0
    if health <= 0 then return 100 end
    -- 1000 * h / (h + 800): при h=50 → 58, при h=800 → 500, при h→∞ → 1000.
    local xp = math.floor(1000 * health / (health + 800))
    if xp < 1 then xp = 1 end
    if xp > 1000 then xp = 1000 end
    return xp
end

-- ======================== ОБРАБОТЧИК СМЕРТИ АКТЁРА ========================
local function onActorDeath(eventStatus, pid, cellDescription, actors)
    for uniqueIndex, actor in pairs(actors) do
        local objData = LoadedCells[cellDescription] and LoadedCells[cellDescription].data.objectData[uniqueIndex]
        if not (objData and objData.summon) and type(actor.refId) == "string" then
        local refIdLower = string.lower(actor.refId) -- 1) Зачёт убийств
        if actor.killer and actor.killer.pid and isPlayerAuthentified(actor.killer.pid) then
            local killerPids = { actor.killer.pid }
            local partyMembers = teamGroup and teamGroup.getGroupData and teamGroup.getGroupData(actor.killer.pid) or {}
            for allyName, _ in pairs(partyMembers) do
                local allyPid = getPidByName(allyName)
                if allyPid and isPlayerAuthentified(allyPid) and isKillEligible(actor.killer.pid, cellDescription, allyPid) then
                    if allyPid ~= actor.killer.pid then
                        table.insert(killerPids, allyPid)
                    end
                end
            end
            for _, killerPid in ipairs(killerPids) do
                initPlayerData(killerPid)
                saveKill(killerPid, refIdLower)
            end
        end -- Отправляем обновлённый счётчик всем
        loadKillCountForEveryone(refIdLower)
        local xpAmount = computeXpAmount(refIdLower, objData)  -- 2) Выдача опыта
        if objData and objData.stats and objData.stats.healthBase then
            xpAmount = objData.stats.healthBase
        end
        if xpAmount <= 0 then xpAmount = 100 end

        local x, y, z = 0, 0, 0
        if objData and objData.location then
            x = objData.location.posX or 0
            y = objData.location.posY or 0
            z = objData.location.posZ or 0
        else
            if actor.killer and actor.killer.pid then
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
        end
        giveXpToNearbyPlayers(cellDescription, x, y, z, xpAmount)
        end -- non-summoned actor; portable Lua 5.1 (no goto)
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
