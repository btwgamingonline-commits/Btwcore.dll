local potionLimiter = {}
local vanillaPotionTable = {}
vanillaPotionTable = jsonInterface.load("custom/vanillapotions.json")

-- ========== НАСТРОЙКИ: ЗАКЛИНАНИЯ АЛХИМИИ (Tiers) ==========
local alhTierBonuses = {
    ["o_tod"] = 3,
    ["o_tod_ii"] = 6,
    ["o_tod_iii"] = 9,
    ["o_tod_iv"] = 12,
    ["o_tod_v"] = 15
}

-- =========================================================

local function GetMaxPotions(pid)
    local baseLimit = 1
    local player = Players[pid]
    if not player or not player.data or not player.data.spellbook then
        return baseLimit
    end
    local spellbook = player.data.spellbook
    local bestBonus = 0
    for spellId, bonus in pairs(alhTierBonuses) do
        if tableHelper.containsValue(spellbook, spellId) and bonus > bestBonus then
            bestBonus = bonus
        end
    end
    return baseLimit + bestBonus
end

local showMessageOnPotionEnd = true

function potionLimiter.getIsPotion(itemRefId)
    -- Крафтовые зелья (префикс $custom)
    if itemRefId and string.match(itemRefId, "^%$custom_potion") then
        return true
    end
    -- Стандартные и модовые зелья
    local recordStore = RecordStores["potion"]
    if recordStore.data.generatedRecords[itemRefId] ~= nil then
        return true
    elseif recordStore.data.permanentRecords[itemRefId] ~= nil then
        return true
    elseif vanillaPotionTable[itemRefId] ~= nil then
        return true
    end
    return false
end

function potionLimiter.OnPlayerItemUseValidator(eventStatus, pid, itemRefId)
    local isPotion = potionLimiter.getIsPotion(itemRefId)
    if not isPotion then
        return customEventHooks.makeEventStatus(nil, nil)
    end

    local activePotions = Players[pid].data.customVariables.activePotions or 0
    local maxActivePotions = GetMaxPotions(pid)

    if activePotions < maxActivePotions then
        return customEventHooks.makeEventStatus(nil, nil)
    else
        tes3mp.MessageBox(pid, -1, color.Red .. "Вы не можете использовать больше зелий (ваш лимит: " .. maxActivePotions .. ")." .. color.Default)
        return customEventHooks.makeEventStatus(false, nil)
    end
end

function potionLimiter.OnPlayerSpellsActiveHandler(eventStatus, pid, playerPacket)
    if eventStatus.validCustomHandlers ~= false and eventStatus.validDefaultHandler ~= false then
        local action = playerPacket.action
        local spells = playerPacket.spellsActive
        local activePotions = Players[pid].data.customVariables.activePotions or 0

        if action == enumerations.spellbook.SET then
            -- Полная перезапись активных эффектов: пересчитываем с нуля
            activePotions = 0
            for spellId, _ in pairs(spells) do
                if potionLimiter.getIsPotion(spellId) then
                    activePotions = activePotions + 1
                end
            end
        else
            for spellId, _ in pairs(spells) do
                if potionLimiter.getIsPotion(spellId) then
                    if action == enumerations.spellbook.ADD then
                        activePotions = activePotions + 1
                    elseif action == enumerations.spellbook.REMOVE then
                        activePotions = activePotions - 1
                        if showMessageOnPotionEnd and activePotions >= 0 then
                            tes3mp.MessageBox(pid, -1, "Эффект зелья закончился")
                        end
                    end
                end
            end
        end

        if activePotions < 0 then activePotions = 0 end
        Players[pid].data.customVariables.activePotions = activePotions
    end
end

function potionLimiter.OnPlayerDeath(eventStatus, pid)
    if eventStatus.validCustomHandlers ~= false and eventStatus.validDefaultHandler ~= false then
        Players[pid].data.customVariables.activePotions = 0
    end
end

-- Сброс счётчика при входе в игру (на случай рассинхронизации)
customEventHooks.registerHandler("OnPlayerAuthentified", function(eventStatus, pid)
    Players[pid].data.customVariables.activePotions = 0
end)

customEventHooks.registerValidator("OnPlayerItemUse", potionLimiter.OnPlayerItemUseValidator)
customEventHooks.registerHandler("OnPlayerSpellsActive", potionLimiter.OnPlayerSpellsActiveHandler)
customEventHooks.registerHandler("OnPlayerDeath", potionLimiter.OnPlayerDeath)

return potionLimiter