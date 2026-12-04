local logicHandler = require("logicHandler")
local itemPrefix = "guar_"
local cfg = {MainGUI = 999363, EditTitleGUI = 999364, EditTextGUI = 999365, ClearTextGUI = 999366, StyleGUI = 999367, TagGUI = 999368, TagColorGUI = 999369, TagAlignGUI = 999370, TagFontGUI = 999371, TagHelpGUI = 999372}
local trd = {mainMenu = color.Orange .. "МЕНЮ СОЗДАНИЯ КНИГИ\n" .. color.Red.. "\nДля написания книги потребуются: " .. color.SkyBlue .. "\nПисьменные принадлежности\n" .. color.Yellow .. "\nНазвание: " .. color.White .. "установить название книги\n\n" .. color.Yellow .. "Текст: " .. color.White .. "добавить строку текста\n\n" .. color.Yellow .. "Новый текст: " .. color.White .. "заменить весь текст\n\n" .. color.Yellow .. "Стили: " .. color.White .. "выбор оформления\n\n" .. color.Yellow .. "Теги: " .. color.White .. "форматирование текста\n" .. color.Default, optionMenu = "Название;Текст;Новый текст;Стили;Выбор стиля;Очистить;Печать;Теги;Назад;Закрыть", editTitle = "Введите название книги:", editText = "Введите текст для добавления:", clearText = "Введите новый текст (заменит старый):", selectStyle = "Введите номер стиля оформления:", clear = "Данные книги очищены!", title = "Название установлено!", addText = "Текст добавлен!", setText = "Текст заменен!", noName = "Сначала создайте книгу!", optionStyle = "Доступные стили:",  style = "Стиль выбран!", help = "Используйте /bookmenu для открытия меню", wrote = "Книга создана!", needPaper = "Нужна бумага для создания книги!", copyBook = "Создана копия вашей книги.", tagMenu = color.Orange .. "МЕНЮ ТЕГОВ\n" .. color.White .. "Выберите действие:\n" .. color.Red .. "\nОткрывать " .. color.SkyBlue .. "теги" .. color.Red .. " надо перед написанием текста!" .. color.Red .. "\nНе забывайте делать" .. color.SkyBlue .. " перенос строки!", tagOptions = "Цвет текста;Выравнивание;Шрифт;Перенос строки;Закрыть FONT;Закрыть DIV;Инструкции;Назад",
    tagHelp = [[
КАК ФОРМАТИРОВАТЬ ТЕКСТ:

<BR> - Перенос строки (работает как Enter)
<DIV ALIGN=""> - Выравнивание (LEFT, CENTER, RIGHT)
<FONT COLOR="" SIZE="" FACE=""> - Цвет, размер и шрифт

Примеры:
<DIV ALIGN="CENTER"><FONT COLOR="640F0F">Красный текст</FONT>
<FONT FACE="Daedric">Текст даэдрическим шрифтом</FONT>
<FONT COLOR="0000FF">Синий текст</FONT>]],
    colorMenu = "Выберите цвет:", colorOptions = "Красный;Зеленый;Синий;Черный;Серый;Золотой;Назад", alignMenu = "Выберите выравнивание:", alignOptions = "По левому краю;По центру;По правому краю;Назад", fontMenu = "Выберите шрифт:", fontOptions = "Обычный;Daedric;Magic Cards;Назад"}
local EditBook = {nameSymbol = "~", currentBooks = {}, bookStyles = {{model = "m\\Text_Octavo_03.nif", icon = "m\\tx_octavo_03.tga", scroll = false, name = "Красная книга"}, {model = "m\\Text_Octavo_06.nif", icon = "m\\Tx_book_03.tga", scroll = false, name = "Зеленая книга"}, {model = "m\\Text_Octavo_08.nif", icon = "m\\Tx_book_02.tga", scroll = false, name = "Синяя книга"}, {model = "m\\Text_Octavo_04.nif", icon = "m\\Tx_octavo_04.tga", scroll = false, name = "Коричневая книга"}, {model = "m\\Text_Parchment_02.nif", icon = "m\\Tx_parchment_02.tga", scroll = true, name = "Письмо"}, {model = "m\\Text_Note_02.nif", icon = "m\\Tx_note_02.tga", scroll = true, name = "Записка"}, {model = "m\\Text_Scroll_open_02.nif", icon = "m\\Tx_scroll_open_02.tga", scroll = true, name = "Открытый свиток"}, {model = "m\\Text_Scroll_02.nif", icon = "m\\Tx_scroll_02.tga", scroll = true, name = "Закрытый свиток"}, {model = "m\\Text_paper_roll_01.nif", icon = "m\\Tx_paper_roll_01.tga", scroll = true, name = "Пергамент"}}}
local fractionCommands = {
    ["mages guild"]         = "pcclearexpelled \"mages guild\"",
    ["fighters guild"]      = "pcclearexpelled \"fighters guild\"",
    ["thieves guild"]       = "pcclearexpelled \"thieves guild\"",
    ["imperial cult"]       = "pcclearexpelled \"imperial cult\"",
    ["imperial legion"]     = "pcclearexpelled \"imperial legion\"",
    ["morag tong"]          = "pcclearexpelled \"morag tong\"",
    ["camonna tong"]        = "pcclearexpelled \"camonna tong\"",
    ["east empire company"] = "pcclearexpelled \"east empire company\"",
    ["redoran"]             = "pcclearexpelled redoran",
    ["temple"]              = "pcclearexpelled temple",
    ["hlaalu"]              = "pcclearexpelled hlaalu",
    ["telvanni"]            = "pcclearexpelled telvanni",
    ["ashlanders"]          = "pcclearexpelled ashlanders",
    ["blades"]              = "pcclearexpelled blades",
    ["tr_fact_narsisarena"] = "pcclearexpelled tr_fact_narsisarena"
}
Methods = {}
------------------------------------------------------------
---- ОБЬЯВЛЕНИЕ MWSCRIPTS
------------------------------------------------------------
local function startGuarScripts(pid)
    logicHandler.RunConsoleCommandOnPlayer(pid, "startscript " .. itemPrefix .. "beginfloatscript", false)
end
------------------------------------------------------------
---- ФУНКЦИОНАЛ РЕСАТА ВО ФРАКЦИИ - НАЧАЛО
------------------------------------------------------------
local function resetExpelt(pid)
    local factionExpulsion = Players[pid].data.factionExpulsion
	if factionExpulsion and factionExpulsion ~= "" then
		for factionName, isExpelled in pairs(factionExpulsion) do
			local lowerFactionName = string.lower(factionName)
			if isExpelled and fractionCommands[lowerFactionName] then
				logicHandler.RunConsoleCommandOnPlayer(pid, fractionCommands[lowerFactionName], false)
				factionExpulsion[factionName] = false
			end
		end
	end
end
------------------------------------------------------------
---- ФУНКЦИОНАЛ РЕСАТА ВО ФРАКЦИИ КОНЕЦ
------------------------------------------------------------
------------------------------------------------------------
-- ФУНКЦИОНАЛ СОЗДАНИЯ КНИГ - НАЧАЛО
------------------------------------------------------------
local function msg(pid, text)
    tes3mp.SendMessage(pid, color.GreenYellow .. "[Книга] " .. color.Default .. text .. "\n" .. color.Default)
end
local function startBook(name)
    if EditBook.currentBooks[name] == nil then
        EditBook.currentBooks[name] = {title = "Без названия", text = "", type = 1}
    end
end
local function nuCreateBookRecord(pid, recordTable)
    local recordStore = RecordStores["book"]
    local id = recordStore:GenerateRecordId()
    recordStore.data.generatedRecords[id] = recordTable
    for _, player in pairs(Players) do
        if not tableHelper.containsValue(player.generatedRecordsReceived, id) then
            table.insert(player.generatedRecordsReceived, id)
        end
    end
    recordStore:Save()
    tes3mp.ClearRecords()
    tes3mp.SetRecordType(enumerations.recordType.BOOK)
    packetBuilder.AddBookRecord(id, recordTable)
    tes3mp.SendRecordDynamic(pid, true, false)
    return id
end
local function createBook(pid)
    local name = Players[pid].name:lower()
    if not EditBook.currentBooks[name] then
        msg(pid, trd.noName)
        return
    end
    local player = Players[pid]
    local style = EditBook.bookStyles[EditBook.currentBooks[name].type]
    local book = {weight = 1, icon = style.icon, skillId = "-1", model = style.model, text = EditBook.currentBooks[name].text, value = 1, scrollState = style.scroll, name = EditBook.nameSymbol .. EditBook.currentBooks[name].title .. EditBook.nameSymbol}
    for id, existingBook in pairs(RecordStores["book"].data.generatedRecords) do
        if existingBook.name == book.name and existingBook.text == book.text then
            msg(pid, trd.copyBook)
            inventoryHelper.addItem(player.data.inventory, id, 1, -1, -1, "")
            local itemRef = {refId = id, count = 1, charge = -1, enchantmentCharge = -1, soul = ""}
            player:LoadItemChanges({itemRef}, enumerations.inventory.ADD)
            return
        end
    end
    local bookId = nuCreateBookRecord(pid, book)
    player:AddLinkToRecord("book", bookId)
    inventoryHelper.addItem(player.data.inventory, bookId, 1, -1, -1, "")
    local itemRef = {refId = bookId, count = 1, charge = -1, enchantmentCharge = -1, soul = ""}
    player:LoadItemChanges({itemRef}, enumerations.inventory.ADD)
	tes3mp.PlaySpeech(pid, "writegoteone.mp3")
    msg(pid, color.Green .. trd.wrote)
end
local function onCommand(pid, cmd)
    local name = Players[pid].name:lower()
    if cmd[2] == "clear" then
        EditBook.currentBooks[name] = nil
        msg(pid, trd.clear)
    elseif cmd[2] == "title" then
        startBook(name)
        EditBook.currentBooks[name].title = table.concat(cmd, " ", 3)
        msg(pid, trd.title)
    elseif cmd[2] == "addtext" then
        startBook(name)
        local message = table.concat(cmd, " ", 3)
        EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. message
        msg(pid, trd.addText)
    elseif cmd[2] == "settext" then
        startBook(name)
        local message = table.concat(cmd, " ", 3) -- .. "<p>")
        EditBook.currentBooks[name].text = message
        msg(pid, trd.setText)
    elseif cmd[2] == "done" then
        if EditBook.currentBooks[name] == nil then
            msg(pid, trd.noName)
        else
            createBook(pid)
        end
    elseif cmd[2] == "liststyle" or cmd[2] == "liststyles" then
        msg(pid, trd.optionStyle)
        for i, bookType in ipairs(EditBook.bookStyles) do
            msg(pid, tostring(i) .. ": " .. bookType.name)
        end
    elseif cmd[2] == "setstyle" then
        startBook(name)
        if tonumber(cmd[3]) == nil then return end
        if tonumber(cmd[3]) < 1 then return end
        if tonumber(cmd[3]) > #EditBook.bookStyles then return end
        EditBook.currentBooks[name].type = tonumber(cmd[3])
        msg(pid, trd.style)
    elseif cmd[2] == "br" then
        startBook(name)
        EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "<BR>"
        msg(pid, "Добавлен перенос строки")
    elseif cmd[2] == "color" and cmd[3] then
        startBook(name)
        local colorCode = cmd[3]:gsub("#", "")
        EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "<FONT COLOR=\"" .. colorCode .. "\">"
        msg(pid, "Цвет установлен: " .. colorCode)
    elseif cmd[2] == "align" and cmd[3] then
        startBook(name)
        local align = cmd[3]:upper()
        if align == "LEFT" or align == "CENTER" or align == "RIGHT" then
            EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "<DIV ALIGN=\"" .. align .. "\">"
            msg(pid, "Выравнивание установлено: " .. align)
        end
    elseif cmd[2] == "font" and cmd[3] then
        startBook(name)
        local font = cmd[3]
        EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "<FONT FACE=\"" .. font .. "\">"
        msg(pid, "Шрифт установлен: " .. font)
    elseif cmd[2] == "closefont" then
        startBook(name)
        EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "</FONT>"
        msg(pid, "Закрыт тег FONT")
    elseif cmd[2] == "closediv" then
        startBook(name)
        EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "</DIV>"
        msg(pid, "Закрыт тег DIV")
    else
        local helpText = trd.help .. "\n\n" .. color.Yellow .. "Дополнительные команды:\n" .. color.White .. "/book br - перенос строки\n" .. "/book color [код] - цвет текста (например #FF0000)\n" .. "/book align [left|center|right] - выравнивание\n" .. "/book font [название] - шрифт\n" .. "/book closefont - закрыть тег цвета/шрифта\n" .. "/book closediv - закрыть тег выравнивания"
        msg(pid, helpText)
    end
end
local function showMainGUI(pid)
    tes3mp.CustomMessageBox(pid, cfg.MainGUI, trd.mainMenu, trd.optionMenu)
end
local function showEditTitlePrompt(pid)
	tes3mp.PlaySpeech(pid, "writedown.mp3")
    tes3mp.InputDialog(pid, cfg.EditTitleGUI, trd.editTitle, "")
end
local function showEditTextPrompt(pid)
	tes3mp.PlaySpeech(pid, "writedown.mp3")
    tes3mp.InputDialog(pid, cfg.EditTextGUI, trd.editText, "")
end
local function showClearTextPrompt(pid)
	tes3mp.PlaySpeech(pid, "writedown.mp3")
    tes3mp.InputDialog(pid, cfg.ClearTextGUI, trd.clearText, "")
end
local function showStylePrompt(pid)
	tes3mp.PlaySpeech(pid, "writedown.mp3")
    tes3mp.InputDialog(pid, cfg.StyleGUI, trd.selectStyle, "")
end
local function showTagMenu(pid)
	tes3mp.PlaySpeech(pid, "writedown.mp3")
    tes3mp.CustomMessageBox(pid, cfg.TagGUI, trd.tagMenu, trd.tagOptions)
end
local function showColorMenu(pid)
	tes3mp.PlaySpeech(pid, "writedown.mp3")
    tes3mp.CustomMessageBox(pid, cfg.TagColorGUI, trd.colorMenu, trd.colorOptions)
end
local function showAlignMenu(pid)
	tes3mp.PlaySpeech(pid, "writedown.mp3")
    tes3mp.CustomMessageBox(pid, cfg.TagAlignGUI, trd.alignMenu, trd.alignOptions)
end
local function showFontMenu(pid)
	tes3mp.PlaySpeech(pid, "writedown.mp3")
    tes3mp.CustomMessageBox(pid, cfg.TagFontGUI, trd.fontMenu, trd.fontOptions)
end
local function showTagHelp(pid)
	tes3mp.PlaySpeech(pid, "writedown.mp3")
    tes3mp.CustomMessageBox(pid, cfg.TagHelpGUI, trd.tagHelp, "Закрыть")
end
------------------------------------------------------------
-- ФУНКЦИОНАЛ СОЗДАНИЯ КНИГ - КОНЕЦ
------------------------------------------------------------
--- ДАЛЬШЕ ИДЕТ ВЗАИМОДЕЙСТВИЯ -----------------------------
Methods.OnObjectActivate = function(eventStatus, pid, cellDescription, objects, players)
    local refId = string.lower(tes3mp.GetObjectRefId(0))   
    local validRefIds = {"o_cleryourcrime_14", "o_cleryourcrime_15", "o_cleryourcrime_16", "o_cleryourcrime_17", "o_cleryourcrime_13", "o_cleryourcrime_12", "o_cleryourcrime_11", "o_cleryourcrime_10", "o_cleryourcrime_9", "o_cleryourcrime", "o_cleryourcrime_8", "o_cleryourcrime_7", "o_cleryourcrime_6", "o_cleryourcrime_5", "o_cleryourcrime_4", "o_cleryourcrime_3", "o_cleryourcrime_2", "o_cleryourcrime_1", "святилище последней надежды"}
    local validRefIdsAuction = {""}
	local validRefIdsBookCreation = {"o_bookcreation"}
	local validRefIdsTradeFurn = {""} 
	local validRefIdsALHCRAFT = {"o_alchemy_craft"}
    for _, validRefId in ipairs(validRefIds) do -- (Алтари) 1
        if refId == validRefId then
			tes3mp.SendMessage(pid, "Ваша совесть перед обществом чиста!\n", false)
			resetExpelt(pid)
			return
        end
    end
	for _, validRefId in ipairs(validRefIdsBookCreation) do -- (книги) 1
        if refId == validRefId then
			tes3mp.PlaySpeech(pid, "writegoteone.mp3")
            showMainGUI(pid)
            return
        end
    end
--  for _, validRefId in ipairs(validRefIdsALHCRAFT) do -- (алхимия)
--      if refId == validRefId then
--      startGuarScripts(pid)  -- Запускаем скрипты езды на гуаре
--          inventoryHelper.addItem(Players[pid].data.inventory, "am_mortar_s", 1)
--          local itemData = { refId = "am_mortar_s", count = 1, charge = -1, enchantmentCharge = -1, soul = "" } 
--          Players[pid]:LoadItemChanges({itemData}, enumerations.inventory.ADD)
--          local shieldSlot = enumerations.equipment.CARRIED_LEFT -- Экипируем щит в левую руку (CARRIED_LEFT = 1)
--          Players[pid].data.equipment[shieldSlot] = itemData
--          Players[pid]:LoadEquipment()
--          Players[pid]:Save()
--             if Players[pid].data.equipment[shieldSlot] and 
--                Players[pid].data.equipment[shieldSlot].refId == "am_mortar_s" then
--             end
--             tes3mp.SetModel(pid, "am_alchemist.nif")
--	           tes3mp.SendBaseInfo(pid)
--             tes3mp.PlayAnimation(pid, "idle9", 0, 1, true)
--          return
--      end
--  end
end
---- ИДЕТ РЕГИСТРАЦИЯ ----------------------------------
customEventHooks.registerValidator("OnObjectActivate", function(eventStatus, pid, cellDescription, objects, players)
    return Methods.OnObjectActivate(eventStatus, pid, cellDescription, objects, players)
end)  --------------------------------------------------
-- Регистрация команды для восстановления во фракциии:
customEventHooks.registerHandler("OnPlayerAuthentified", function(eventStatus, pid)
    local factionExpulsion = Players[pid].data.factionExpulsion
	if factionExpulsion and factionExpulsion ~= "" then
		for factionName, isExpelled in pairs(factionExpulsion) do
			local lowerFactionName = string.lower(factionName)
			if isExpelled and fractionCommands[lowerFactionName] then
				logicHandler.RunConsoleCommandOnPlayer(pid, fractionCommands[lowerFactionName], false)
				factionExpulsion[factionName] = false
			end
		end
	end
end)
------------
customEventHooks.registerHandler("OnGUIAction", function(eventStatus, pid, idGui, data)  
    if idGui == cfg.MainGUI then
        local action = tonumber(data)
        if action == 0 then     -- Название
            showEditTitlePrompt(pid)
        elseif action == 1 then -- Текст
            showEditTextPrompt(pid)
        elseif action == 2 then -- Новый текст
            showClearTextPrompt(pid)
        elseif action == 3 then -- Список стилей
            msg(pid, trd.optionStyle)
            for i, bookType in ipairs(EditBook.bookStyles) do
                msg(pid, tostring(i) .. ": " .. bookType.name)
            end
            showMainGUI(pid)
        elseif action == 4 then -- Выбор стиля
            showStylePrompt(pid)
        elseif action == 5 then -- Очистка
            EditBook.currentBooks[Players[pid].name:lower()] = nil
            msg(pid, trd.clear)
            showMainGUI(pid)
        elseif action == 6 then -- Печать
            local name = Players[pid].name:lower()
            if EditBook.currentBooks[name] == nil then
                msg(pid, trd.noName)
            else
                createBook(pid)
            end
        elseif action == 7 then -- Теги
            showTagMenu(pid)
        end
    elseif idGui == cfg.TagGUI then
        local action = tonumber(data)
        local name = Players[pid].name:lower()
        if action == 0 then     -- Цвет текста
            showColorMenu(pid)
        elseif action == 1 then -- Выравнивание
            showAlignMenu(pid)
        elseif action == 2 then -- Шрифт
            showFontMenu(pid)
        elseif action == 3 then -- Перенос строки
            startBook(name)
            EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "<BR>"
            showTagMenu(pid)
        elseif action == 4 then -- Закрыть FONT
            startBook(name)
            EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "</FONT>"
            showTagMenu(pid)
        elseif action == 5 then -- Закрыть DIV
            startBook(name)
            EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "</DIV>"
            showTagMenu(pid)
        elseif action == 6 then -- Инструкции
            showTagHelp(pid)
        elseif action == 7 then -- Назад
            showMainGUI(pid)
        end
    elseif idGui == cfg.TagColorGUI then
        local action = tonumber(data)
        local name = Players[pid].name:lower()
        if action >= 0 and action <= 5 then
            startBook(name)
            local colors = {[0] = "640F0F", [1] = "008000", [2] = "0000FF", [3] = "000000", [4] = "808080", [5] = "FFD700"}
            EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "<FONT COLOR=\"" .. colors[action] .. "\">"
        end
        showTagMenu(pid)
    elseif idGui == cfg.TagAlignGUI then
        local action = tonumber(data)
        local name = Players[pid].name:lower()
        if action >= 0 and action <= 2 then
            startBook(name)
            local aligns = {[0] = "LEFT", [1] = "CENTER", [2] = "RIGHT"}
            EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "<DIV ALIGN=\"" .. aligns[action] .. "\">"
        end
        showTagMenu(pid)
    elseif idGui == cfg.TagFontGUI then
        local action = tonumber(data)
        local name = Players[pid].name:lower()
        if action >= 0 and action <= 2 then
            startBook(name)
            local fonts = {[0] = "", [1] = "Daedric", [2] = "Magic Cards"}
            EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. "<FONT FACE=\"" .. fonts[action] .. "\">"
        end
        showTagMenu(pid)
    elseif idGui == cfg.TagHelpGUI then
        showTagMenu(pid)
    elseif idGui == cfg.EditTitleGUI then
        if data and data ~= "" then
            local name = Players[pid].name:lower()
            startBook(name)
            EditBook.currentBooks[name].title = tostring(data)
            msg(pid, trd.title)
        end
        showMainGUI(pid)
    elseif idGui == cfg.EditTextGUI then
        if data and data ~= "" then
            local name = Players[pid].name:lower()
            startBook(name)
            EditBook.currentBooks[name].text = EditBook.currentBooks[name].text .. tostring(data)
            msg(pid, trd.addText)
        end
        showMainGUI(pid)
    elseif idGui == cfg.ClearTextGUI then
        if data and data ~= "" then
            local name = Players[pid].name:lower()
            startBook(name)
            EditBook.currentBooks[name].text = tostring(data)
            msg(pid, trd.setText)
        end
        showMainGUI(pid)
    elseif idGui == cfg.StyleGUI then
        if data and tonumber(data) then
            local styleNum = tonumber(data)
            if styleNum >= 1 and styleNum <= #EditBook.bookStyles then
                local name = Players[pid].name:lower()
                startBook(name)
                EditBook.currentBooks[name].type = styleNum
                msg(pid, trd.style)
            end
        end
        showMainGUI(pid)
    end
end)
local onServerPostInit = function()
    RecordStores["script"].data.permanentRecords[itemPrefix .. "beginfloatscript"] = {
        scriptText = [[
            begin ]] .. itemPrefix .. [[beginfloatscript
                PCForce3rdPerson
                player->startscript ]] .. itemPrefix .. [[floatscript
                player->stopscript ]]..itemPrefix..[[beginfloatscript
            end 
        ]]
    }
end
customEventHooks.registerHandler("OnServerPostInit", onServerPostInit)