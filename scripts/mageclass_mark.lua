local trd = {
    BackList = "* Назад *\n",
    LimiteMark = color.Red.."Количество меток ограничено: ",
    SelectMark = color.Green.."Выберите метку для телепортации или редактирования",
    ChoiceMark = color.Yellow.."Выберите действие",
    ChoiceMarkOpt = "Телепорт;Редактировать;Удалить",
    AddNewMark = "Новая метка в\n",
    NameMark = "Пометка",
    NameRecall = "[Возврат & Медитация]",
    InputMsg = "Введите название метки"
}

local cfg = {
    OnServerInit = true,
    costMark = 0,
    costRecall = 0
}

-- ========== НАСТРОЙКИ ЗАКЛИНАНИЙ МИСТИЦИЗМА ==========
local MisticTierBonuses = { ["mistic_tier_1"] = 1, ["mistic_tier_2"] = 2, ["mistic_tier_3"] = 3, ["mistic_tier_4"] = 4, ["mistic_tier_5"] = 5 }
-- ========== НАСТРОЙКИ МЕДИТАЦИИ ==========
local meditationBaseCell = "Twilight Test"  -- базовая ячейка для инстанса Dark Nebula Chamber
-- ========================================
local gui = { MainGUI = 210920225, ChoiceGUI = 210920235, MessageInput = 210920245 }
local playerIndex = {}

local function GetName(pid)
    return string.lower(Players[pid].accountName)
end

-- ========== РАСЧЁТ ЛИМИТА МЕТОК ==========
local function GetMaxMark(pid)
    local baseLimit = 1
    local player = Players[pid]
    if not player or not player.data or not player.data.spellbook then
        return baseLimit
    end
    local spellbook = player.data.spellbook
    local bestBonus = 0
    for spellId, bonus in pairs(MisticTierBonuses) do
        if tableHelper.containsValue(spellbook, spellId) then
            if bonus > bestBonus then
                bestBonus = bonus
            end
        end
    end
    return baseLimit + bestBonus
end

-- ========== МЕДИТАЦИЯ (ИНСТАНС) ==========
local function TeleportToMeditation(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end
    local custom = player.data.customVariables
    local instanceCell = custom.meditationCell
    local playerName = player.accountName
    if not instanceCell then
        instanceCell = meditationBaseCell .. " - Instance for " .. playerName
        custom.meditationCell = instanceCell
        -- Отправить запись инстанса на клиент (один раз)
        tes3mp.ClearRecords()
        tes3mp.SetRecordType(enumerations.recordType["CELL"])
        packetBuilder.AddCellRecord(instanceCell, {baseId = meditationBaseCell})
        tes3mp.SendRecordDynamic(pid, false, false)
    end
    -- Телепортация в инстанс
    tes3mp.SetCell(pid, instanceCell)
    tes3mp.SendCell(pid)
    tes3mp.SetPos(pid, 4102, 4022, 12250)   -- точка появления, можно настроить
    tes3mp.SetRot(pid, 0, 0)
    tes3mp.SendPos(pid)
end

-- ========== ФУНКЦИИ МЕТОК ==========
local function SelectChoice(pid, index)
    playerIndex[GetName(pid)] = index
    tes3mp.CustomMessageBox(pid, gui.ChoiceGUI, trd.ChoiceMark, trd.ChoiceMarkOpt)
end

local function ShowRecallMenu(pid)
    local options = Players[pid].data.customVariables.markLocation
    local list = trd.BackList
    for i = 1, #options do
        local name = ""
        if options[i].name and options[i].name ~= "" then
            name = options[i].name
        else
            name = string.sub(options[i].cell, 1, 25).." : "..math.floor(options[i].posX).." ; "..math.floor(options[i].posY).." ; "..math.floor(options[i].posZ)
        end
        list = list..name
        if not(i == #options) then
            list = list .. "\n"
        end
    end
    if #options > 0 then
        list = list .. "\n"
    end
    list = list .. color.Green .. "Медитация" .. color.Default
    tes3mp.ListBox(pid, gui.MainGUI, trd.SelectMark..color.Default, list)
end

local function ListMark(pid)   -- оставлена для обратной совместимости (вызов после удаления метки)
    local options = Players[pid].data.customVariables.markLocation
    local list = trd.BackList
    for i = 1, #options do
        local name = ""
        if options[i].name and options[i].name ~= "" then
            name = options[i].name
        else
            name = string.sub(options[i].cell, 1, 25).." : "..math.floor(options[i].posX).." ; "..math.floor(options[i].posY).." ; "..math.floor(options[i].posZ)
        end
        list = list..name
        if not(i == #options) then
            list = list .. "\n"
        end
    end
    tes3mp.ListBox(pid, gui.MainGUI, trd.SelectMark..color.Default, list)
end

local function CountMark(pid)
    local count = 0
    for _ in pairs(Players[pid].data.customVariables.markLocation) do
        count = count + 1
    end
    return count
end

local function AddMark(pid)
    local maxMark = GetMaxMark(pid)
    if CountMark(pid) < maxMark then
        local tablePos = {
            cell = tes3mp.GetCell(pid),
            posX = tes3mp.GetPosX(pid),
            posY = tes3mp.GetPosY(pid),
            posZ = tes3mp.GetPosZ(pid),
            rotX = tes3mp.GetRotX(pid),
            rotZ = tes3mp.GetRotZ(pid)
        }
        table.insert(Players[pid].data.customVariables.markLocation, tablePos)
        tes3mp.MessageBox(pid, -1, trd.AddNewMark..color.Green..tablePos.cell.."\n"..color.White..math.floor(tablePos.posX).." ; "..math.floor(tablePos.posY).." ; "..math.floor(tablePos.posZ))
    else
        tes3mp.MessageBox(pid, -1, trd.LimiteMark..color.Green..maxMark)
    end
end

local function RemoveMark(pid)
    local index = playerIndex[GetName(pid)]
    Players[pid].data.customVariables.markLocation[index] = nil
    tableHelper.cleanNils(Players[pid].data.customVariables.markLocation)
end

local function InputMessage(pid)
    tes3mp.InputDialog(pid, gui.MessageInput, trd.InputMsg, "")
end

local function NamedMark(pid, data)
    local index = playerIndex[GetName(pid)]
    Players[pid].data.customVariables.markLocation[index].name = data
end

local function RecallPlayer(pid)
    local index = playerIndex[GetName(pid)]
    local cell = Players[pid].data.customVariables.markLocation[index].cell
    local posX = Players[pid].data.customVariables.markLocation[index].posX
    local posY = Players[pid].data.customVariables.markLocation[index].posY
    local posZ = Players[pid].data.customVariables.markLocation[index].posZ
    local rotX = Players[pid].data.customVariables.markLocation[index].rotX
    local rotZ = Players[pid].data.customVariables.markLocation[index].rotZ
    tes3mp.SetCell(pid, cell)
    tes3mp.SendCell(pid)
    tes3mp.SetPos(pid, posX, posY, posZ)
    tes3mp.SetRot(pid, rotX, rotZ)
    tes3mp.SendPos(pid)
end

-- ========== ОБРАБОТЧИКИ СОБЫТИЙ ==========
customEventHooks.registerHandler("OnServerInit", function(eventStatus)
    if cfg.OnServerInit then
        local recordStoreSpells = RecordStores["spell"]
        local recordTable
        recordTable = {
            name = trd.NameMark,
            cost = cfg.costMark,
            subtype = 0,
            flags = 1,
            effects = {
                {
                    attribute = -1,
                    area = 0,
                    duration = 0,
                    id = 60,
                    rangeType = 0,
                    skill = -1,
                    magnitudeMax = 0,
                    magnitudeMin = 0
                }
            }
        }
        recordStoreSpells.data.permanentRecords["mark"] = recordTable
        recordTable = {
            name = trd.NameRecall,
            cost = cfg.costRecall,
            subtype = 0,
            flags = 1,
            effects = {
                {
                    attribute = -1,
                    area = 0,
                    duration = 0,
                    id = 61,
                    rangeType = 0,
                    skill = -1,
                    magnitudeMax = 0,
                    magnitudeMin = 0
                }
            }
        }
        recordStoreSpells.data.permanentRecords["recall"] = recordTable
        recordStoreSpells:Save()

        local recordStoreEnchant = RecordStores["enchantment"]
        recordTable = {
            cost = cfg.costMark,
            subtype = 2,
            flags = 90,
            charge = 90,
            effects = {
                {
                    attribute = -1,
                    area = 0,
                    duration = 0,
                    id = 60,
                    rangeType = 0,
                    skill = -1,
                    magnitudeMax = 0,
                    magnitudeMin = 0
                }
            }
        }
        recordStoreEnchant.data.permanentRecords["mark_en"] = recordTable
        recordStoreEnchant.data.permanentRecords["markring_en"] = recordTable
        recordTable = {
            cost = cfg.costMark,
            subtype = 0,
            flags = 18,
            charge = 18,
            effects = {
                {
                    attribute = -1,
                    area = 0,
                    duration = 0,
                    id = 60,
                    rangeType = 0,
                    skill = -1,
                    magnitudeMax = 0,
                    magnitudeMin = 0
                }
            }
        }
        recordStoreEnchant.data.permanentRecords["sc_mark_en"] = recordTable
        recordTable = {
            cost = cfg.costRecall,
            subtype = 2,
            flags = 90,
            charge = 90,
            effects = {
                {
                    attribute = -1,
                    area = 0,
                    duration = 0,
                    id = 61,
                    rangeType = 0,
                    skill = -1,
                    magnitudeMax = 0,
                    magnitudeMin = 0
                }
            }
        }
        recordStoreEnchant.data.permanentRecords["recallring_en"] = recordTable
        recordStoreEnchant.data.permanentRecords["recall_en"] = recordTable
        recordTable = {
            cost = cfg.costRecall,
            subtype = 0,
            flags = 18,
            charge = 18,
            effects = {
                {
                    attribute = -1,
                    area = 0,
                    duration = 0,
                    id = 61,
                    rangeType = 0,
                    skill = -1,
                    magnitudeMax = 0,
                    magnitudeMin = 0
                }
            }
        }
        recordStoreEnchant.data.permanentRecords["sc_leaguestep_en"] = recordTable
        recordStoreEnchant:Save()
    end
end)

customEventHooks.registerHandler("OnPlayerSpellsActive", function(eventStatus, pid, playerPacket)
    for spellId, spellInstances in pairs(playerPacket.spellsActive) do
        for _, spellInstance in ipairs(spellInstances) do
            for _, effect in ipairs(spellInstance.effects) do
                if effect.id == enumerations.effects.MARK then
                    AddMark(pid)
                    break
                elseif effect.id == enumerations.effects.RECALL then
                    ShowRecallMenu(pid)   -- показываем список с медитацией
                    break
                end
            end
        end
    end
end)

customEventHooks.registerHandler("OnGUIAction", function(eventStatus, pid, idGui, data)
    if idGui == gui.MainGUI then
        local numData = tonumber(data)
        if numData == 0 or numData == 18446744073709551615 then
            -- кнопка "Назад" — ничего не делаем
        else
            local markCount = #Players[pid].data.customVariables.markLocation
            if numData <= markCount then
                SelectChoice(pid, numData)   -- обычная метка
            elseif numData == markCount + 1 then
                TeleportToMeditation(pid)     -- медитация
            end
        end
    elseif idGui == gui.ChoiceGUI then
        if tonumber(data) == 0 then
            RecallPlayer(pid)
        elseif tonumber(data) == 1 then
            InputMessage(pid)
        elseif tonumber(data) == 2 then
            RemoveMark(pid)
            ListMark(pid)   -- после удаления показываем обычный список (без медитации, т.к. она не затрагивается)
        end
    elseif idGui == gui.MessageInput then
        if data and tonumber(data) and tonumber(data) <= 0 or tonumber(data) == 18446744073709551615 then
            ListMark(pid)
        elseif data and tostring(data) then
            NamedMark(pid, tostring(data))
            ListMark(pid)
        else
            ListMark(pid)
        end
    end
end)

customEventHooks.registerHandler("OnPlayerAuthentified", function(eventStatus, pid)
    if not Players[pid].data.customVariables.markLocation then
        Players[pid].data.customVariables.markLocation = {}
    end
    -- Если у игрока уже был создан инстанс медитации, отправить запись ячейки на клиент
    if Players[pid].data.customVariables.meditationCell then
        tes3mp.ClearRecords()
        tes3mp.SetRecordType(enumerations.recordType["CELL"])
        packetBuilder.AddCellRecord(Players[pid].data.customVariables.meditationCell, {baseId = meditationBaseCell})
        tes3mp.SendRecordDynamic(pid, false, false)
    end
end)

customEventHooks.registerValidator("OnRecordDynamic", function(eventStatus, pid, recordArray, storeType)
    if storeType == "enchantment" or storeType == "spell" or storeType == "potion" then
        for _, record in ipairs(recordArray) do
            for _, effect in ipairs(record.effects) do
                if effect.id == enumerations.effects.MARK or effect.id == enumerations.effects.RECALL then
                    effect.magnitudeMin = 0
                    effect.magnitudeMax = 0
                end
            end
        end
    end
end)