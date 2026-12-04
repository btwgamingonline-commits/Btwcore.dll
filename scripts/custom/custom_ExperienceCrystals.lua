local config = {}

config.random = 25 -- Шанс дропа
config.maxLevelAttributes = 300 -- Максимальное значение всех атрибутов
config.maxLevelSkills = 300 -- Максимальное значение всех навыков
config.maxLevel = 25 -- Максимальный уровень персонажа
config.maxHealth = 5000 -- Максимальный значение здоровья

-- Заклинания, увеличивающие шанс дропа сфер (можно расширять)
local sphereDropSpells = {
    ["o_s_sphere_1"] = 5,   -- +5%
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
local clasPiecesDropSpells={}
for level=1,10 do
 sphereDropSpells["btw_sphere_drop116_"..level]=5*level
 clasPiecesDropSpells["btw_scroll_drop116_"..level]=level
 -- Existing external o_s_sphere abilities retain their old two bonuses.
 clasPiecesDropSpells["o_s_sphere_"..level]=level
end
local function hasDropSpell116(player,id)
 for _,v in pairs(player.data.spellbook or{})do
  local s=type(v)=="table"and v.spellId or v
  if type(s)=="string"and s:lower()==id:lower()then return true end
 end
 return false
end
------------ сферы
local function getSphereDropBonus(pid)
    local player = Players[pid]
    if not player or not player.data.spellbook then return 0 end
    local maxBonus = 0
    for spellId, bonus in pairs(sphereDropSpells) do
        if hasDropSpell116(player,spellId) and bonus > maxBonus then
            maxBonus = bonus
        end
    end
    return maxBonus
end
------------ скитки
local function getClasPiecesDropBonus(pid)
    local player = Players[pid]
    if not player or not player.data.spellbook then return 0 end
    local maxLevel = 0
    for spellId, level in pairs(clasPiecesDropSpells) do
        if hasDropSpell116(player,spellId) and level > maxLevel then
            maxLevel = level
        end
    end
    return maxLevel * 2   -- +2% за каждый уровень самого высокого заклинания
end

local custom_ExperienceCrystals = {}
local summonedCreatures = {}

-- A death report's pid is the cell authority, not necessarily the killer.
-- Use the parsed ActorDeath identity; never call GetActorKiller* with a UID.
local function rewardPlayer118(pid,name)
    pid=tonumber(pid)
    local p=pid and Players[pid]
    if p and p.IsLoggedIn and p:IsLoggedIn() and (name==nil or name==p.accountName) then return pid,p end
end
local function rewardKiller118(actor,cell)
    local killer=type(actor)=="table" and actor.killer
    if type(killer)~="table" then return nil end
    if killer.pid~=nil then return rewardPlayer118(killer.pid,killer.playerName) end
    local uid=killer.uniqueIndex
    if type(uid)~="string" or not uid:match("^%d+%-%d+$") then return nil end
    local o=cell.data.objectData[uid]
    if not o or o.cellChangeTo then
        o=nil
        for _,c in pairs(LoadedCells or {})do
            local candidate=c.data and c.data.objectData and c.data.objectData[uid]
            if candidate and not candidate.cellChangeTo then o=candidate;break end
        end
    end
    if type(o)~="table" or type(o.summon)~="table" or type(o.summon.summoner)~="table" then return nil end
    local owner=o.summon.summoner
    for pid,p in pairs(Players or {})do
        local named=owner.playerName or owner.accountName or owner.name
        local matches=owner.pid~=nil and tonumber(owner.pid)==pid or owner.pid==nil and type(named)=="string" and named==p.accountName
        if matches and rewardPlayer118(pid,named) and p.summons and p.summons[uid] and
            (type(p.summons[uid])~="string" or string.lower(p.summons[uid])==string.lower(o.refId or "")) then return pid,p end
    end
end
local function processDeath118(cellDescription,cell,uniqueIndex,actor,locations)
    local actorData=cell.data.objectData[uniqueIndex]
    if type(actorData)~="table" or actorData.cellChangeTo or actorData.spawnedCrystal or actorData.btwCrystalDeath118 then return end
    if summonedCreatures[uniqueIndex] or actorData.summon or actorData.btwSummon75 or actorData.btwReanimate73 then
        summonedCreatures[uniqueIndex]=nil;return
    end
    if type(actorData.refId)~="string"then return end
    local ref=string.lower(actorData.refId)
    if ref=="db_assassin1" or ref=="instance_" then return end
    local killerPid=rewardKiller118(actor,cell)
    if killerPid==nil then return end -- no bonus/reward attributed to a reporting authority
    local location=locations[uniqueIndex]
    if not location then return end
    -- An attempted roll is final for this corpse, including a miss. It is part
    -- of the existing cell record (no unbounded in-memory event history).
    actorData.btwCrystalDeath118=true
    if ref:match("^tier_1%.5_") then
        logicHandler.CreateObjectAtLocation(cellDescription,location,{refId="rb_treasure_02_3",count=1,charge=-1,enchantmentCharge=-1,soul=""},"place")
        logicHandler.DeleteObjectForEveryone(cellDescription,uniqueIndex);return true
    end
    if ref:match("^d_symphony_creature_0") then
        logicHandler.CreateObjectAtLocation(cellDescription,location,{refId="CLAS_PIECES",count=10,charge=-1,enchantmentCharge=-1,soul=""},"place")
        logicHandler.DeleteObjectForEveryone(cellDescription,uniqueIndex);return true
    end
    -- Дроп для dwr_ мобов: CLAS_PIECES
    if string.match(ref, "dwr_") then
        local clasDropChance = 10  -- базовый шанс
        if killerPid then
            clasDropChance = clasDropChance + getClasPiecesDropBonus(killerPid)
        end
        clasDropChance = math.min(clasDropChance, 100)

        if math.random(100) <= clasDropChance then
            local clasData = {refId = "CLAS_PIECES", count = 1, charge = -1, enchantmentCharge = -1, soul = ""}
            logicHandler.CreateObjectAtLocation(cellDescription, location, clasData, "place")
            actorData.spawnedCrystal = true
        end
        return true
    end

    -- Дроп сфер для остальных мобов
    local dropChance = config.random
    if killerPid then
        dropChance = dropChance + getSphereDropBonus(killerPid)
    end
    dropChance = math.min(dropChance, 100)

    if math.random(100) <= dropChance then
        local aaa_nerevar_fallen_pool = {"aaa_nerevar_fallen_life_2", "aaa_nerevar_fallen_2_2", "aaa_nerevar_fallen_3_2", "aaa_nerevar_fallen_4_2", "aaa_nerevar_fallen_5_2", "aaa_nerevar_fallen_6_2", "aaa_nerevar_fallen_7_2", "aaa_nerevar_fallen_8_2", "aaa_nerevar_fallen_9_2", "aaa_nerevar_fallen_11_2", "aaa_nerevar_fallen_12_2", "aaa_nerevar_fallen_13_2", "aaa_nerevar_fallen_14_2", "aaa_nerevar_fallen_17_2", "aaa_nerevar_fallen_18_2", "aaa_nerevar_fallen_19_2", "aaa_nerevar_fallen_20_2", "aaa_nerevar_fallen_21_2", "aaa_nerevar_fallen_22_2", "aaa_nerevar_fallen_23_2", "aaa_nerevar_fallen_24_2", "aaa_nerevar_fallen_25_2", "aaa_nerevar_fallen_26_2", "aaa_nerevar_fallen_27_2", "aaa_nerevar_fallen_28_2", "aaa_nerevar_fallen_29_2", "aaa_nerevar_fallen_30_2", "aaa_nerevar_fallen_31_2", "aaa_nerevar_fallen_32_2", "aaa_nerevar_fallen_33_2", "aaa_nerevar_fallen_34_2", "aaa_nerevar_fallen_35_2", "aaa_nerevar_fallen_36_2", "aaa_nerevar_fallen_37_2", "aaa_nerevar_fallen_38_2", "aaa_nerevar_fallen_39_2", "aaa_nerevar_fallen_41_2"}
        local selectedRefId = aaa_nerevar_fallen_pool[math.random(#aaa_nerevar_fallen_pool)]
        local objectData = {refId = selectedRefId, count = 1, charge = -1, enchantmentCharge = -1, soul = ""}
        logicHandler.CreateObjectAtLocation(cellDescription, location, objectData, "place")
        actorData.spawnedCrystal = true
    end
    return true
end
customEventHooks.registerHandler("OnActorDeath",function(eventStatus,pid,cellDescription,actors)
    if eventStatus and(eventStatus.validDefaultHandler==false or eventStatus.validCustomHandlers==false)then return end
    local cell=LoadedCells[cellDescription]
    if not cell or not cell.data or type(cell.data.objectData)~="table" or type(actors)~="table" then return end
    -- Read one snapshot for the whole death packet, not one native actor scan
    -- per dead target. Reuse the original validated six-field location format.
    local locations={}
    tes3mp.ReadCellActorList(cellDescription)
    for index=0,tes3mp.GetActorListSize()-1 do
        local uid=tes3mp.GetActorRefNum(index).."-"..tes3mp.GetActorMpNum(index)
        locations[uid]={posX=tes3mp.GetActorPosX(index),posY=tes3mp.GetActorPosY(index),posZ=tes3mp.GetActorPosZ(index),
            rotX=tes3mp.GetActorRotX(index),rotY=tes3mp.GetActorRotY(index),rotZ=tes3mp.GetActorRotZ(index)}
    end
    local changed=false
    for uid,actor in pairs(actors)do
        if type(uid)=="string" and uid:match("^%d+%-%d+$") and type(actor)=="table" then if processDeath118(cellDescription,cell,uid,actor,locations)then changed=true end end
    end
    -- Persist missed rolls too, so a duplicate packet/restart cannot reroll.
    if changed then cell:Save()end
end)

-- ============================================================
--  ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ДЛЯ РАБОТЫ СО СФЕРАМИ
-- ============================================================

-- Удаляет один экземпляр предмета из инвентаря (используется levelup/increaseHealth)
local function removeSingleItemFromInventory(pid, itemId)
    local inventoryTemp = Players[pid].data.inventory
    local removedItem = nil
    for index, item in pairs(inventoryTemp) do
        if item.refId == itemId then
            if item.count > 1 then
                item.count = item.count - 1
                removedItem = {refId = itemId, count = 1, charge = item.charge or -1, enchantmentCharge = item.enchantmentCharge or -1, soul = item.soul or ""}
            else
                removedItem = item
                table.remove(Players[pid].data.inventory, index)
            end
            tableHelper.cleanNils(Players[pid].data.inventory)
            break
        end
    end
    if removedItem then
        Players[pid]:LoadItemChanges({ removedItem }, enumerations.inventory.REMOVE)
        Players[pid]:LoadEquipment()
    end
end

-- Сколько сфер нужно для +1 к навыку/атрибуту при текущем base
local function getSpheresRequiredForNextPoint(base)
    if base < 100 then return 1
    elseif base < 120 then return 2
    elseif base < 150 then return 10
    else return 100 end
end

-- Сколько сфер данного refId сейчас у игрока (сумма по всем стакам)
local function getSphereCountInInventory(pid, refId)
    local count = 0
    for _, item in pairs(Players[pid].data.inventory) do
        if item.refId == refId then
            count = count + (item.count or 1)
        end
    end
    return count
end

-- Удаляет сразу N сфер одного типа, возвращает фактически удалённое количество
local function removeMultipleItemsFromInventory(pid, refId, count)
    local toRemove = count
    local inventory = Players[pid].data.inventory
    local removed = {}

    for index = #inventory, 1, -1 do
        if toRemove <= 0 then break end
        local item = inventory[index]
        if item.refId == refId then
            local take = math.min(item.count or 1, toRemove)
            table.insert(removed, {
                refId = refId, count = take,
                charge = item.charge or -1,
                enchantmentCharge = item.enchantmentCharge or -1,
                soul = item.soul or ""
            })
            if (item.count or 1) > take then
                item.count = item.count - take
            else
                table.remove(inventory, index)
            end
            toRemove = toRemove - take
        end
    end

    tableHelper.cleanNils(inventory)
    if #removed > 0 then
        Players[pid]:LoadItemChanges(removed, enumerations.inventory.REMOVE)
        Players[pid]:LoadEquipment()
    end
    return count - toRemove
end

-- ============================================================
--  ПРОКАЧКА
-- ============================================================

local function levelup(pid, refId)
    local level = tes3mp.GetLevelProgress(pid)
    if level < config.maxLevel then
        Players[pid].data.stats.levelProgress = level + 1
        tes3mp.SetLevelProgress(pid, level + 1)
        tes3mp.SendLevel(pid)
        removeSingleItemFromInventory(pid, refId)
        tes3mp.PlaySpeech(pid, "Fx\\inter\\levelup.wav")
        tes3mp.MessageBox(pid, -1, "Разбив сферу вы вобрали в себя ее силу")
    else
        tes3mp.MessageBox(pid, -1, color.Red .. "Достигнут предел уровня")
    end
end

local function increaseHealth(pid, refId)
    local healthBase = tes3mp.GetHealthBase(pid)
    local healthCurrent = tes3mp.GetHealthCurrent(pid)
    if healthBase < config.maxHealth then
        local delta
        if healthBase <= 500 then
            delta = 3
        elseif healthBase <= 1000 then
            delta = 2
        else
            delta = 1
        end
        local newHealthBase = healthBase + delta
        tes3mp.SetHealthBase(pid, newHealthBase)
        tes3mp.SetHealthCurrent(pid, healthCurrent)
        Players[pid].data.stats.healthBase = newHealthBase
        Players[pid].data.stats.healthCurrent = healthCurrent
        Players[pid]:LoadStatsDynamic()
        tes3mp.SendStatsDynamic(pid)

        removeSingleItemFromInventory(pid, refId)
        tes3mp.PlaySpeech(pid, "Fx\\inter\\levelup.wav")
        tes3mp.MessageBox(pid, -1, "Разбив сферу вы вобрали в себя ее силу")
    else
        tes3mp.MessageBox(pid, -1, color.Red .. "Достигнут предел здоровья")
    end
end

local function increaseSkill(pid, skillName, refId)
    local skillId = tes3mp.GetSkillId(skillName)
    local base = tes3mp.GetSkillBase(pid, skillId)
    local skillData = Players[pid].data.skills[skillName]
    if not skillData then
        skillData = {}
        Players[pid].data.skills[skillName] = skillData
    end

    local maxLevel = config.maxLevelSkills
    if skillName == "Acrobatics" then
        maxLevel = 120
    end

    if base >= maxLevel then
        tes3mp.MessageBox(pid, -1, color.Red .. "Достигнут максимум развития в навыке")
        return
    end

    local spheresNeeded = getSpheresRequiredForNextPoint(base)
    local spheresHave   = getSphereCountInInventory(pid, refId)

    if spheresHave < spheresNeeded then
        tes3mp.MessageBox(pid, -1,
            color.Red .. "Недостаточно сфер!\n" ..
            "Нужно для +1: " .. spheresNeeded .. "\n" ..
            "У вас в инвентаре: " .. spheresHave)
        return
    end

    local removed = removeMultipleItemsFromInventory(pid, refId, spheresNeeded)
    if removed < spheresNeeded then
        tes3mp.MessageBox(pid, -1, color.Red .. "Ошибка списания сфер.")
        return
    end

    base = base + 1
    skillData.base = base
    skillData.progress = 0

    tes3mp.SetSkillBase(pid, skillId, base)
    Players[pid]:LoadSkills()
    tes3mp.SendSkills(pid)
    Players[pid]:Save()

    tes3mp.PlaySpeech(pid, "Fx\\inter\\levelup.wav")
    tes3mp.MessageBox(pid, -1,
        "Разбив " .. spheresNeeded .. " сфер, вы повысили навык до " .. base)
end

local function increaseAttributes(pid, attributeName, refId)
    local AttributeId = tes3mp.GetAttributeId(attributeName)
    local base = tes3mp.GetAttributeBase(pid, AttributeId)
    local attributeData = Players[pid].data.attributes[attributeName]
    if not attributeData then
        attributeData = {}
        Players[pid].data.attributes[attributeName] = attributeData
    end

    local maxLevel = config.maxLevelAttributes
    if attributeName == "Speed" then
        maxLevel = 100
    end

    if base >= maxLevel then
        if attributeName == "Speed" then
            tes3mp.MessageBox(pid, -1, color.Red .. "Достигнут максимум скорости (100)")
        else
            tes3mp.MessageBox(pid, -1, color.Red .. "Достигнут максимум развития в характеристике")
        end
        return
    end

    local spheresNeeded = getSpheresRequiredForNextPoint(base)
    local spheresHave   = getSphereCountInInventory(pid, refId)

    if spheresHave < spheresNeeded then
        tes3mp.MessageBox(pid, -1,
            color.Red .. "Недостаточно сфер!\n" ..
            "Нужно для +1: " .. spheresNeeded .. "\n" ..
            "У вас в инвентаре: " .. spheresHave)
        return
    end

    local removed = removeMultipleItemsFromInventory(pid, refId, spheresNeeded)
    if removed < spheresNeeded then
        tes3mp.MessageBox(pid, -1, color.Red .. "Ошибка списания сфер.")
        return
    end

    base = base + 1
    attributeData.base = base
    attributeData.progress = 0

    tes3mp.SetAttributeBase(pid, AttributeId, base)
    Players[pid]:LoadAttributes()
    tes3mp.SendAttributes(pid)
    Players[pid]:Save()

    tes3mp.PlaySpeech(pid, "Fx\\inter\\levelup.wav")
    tes3mp.MessageBox(pid, -1,
        "Разбив " .. spheresNeeded .. " сфер, вы повысили характеристику до " .. base)
end

-- ============================================================
--  ИСПОЛЬЗОВАНИЕ СФЕР
-- ============================================================

local sphereEffects = {
    ["aaa_nerevar_fallen_life_2"] = { type = "skill", value = "Handtohand", name = "Кулачный бой" },
    ["aaa_nerevar_fallen_2_2"] = { type = "skill", value = "Block", name = "Защита" },
    ["aaa_nerevar_fallen_3_2"] = { type = "skill", value = "Alteration", name = "Изменение" },
    ["aaa_nerevar_fallen_4_2"] = { type = "skill", value = "Acrobatics", name = "Акробатика" },
    ["aaa_nerevar_fallen_5_2"] = { type = "skill", value = "Lightarmor", name = "Легкая броня" },
    ["aaa_nerevar_fallen_6_2"] = { type = "skill", value = "Shortblade", name = "Короткие клинки" },
    ["aaa_nerevar_fallen_7_2"] = { type = "skill", value = "Marksman", name = "Меткость" },
    ["aaa_nerevar_fallen_8_2"] = { type = "skill", value = "Mercantile", name = "Торговля" },
    ["aaa_nerevar_fallen_9_2"] = { type = "skill", value = "Speechcraft", name = "Красноречие" },
    ["aaa_nerevar_fallen_11_2"] = { type = "attribute", value = "Strength", name = "Сила" },
    ["aaa_nerevar_fallen_12_2"] = { type = "attribute", value = "Intelligence", name = "Интеллект" },
    ["aaa_nerevar_fallen_13_2"] = { type = "attribute", value = "Willpower", name = "Сила воли" },
    ["aaa_nerevar_fallen_14_2"] = { type = "attribute", value = "Agility", name = "Ловкость" },
    ["aaa_nerevar_fallen_17_2"] = { type = "attribute", value = "Endurance", name = "Выносливость" },
    ["aaa_nerevar_fallen_18_2"] = { type = "attribute", value = "Personality", name = "Обаяние" },
    ["aaa_nerevar_fallen_19_2"] = { type = "attribute", value = "Luck", name = "Удача" },
    ["aaa_nerevar_fallen_20_2"] = { type = "skill", value = "Armorer", name = "Кузнечное дело" },
    ["aaa_nerevar_fallen_21_2"] = { type = "skill", value = "Mediumarmor", name = "Средняя броня" },
    ["aaa_nerevar_fallen_22_2"] = { type = "skill", value = "Heavyarmor", name = "Тяжелая броня" },
    ["aaa_nerevar_fallen_23_2"] = { type = "skill", value = "Bluntweapon", name = "Дробящее оружие" },
    ["aaa_nerevar_fallen_24_2"] = { type = "skill", value = "Longblade", name = "Длинные клинки" },
    ["aaa_nerevar_fallen_25_2"] = { type = "skill", value = "Axe", name = "Секиры" },
    ["aaa_nerevar_fallen_26_2"] = { type = "skill", value = "Spear", name = "Копье" },
    ["aaa_nerevar_fallen_27_2"] = { type = "skill", value = "Athletics", name = "Атлетика" },
    ["aaa_nerevar_fallen_28_2"] = { type = "skill", value = "Enchant", name = "Зачарование" },
    ["aaa_nerevar_fallen_29_2"] = { type = "skill", value = "Destruction", name = "Разрушение" },
    ["aaa_nerevar_fallen_30_2"] = { type = "skill", value = "Illusion", name = "Иллюзия" },
    ["aaa_nerevar_fallen_31_2"] = { type = "skill", value = "Conjuration", name = "Колдовство" },
    ["aaa_nerevar_fallen_32_2"] = { type = "skill", value = "Mysticism", name = "Мистицизм" },
    ["aaa_nerevar_fallen_33_2"] = { type = "skill", value = "Restoration", name = "Восстановление" },
    ["aaa_nerevar_fallen_34_2"] = { type = "skill", value = "Alchemy", name = "Алхимия" },
    ["aaa_nerevar_fallen_35_2"] = { type = "skill", value = "Unarmored", name = "Бездоспешный бой" },
    ["aaa_nerevar_fallen_36_2"] = { type = "skill", value = "Security", name = "Взлом" },
    ["aaa_nerevar_fallen_37_2"] = { type = "health", name = "Здоровье" },
    ["aaa_nerevar_fallen_38_2"] = { type = "skill", value = "Sneak", name = "Скрытность" },
    ["aaa_nerevar_fallen_39_2"] = { type = "level", name = "Испытание (опыт)" },
    ["aaa_nerevar_fallen_41_2"] = { type = "attribute", value = "Speed", name = "Скорость" }
}

-- Функция для обработки использования сферы
local function handleSphereUse(pid, refId)
    local effect = sphereEffects[refId]
    if not effect then
        tes3mp.MessageBox(pid, -1, "Ошибка: неизвестный тип сферы")
        return
    end
    -- Проверяем наличие даже для сфер здоровья и опыта.
    if getSphereCountInInventory(pid, refId) < 1 then
        tes3mp.MessageBox(pid, -1, color.Red .. "Недостаточно сфер!")
        return
    end
    local success, result = pcall(function()
        if effect.type == "skill" then
            increaseSkill(pid, effect.value, refId)
        elseif effect.type == "attribute" then
            increaseAttributes(pid, effect.value, refId)
        elseif effect.type == "health" then
            increaseHealth(pid, refId)
        elseif effect.type == "level" then
            levelup(pid, refId)
        end
    end)
    if not success then
        tes3mp.MessageBox(pid, -1, "Ошибка при использовании сферы: " .. tostring(result))
    end
end

-- Сфера применяется синхронно, без ожидания ответа GUI.
customEventHooks.registerValidator("OnPlayerItemUse", function(eventStatus, pid, itemRefId)
    if type(itemRefId) ~= "string" then return end
    local refId = string.lower(itemRefId)
    if not string.find(refId, "aaa_nerevar_fallen", 1, true) then return end
    if eventStatus and (eventStatus.validDefaultHandler == false or
        eventStatus.validCustomHandlers == false) then return end
    local player = Players[pid]
    if player and player:IsLoggedIn() then
        handleSphereUse(pid, refId)
    end
    -- Не передаём стандартное использование предмета клиентам.
    return customEventHooks.makeEventStatus(false, false)
end)

customEventHooks.registerHandler("OnObjectSpawn", function(eventStatus, pid, cellDescription, objects)
    for uniqueIndex, object in pairs(objects) do
        if object.summon then
            summonedCreatures[uniqueIndex] = true
        end
    end
end)

customEventHooks.registerHandler("OnObjectDelete", function(eventStatus, pid, cellDescription, objects)
    for uniqueIndex, _ in pairs(objects) do
        if summonedCreatures[uniqueIndex] then
            summonedCreatures[uniqueIndex] = nil
        end
    end
end)

return custom_ExperienceCrystals
