tableHelper = require("tableHelper")
require("utils")
local contentFixer = {}
local deadlyItems = { "keening", "sunder" } --- при смерти эти предметы снимаются
local fixesByCell = {}
fixesByCell["-1, -9"] = { disable =  { 268178, 297457, 297459, 297460, 299125 }}
fixesByCell["-2, -9"] = { disable = { 172848, 172850, 172852, 289104, 297461, 397559 }}
fixesByCell["-2, -10"] = { disable = { 297463, 297464, 297465, 297466 }}
fixesByCell["Seyda Neen, Census and Excise Office"] = { disable = { 172859 }, unlock = { 119513, 172860 }}
function contentFixer.FixCell(pid, cellDescription)
    if fixesByCell[cellDescription] ~= nil then
        for action, refNumArray in pairs(fixesByCell[cellDescription]) do
            tes3mp.ClearObjectList()
            tes3mp.SetObjectListPid(pid)
            tes3mp.SetObjectListCell(cellDescription)
            for arrayIndex, refNum in ipairs(refNumArray) do
                tes3mp.SetObjectRefNum(refNum)
                tes3mp.SetObjectMpNum(0)
                tes3mp.SetObjectRefId("")
                if action == "disable" then tes3mp.SetObjectState(false) end
                if action == "unlock" then tes3mp.SetObjectLockLevel(0) end
                tes3mp.AddObject()
            end
            if action == "delete" then
                tes3mp.SendObjectDelete()
            elseif action == "disable" then
                tes3mp.SendObjectState()
            elseif action == "unlock" then
                tes3mp.SendObjectLock()
            end
        end
    end
end
function contentFixer.UnequipDeadlyItems(pid)
    local itemsFound = 0
    for arrayIndex, itemRefId in pairs(deadlyItems) do
        if tableHelper.containsKeyValue(Players[pid].data.equipment, "refId", itemRefId, true) then
            local itemSlot = tableHelper.getIndexByNestedKeyValue(Players[pid].data.equipment, "refId", itemRefId, true)
            Players[pid].data.equipment[itemSlot] = nil
            itemsFound = itemsFound + 1
        end
    end
    if itemsFound > 0 then
        Players[pid]:QuicksaveToDrive()
        Players[pid]:LoadEquipment()
    end
end
function contentFixer.AdjustSharedCorprusState(pid)
    local corprusId = "corprus"
    if WorldInstance.data.customVariables.corprusCured == true then
        if tableHelper.containsValue(Players[pid].data.spellbook, corprusId) == true then
            tableHelper.removeValue(Players[pid].data.spellbook, corprusId)
            tableHelper.cleanNils(Players[pid].data.spellbook)
            tes3mp.ClearSpellbookChanges(pid)
            tes3mp.SetSpellbookChangesAction(pid, enumerations.spellbook.REMOVE)
            tes3mp.AddSpell(pid, corprusId)
            tes3mp.SendSpellbookChanges(pid)
            tes3mp.ClearSpellbookChanges(pid)
            tes3mp.SetSpellbookChangesAction(pid, enumerations.spellbook.ADD)
            for _, spellId in ipairs({"common disease immunity", "blight disease immunity","corprus immunity"}) do
                table.insert(Players[pid].data.spellbook, spellId)
                tes3mp.AddSpell(pid, spellId)
            end
            tes3mp.SendSpellbookChanges(pid)
            tes3mp.MessageBox(pid, -1, "Вы излечились от корпруса.")
        end
    elseif WorldInstance.data.customVariables.corprusGained == true then
        if tableHelper.containsValue(Players[pid].data.spellbook, corprusId) == false then
            table.insert(Players[pid].data.spellbook, corprusId)
            tes3mp.ClearSpellbookChanges(pid)
            tes3mp.SetSpellbookChangesAction(pid, enumerations.spellbook.ADD)
            tes3mp.AddSpell(pid, corprusId)
            tes3mp.SendSpellbookChanges(pid)
            tes3mp.MessageBox(pid, -1, "Вы заболели корпрусом.")
        end
    end
end
function contentFixer.AdjustWorldCorprusVariables(journal)
    local madeAdjustment = false
    for _, journalItem in ipairs(journal) do
        if journalItem.quest == "a2_3_corpruscure" and journalItem.index >= 50 then
            WorldInstance.data.customVariables.corprusCured = true
            madeAdjustment = true
        elseif journalItem.quest == "a2_2_6thhouse" and journalItem.index >= 50 then
            WorldInstance.data.customVariables.corprusGained = true
            madeAdjustment = true
        end
    end
    return madeAdjustment
end
customEventHooks.registerHandler("OnPlayerJournal", function(eventStatus, pid, playerPacket)
    if config.shareJournal == true then
        local madeAdjustment = contentFixer.AdjustWorldCorprusVariables(playerPacket.journal)
        if madeAdjustment == true then
            for otherPid, otherPlayer in pairs(Players) do
                if otherPid ~= pid then
                    contentFixer.AdjustSharedCorprusState(otherPid)
                end
            end
        end
    end
end)
customEventHooks.registerHandler("OnPlayerFinishLogin", function(eventStatus, pid)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    local gender = Players[pid].data.character.gender   -- 0 = female, 1 = male
    local rawRace = Players[pid].data.character.race or ""
    local race = string.lower(string.gsub(rawRace, "%s+", " "))     -- Нормализуем расу: нижний регистр, убираем лишние пробелы
    local voiceScripts = {     -- Таблица голосовых скриптов (ключи в нижнем регистре)
        argonian  = { "AO_PCVoice_AM", "AO_PCVoice_AF" },
        khajiit   = { "AO_PCVoice_KM", "AO_PCVoice_KF" },
        breton    = { "AO_PCVoice_BM", "AO_PCVoice_BF" },
        ["dark elf"]  = { "AO_PCVoice_DM", "AO_PCVoice_DF" },
        ["high elf"]  = { "AO_PCVoice_HM", "AO_PCVoice_HF" },
        imperial  = { "AO_PCVoice_IM", "AO_PCVoice_IF" },
        nord      = { "AO_PCVoice_NM", "AO_PCVoice_NF" },
        orc       = { "AO_PCVoice_OM", "AO_PCVoice_OF" },
        redguard  = { "AO_PCVoice_RM", "AO_PCVoice_RF" },
        ["wood elf"]  = { "AO_PCVoice_WM", "AO_PCVoice_WF" },
    }
    local scripts = voiceScripts[race]
    if scripts then
        local voiceScript = (gender == 1) and scripts[1] or scripts[2]
        logicHandler.RunConsoleCommandOnPlayer(pid, "startscript " .. voiceScript, false)
        -- Лог в чат
        local genderStr = (gender == 1) and "мужской" or "женский"
    else
        -- Сообщение об ошибке с указанием полученной расы
        local errMsg = string.format("Не удалось определить голосовой скрипт для расы '%s'. Пожалуйста, сообщите администратору.", rawRace)
        tes3mp.SendMessage(pid, errMsg, false)
        tes3mp.LogMessage(enumerations.log.ERROR, "[contentFixer] Unknown race for pid " .. pid .. ": '" .. rawRace .. "'")
    end
    -- Сохраняем пол на сервере (опционально)
    Players[pid].data.customVariables = Players[pid].data.customVariables or {}
    Players[pid].data.customVariables.playerSex = gender
    if config.shareJournal == true then
        contentFixer.AdjustSharedCorprusState(pid)
    end
end)

customEventHooks.registerHandler("OnWorldReload", function(eventStatus)
    if config.shareJournal == true then
        contentFixer.AdjustWorldCorprusVariables(WorldInstance.data.journal)
    end
end)
return contentFixer