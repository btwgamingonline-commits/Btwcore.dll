--[[FractoinMap tes3mp 0.8.1 Script by GoogleRa]]

local mapColors = jsonInterface.load("custom/RPGMap.json") or {} -- База данных фракционной карты
local rawFractionToRus = color.fractionToRus -- Импотритуем таблицу имен фракций
local currentPlayerFactionTerritory = {} -- Хранит текущую фракцию территории для каждого игрока
local factionCaptureAttempts = {} -- Таблица для хранения количества попыток захвата
local adminBlockVisibility = {} -- Таблица для хранения состояния видимости блоков для каждого админа
local fractionBlacklist = {} -- Черный список для гильдий
local rewardedLeaders = {} -- Таблица глав фракций для получения наград 1 раз за ресет
local captureTimers = {} -- Таблица таймеров захвата
local fractionToRus = {} -- Черный список для фракций
local asyncMapQueue = {} -- Таблица улучшенной синхронизации карты
local fractionNPCs = {} -- Хранилище НПС для спавна при захвате
local loadMapTime = {} -- Хранилище таймеров для индивидуальной синхронихации
local spawnedNPCs = {} -- Хранилище заспавленых НПС системой
local mainHouse = {} -- Объявление главных ячеек великих домов
local rpgData = {} -- Хранилице всех рангов и участников фракции

-- Общие настройки:
local statisticActivator = string.lower("o_war") -- refId объекта для вывода статистики при взаимодействии
local fractionPlayersOnBattle = 3 -- Количество игроков для регистрации захвата
local captureTime = 20 -- Время захвата территории (в минутах)
local spawnMin, spawnMax = 60, 300 -- Время появления волн НПС (в секундах)
local passiveIncome = 20000 -- Пассивный доход за ячейку за ресет (получает лидер фракции)
local monsterCount = 3 -- Количество НПС на игрока при захвате в волнах
local maxDeathsDuringCapture = 10 -- Максимальное количество смертей на фракцию при захвате
local maxFactionCaptureAttempts = 5 -- Максимальное количество попыток захвата за ресет
local rpgAdminMenu = 2 -- Админ меню (0 - игрок, 1 - модератор, 2 - админ, 3 - создатель сервера)

-- Настройка столиц фракций:
mainHouse.Redoran = {"-2, 7", "-12, -18"}
mainHouse.Sixth = {"2, 8", "11, -17"}
mainHouse.Empire = {"6, -18", "0, -7"}
mainHouse.Hlaalu = {"-3, -2", "0, -17"}
mainHouse.Telvanni = {"18, 4", "33, 10"}
mainHouse.Indoril = {"3, -11", "23, -28"}
mainHouse.Dres = {"32, -19"}
mainHouse.DEBILI = {"32, -19"}

-- Список спавнящихся НПС, если "monsterCount" больше ноля (соблюдайте нижний регистр):
fractionNPCs.Redoran = {"frak_red1", "frak_red2", "frak_red3"}
fractionNPCs.Sixth = {"frak_dag1", "frak_dag2", "frak_dag3"}
fractionNPCs.Empire = {"frak_imp1", "frak_imp2", "frak_imp3"}
fractionNPCs.Hlaalu = {"frak_hla1", "frak_hla2", "frak_hla"}
fractionNPCs.Telvanni = {"frak_tel1", "frak_tel2", "frak_tel3"}
fractionNPCs.Indoril = {"frak_ind1", "frak_ind2", "frak_ind3"}
fractionNPCs.Dres = {"frak_dre1", "frak_dre2", "frak_dre3"}
fractionNPCs.Neutral = {"frak_1", "frak_2", "frak_3"}
fractionNPCs.DEBILI = {"frak_1", "frak_2", "frak_3"}

-- Черный список фракций (гильдий):
fractionBlacklist["ThievesGuild"] = true
fractionBlacklist["Tribunal"] = true
fractionBlacklist["MoragTong"] = true
fractionBlacklist["MagesGuild"] = true
fractionBlacklist["DarkBrotherhood"] = true
fractionBlacklist["FightersGuild"] = true
fractionBlacklist["CamonnaTong"] = true

local guiRPGMap = {}
guiRPGMap.SelectColorToLoc = 1337
guiRPGMap.ConfirmCapture = 1338
guiRPGMap.MapStatistic = 1339

local function OnServerPostInit()
	rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
end

local function Load()
	rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
end

local function getName(pid)
	return string.lower(Players[pid].accountName)
end

for k, v in pairs(rawFractionToRus) do
    if not fractionBlacklist[k] then
        fractionToRus[k] = v
    end
end

local function findAttackFaction(playerName)
    for factionName, factionData in pairs(rpgData.fractions or {}) do
        if (factionData.master == playerName) or (factionData.members and tableHelper.containsValue(factionData.members, playerName)) then
            return factionName
        end
    end
    return nil
end

local function findDefeatFaction(playerName, defendingFraction)
	local rusFraction = fractionToRus[defendingFraction]
    local factionData = rpgData.fractions[rusFraction]
    if not factionData then return false end
    if factionData.master == playerName then return true end
    if tableHelper.containsValue(factionData.members or {}, playerName) then return true end
    return false
end

-- Функция для отправки сообщения о времени до завершения захвата
local function sendCaptureTimeRemaining(pid, remainingTime)
	tes3mp.MessageBox(pid, -1, "До завершения захвата осталось " .. remainingTime .. " минут")
end

-- Таймер захвата территории (ИСПРАВЛЕНО)
function updateCaptureTime(pid)
    if not captureTimers[pid] then return end
    local playerName = getName(pid)
    local attackingFractionRus = findAttackFaction(playerName)
    if not attackingFractionRus then
        captureTimers[pid] = nil
        return
    end
    local timerData = captureTimers[pid]
    timerData.remainingTime = timerData.remainingTime - 1
    if timerData.remainingTime > 0 then
        for otherPid, player in pairs(Players) do
            if player:IsLoggedIn() then
                local otherName = getName(otherPid)
                local otherFraction = findAttackFaction(otherName)

                if otherFraction == attackingFractionRus then
                    local otherCellKey = tes3mp.GetExteriorX(otherPid) .. ", " .. tes3mp.GetExteriorY(otherPid)
                    if otherCellKey == timerData.cellKey then
                        sendCaptureTimeRemaining(otherPid, timerData.remainingTime)
                    end
                end
            end
        end
        return tes3mp.StartTimer(tes3mp.CreateTimerEx("updateCaptureTime", time.minutes(1), "i", pid))
    end
    local cellKey = timerData.cellKey
    local defendingFraction = mapColors[cellKey]
    local attackingFractionEng
    for engName, rusName in pairs(fractionToRus) do
        if rusName == attackingFractionRus then
            attackingFractionEng = engName
            break
        end
    end
    mapColors[cellKey] = attackingFractionEng
    jsonInterface.save("custom/RPGMap.json", mapColors)
    for otherPid, player in pairs(Players) do
        if player:IsLoggedIn() then
            local otherName = getName(otherPid)
            local otherFraction = findAttackFaction(otherName)
            if otherFraction == attackingFractionRus then
                local otherCellKey = tes3mp.GetExteriorX(otherPid) .. ", " .. tes3mp.GetExteriorY(otherPid)
                if otherCellKey == cellKey then
                    tes3mp.SendMessage(otherPid, color.Red .. "[Система]:" .. color.Warning .. " Территория (" .. cellKey .. ") успешно захвачена!\n", false)
                else
                    tes3mp.MessageBox(otherPid, -1, "Ваша фракция захватила территорию (" .. cellKey .. ")!")
                end
            end
        end
    end
    if defendingFraction and defendingFraction ~= attackingFractionEng then
        for otherPid, player in pairs(Players) do
            if player:IsLoggedIn() then
                local otherName = getName(otherPid)
                if findDefeatFaction(otherName, defendingFraction) then
                    local otherCellKey = tes3mp.GetExteriorX(otherPid) .. ", " .. tes3mp.GetExteriorY(otherPid)
                    if otherCellKey == cellKey then
                        tes3mp.SendMessage(otherPid, color.Red .. "[Система]:" .. color.Warning .. " Территория (" .. cellKey .. ") потеряна!\n", false)
                    else
                        tes3mp.MessageBox(otherPid, -1, "Территория (" .. cellKey .. ") была потеряна")
                    end
                end
            end
        end
    end
    tes3mp.ClearMapChanges()
    local cellX, cellY = cellKey:match("([^,]+), ([^,]+)")
    local filePath = config.dataPath .. "/map/" .. attackingFractionEng .. "/" .. cellKey .. ".png"
    tes3mp.LoadMapTileImageFile(cellX, cellY, filePath)
    for otherPid, player in pairs(Players) do
        if player:IsLoggedIn() and player.data.mapExplored and tableHelper.containsValue(player.data.mapExplored, cellKey) then
            tes3mp.SendWorldMap(otherPid, false, false)
        end
    end
    captureTimers[pid] = nil
end


-- Появление противников (ИСПРАВЛЕНО)
function spawnObject(pid)
    if not captureTimers[pid] then return end
    local fraction = findAttackFaction(getName(pid))
    local cellX = tes3mp.GetExteriorX(pid)
    local cellY = tes3mp.GetExteriorY(pid)
    local currentCellKey = cellX .. ", " .. cellY
    local defendingFraction = mapColors[currentCellKey] or "Neutral"
    local npcPool = fractionNPCs[defendingFraction] or fractionNPCs.Neutral
    for otherPid, player in pairs(Players) do
        if player:IsLoggedIn() then
            local otherName = getName(otherPid)
            local otherCellKey = tes3mp.GetExteriorX(otherPid) .. ", " .. tes3mp.GetExteriorY(otherPid)
            if otherCellKey == currentCellKey then
                local otherFraction = findAttackFaction(otherName)
                local sameFaction = (fraction == otherFraction)
                if sameFaction then
                    if spawnMax - spawnMin > 179 then
                        tes3mp.SendMessage(otherPid, color.Red .. "[Система]:" .. color.Warning .. " На горизонте появились враги!\n", false)
                    end
                    for i = 1, monsterCount do
                        local randomNPC = npcPool[math.random(1, #npcPool)]
                        local rnd = math.random(-500, 500)
                        local posX = tes3mp.GetPosX(otherPid) + rnd
                        local posY = tes3mp.GetPosY(otherPid) + rnd
                        local posZ = tes3mp.GetPosZ(otherPid) + 2000
                        local location = {posX = posX, posY = posY, posZ = posZ, rotX = 0, rotY = 0, rotZ = 0}
                        local objectData = dataTableBuilder.BuildObjectData(randomNPC)
                        local uniqueIndex = logicHandler.CreateObjectAtLocation(tes3mp.GetCell(otherPid), location, objectData, "spawn")
                        spawnedNPCs[uniqueIndex] = tes3mp.GetCell(otherPid)
                    end
                end
            end
        end
    end
    if captureTimers[pid] then
        local randomDelay = math.random(spawnMin, spawnMax)
        tes3mp.StartTimer(tes3mp.CreateTimerEx("spawnObject", time.seconds(randomDelay), "i", pid))
    end
end

-- Битва за территорию
function mapBattle(pid)
	if monsterCount > 0 then
		local randomDelay = math.random(spawnMin, spawnMax)
		--tes3mp.SendMessage(pid, "[DEBAG] Таймер для спавна NPC установлен на " .. randomDelay .. " секунд.\n", false)
		tes3mp.StartTimer(tes3mp.CreateTimerEx("spawnObject", time.seconds(randomDelay), "i", pid))
	end
end

-- Функция отслеживания состояния захвата (ИСПРАВЛЕНО)
function checkPlayerPosition(pid)
    if not captureTimers[pid] then return end
    local playerName = getName(pid)
    local timerData = captureTimers[pid]
    local cellKey = timerData.cellKey
    local fraction
    for factionName, factionData in pairs(rpgData.fractions) do
        if factionData.master == playerName or tableHelper.containsValue(factionData.members or {}, playerName) then
            fraction = factionName
            break
        end
    end
    if not fraction then
        captureTimers[pid] = nil
        return
    end
    if timerData.deaths and maxDeathsDuringCapture ~= 0 and timerData.deaths >= maxDeathsDuringCapture then
        for otherPid, player in pairs(Players) do
            if player:IsLoggedIn() then
				local otherFraction = findAttackFaction(getName(otherPid))
				if otherFraction == fraction then

                    if otherPid == pid then
                        tes3mp.SendMessage(otherPid, color.Red .. "[Система]:" .. color.Warning .. " Превышен лимит смертей ("..maxDeathsDuringCapture..")! Захват прерван.\n", false)
                    else
                        tes3mp.MessageBox(otherPid, -1, "Превышен лимит смертей (" .. maxDeathsDuringCapture .. ") на территории (" .. cellKey .. ")! Захват прерван")
                    end
                end
            end
        end
        local defendingFraction = mapColors[cellKey]
        if defendingFraction and defendingFraction ~= fraction then
            for otherPid, player in pairs(Players) do
                if player:IsLoggedIn() then
                    local otherName = getName(otherPid)
                    local isDefender = false
					local factionData = rpgData.fractions[fractionToRus[defendingFraction]]
					if factionData then
						if factionData.master == otherName or tableHelper.containsValue(factionData.members or {}, otherName) then
							isDefender = true
						end
					end
                    if isDefender then
                        local otherCellKey = tes3mp.GetExteriorX(otherPid)..", "..tes3mp.GetExteriorY(otherPid)
                        if otherCellKey == cellKey then
                            tes3mp.SendMessage(otherPid, color.Red .. "[Система]:" .. color.Warning .. " Территория ("..cellKey..") защищена! Враги потеряли слишком много бойцов.\n", false)
                        else
                            tes3mp.MessageBox(otherPid, -1, "Территория (" .. cellKey .. ") защищена! Враги потеряли слишком много бойцов.")
                        end
                    end
                end
            end
        end
        captureTimers[pid] = nil
        return
    end
	local playersInCell = 0
	for otherPid, player in pairs(Players) do
		if player:IsLoggedIn() then
			local otherName = getName(otherPid)
			local otherCellX = tes3mp.GetExteriorX(otherPid)
			local otherCellY = tes3mp.GetExteriorY(otherPid)
			local otherCellKey = otherCellX .. ", " .. otherCellY
			if otherCellKey == cellKey then
				local otherFraction
				for fracName, fracData in pairs(rpgData.fractions) do
					if fracData.master == otherName or tableHelper.containsValue(fracData.members or {}, otherName) then
						otherFraction = fracName
						break
					end
				end
				if otherFraction == fraction then
					playersInCell = playersInCell + 1
				end
			end
		end
	end
    if playersInCell < fractionPlayersOnBattle then
		for otherPid, player in pairs(Players) do
			if player:IsLoggedIn() then
				local otherFraction = findAttackFaction(getName(otherPid))
				if otherFraction == fraction then
					if otherPid == pid then
						tes3mp.SendMessage(otherPid, color.Red .. "[Система]:" .. color.Warning .. " На захватываемой территории недостаточно участников! Захват прерван.\n", false)
					else
						tes3mp.MessageBox(otherPid, -1, "На захватываемой территории (".. cellKey .. ") недостаточно участников! Захват прерван")
					end
				end
			end
		end
        local defendingFraction = mapColors[cellKey]
        if defendingFraction and defendingFraction ~= fraction then
            for otherPid, player in pairs(Players) do
                if player:IsLoggedIn() then
					local isDefender = findDefeatFaction(getName(otherPid), defendingFraction)
                    if isDefender then
                        local otherCellKey = tes3mp.GetExteriorX(otherPid)..", "..tes3mp.GetExteriorY(otherPid)
                        if otherCellKey == cellKey then
                            tes3mp.SendMessage(otherPid, color.Red .. "[Система]:" .. color.Warning .. " Территория (" .. cellKey .. ") успешно защищена!\n", false)
                        else
                            tes3mp.MessageBox(otherPid, -1, "Территория (" .. cellKey .. ") успешно защищена!")
                        end
                    end
                end
            end
        end
        captureTimers[pid] = nil
    else
        tes3mp.StartTimer(tes3mp.CreateTimerEx("checkPlayerPosition", time.seconds(1), "i", pid))
    end
end

-- Основная функция для проверки и захвата ячейки
local function locationBattle(pid)
	Load()
	local playerName = getName(pid)
    local cellX = tes3mp.GetExteriorX(pid)
    local cellY = tes3mp.GetExteriorY(pid)
    local currentCellKey = cellX .. ", " .. cellY
	if mapColors[currentCellKey] == "Blocked" then
        return tes3mp.MessageBox(pid, -1, "Эта территория заблокирована для захвата")
    end
	for _, timerData in pairs(captureTimers) do
        if timerData.cellKey == currentCellKey then
            local attackingFraction = timerData.attackingFraction
            return tes3mp.MessageBox(pid, -1, "Эта территория уже захватывается фракцией " .. attackingFraction)
        end
    end
	local playerName = getName(pid)
	local fraction
	for factionName, factionData in pairs(rpgData.fractions) do
		if factionData.master == playerName or tableHelper.containsValue(factionData.members or {}, playerName) then
			fraction = factionName
			break
		end
	end
	if not fraction then
		return tes3mp.MessageBox(pid, -1, "Вы не состоите в фракции и не можете захватывать ячейки")
	end
    local englishFraction
	for engName, rusName in pairs(fractionToRus) do
        if rusName == fraction then
            englishFraction = engName
            break
        end
    end
    if not englishFraction then
        return tes3mp.MessageBox(pid, -1, "Ваша фракция не может участвовать в захвате")
    end
    if mapColors[currentCellKey] == englishFraction then
        return tes3mp.MessageBox(pid, -1, "Эта территория уже принадлежит вашей фракции и не может быть захвачена снова")
    end
	if factionCaptureAttempts[englishFraction] and factionCaptureAttempts[englishFraction] >= maxFactionCaptureAttempts then
        return tes3mp.MessageBox(pid, -1, "На сегодня лимит попыток захвата исчерпан")
    end
	factionCaptureAttempts[englishFraction] = (factionCaptureAttempts[englishFraction] or 0)
    for _, mainCellKeys in pairs(mainHouse) do
        for _, mainCellKey in ipairs(mainCellKeys) do
            if currentCellKey == mainCellKey then
                return tes3mp.MessageBox(pid, -1, "Эту территорию захватить невозможно")
            end
        end
    end
    local neighborCells = {{x = cellX + 1, y = cellY}, {x = cellX - 1, y = cellY}, {x = cellX, y = cellY + 1}, {x = cellX, y = cellY - 1}}
    local canCapture = false
    for _, neighbor in ipairs(neighborCells) do
        local neighborKey = neighbor.x .. ", " .. neighbor.y
        for _, mainCellKey in ipairs(mainHouse[englishFraction] or {}) do
            if neighborKey == mainCellKey then
                canCapture = true
                break
            end
        end
        if mapColors[neighborKey] == englishFraction then
            canCapture = true
        end
        if canCapture then
            break
        end
    end
    if not canCapture then
		return tes3mp.MessageBox(pid, -1, "Вы не можете захватить эту ячейку, так как она не граничит с территорией вашей фракции")
    end
	local playersInCell = 0
    for otherPid, player in pairs(Players) do
        if player:IsLoggedIn() then
            local otherCellX = tes3mp.GetExteriorX(otherPid)
            local otherCellY = tes3mp.GetExteriorY(otherPid)
            local otherCellKey = otherCellX .. ", " .. otherCellY
			local otherPlayerName = getName(otherPid)
			local otherPlayerInSameFraction = false
			local factionData = rpgData.fractions[fraction]
			if factionData then
				if factionData.master == otherPlayerName or tableHelper.containsValue(factionData.members or {}, otherPlayerName) then
					otherPlayerInSameFraction = true
				end
			end
			if otherCellKey == currentCellKey and otherPlayerInSameFraction then
				playersInCell = playersInCell + 1
			end
        end
    end
    if playersInCell < fractionPlayersOnBattle then
        return tes3mp.MessageBox(pid, -1, "Необходимо " .. fractionPlayersOnBattle .. " человека для захвата")
    end
	local attemptsUsed = factionCaptureAttempts[englishFraction]
    local message = "Битва за территорию\n\nЗахватываемая территория: " .. currentCellKey .. "\nПопыток захвата: " .. attemptsUsed  .. " из " .. maxFactionCaptureAttempts .. "\nСоратников в локации: " .. playersInCell .. " из " .. fractionPlayersOnBattle .. "\nОтведенное время: " .. captureTime .. " минут"
	tes3mp.CustomMessageBox(pid, guiRPGMap.ConfirmCapture, message, "Начать захват;Отмена")
	Players[pid].tempCaptureContext = {cellKey = currentCellKey, fraction = fraction, englishFraction = englishFraction, playerName = getName(pid)}
end

-- Функция внесения изменений в текущую карту
local function updateMapColor(pid, Fraction)
    local cellX = tes3mp.GetExteriorX(pid)
    local cellY = tes3mp.GetExteriorY(pid)
    local cellKey = cellX .. ", " .. cellY
    mapColors[cellKey] = Fraction
    jsonInterface.save("custom/RPGMap.json", mapColors)
    local filePath
    if Fraction == "По умолчанию" then
		if mapColors[cellKey] then
			mapColors[cellKey] = nil
			jsonInterface.save("custom/RPGMap.json", mapColors)
			filePath =  config.dataPath .. "/map/" .. cellKey .. ".png"
		end
    else
		mapColors[cellKey] = Fraction
		jsonInterface.save("custom/RPGMap.json", mapColors)
        filePath =  config.dataPath .. "/map/" .. Fraction .. "/" .. cellKey .. ".png"
    end
    tes3mp.ClearMapChanges()
    tes3mp.LoadMapTileImageFile(cellX, cellY, filePath)
    for otherPid, player in pairs(Players) do
        if player:IsLoggedIn() then
            local mapData = player.data.mapExplored
            if mapData and tableHelper.containsValue(mapData, cellKey) then
                tes3mp.SendWorldMap(otherPid, false, false)
            end
        end
    end
end

-- Графическое окно
local function showAdminMenu(pid)
    local isAdmin = Players[pid].data.settings.staffRank
    if isAdmin >= rpgAdminMenu then
        local showBlocksText
        if adminBlockVisibility[pid] then
            showBlocksText = color.Green .. "Скрыть блоки" .. color.Default
        else
            showBlocksText = color.Red .. "Показать блоки" .. color.Default
        end
        tes3mp.CustomMessageBox(pid, guiRPGMap.SelectColorToLoc, "Выберите действие для текущей ячейки карты:", "Имперский легион;Редоран;Шестой дом;Телвани;Индорил;Хлаалу;Дрес;Заблокировать территорию;Освободить территорию;" .. showBlocksText .. ";Закрыть")
    end
end

-- Фукция сихронизации цвета ячейки после посещения (все функции с таймером не могут быть локальными)
function asyncMap(pid)
    if not asyncMapQueue[pid] then return end
    tes3mp.ClearMapChanges()
		local x = tes3mp.GetExteriorX(pid)
		local y = tes3mp.GetExteriorY(pid)
		local alreadyExists = false
		for _, coords in ipairs(asyncMapQueue[pid]) do
			if coords.x == x and coords.y == y then
				alreadyExists = true
				break
			end
		end
		if not alreadyExists then
			table.insert(asyncMapQueue[pid], {x = x, y = y})
		end
    for _, coords in ipairs(asyncMapQueue[pid]) do
        local cellX = coords.x
        local cellY = coords.y
        local cellKey = cellX .. ", " .. cellY
---     local isAdmin = Players[pid].data.settings.staffRank
        local isMainCell = false
        local mainFraction = nil
        for fraction, mainCellKeys in pairs(mainHouse) do
            for _, mainCellKey in ipairs(mainCellKeys) do
                if cellKey == mainCellKey then
                    isMainCell = true
                    mainFraction = fraction
                    break
                end
            end
            if isMainCell then break end
        end
        local Fraction = mapColors[cellKey]
        if isMainCell then
            Fraction = mainFraction
        end
        local filePath
        if Fraction == "Blocked" and isAdmin >= rpgAdminMenu and adminBlockVisibility[pid] then
            filePath = config.dataPath .. "/map/block.png"
        elseif isMainCell then
            filePath = config.dataPath .. "/map/" .. mainFraction .. "Main/" .. cellKey .. ".png"
        elseif Fraction then
            filePath = config.dataPath .. "/map/" .. Fraction .. "/" .. cellKey .. ".png"
        else
            filePath = config.dataPath .. "/map/" .. cellKey .. ".png"
        end
        tes3mp.LoadMapTileImageFile(cellX, cellY, filePath)
    end
    tes3mp.SendWorldMap(pid, false, false)
    asyncMapQueue[pid] = nil
end

-- Цепляемся за первую итерацию "OnCellLoad" и откладываем синхранизацию на 1.5 сек
local function OnCellLoad(eventStatus, pid, cellDescription)
    local currentTime = os.clock()
    if not loadMapTime[getName(pid)] or (currentTime - loadMapTime[getName(pid)] > 0.1) then
        loadMapTime[getName(pid)] = currentTime
        local cellX = tes3mp.GetExteriorX(pid)
        local cellY = tes3mp.GetExteriorY(pid)
        local cellKey = cellX .. ", " .. cellY
        asyncMapQueue[pid] = asyncMapQueue[pid] or {}
        local alreadyQueued = false
        for _, cell in ipairs(asyncMapQueue[pid]) do
            if cell.x == cellX and cell.y == cellY then
                alreadyQueued = true
                break
            end
        end
        if not alreadyQueued then
            table.insert(asyncMapQueue[pid], { x = cellX, y = cellY })
        end
        tes3mp.StartTimer(tes3mp.CreateTimerEx("asyncMap", time.seconds(1.5), "i", pid))
    end
end

-- Синхронизация карты после захода в игру
local function OnPlayerAuthentified(eventStatus, pid)
	local isAdmin = Players[pid].data.settings.staffRank
    for cellKey, Fraction in pairs(mapColors) do
        local cellX, cellY = cellKey:match("([^,]+), ([^,]+)")
        local mapData = Players[pid].data.mapExplored
        if mapData and tableHelper.containsValue(mapData, cellKey) then
            local isMainCell = false
            local mainFraction = nil
            for fraction, mainCellKeys in pairs(mainHouse) do
                for _, mainCellKey in ipairs(mainCellKeys) do
                    if cellKey == mainCellKey then
                        isMainCell = true
                        mainFraction = fraction
                        break
                    end
                end
                if isMainCell then break end
            end
            local filePath
            if Fraction == "Blocked" and isAdmin >= rpgAdminMenu and adminBlockVisibility[pid] then
                filePath = config.dataPath .. "/map/block.png"
            elseif isMainCell then
                filePath = config.dataPath .. "/map/" .. mainFraction .. "Main/" .. cellKey .. ".png"
            else
                filePath = config.dataPath .. "/map/" .. Fraction .. "/" .. cellKey .. ".png"
            end
            tes3mp.LoadMapTileImageFile(cellX, cellY, filePath)
        end
    end
    for fraction, mainCellKeys in pairs(mainHouse) do
        for _, mainCellKey in ipairs(mainCellKeys) do
            local cellX, cellY = mainCellKey:match("([^,]+), ([^,]+)")
            local mapData = Players[pid].data.mapExplored
            if mapData and tableHelper.containsValue(mapData, mainCellKey) then
                local filePath = config.dataPath .. "/map/" .. fraction .. "Main/" .. mainCellKey .. ".png"
                tes3mp.LoadMapTileImageFile(cellX, cellY, filePath)
            end
        end
    end
    tes3mp.SendWorldMap(pid, false, false)

	-- Пассивный доход с захваченных территорий
	local playerName = getName(pid)
	for engName, rusName in pairs(fractionToRus) do
		local fractionData = rpgData.fractions[rusName]
		if fractionData and fractionData.master == playerName and not rewardedLeaders[playerName] then
			local ownedCells = 0
			for _, owner in pairs(mapColors) do
				if owner == engName then
					ownedCells = ownedCells + 1
				end
			end
			if ownedCells > 0 then
				local reward = ownedCells * passiveIncome
				logicHandler.RunConsoleCommandOnPlayer(pid, "additem \"gold_001\" " .. reward)
				tes3mp.MessageBox(pid, -1, "Уважаемый глава, вы получили " .. reward .. " дрейков за контроль " .. ownedCells .. " территорий")
				rewardedLeaders[playerName] = true
			end
			break
		end
	end
end

-- Обработка кнопок графического окна
local function OnGUIAction(eventStatus, pid, idGui, data)
    if idGui == guiRPGMap.SelectColorToLoc then
        local choice = tonumber(data)
        if choice == 0 then
            updateMapColor(pid, "Empire")
        elseif choice == 1 then
            updateMapColor(pid, "Redoran")
        elseif choice == 2 then
            updateMapColor(pid, "Sixth")
        elseif choice == 3 then
            updateMapColor(pid, "Telvanni")
        elseif choice == 4 then
            updateMapColor(pid, "Indoril")
        elseif choice == 5 then
            updateMapColor(pid, "Hlaalu")
        elseif choice == 6 then
            updateMapColor(pid, "Dres")
        elseif choice == 7 then
		    updateMapColor(pid, "DEBILI")
        elseif choice == 8 then
            local cellX = tes3mp.GetExteriorX(pid)
            local cellY = tes3mp.GetExteriorY(pid)
            local cellKey = cellX .. ", " .. cellY
            mapColors[cellKey] = "Blocked"
            jsonInterface.save("custom/RPGMap.json", mapColors)
			if adminBlockVisibility[pid] then
				tes3mp.ClearMapChanges()
				local filePath = config.dataPath .. "/map/block.png"
				tes3mp.LoadMapTileImageFile(cellX, cellY, filePath)
				for otherPid, player in pairs(Players) do
					if player:IsLoggedIn() then
						local mapData = player.data.mapExplored
						if mapData and tableHelper.containsValue(mapData, cellKey) then
							tes3mp.SendWorldMap(otherPid, false, false)
						end
					end
				end
			end
        elseif choice == 8 then
			local cellX = tes3mp.GetExteriorX(pid)
			local cellY = tes3mp.GetExteriorY(pid)
			local cellKey = cellX .. ", " .. cellY
			if mapColors[cellKey] then
				mapColors[cellKey] = nil
				jsonInterface.save("custom/RPGMap.json", mapColors)
				tes3mp.ClearMapChanges()
				local defaultFilePath = config.dataPath .. "/map/" .. cellKey .. ".png"
				tes3mp.LoadMapTileImageFile(cellX, cellY, defaultFilePath)
				for otherPid, player in pairs(Players) do
					if player:IsLoggedIn() then
						local mapData = player.data.mapExplored
						if mapData and tableHelper.containsValue(mapData, cellKey) then
							tes3mp.SendWorldMap(otherPid, false, false)
						end
					end
				end
			end
		elseif choice == 9 then
			adminBlockVisibility[pid] = not adminBlockVisibility[pid]
			tes3mp.ClearMapChanges()
			for cellKey, Fraction in pairs(mapColors) do
				if Fraction == "Blocked" then
					local cellX, cellY = cellKey:match("([^,]+), ([^,]+)")
					local filePath = adminBlockVisibility[pid] and config.dataPath .. "/map/block.png" or config.dataPath .. "/map/" .. cellKey .. ".png"
					tes3mp.LoadMapTileImageFile(cellX, cellY, filePath)
				end
			end
			for cellKey, Fraction in pairs(mapColors) do
				if Fraction ~= "Blocked" then
					local cellX, cellY = cellKey:match("([^,]+), ([^,]+)")
					local isMainCell = false
					local mainFraction = nil
					for fraction, mainCellKeys in pairs(mainHouse) do
						for _, mainCellKey in ipairs(mainCellKeys) do
							if cellKey == mainCellKey then
								isMainCell = true
								mainFraction = fraction
								break
							end
						end
						if isMainCell then break end
					end
					local filePath
					if isMainCell then
						filePath = config.dataPath .. "/map/" .. mainFraction .. "Main/" .. cellKey .. ".png"
					else
						filePath = config.dataPath .. "/map/" .. Fraction .. "/" .. cellKey .. ".png"
					end
					tes3mp.LoadMapTileImageFile(cellX, cellY, filePath)
				end
			end
			tes3mp.SendWorldMap(pid, false, false)
			showAdminMenu(pid)
			return
		end
	end
	if idGui == guiRPGMap.ConfirmCapture then
		local choice = tonumber(data)
		local context = Players[pid].tempCaptureContext
		if choice == 0 and context then
			factionCaptureAttempts[context.englishFraction] = (factionCaptureAttempts[context.englishFraction] or 0) + 1
			captureTimers[pid] = {remainingTime = captureTime, cellKey = context.cellKey, deaths = 0, attackingFraction = context.fraction}
			local defendingFraction = mapColors[context.cellKey]
			for otherPid, player in pairs(Players) do
				if player:IsLoggedIn() then
					local otherPlayerName = getName(otherPid)
					local otherCellKey = tes3mp.GetExteriorX(otherPid)..", "..tes3mp.GetExteriorY(otherPid)
					local isInCell = (otherCellKey == context.cellKey)
					local otherPlayerFraction
					for factionName, factionData in pairs(rpgData.fractions) do
						if factionData.master == otherPlayerName or tableHelper.containsValue(factionData.members or {}, otherPlayerName) then
							otherPlayerFraction = factionName
							break
						end
					end
					if otherPlayerFraction == context.fraction then
						if isInCell then
							tes3mp.SendMessage(otherPid, color.Red .. "[Система]: " .. color.Warning .. context.playerName .. " начал захват территории (" .. context.cellKey .. ")!\n", false)
							tes3mp.PlaySpeech(pid, "war.mp3")
						else
							tes3mp.MessageBox(otherPid, -1, context.playerName .. " из вашей фракции начал захват территории (" .. context.cellKey .. ")")
						end  
					elseif defendingFraction and defendingFraction ~= context.englishFraction and 
						otherPlayerFraction == fractionToRus[defendingFraction] then
						if isInCell then
							tes3mp.SendMessage(otherPid, color.Red .. "[Система]:" .. color.Warning .. " Ваша территория (" .. context.cellKey .. ") подвергается захвату!\n", false)
						else
							tes3mp.MessageBox(otherPid, -1, "Ваша территория (" .. context.cellKey .. ") подвергается захвату")
						end
					end
				end
			end
			tes3mp.StartTimer(tes3mp.CreateTimerEx("mapBattle", time.seconds(1), "i", pid))
			tes3mp.StartTimer(tes3mp.CreateTimerEx("updateCaptureTime", time.minutes(1), "i", pid))
			tes3mp.StartTimer(tes3mp.CreateTimerEx("checkPlayerPosition", time.seconds(1), "i", pid))
		end
		Players[pid].tempCaptureContext = nil
		return
	end
end

-- Обрабатываем выход из игры инициатора захвата
local function OnPlayerDisconnect(eventStatus, pid)
    currentPlayerFactionTerritory[pid] = nil
    if captureTimers[pid] then
        local cellKey = captureTimers[pid].cellKey
        local playerName = getName(pid)
        local fraction = findAttackFaction(playerName)
        local defendingFraction = mapColors[cellKey]
        if fraction then
            for otherPid, player in pairs(Players) do
                if player:IsLoggedIn() then
                    local otherName = getName(otherPid)
                    local otherFraction = findAttackFaction(otherName)
                    if otherFraction == fraction then
                        local otherCellKey = tes3mp.GetExteriorX(otherPid) .. ", " .. tes3mp.GetExteriorY(otherPid)
                        if otherCellKey == cellKey then
                            tes3mp.SendMessage(otherPid, color.Red .. "[Система]:" .. color.Warning .. " Инициатор захвата " .. playerName .. " покинул игру! Захват территории (" .. cellKey .. ") провален.\n", false)
                        else
                            tes3mp.MessageBox(otherPid, -1, "Захват территории (" .. cellKey .. ") провален, так как " .. playerName .. " покинул игру")
                        end
                    end
                end
            end
            if defendingFraction and defendingFraction ~= fraction then
                for otherPid, player in pairs(Players) do
                    if player:IsLoggedIn() then
                        local otherName = getName(otherPid)
                        if findDefeatFaction(otherName, defendingFraction) then
                            local otherCellKey = tes3mp.GetExteriorX(otherPid) .. ", " .. tes3mp.GetExteriorY(otherPid)
                            if otherCellKey == cellKey then
                                tes3mp.SendMessage(otherPid, color.Red .. "[Система]:" .. color.Warning .. " Территория (" .. cellKey .. ") досрочно успешно защищена!\n", false)
                            else
                                tes3mp.MessageBox(otherPid, -1, "Территория (" .. cellKey .. ") досрочно успешно защищена!")
                            end
                        end
                    end
                end
            end
        end
        captureTimers[pid] = nil
    end
end


-- Ограничение захватчиков по количетсву смертей (ИСПРАВЛЕНО)
local function OnPlayerDeath(eventStatus, pid)
    if maxDeathsDuringCapture == 0 then return end
    local cellX = tes3mp.GetExteriorX(pid)
    local cellY = tes3mp.GetExteriorY(pid)
    local currentCellKey = cellX .. ", " .. cellY
    local initiatorPid
    for iPid, timerData in pairs(captureTimers) do
        if timerData.cellKey == currentCellKey then
            initiatorPid = iPid
            break
        end
    end
    if not initiatorPid then return end
    local timerData = captureTimers[initiatorPid]
    timerData.deaths = (timerData.deaths or 0) + 1
    local remainingLives = maxDeathsDuringCapture - timerData.deaths
    local playerName = getName(pid)
    local attackingFraction = findAttackFaction(playerName)
    if not attackingFraction then return end
    for otherPid, player in pairs(Players) do
        if player:IsLoggedIn() then
            local otherName = getName(otherPid)
            local otherFraction = findAttackFaction(otherName)
            if otherFraction == attackingFraction then
                tes3mp.MessageBox(otherPid, -1, "Фракция " .. attackingFraction .. " потеряла бойца, осталось " .. remainingLives .. " жизней.")
            end
        end
    end
    local defendingFraction = mapColors[timerData.cellKey]
    if defendingFraction and defendingFraction ~= attackingFraction then
        for otherPid, player in pairs(Players) do
            if player:IsLoggedIn() then
                local otherName = getName(otherPid)
                if findDefeatFaction(otherName, defendingFraction) then
                    tes3mp.MessageBox(otherPid, -1, "Фракция " .. attackingFraction .. " потеряла бойца при штурме, осталось " .. remainingLives .. " жизней.")
                end
            end
        end
    end
end

-- Автоматическое удаление трупов НПС после их смерти
--[[local function OnActorDeath(eventStatus, pid)
	if not captureTimers[pid] then return end
    local cellX = tes3mp.GetExteriorX(pid)
    local cellY = tes3mp.GetExteriorY(pid)
	if cellX and cellY then
		local cellKey = cellX .. ", " .. cellY
		local deathPackets = LoadedCells[cellKey].data.packets.death
		if deathPackets then
			for _, deadUniqueIndex in ipairs(deathPackets) do
				if spawnedNPCs[deadUniqueIndex] then
					logicHandler.DeleteObjectForEveryone(spawnedNPCs[deadUniqueIndex], deadUniqueIndex)
					spawnedNPCs[deadUniqueIndex] = nil
				end
			end
		end
	end
end]]
local function OnActorDeath(eventStatus, pid, cellDescription)
  if not captureTimers[pid] then return end
  if not cellDescription:match("^-?%d+,%s*-?%d+$") then return end
    local deathPackets = LoadedCells[cellDescription].data.packets.death
    local isCaptureActive = false
    for _, timerData in pairs(captureTimers) do
        if timerData.cellKey == cellDescription then
            isCaptureActive = true
            break
        end
    end
    if not isCaptureActive then return end
    if deathPackets then
        for _, deadUniqueIndex in ipairs(deathPackets) do
            if spawnedNPCs[deadUniqueIndex] then
                logicHandler.DeleteObjectForEveryone(spawnedNPCs[deadUniqueIndex], deadUniqueIndex)
                spawnedNPCs[deadUniqueIndex] = nil
            end
        end
    end
end

-- Оповещение при посещении территории фракции
local function OnPlayerCellChange(eventStatus, pid)
    local cellX = tes3mp.GetExteriorX(pid)
    local cellY = tes3mp.GetExteriorY(pid)
    local cellKey = cellX .. ", " .. cellY
    local currentFaction = mapColors[cellKey]
    local playerName = getName(pid)
    local playerFraction
    local playerFractionEng
    for engName, rusName in pairs(fractionToRus) do
        local fractionData = rpgData.fractions[rusName]
        if fractionData and (fractionData.master == playerName or tableHelper.containsValue(fractionData.members or {}, playerName)) then
            playerFractionEng = engName
            playerFraction = rusName
            break
        end
    end
    if currentFaction == "Blocked" then
        currentPlayerFactionTerritory[pid] = nil
        return
    end
    for faction, mainCellKeys in pairs(mainHouse) do
        for _, mainCellKey in ipairs(mainCellKeys) do
            if cellKey == mainCellKey then
                currentFaction = faction
                break
            end
        end
        if currentFaction then break end
    end
    if currentFaction and currentPlayerFactionTerritory[pid] ~= currentFaction then
        local factionName = fractionToRus[currentFaction] or currentFaction
        local fractionColor = color[currentFaction] or color.Default
        
        local message
        if playerFractionEng and playerFractionEng == currentFaction then
            message = "Вы на территории вашей фракции " .. fractionColor .. factionName
        else
            message = "Эта территория принадлежит " .. fractionColor .. factionName
        end
        tes3mp.MessageBox(pid, -1, message)
        currentPlayerFactionTerritory[pid] = currentFaction
    elseif not currentFaction then
        currentPlayerFactionTerritory[pid] = nil
    end
end

-- Меню статистики фракций
local function OnObjectActivate(eventStatus, pid)
	local refId = string.lower(tes3mp.GetObjectRefId(0))
		if refId == statisticActivator then
		Load()
		local leadersByFraction = {}
		for fractionName, fractionData in pairs(rpgData.fractions or {}) do
			if fractionData.master then
				if not leadersByFraction[fractionName] then
					leadersByFraction[fractionName] = {}
				end
				table.insert(leadersByFraction[fractionName], fractionData.master)
			end
		end
		local fractionCounts = {}
		for fraction, _ in pairs(fractionToRus) do
			fractionCounts[fraction] = 0
		end
		for cellKey, fraction in pairs(mapColors) do
			if fractionCounts[fraction] then
				fractionCounts[fraction] = fractionCounts[fraction] + 1
			end
		end
		local sortedFractions = {}
		for fraction, count in pairs(fractionCounts) do
			table.insert(sortedFractions, {fraction = fraction, count = count})
		end
		table.sort(sortedFractions, function(a, b)
			return a.count > b.count
		end)
		local message = "Статистика фракций\n\n"
		for index, data in ipairs(sortedFractions) do
			local fractionName = fractionToRus[data.fraction] or data.fraction
			local clr = color[data.fraction] or color.Warning
			message = message .. color.Vanilla .. index .. "). " .. clr .. fractionName .. color.Vanilla .. " | Территорий: " .. data.count
			local leaders = leadersByFraction[fractionName]
			if leaders and #leaders > 0 then
				message = message .. "\nЛидер фракции: " .. table.concat(leaders, ", ")
			else
				message = message .. "\nЛидер фракции: Нет"
			end
			message = message .. "\nОбщий доход: " .. data.count * passiveIncome .. " дрейков"
			if index < #sortedFractions then
				message = message .. "\n\n"
			end
		end
		tes3mp.CustomMessageBox(pid, guiRPGMap.MapStatistic, message, "Закрыть")
	end
end

-- Исписок используемых событий (Validator):
customEventHooks.registerValidator("OnPlayerDisconnect", OnPlayerDisconnect)
customEventHooks.registerValidator("OnObjectActivate", OnObjectActivate)

-- Исписок используемых событий (Handler):
customEventHooks.registerHandler("OnPlayerAuthentified", OnPlayerAuthentified) 
customEventHooks.registerHandler("OnPlayerCellChange", OnPlayerCellChange)
customEventHooks.registerHandler("OnServerPostInit", OnServerPostInit)
customEventHooks.registerHandler("OnPlayerDeath", OnPlayerDeath)
customEventHooks.registerHandler("OnActorDeath", OnActorDeath)
customEventHooks.registerHandler("OnGUIAction", OnGUIAction)
customEventHooks.registerHandler("OnCellLoad", OnCellLoad)

-- Список команд
customCommandHooks.registerCommand("rpgmap", showAdminMenu)
customCommandHooks.registerCommand("war", locationBattle)
