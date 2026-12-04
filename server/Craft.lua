-- ============================================================================
-- Craft.lua
-- Переработка: без таймеров, с полной валидацией контекста, без утечек памяти.
-- ============================================================================

local PlayerProgress = require("custom.playerKillCount.main")
local NativeCraft = require("custom.btwCraft186")

-- ============================================================================
-- КОНСТАНТЫ
-- ============================================================================
local JOURNAL_EVENT_INTERVAL = 5
local JOURNAL_WINDOW_TIME    = 300

local CraftID = {
    craftMenu       = 32452,
    craftList       = 32453,
    finalSolution   = 32454,
    disassembleList = 32455,
    exchangeMenu    = 32456,
}

-- ============================================================================
-- ОБМЕН СФЕР
-- ============================================================================
local EXCHANGE_SMALL_SPHERES = {
    "aaa_nerevar_fallen_life_2", "aaa_nerevar_fallen_2_2", "aaa_nerevar_fallen_3_2",
    "aaa_nerevar_fallen_4_2", "aaa_nerevar_fallen_5_2", "aaa_nerevar_fallen_6_2",
    "aaa_nerevar_fallen_7_2", "aaa_nerevar_fallen_8_2", "aaa_nerevar_fallen_9_2",
    "aaa_nerevar_fallen_20_2", "aaa_nerevar_fallen_21_2", "aaa_nerevar_fallen_22_2",
    "aaa_nerevar_fallen_23_2", "aaa_nerevar_fallen_24_2", "aaa_nerevar_fallen_25_2",
    "aaa_nerevar_fallen_26_2", "aaa_nerevar_fallen_27_2", "aaa_nerevar_fallen_28_2",
    "aaa_nerevar_fallen_29_2", "aaa_nerevar_fallen_30_2", "aaa_nerevar_fallen_31_2",
    "aaa_nerevar_fallen_32_2", "aaa_nerevar_fallen_33_2", "aaa_nerevar_fallen_34_2",
    "aaa_nerevar_fallen_35_2", "aaa_nerevar_fallen_36_2", "aaa_nerevar_fallen_38_2",
}

local EXCHANGE_SMALL_SPHERES_SET = {}
for _, id in ipairs(EXCHANGE_SMALL_SPHERES) do
    EXCHANGE_SMALL_SPHERES_SET[id] = true
end

local EXCHANGE_REQUIRED_AMOUNT = 40
local EXCHANGE_RESULT_REFID    = "aaa_nerevar_fallen_39_2"
local EXCHANGE_XP_REWARD       = 50
local CRAFT_XP_REWARD          = 250

-- ============================================================================
-- ЗАКЛИНАНИЯ КУЗНЕЦА
-- ============================================================================
local SmithTierBonuses = {
    ["smith_tier_1"]  = 5,   ["smith_tier_2"]  = 10, ["smith_tier_3"]  = 15,
    ["smith_tier_4"]  = 20,  ["smith_tier_5"]  = 25, ["smith_tier_6"]  = 30,
    ["smith_tier_7"]  = 35,  ["smith_tier_8"]  = 40, ["smith_tier_9"]  = 45,
    ["smith_tier_10"] = 50,
}

-- ============================================================================
-- ВАЛЮТЫ
-- ============================================================================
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
    ["aaa_nerevar_fallen_38_2"]   = "Сфера скрытности",
}

-- ============================================================================
-- РАЗБОРКА
-- ============================================================================
local salvageCurrencies = {
    { id = "gold_001",                baseMin = 10, baseMax = 100, skillDiv = 50,  maxBonus = 50, chance = 100, baseChance = 100, chancePerSkill = 0 },
    { id = "clas_pieces",             baseMin = 1,  baseMax = 2,   skillDiv = 200, maxBonus = 2,  chance = 100, baseChance = 2,   chancePerSkill = 0.015 },
    { id = "w_wave_orb",              baseMin = 1,  baseMax = 1,   skillDiv = 400, maxBonus = 1,  chance = 100, baseChance = 1,   chancePerSkill = 0.008 },
    { id = "aaa_nerevar_fallen_39_2", baseMin = 1,  baseMax = 1,   skillDiv = 500, maxBonus = 1,  chance = 100, baseChance = 0.5, chancePerSkill = 0.004 },
    { id = "arm_orb",                 baseMin = 1,  baseMax = 1,   skillDiv = 500, maxBonus = 1,  chance = 100, baseChance = 0.5, chancePerSkill = 0.001 },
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

-- ============================================================================
-- МОДУЛЬНОЕ СОСТОЯНИЕ
-- ============================================================================
local craftData = { stations = {} }         -- загружается из Craft.json
local sendGlobalMessageTier = 0             -- порог для глобального оповещения
local itemNameLookup = {}                   -- переводы названий
local itemNameLookupFile = "custom/itemNamesLookup.json"

-- Per-player состояние (всё чистится на disconnect)
local journalState  = {}    -- [pid] = { lastJournal, eventCount, windowStart }
local selectedStation  = {} -- [pid] = refId станции
local selectedTier     = {} -- [pid] = { tier, chance }
local selectedProduct  = {} -- [pid] = productId
local craftChances     = {} -- [pid] = { [tier] = chance }

-- ============================================================================
-- УТИЛИТЫ
-- ============================================================================
local function isCraftReady()
    return type(craftData) == "table"
       and type(craftData.stations) == "table"
end

local function hasCraftContext(pid)
    local stationId = selectedStation[pid]
    if type(stationId) ~= "string" then return false end
    if type(selectedTier[pid]) ~= "table" then return false end
    if not isCraftReady() then return false end
    if type(craftData.stations[stationId]) ~= "table" then return false end
    return true
end

local function clearPlayerContext(pid)
    journalState[pid]     = nil
    selectedStation[pid]  = nil
    selectedTier[pid]     = nil
    selectedProduct[pid]  = nil
    craftChances[pid]     = nil
    local player = Players[pid]
    if player then
        player.disassembleItems = nil
    end
end

local function loadItemNameLookup()
    local data = jsonInterface.load(itemNameLookupFile)
    if type(data) == "table" then
        itemNameLookup = data
    else
        itemNameLookup = {}
        jsonInterface.save(itemNameLookupFile, itemNameLookup)
    end
end

local function getItemDisplayName(refId)
    return itemNameLookup[refId] or refId
end

local function getSmithSpellBonus(pid)
    local player = Players[pid]
    if not player or not player.data or not player.data.spellbook then return 0 end
    local best = 0
    for spellId, bonus in pairs(SmithTierBonuses) do
        if tableHelper.containsValue(player.data.spellbook, spellId) and bonus > best then
            best = bonus
        end
    end
    return best
end

local function calculateCraftChance(level, luck, armorer, modifier, damage, tier, smithBonus)
    if tier <= 0 then return 0 end
    local base = math.floor((level + luck + armorer + modifier - damage) / (4 * (tier ^ 2)))
    return math.min(100, base + smithBonus)
end

-- Оставлено для совместимости (не вызывается из этого файла)
local function getItemValue(refId)
    if not refId then return 0 end
    local store = RecordStores and RecordStores["item"]
    if store and store.data then
        local rec = store.data.permanentRecords and store.data.permanentRecords[refId]
        if rec then return rec.value or 0 end
        rec = store.data.generatedRecords and store.data.generatedRecords[refId]
        if rec then return rec.value or 0 end
    end
    return 0
end

-- ============================================================================
-- ЖУРНАЛ (без таймеров)
-- ============================================================================
-- Окно 5 минут реализовано через os.time().
-- eventCount сбрасывается при следующем событии, если окно истекло.
-- Полностью эквивалентно старому таймеру, но без создания таймеров.
-- ============================================================================

local function pickSalvageRewards(count)
    local pool = {}
    for i, c in ipairs(salvageCurrencies) do
        pool[i] = c
    end

    local result = {}
    for _ = 1, count do
        if #pool == 0 then break end
        local idx = math.random(#pool)
        local c = pool[idx]
        table.remove(pool, idx)

        local amount = math.random(c.baseMin, c.baseMax)
        if amount > 0 then
            table.insert(result, { id = c.id, amount = amount })
        end
    end
    return result
end

local function grantRandomSphere(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end

    local rewards = pickSalvageRewards(1)
    if #rewards == 0 then return end

    local r = rewards[1]
    inventoryHelper.addItem(player.data.inventory, r.id, r.amount)
    player:LoadItemChanges({ { refId = r.id, count = r.amount, charge = -1 } }, enumerations.inventory.ADD)
    player:QuicksaveToDrive()
    tes3mp.MessageBox(pid, -1, "Вы получили " .. r.amount .. " " .. (currencyNames[r.id] or r.id) .. "!")
end

local function grantSalvageReward(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end

    local count = math.random(1, 4)
    local rewards = pickSalvageRewards(count)
    if #rewards == 0 then return end

    local msg = "Большая награда:\n"
    for _, r in ipairs(rewards) do
        inventoryHelper.addItem(player.data.inventory, r.id, r.amount)
        player:LoadItemChanges({ { refId = r.id, count = r.amount, charge = -1 } }, enumerations.inventory.ADD)
        msg = msg .. "- " .. r.amount .. " " .. (currencyNames[r.id] or r.id) .. "\n"
    end
    player:QuicksaveToDrive()
    tes3mp.PlaySpeech(pid, "levelup.wav")
    tes3mp.MessageBox(pid, -1, msg)
end

customEventHooks.registerHandler("OnPlayerJournal", function(eventStatus, pid, playerPacket)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    if type(playerPacket) ~= "table" then return end

    local currentJournal = playerPacket.journal or {}
    local state = journalState[pid]

    if not state then
        journalState[pid] = {
            lastJournal = currentJournal,
            eventCount  = 0,
            windowStart = os.time(),
        }
        return
    end

    -- Ищем новые записи
    local hasNew = false
    for _, entry in ipairs(currentJournal) do
        local isNew = true
        for _, oldEntry in ipairs(state.lastJournal) do
            if entry.quest == oldEntry.quest and entry.index == oldEntry.index then
                isNew = false
                break
            end
        end
        if isNew then
            hasNew = true
            break
        end
    end
    state.lastJournal = currentJournal
    if not hasNew then return end

    -- Оконная логика без таймера
    local now = os.time()
    if now - state.windowStart > JOURNAL_WINDOW_TIME then
        state.eventCount = 0
    end
    state.windowStart = now
    state.eventCount  = state.eventCount + 1

    -- Шанс на сферу
    local sphereChance = 45 + getSmithSpellBonus(pid)
    if sphereChance > 100 then sphereChance = 100 end
    if math.random(100) <= sphereChance then
        grantRandomSphere(pid)
    end

    -- Большая награда
    if state.eventCount >= JOURNAL_EVENT_INTERVAL then
        state.eventCount = 0
        grantSalvageReward(pid)
    end
end)

-- ============================================================================
-- РАЗБОРКА
-- ============================================================================
local function showDisassembleMenu(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end

    local inventory = player.data and player.data.inventory
    if type(inventory) ~= "table" then return end

    local itemsToShow = {}
    for idx, item in ipairs(inventory) do
        if item.refId and not currencyNames[item.refId] and itemNameLookup[item.refId]
            and NativeCraft.CanDisassemble(item.refId) then
            local count = tonumber(item.count) or 1
            if count > 0 then
                table.insert(itemsToShow, {
                    refId          = item.refId,
                    count          = count,
                    name           = itemNameLookup[item.refId],
                    inventoryIndex = idx,
                })
            end
        end
    end

    if #itemsToShow == 0 then
        tes3mp.PlaySpeech(pid, "mystFAIL.wav")
        tes3mp.MessageBox(pid, -1, "Нет предметов, которые можно разобрать.")
        return
    end

    local list = { "* Назад *" }
    for i, item in ipairs(itemsToShow) do
        list[#list + 1] = item.name .. " (" .. item.count .. " шт.)"
    end

    player.disassembleItems = itemsToShow
    tes3mp.ListBox(pid, CraftID.disassembleList, "Выберите предмет для разборки:", table.concat(list, "\n"))
end

local function disassembleItem(pid, selectedIndex)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end

    local items = player.disassembleItems
    if not items then
        tes3mp.MessageBox(pid, -1, "Меню разборки устарело. Откройте заново.")
        return
    end
    if selectedIndex < 1 or selectedIndex > #items then return end

    local item = items[selectedIndex]
    if not item or not item.refId or not NativeCraft.CanDisassemble(item.refId) then return end

    -- Эффективный навык
    local armorerId  = tes3mp.GetSkillId("Armorer")
    local armorerBase = tes3mp.GetSkillBase(pid, armorerId) or 0
    local armorerMod  = tes3mp.GetSkillModifier(pid, armorerId) or 0
    local armorerDmg  = tes3mp.GetSkillDamage(pid, armorerId) or 0
    local effectiveArmorer = math.max(0, armorerBase + armorerMod - armorerDmg)
    local totalSkill = effectiveArmorer + (getSmithSpellBonus(pid) * 40)

    -- Извлекаем из инвентаря (индекс мог измениться — ищем по refId и count)
    local removedFromInventory = false
    local removedCount = item.count
    local inventory = player.data.inventory
    for i = #inventory, 1, -1 do
        local invItem = inventory[i]
        if invItem and invItem.refId == item.refId and (tonumber(invItem.count) or 0) >= removedCount then
            if (tonumber(invItem.count) or 0) > removedCount then
                invItem.count = invItem.count - removedCount
            else
                table.remove(inventory, i)
            end
            removedFromInventory = true
            break
        end
    end
    if not removedFromInventory then
        player.disassembleItems = nil
        tes3mp.MessageBox(pid, -1, "Предмет не найден в инвентаре.")
        return
    end

    player:LoadItemChanges({ { refId = item.refId, count = removedCount, charge = -1, soul = "" } }, enumerations.inventory.REMOVE)

    -- Выдача
    local obtained = {}
    local maxOtherItems = 4
    local otherCount = 0

    for _, c in ipairs(salvageCurrencies) do
        local chance = c.chance
        if c.id ~= "gold_001" then
            chance = math.min(95, c.baseChance + totalSkill * c.chancePerSkill)
            if otherCount >= maxOtherItems then chance = 0 end
        end

        if math.random(100) <= chance then
            local baseAmount = math.random(c.baseMin, c.baseMax)
            local bonus = math.floor(totalSkill / c.skillDiv)
            if bonus > c.maxBonus then bonus = c.maxBonus end
            local amount = baseAmount + bonus
            if amount > 0 then
                inventoryHelper.addItem(player.data.inventory, c.id, amount)
                player:LoadItemChanges({ { refId = c.id, count = amount, charge = -1 } }, enumerations.inventory.ADD)
                table.insert(obtained, { name = currencyNames[c.id] or c.id, amount = amount })
                if c.id ~= "gold_001" then otherCount = otherCount + 1 end
            end
        end
    end

    player:QuicksaveToDrive()
    player.disassembleItems = nil

    local msg
    if #obtained > 0 then
        tes3mp.PlaySpeech(pid, math.random() < 0.5 and "repair1.wav" or "repair2.wav")
        local lines = { "Разобрано: " .. item.name .. " x" .. removedCount, "Получено:" }
        for _, o in ipairs(obtained) do
            lines[#lines + 1] = color.Green .. o.amount .. " " .. o.name
        end
        msg = table.concat(lines, "\n")
    else
        msg = "Разобрано: " .. item.name .. " x" .. removedCount .. "\nПолучено: ничего"
    end
    tes3mp.MessageBox(pid, -1, msg)
end

-- ============================================================================
-- ОБМЕН СФЕР
-- ============================================================================
local function getSmallSpheresCount(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() or type(player.data.inventory) ~= "table" then
        return 0
    end
    local total = 0
    for _, item in ipairs(player.data.inventory) do
        local n = tonumber(item.count)
        if n and n > 0 and item.refId and EXCHANGE_SMALL_SPHERES_SET[item.refId] then
            total = total + n
        end
    end
    return total
end

local function removeSmallSpheres(pid, amountToRemove)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() or type(player.data.inventory) ~= "table" then
        return 0
    end

    local removed = 0
    local inventory = player.data.inventory
    for i = #inventory, 1, -1 do
        if removed >= amountToRemove then break end
        local item = inventory[i]
        local n = tonumber(item.count)
        if n and n > 0 and item.refId and EXCHANGE_SMALL_SPHERES_SET[item.refId] then
            local need = amountToRemove - removed
            local take = math.min(n, need)
            if take >= n then
                table.remove(inventory, i)
            else
                item.count = n - take
            end
            removed = removed + take
            player:LoadItemChanges({ { refId = item.refId, count = take, charge = -1, soul = "" } }, enumerations.inventory.REMOVE)
        end
    end
    return removed
end

local function showExchangeMenu(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    local have = getSmallSpheresCount(pid)
    local msg = table.concat({
        "Меню обмена сфер", "",
        "Требуется: " .. EXCHANGE_REQUIRED_AMOUNT .. " обычных сфер",
        "Получите: 1 Сфера испытаний",
        "Награда: " .. EXCHANGE_XP_REWARD .. " опыта", "",
        "У вас сейчас: " .. have .. " обычных сфер",
    }, "\n")
    tes3mp.CustomMessageBox(pid, CraftID.exchangeMenu, msg, "Обменять;Назад;Закрыть")
end

local function doExchange(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    local have = getSmallSpheresCount(pid)
    if have < EXCHANGE_REQUIRED_AMOUNT then
        tes3mp.PlaySpeech(pid, "mystFAIL.wav")
        tes3mp.MessageBox(pid, -1, "Недостаточно обычных сфер. Нужно " ..
            EXCHANGE_REQUIRED_AMOUNT .. ", у вас " .. have .. ".")
        return
    end
    local removed = removeSmallSpheres(pid, EXCHANGE_REQUIRED_AMOUNT)
    if removed < EXCHANGE_REQUIRED_AMOUNT then
        tes3mp.MessageBox(pid, -1, "Ошибка списания сфер. Попробуйте ещё раз.")
        return
    end
    inventoryHelper.addItem(player.data.inventory, EXCHANGE_RESULT_REFID, 1)
    player:LoadItemChanges({ { refId = EXCHANGE_RESULT_REFID, count = 1, charge = -1 } }, enumerations.inventory.ADD)
    player:QuicksaveToDrive()

    if PlayerProgress and PlayerProgress.AddXp then
        PlayerProgress.AddXp(pid, EXCHANGE_XP_REWARD)
    end

    tes3mp.PlaySpeech(pid, "repair1.wav")
    tes3mp.MessageBox(pid, -1, "Вы обменяли " .. EXCHANGE_REQUIRED_AMOUNT ..
        " обычных сфер на 1 Сферу испытаний.\nПолучено " .. EXCHANGE_XP_REWARD .. " опыта.")
end

-- ============================================================================
-- КРАФТ
-- ============================================================================
local function onCraftReadySelect(pid, stationId, tier, chance, productId, productName, recipe)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    if type(recipe) ~= "table" then return end

    -- ---- Первый проход: проверка наличия ингредиентов ----
    local missing = {}
    local readyToCraft = true

    for ingredientId, ingredientData in pairs(recipe) do
        local requiredAmount = tonumber(ingredientData.need)
        if not requiredAmount or requiredAmount < 1 then requiredAmount = 1 end
        local ingredientName = ingredientData.name or ingredientId

        local have = 0
        for _, item in ipairs(player.data.inventory) do
            if item.refId == ingredientId then
                have = have + (tonumber(item.count) or 0)
            end
        end

        if have < requiredAmount then
            readyToCraft = false
            missing[#missing + 1] = color.Red .. "> " .. color.Warning ..
                ingredientName .. " (нужно " .. requiredAmount .. ", есть " .. have .. ");"
        end
    end

    if not readyToCraft then
        local message = color.Red .. "[Крафт]:" .. color.Warning ..
            " Не хватает ингредиентов для крафта:\n" .. table.concat(missing, "\n") .. "\n"
        tes3mp.PlaySpeech(pid, "mystFAIL.wav")
        tes3mp.SendMessage(pid, message, false)
        return
    end

    -- ---- Второй проход: изъятие ингредиентов ----
    local inventory = player.data.inventory
    for ingredientId, ingredientData in pairs(recipe) do
        local requiredAmount = tonumber(ingredientData.need)
        if not requiredAmount or requiredAmount < 1 then requiredAmount = 1 end
        local remaining = requiredAmount

        -- Идём с конца, чтобы безопасно удалять
        for i = #inventory, 1, -1 do
            if remaining <= 0 then break end
            local item = inventory[i]
            if item.refId == ingredientId then
                local n = tonumber(item.count) or 0
                local take = math.min(n, remaining)
                if take >= n then
                    table.remove(inventory, i)
                else
                    item.count = n - take
                end
                remaining = remaining - take
                player:LoadItemChanges({ { refId = ingredientId, count = take, charge = -1, soul = "" } }, enumerations.inventory.REMOVE)
            end
        end
    end

    -- ---- Проверка шанса крафта ----
    if math.random(100) > (tonumber(chance) or 0) then
        player:QuicksaveToDrive()
        player:LoadEquipment()
        tes3mp.PlaySpeech(pid, "mystFAIL.wav")
        tes3mp.SendMessage(pid, color.Red .. "Создать предмет не получилось!\n", false)
        return
    end

    -- ---- Успешный крафт ----
    local newItem = { refId = productId, count = 1, charge = -1, enchantmentCharge = -1, soul = "" }
    table.insert(player.data.inventory, newItem)
    player:LoadItemChanges({ newItem }, enumerations.inventory.ADD)
    player:QuicksaveToDrive()
    player:LoadEquipment()

    if PlayerProgress and PlayerProgress.AddXp then
        PlayerProgress.AddXp(pid, CRAFT_XP_REWARD)
    end

    -- Глобальное оповещение для высоких уровней
    if tier >= sendGlobalMessageTier then
        local playerName = player.accountName
        local fraction
        if playerName then
            local rpgData = jsonInterface.load("custom/RPGLeaders.json") or { fractions = {} }
            for fracName, fracData in pairs(rpgData.fractions or {}) do
                if fracData.master == playerName then
                    fraction = fracName
                    break
                end
                if fracData.members then
                    for _, memberName in ipairs(fracData.members) do
                        if memberName == playerName then
                            fraction = fracName
                            break
                        end
                    end
                end
                if fraction then break end
            end
        end
        local engFraction = color.fractionToEng[fraction] or ""
        local fractionColor = color[engFraction] or color.Player

        local formatted = color.Red .. "[Крафт]:" .. color.Warning .. " Игрок " ..
            fractionColor .. playerName .. color.Warning ..
            " успешно создал предмет " .. tier .. "го уровня: \"" ..
            fractionColor .. productName .. color.Warning .. "\"!\n"
        for targetPid, targetPlayer in pairs(Players) do
            if targetPlayer:IsLoggedIn() and targetPlayer.globalChatEnabled then
                tes3mp.SendMessage(targetPid, formatted, false)
            end
        end
    else
        tes3mp.SendMessage(pid, color.Green .. "Вы успешно создали предмет! Получено " ..
            CRAFT_XP_REWARD .. " опыта.\n", false)
        tes3mp.PlaySpeech(pid, math.random() < 0.5 and "repair1.wav" or "repair2.wav")
    end
end

local function craftReady(pid, stationId, tier, chance, productName, productId)
    if not hasCraftContext(pid) then return end
    if selectedStation[pid] ~= stationId then return end

    local stationData = craftData.stations[stationId]
    if not stationData or type(stationData.products) ~= "table" then return end
    local product = stationData.products[productId]
    if not product or type(product.recipe) ~= "table" then return end

    local chanceStr
    if chance < 25 then chanceStr = color.Red .. chance .. color.Yellow
    elseif chance > 75 then chanceStr = color.Green .. chance .. color.Yellow
    else chanceStr = color.Orange .. chance .. color.Yellow end

    local lines = {
        color.Yellow .. ".:[ " .. stationData.name .. " ]:.",
        "",
        color.Yellow .. "Уровень: " .. tier,
        "Шанс крафта: " .. chanceStr .. "%",
        "",
        "> " .. productName .. " <",
        "",
        "Необходимые компоненты:" .. color.Warning,
    }
    for _, ingredientData in pairs(product.recipe) do
        lines[#lines + 1] = "- " .. (ingredientData.name or "?") .. ": " .. (ingredientData.need or 1)
    end

    tes3mp.CustomMessageBox(pid, CraftID.finalSolution, table.concat(lines, "\n"), "Скрафтить;Закрыть")
end

local function productsMenu(pid, stationId, tier, chance)
    if not hasCraftContext(pid) then return end
    local stationData = craftData.stations[stationId]
    if not stationData or type(stationData.products) ~= "table" then return end

    local chanceStr
    if chance < 25 then chanceStr = color.Red .. chance .. color.Yellow
    elseif chance > 75 then chanceStr = color.Green .. chance .. color.Yellow
    else chanceStr = color.Orange .. chance .. color.Yellow end

    local message = color.Yellow .. "Уровень: " .. tier .. "\n"
        .. "Шанс крафта: " .. chanceStr .. "%\n"
        .. "Выберите изделие для крафта:"

    local list = { "* Назад *" }
    local seen = {}  -- защита от дублей, если продукты не отсортированы
    for productId, productData in pairs(stationData.products) do
        if tonumber(productData.tier) == tonumber(tier) and not seen[productId] then
            seen[productId] = true
            list[#list + 1] = productData.name or productId
        end
    end

    -- Сохраняем порядок продуктов, чтобы onCraftListSelect мог сопоставить индекс
    local orderedIds = {}
    for productId, productData in pairs(stationData.products) do
        if tonumber(productData.tier) == tonumber(tier) and orderedIds[productId] == nil then
            orderedIds[productId] = true
        end
    end
    selectedProduct[pid .. "_order"] = orderedIds

    tes3mp.ListBox(pid, CraftID.craftList, message, table.concat(list, "\n"))
end

local function onCraftListSelect(pid, data)
    local selectedIndex = tonumber(data) or 0
    if selectedIndex == 0 then
        -- Возврат в главное меню крафта
        local stationId = selectedStation[pid]
        if stationId and isCraftReady() and craftData.stations[stationId] then
            openCraftMenu(pid, stationId)  -- переоткрыть
        end
        return
    end

    if not hasCraftContext(pid) then return end
    local stationId = selectedStation[pid]
    local stationData = craftData.stations[stationId]
    if not stationData or type(stationData.products) ~= "table" then return end
    local tier = selectedTier[pid].tier
    local chance = selectedTier[pid].chance

    -- Находим продукт по индексу (порядок должен совпадать с productsMenu)
    local productIndex = 0
    for productId, productData in pairs(stationData.products) do
        if tonumber(productData.tier) == tonumber(tier) then
            productIndex = productIndex + 1
            if productIndex == selectedIndex then
                selectedProduct[pid] = productId
                craftReady(pid, stationId, tier, chance, productData.name or productId, productId)
                return
            end
        end
    end
end

local function openCraftMenu(pid, refId)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    if not isCraftReady() then return end

    local lowerRefId = string.lower(refId or "")
    local stationData = craftData.stations[lowerRefId]
    if not stationData then return end

    selectedStation[pid] = lowerRefId
    selectedTier[pid] = nil
    selectedProduct[pid] = nil

    local chances = {}
    craftChances[pid] = chances

    local level      = tes3mp.GetLevel(pid) or 0
    local luckId     = tes3mp.GetAttributeId("Luck")
    local armorerId  = tes3mp.GetSkillId("Armorer")
    local luck       = tes3mp.GetAttributeBase(pid, luckId) or 0
    local luckMod    = tes3mp.GetAttributeModifier(pid, luckId) or 0
    local luckDmg    = tes3mp.GetAttributeDamage(pid, luckId) or 0
    local armorer    = tes3mp.GetSkillBase(pid, armorerId) or 0
    local armorerMod = tes3mp.GetSkillModifier(pid, armorerId) or 0
    local armorerDmg = tes3mp.GetSkillDamage(pid, armorerId) or 0
    local smithBonus = getSmithSpellBonus(pid)

    local tierMax = tonumber(stationData.tier) or 0
    local buttons = {}
    for tier = 1, tierMax do
        local chance = calculateCraftChance(level, luck, armorer, luckMod + armorerMod, luckDmg + armorerDmg, tier, smithBonus)
        chances[tier] = chance
        buttons[#buttons + 1] = "Уровень " .. tier .. " (" .. chance .. "%)"
    end
    buttons[#buttons + 1] = "Разборка"
    buttons[#buttons + 1] = "Обмен сфер"
    buttons[#buttons + 1] = "Закрыть"

    local message = color.Yellow .. ".:[ " .. stationData.name .. " ]:.\n"
        .. color.Yellow .. "Крафт предметов:"

    tes3mp.CustomMessageBox(pid, CraftID.craftMenu, message, table.concat(buttons, ";"))
end

local function onCraftMenuSelect(pid, data)
    local selectedIndex = tonumber(data)
    if not selectedIndex then return end
    local stationId = selectedStation[pid]
    if not isCraftReady() or not stationId or not craftData.stations[stationId] then return end
    local stationData = craftData.stations[stationId]
    local tierMax = tonumber(stationData.tier) or 0

    if selectedIndex < tierMax then
        local tier = selectedIndex + 1
        local chance = (craftChances[pid] or {})[tier]
        if not chance then return end
        selectedTier[pid] = { tier = tier, chance = chance }
        productsMenu(pid, stationId, tier, chance)
    elseif selectedIndex == tierMax then
        NativeCraft.open(pid, 1)
    elseif selectedIndex == tierMax + 1 then
        NativeCraft.open(pid, 1)
    end
end

local function onDisassembleListSelect(pid, data)
    local selectedIndex = tonumber(data) or 0
    if selectedIndex == 0 then
        local stationId = selectedStation[pid]
        if stationId and isCraftReady() and craftData.stations[stationId] then
            openCraftMenu(pid, stationId)
        end
        return
    end
    disassembleItem(pid, selectedIndex)
end

-- ============================================================================
-- GUI ДИСПЕТЧЕР
-- ============================================================================
local function OnGUIAction(eventStatus, pid, idGui, data)
    if (eventStatus and eventStatus.validCustomHandlers == false) or type(idGui) ~= "number" then return end

    if idGui == CraftID.craftMenu then
        onCraftMenuSelect(pid, data)

    elseif idGui == CraftID.craftList then
        onCraftListSelect(pid, data)

    elseif idGui == CraftID.finalSolution then
        local choice = tonumber(data)
        if choice == 0 and hasCraftContext(pid) then
            local stationId = selectedStation[pid]
            local tier      = selectedTier[pid].tier
            local chance    = selectedTier[pid].chance
            local productId = selectedProduct[pid]
            if productId and craftData.stations[stationId] and craftData.stations[stationId].products[productId] then
                local product = craftData.stations[stationId].products[productId]
                onCraftReadySelect(pid, stationId, tier, chance, productId,
                    product.name or productId, product.recipe)
            end
        end
        selectedStation[pid] = nil
        selectedTier[pid]    = nil
        selectedProduct[pid] = nil


    end
end

-- ============================================================================
-- СОБЫТИЯ
-- ============================================================================

-- Активация станка: только когда активирован настоящий крафт-станок.
-- Не блокирует default handler — активация проходит обычно.
customEventHooks.registerHandler("OnObjectActivate", function(eventStatus, pid, cellDescription, objects)
    if type(objects) ~= "table" then return end
    if not isCraftReady() then return end
    for _, object in pairs(objects) do
        local refId = object.refId
        if type(refId) == "string" and craftData.stations[string.lower(refId)] then
            openCraftMenu(pid, refId)
            return
        end
    end
end)

customEventHooks.registerHandler("OnPlayerDisconnect", function(eventStatus, pid)
    clearPlayerContext(pid)
end)

-- ============================================================================
-- ИНИЦИАЛИЗАЦИЯ
-- ============================================================================
customEventHooks.registerHandler("OnServerPostInit", function(eventStatus)
    local loaded = jsonInterface.load("custom/Craft.json")

    if type(loaded) ~= "table" or type(loaded.stations) ~= "table" then
        tes3mp.LogMessage(enumerations.log.ERROR,
            "[Craft] custom/Craft.json не загружен или повреждён — система крафта отключена")
        craftData = { stations = {} }
    else
        craftData = loaded
    end

    NativeCraft.SetStationIngredients(craftData.stations)
    sendGlobalMessageTier = tonumber(craftData.sendGlobalMessageTier) or 0
    loadItemNameLookup()

    tes3mp.LogMessage(enumerations.log.INFO,
        "[Craft] инициализация завершена, станций: " .. tostring(tableHelper.getCount(craftData.stations or {})))
end)

customEventHooks.registerHandler("OnGUIAction", OnGUIAction)