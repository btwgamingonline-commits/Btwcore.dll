local config = {}

config.defaultPrice = 15000000 -- Цена дома, установленная по умолчанию при его создании.
config.requiredAdminRank = 1 -- Ранг администратора, необходимый для использования графического интерфейса администратора.
config.allowWarp = true -- Могут ли игроки использовать возможность телепортироваться в свой дом.
config.logging = true -- Если скрипт сообщает свою информацию в журнал сервера.
config.takeAdminRank = 3 -- Могут ли админы шариться в домах? [0 - все игроки; 1 - модераторы, админы и создатель; 2 - админы и создатель; 3 - создатель, 4 - никто].
config.sellHouse = 0 -- То, сколько денег вернется игроку при продаже дома.
config.countHouse = 1 -- Сколько домов может купить каждый игрок.
config.maxObjectHouse = 600 -- Лимит на количество размещаемых предметов в ячейке.

config.AdminMainGUI = 31371
config.AdminHouseCreateGUI = 31372
config.AdminHouseSelectGUI = 31373
config.CellEditGUI = 31374
config.HouseEditGUI = 31375
config.HouseEditPriceGUI = 31376
config.HouseEditOwnerGUI = 31377
config.HouseInfoGUI = 31378
config.PlayerMainGUI = 31379
config.PlayerAllHouseSelectGUI = 31380
config.PlayerSettingGUI = 31381
config.PlayerOwnedHouseSelect = 31382
config.PlayerAddCoOwnerGUI = 31383
config.PlayerRemoveCoOwnerGUI = 31384
config.PlayerSellConfirmGUI = 31385

local serverConfig = require("config")
jsonInterface = require("jsonInterface")
inventoryHelper = require("inventoryHelper")
color = require("color")

-- Заклинания, увеличивающие лимит предметов в доме
local houseLimitSpells = {
    ["o_house_limit_1"]  = 50,  -- +50 предметов
    ["o_house_limit_2"]  = 100,
    ["o_house_limit_3"]  = 150,
    ["o_house_limit_4"]  = 200,
    ["o_house_limit_5"]  = 250,
	["o_house_limit_1"]  = 300,
    ["o_house_limit_2"]  = 350,
    ["o_house_limit_3"]  = 400,
    ["o_house_limit_4"]  = 450,
    ["o_house_limit_5"]  = 500,
}

local Methods = {}
local showAdminMain, showHouseCreate, showAdminHouseSelect, showCellEditMain, showHouseEditMain, showHouseEditPricePrompt, showHouseEditOwnerPrompt, showHouseInfo, showUserMain, showAllHousesList, showPlayerSettingsMain, showPlayerSettingsOwnedList, showPlayerSettingsAddPrompt, showPlayerSettingsRemoveList, showPlayerSellOptions, onLockStatusChange
local itemDataGlobal = {} -- таблица предметов с правами
local libraryData_kanahousing = {} -- таблица книг и свитков
local housingData = {houses = {}, cells = {}, owners = {}}

-- Функция получения максимального бонуса от изученных заклинаний
local function getHouseLimitBonus(pid)
    local player = Players[pid]
    if not player or not player.data.spellbook then return 0 end
    local maxBonus = 0
    for spellId, bonus in pairs(houseLimitSpells) do
        if tableHelper.containsValue(player.data.spellbook, spellId) and bonus > maxBonus then
            maxBonus = bonus
        end
    end
    return maxBonus
end

local function doLog(text)
	if config.logging then
		tes3mp.LogMessage(1, "[kanaHousing] " .. text)
	end
end

local function Save()
	jsonInterface.save("custom/kanaHousing.json", housingData)
end

Methods.OnServerPostInit = function()
	if jsonInterface.load("custom/libraryData_kanahousing.json") ~= nil then
	    local data = jsonInterface.load("custom/libraryData_kanahousing.json")
        if data and data.library then
            libraryData_kanahousing = data.library
        end
	end
	if jsonInterface.load("custom/kanaHousing.json") ~= nil then
		housingData = jsonInterface.load("custom/kanaHousing.json")
	else
		Save()
	end
end

function adjustNameEndings(name)
    local vowels = "аеёиуыэюя"
    local consonants = "бвгджзклмнпрстфхцчшщ"
    -- Функция для проверки, является ли буква гласной
    local function isVowel(letter)
        return vowels:find(letter) ~= nil
    end
    -- Функция для проверки, являются ли последние две буквы гласными
    local function areLastTwoVowels(word)
        local penultimateChar = word:sub(-2, -2) -- Предпоследний символ
        local lastChar = word:sub(-1) -- Последний символ
        return isVowel(penultimateChar) and isVowel(lastChar)
    end
    local words = {}
    for word in name:gmatch("%S+") do -- Разбиваем имя на слова
        local lastChar = word:sub(-1) -- Получаем последнюю букву

        if not areLastTwoVowels(word) then
            if isVowel(lastChar) then
                -- Если последняя буква гласная, меняем на "е"
                word = word:sub(1, -2) .. "е"
            elseif consonants:find(lastChar) ~= nil then
                -- Если последняя буква согласная, добавляем "у"
                word = word .. "у"
            end
        end 
        table.insert(words, word)
    end
    return table.concat(words, " ") -- Соединяем слова обратно в строку
end

-- Белый список для сохранения ячеек
local function addToWhitelist(houseName, cell)
    local path = "custom/kanaHousingWhitelist.json"
	local whitelistData = jsonInterface.load(path) or {}	
	whitelistData[houseName] = { cell = cell }	
	jsonInterface.save(path, whitelistData)	
end

local function getName(pid)
	return string.lower(Players[pid].accountName)
end

-- Возвращает количество золота в инвентаре игрока.
-- playerName — имя игрока (заглавные буквы не имеют значения).
local function getPlayerGold(playerName)
	local player = logicHandler.GetPlayerByName(playerName)
	if player then
		local goldLoc = inventoryHelper.getItemIndex(player.data.inventory, "gold_001", -1)
		
		if goldLoc then
			return player.data.inventory[goldLoc].count
		else
			return 0
		end
	else
		-- Не удалось найти игрока
		return false
	end
end

-- playerName — имя игрока, которому нужно добавить золото (заглавные буквы не имеют значения).
-- amount — это количество золота, которое нужно добавить (может быть отрицательным, если вы хотите вычесть золото).
local function addGold(playerName, amount)
	local player = logicHandler.GetPlayerByName(playerName) -- Поиск игрока, перед тем как продолжить.
	if player then
		-- Просмотр инвентаря, для поиска золота, если оно у них есть.
		local goldLoc = inventoryHelper.getItemIndex(player.data.inventory, "gold_001", -1)
		
		-- Если у них есть золото в инвентаре, редактируем данные, в противном случае введим новые данные.
		if goldLoc then
			player.data.inventory[goldLoc].count = player.data.inventory[goldLoc].count + amount
			
			-- Если общая сумма игрока теперь равна 0 или меньше, удаляем запись из инвентаря игрока.
			if player.data.inventory[goldLoc].count < 1 then
				player.data.inventory[goldLoc] = nil
			end
		else
			-- Создавайте новую запись для золота только в том случае, если сумма больше 0, иначе будет отрицательное значение.
			if amount > 0 then
				table.insert(player.data.inventory, {refId = "gold_001", count = amount, charge = -1})
			end
		end
		
		-- Способ сохранения персонажа зависит от того, находится ли игрок в сети или нет.
		if player:IsLoggedIn() then
			-- Если игрок вошел в систему, нам необходимо обновить его инвентарь, чтобы отразить изменения.
			player:Save()
			player:LoadInventory()
			player:LoadEquipment()
		else
			-- Если игрок не вошел в игру, то временно установливаем переменную входа в систему игрока в значение true,
			-- иначе функция Save не сохранит данные игрока.
			player.loggedIn = true
			player:Save()
			player.loggedIn = false
		end
		
		return true
	else
		-- Не удалось найти существующего игрока с таким именем.
		return false
	end
end

local function warpPlayer(pid, cell, pos, rot)
	tes3mp.SetCell(pid, cell)
	tes3mp.SendCell(pid)
	tes3mp.SetPos(pid, pos.x, pos.y, pos.z)
	tes3mp.SendPos(pid)
end

local function createNewHouse(houseName)
	housingData.houses[houseName] = {
		name = houseName, -- Название дома.
		price = config.defaultPrice, -- Цена.
		cells = {}, -- Имена ячеек, связанных с домом в качестве ключей.
		doors = {}, -- Информация обо всех дверях, связанных с домом, поэтому сценарий может гарантировать, что они всегда будут незаперты. Для добавления записей требуется ручное редактирование .json.
		inside = {},
		outside = {}
	}
	Save()
end

local function createNewOwner(oname)
	local oname = string.lower(oname)
	housingData.owners[oname] = {
		houses = {},
	}
	Save()
end

local function createNewCell(cellDescription)
	housingData.cells[cellDescription] = {
		name = cellDescription, -- Имя ячейки для создания дома.
		house = nil, -- Название дома, которому присвоена ячейка.
		ownedContainers = false, -- Если ячейка содержит какие-либо принадлежащие контейнеры.
		requiredAccess = false, -- Если к ячейке необходимо получить доступ/пройти через нее для квеста.
		requiresResets = false, -- Если в ячейке есть предметы/люди и т.п., необходимые для квеста.
		resetInfo = {}, -- Содержит подробную информацию о том, что именно следует сбросить, если значение requireResets истинно. Требуется ручное редактирование файла .json для добавления записей и сценарий сброса ячейки, который для начала поддерживает более точный сброс. Если это пусто, всю ячейку следует просто сбросить.
	}
	Save()
end

local function deleteHouse(houseName)
	housingData.houses[houseName] = nil
	for cellName, v in pairs(housingData.cells) do
		if housingData.cells[cellName].house == houseName then
			housingData.cells[cellName].house = nil
		end
	end
	Save()
end

local function setHousePrice(houseName, price)
	if housingData.houses[houseName] then
	    -- Если цена по какой-то причине не является допустимым числом, используйте цену по умолчанию.
		housingData.houses[houseName].price = tonumber(price) or config.defaultPrice
		Save()
	end
end

local function getHouseOwnerName(houseName)
	for pname, v in pairs(housingData.owners) do
		if housingData.owners[pname].houses[houseName] ~= nil then
			return pname
		end
	end
	return false
end

-- Возвращаем название дома, в котором игрок находятся, или false.
-- Если они находятся в доме, также возвращает данные ячейки, в которой они находятся.
local function getIsInHouse(pid)
	local currentCell = tes3mp.GetCell(pid)
	if housingData.cells[currentCell] and housingData.cells[currentCell].house ~= nil then
		return housingData.cells[currentCell].house, housingData.cells[currentCell]
	else
		return false
	end
end

local function assignCellToHouse(cell, houseName)
	if housingData.houses[houseName] then
		housingData.houses[houseName].cells[cell] = true
		housingData.cells[cell].house = houseName
		doLog("Ячейка " .. cell .. " навначена в качестве дома " .. houseName)
		Save()
	end
end

local function removeCellFromHouse(cell, houseName)
	if housingData.houses[houseName] then
		housingData.houses[houseName].cells[cell] = nil
		housingData.cells[cell].house = nil
		Save()
	end
end

-- FurnReturn = «return» — удалить мебель и снова добавить ее в инвентарь мебели. «sell» удалить и добавить игроку стоимость
-- при перепродаже. "remove" - удалить их все.
local function removeHouseOwner(houseName, refund, furnReturn)
	local oname = getHouseOwnerName(houseName)
	local hdata = housingData.houses[houseName]
	if not oname or not hdata then
		return false
	end
	if refund then
		addGold(oname, math.floor(hdata.price * (config.sellHouse / 100)))
	end
	if kanaFurniture ~= nil then
		for cellName, v in pairs(hdata.cells) do
			kanaFurniture.RemoveAllPermissions(cellName) -- Удалием разрешения на размещение мебели для владельца и совладельцев.
			-- Теперь, независимо от настроек, мебель совладельцев всегда возвращается к ним.
			for coName, v in pairs(housingData.owners[oname].houses[houseName].coowners) do
				kanaFurniture.RemoveAllPlayerFurnitureInCell(coName, cellName, true)
			end
		end
		if furnReturn == "return" then
			for cellName, v in pairs(hdata.cells) do
				kanaFurniture.RemoveAllPlayerFurnitureInCell(oname, cellName, true)
			end
		elseif furnReturn == "sell" then
			local placedNum = 0
			local placedSellback = 0
			for cellName, v in pairs(hdata.cells) do
				local placed = kanaFurniture.GetPlacedInCell(cellName)
				if placed then
					for refIndex, v2 in pairs(placed) do
						if v2.owner == oname then
							placedNum = placedNum + 1
							placedSellback = placedSellback + kanaFurniture.GetSellBackPrice(kanaFurniture.GetFurnitureDataByRefId(v2.refId).price)
						end
					end
				end
				kanaFurniture.RemoveAllPlayerFurnitureInCell(oname, cellName, false)
			end
			addGold(oname, placedSellback)			
		end
	end
	housingData.owners[oname].houses[houseName] = nil
	Save()
	doLog(oname .. " был удален как владелец дома " .. houseName)
end

local function addHouseOwner(oname, houseName)
	local oname = string.lower(oname)
	local hdata = housingData.houses[houseName]
	if not housingData.owners[oname] then
		createNewOwner(oname)
	end
	-- ЗАДАЧА: Сделать все остальные данные.
	housingData.owners[oname].houses[houseName] = {}
	housingData.owners[oname].houses[houseName].coowners = {}
	housingData.owners[oname].houses[houseName].isLocked = false
	-- ЗАДАЧА: передача остатков мебели новому владельцу.
	if kanaFurniture ~= nil then
		-- Разрешаем игроку размещать мебель во всех домах.
		for cellName, v in pairs(hdata.cells) do
			kanaFurniture.AddPermission(oname, cellName)
		end
	end
	Save()
	doLog(oname .. " был назначен владельцем дома " .. houseName)
end

local function addCoOwner(houseName, pname)
	local pname = string.lower(pname)
	local oname = getHouseOwnerName(houseName)
	local hdata = housingData.houses[houseName]
	if pname ~= oname then
		housingData.owners[oname].houses[houseName].coowners[pname] = true
		if kanaFurniture ~= nil then
			-- Разрешаем игроку размещать мебель во всех ячейках дома.
			for cellName, v in pairs(hdata.cells) do
				kanaFurniture.AddPermission(pname, cellName)
			end
		end
	end
	Save()
end

local function removeCoOwner(houseName, pname)
	local pname = string.lower(pname)
	local oname = getHouseOwnerName(houseName)
	local hdata = housingData.houses[houseName]
	housingData.owners[oname].houses[houseName].coowners[pname] = nil
	if kanaFurniture ~= nil then
		-- Удаляем игроку разрешение расставлять мебель во всех домах и возвращаем всю мебель, которую он разместил.
		for cellName, v in pairs(hdata.cells) do
			kanaFurniture.RemovePermission(pname, cellName)
			kanaFurniture.RemoveAllPlayerFurnitureInCell(pname, cellName, true)
		end
	end
	Save()
	-- Взломайте, чтобы запустить повторную оценку, чтобы узнать, следует ли им по-прежнему пускать в дом, если они были в нем, когда их выселили.
	onLockStatusChange(houseName)
end

-- Метки графического интерфейса
local function getHouseInfoLong(houseName, toggleMeanings)
	local text = ""
	local hdata = housingData.houses[houseName]
	if not hdata then
		return false
	end

	text = text .. ".:[ " .. hdata.name .. " ]:.\n"

	if getHouseOwnerName(hdata.name) then
	    owner = getHouseOwnerName(hdata.name)
	    text = text .. "Владелец дома " .. owner .. ".\n"
	else
	    text = text .. "Стоимость дома " .. hdata.price .. " дрейков, он доступен для покупки.\n"	
	end
	
	return text
end

local function assignHouseInside(houseName, cell, x, y, z)
	local hdata = housingData.houses[houseName]
	if not hdata then
		return false
	end
	
	hdata.inside.cell = cell
	hdata.inside.pos = {x = x, y = y, z = z}
	
	Save()	
end

local function assignHouseOutside(houseName, cell, x, y, z)
	local hdata = housingData.houses[houseName]
	if not hdata then
		return false
	end
	
	hdata.outside.cell = cell
	hdata.outside.pos = {x = x, y = y, z = z}
	
	Save()	
end

local function isOwner(pname, houseName)
	local pname = string.lower(pname)
	--Assumes that the house is valid, etc.
	if getHouseOwnerName(houseName) == pname then
		return true
	else
		return false
	end
end

local function isCoOwner(pname, houseName)
	local pname = string.lower(pname)
	--Assumes that the house is valid, etc.
	local oname = getHouseOwnerName(houseName)
	for coOwner, v in pairs(housingData.owners[getHouseOwnerName(houseName)].houses[houseName].coowners) do
		if pname == string.lower(coOwner) then
			return true
		end
	end
	return false
end

local function getOwnedHouse(cellDescription)
    local cellData = housingData.cells[cellDescription]
    local houseName = cellData and cellData.house
    if not houseName then return end
    local owner = getHouseOwnerName(houseName)
    if owner then return houseName, cellData, owner end
end

local function getPlacedItemOwners(cellDescription)
    local owners = itemDataGlobal[cellDescription]
    if not owners then
        owners = jsonInterface.load("custom/kanaHousing/" .. cellDescription .. ".json") or {}
        itemDataGlobal[cellDescription] = owners
    end
    return owners
end

local function getPlacedItemOwner(object, oldOwner, houseOwner)
    if object then
        -- Old server drops have a drop marker but no saved account.
        return object.btwHousingOwner or oldOwner or (object.droppedByPlayer and houseOwner)
    end
    return oldOwner
end

function Methods.CheckDropPlacement(pid, cellDescription, cell)
    local houseName, _, houseOwner = getOwnedHouse(cellDescription)
    if not houseName then return true end
    local owners = getPlacedItemOwners(cellDescription)
    local limit = config.maxObjectHouse + getHouseLimitBonus(pid)
    local count = 0
    for uid, object in pairs(cell.data.objectData or {}) do
        if getPlacedItemOwner(object, owners[uid], houseOwner) then count = count + 1 end
    end
    if count >= limit then
        return false, "Достигнут лимит предметов в ячейке дома (" .. limit .. ")."
    end
    return true, getName(pid)
end

function Methods.GetNearestPlacedItem(pid, cellDescription)
    local houseName, _, houseOwner = getOwnedHouse(cellDescription)
    local cell = LoadedCells[cellDescription]
    if not houseName or not cell then return end
    local name = getName(pid)
    local owners = getPlacedItemOwners(cellDescription)
    local x, y, z = tes3mp.GetPosX(pid), tes3mp.GetPosY(pid), tes3mp.GetPosZ(pid)
    if not (x and y and z) then return end
    local best, distance = nil, 512 ^ 2
    for uid, object in pairs(cell.data.objectData or {}) do
        local pos = object.location
        if pos and pos.posX and pos.posY and pos.posZ
            and getPlacedItemOwner(object, owners[uid], houseOwner) == name then
            local d = (x - pos.posX)^2 + (y - pos.posY)^2 + (z - pos.posZ)^2
            if d <= distance and (not best or d < distance or uid < best) then
                best, distance = uid, d
            end
        end
    end
    return best
end

local function isSharedLibraryItem(refId)
    if type(refId) ~= "string" then return false end
    for _, allowedRefId in pairs(libraryData_kanahousing) do
        if refId:lower() == allowedRefId:lower() then return true end
    end
    return false
end

local function canTakeHouseItems(pid, houseName, houseOwner)
    local name = getName(pid)
    local settings = Players[pid].data.settings or {}
    local isAdmin = (settings.staffRank or 0) >= config.takeAdminRank
    return isAdmin or name == houseOwner or isCoOwner(name, houseName), isAdmin
end

local function isLocked(houseName)
	if getHouseOwnerName(houseName) then
		return housingData.owners[getHouseOwnerName(houseName)].houses[houseName].isLocked
	else
		return false
	end
end

--Used for determining if a player is allowed in a cell. Returns if they are allowed, as well as the reason why they are/aren't allowed.
local function isAllowedEnter(pid, cell)
	local pname = getName(pid)
	local cdata = housingData.cells[cell]
	
	if not cdata or cdata.house == nil then
		return true, "no data"
	end
	
	local hdata = housingData.houses[cdata.house]
	
	if not hdata then
		return true, "no data"
	end
	
	if isLocked(hdata.name) then
		if isOwner(pname, hdata.name) then
			return true, "owner"
		elseif isCoOwner(pname, hdata.name) then
			return true, "coowner"
		elseif Players[pid].data.settings.staffRank > 0 then --Moderators/Admins should always be allowed to enter
			return true, "admin"
		elseif cdata.requiredAccess then
			return true, "access"
		else
			return false, "locked"
		end
	elseif not getHouseOwnerName(hdata.name) then --There's no owner
		return true, "unowned"
	else
		return true, "unlocked"
	end
end

local function canWarp(pid)
	return config.allowWarp
end

-- Проверяет все записанные данные о дверях, чтобы найти записи о дверях в предоставленной ячейке.
-- Убеждается, что все двери в ячейке разблокированы, и если нет, разблокирует их.
local function unlockChecks(cell)
	local changes = false
	for houseName, hdata in pairs(housingData.houses) do
		for cellName, ddata in pairs(hdata.doors) do
			if cellName == cell then
				if LoadedCells[cell] == nil then
					logicHandler.LoadCell(cell)
				end
				for i, doorData in pairs(ddata) do
					local refIndex = doorData.refIndex
					local refId = doorData.refId
					if not LoadedCells[cell]:ContainsObject(refIndex) then
						LoadedCells[cell]:InitializeObjectData(refIndex, refId)
						changes = true
					end
					
					if not LoadedCells[cell].data.objectData[refIndex].lockLevel or LoadedCells[cell].data.objectData[refIndex].lockLevel ~= 0 then
						LoadedCells[cell].data.objectData[refIndex].lockLevel = 0
						tableHelper.insertValueIfMissing(LoadedCells[cell].data.packets.lock, refIndex)
						changes = true
					end
				end
				
			end
		end
	end
	if changes then
		LoadedCells[cell]:Save()
		for playerId, player in pairs(Players) do
			if player:IsLoggedIn() then
				LoadedCells[cell]:LoadObjectsLocked(playerId, LoadedCells[cell].data.objectData, LoadedCells[cell].data.packets.lock)
			end
		end
	end
end

-- Заявление наперед
onLockStatusChange = function(houseName)
	local hdata = housingData.houses[houseName]
	local destinationCell, destinationPos
	
	-- Для этого дома сохранены данные о выходе.
	if hdata.outside.cell then
		destinationCell = hdata.outside.cell
		destinationPos = hdata.outside.pos
	else
		-- Без каких-либо данных для выхода мы по умолчанию помещаем игроков обратно на точку возрождения.
		destinationCell = serverConfig.defaultSpawnCell
		destinationPos = {x = serverConfig.defaultSpawnPos[1], y = serverConfig.defaultSpawnPos[2], z = serverConfig.defaultSpawnPos[3]}
	end
	
	if isLocked(houseName) then
		for playerId, player in pairs(Players) do
			if player:IsLoggedIn() then
				local inHouse, cdata = getIsInHouse(playerId)
				
				if inHouse == houseName then
					local canEnter, reason = isAllowedEnter(playerId, cdata.name)
					if reason == "owner" or reason == "coowner" or reason == "admin" then
						-- Ничего не делать
					elseif reason == "access" then
					    tes3mp.MessageBox(playerId, -1, color.GreenYellow .. "Дом закрыт, но вы можете войти.")
					else
						-- Выгнать игроков
						warpPlayer(playerId, destinationCell, destinationPos)
						tes3mp.MessageBox(playerId, -1, color.Chocolate .. "Дом закрыт владельцем.")
					end
				end
			end
		end
	end
	
	if isLocked(houseName) then
		doLog(getHouseOwnerName(houseName) .. " закрыл дом " .. hdata.name)
	else
		doLog(getHouseOwnerName(houseName) .. " открыл дом " .. hdata.name)
	end
end

local adminSelectedHouse = {}
local adminHouseList = {}
local playerSelectedHouse = {}
local playerAllHouseList = {}
local playerOwnedHouseList = {}
local playerCoOwnerList = {}

-- PLAYER SELL OPTIONS
showPlayerSellOptions = function(pid)
	local message = ""
	local buttons = ""

	local hdata = housingData.houses[playerSelectedHouse[getName(pid)]]
	if kanaFurniture ~= nil then
		local placedNum = 0
		local placedSellback = 0

		for cellName, v in pairs(hdata.cells) do
			local placed = kanaFurniture.GetPlacedInCell(cellName)
			if placed then
				for refIndex, v2 in pairs(placed) do
					if v2.owner == getName(pid) then
						placedNum = placedNum + 1
						placedSellback = placedSellback + kanaFurniture.GetSellBackPrice(kanaFurniture.GetFurnitureDataByRefId(v2.refId).price)
					end
				end
			end
		end

		message = message .. hdata.name .. " стоит " .. hdata.price .. " дрейков. " .. placedNum .. "предметы мебели, которые вы разместили внутри, имеют возвратную стоимость в размере " .. placedSellback .. " дрейков. Внимание: купленная утварь вернется в меню мебели."
		buttons = "Продать дом + Аксессуары;Продать дом + собрать мебель;Отмена"
	else
		message = message .. ".:[ " .. hdata.name .. " ]:.\nСобственность стоит " .. hdata.price .. " дрейков.\n При продаже дома вам вернется " .. config.sellHouse .. "% стоимости дома, это " .. math.floor(hdata.price * (config.sellHouse / 100)) .. " дрейков."

		buttons = "Продать дом;Отмена"
	end
	
	tes3mp.CustomMessageBox(pid, config.PlayerSellConfirmGUI, message, buttons)
end

local function cellWipe(pid)
    local hdata = housingData.houses[playerSelectedHouse[getName(pid)]]
	local cells = housingData.houses[hdata.name].cells
	local home
	for cellName, _ in pairs(cells) do
		home = cellName
		break
	end
    jsonInterface.save("custom/kanaHousing/" .. home .. ".json", {})
end

local function onPlayerSellHouseAndFurniture(pid)
	cellWipe(pid)
	removeHouseOwner(playerSelectedHouse[getName(pid)], true, "sell")
end

local function onPlayerSellHouseAndCollect(pid)
	cellWipe(pid)
	removeHouseOwner(playerSelectedHouse[getName(pid)], true, "return")
end

local function onPlayerSellHouse(pid)
	cellWipe(pid)
	removeHouseOwner(playerSelectedHouse[getName(pid)], true)
end

-- PLAYER SETTINGS REMOVE CO-OWNER
showPlayerSettingsRemoveList = function(pid)
	local message = "Кого убрать из совладельцев:" -- "Заметьте: Вся мебель установленнная им вернется." - Вырезано
	--Generate a list of options
	local options = {}	
	local list = "* закрыть *\n"
	local coOwners = housingData.owners[getName(pid)].houses[playerSelectedHouse[getName(pid)]].coowners
	
	for coname, v in pairs(coOwners) do
		table.insert(options, coname)
	end
	for i=1, #options do
		list = list .. options[i]
		if not (i == #options) then
			list = list .. "\n"
		end
	end
	
	playerCoOwnerList[getName(pid)] = options
	return tes3mp.ListBox(pid, config.PlayerRemoveCoOwnerGUI, message, list)
end

local function onCoOwnerRemoveSelect(pid, index)
	removeCoOwner(playerSelectedHouse[getName(pid)], playerCoOwnerList[getName(pid)][index])
	return showPlayerSettingsMain(pid)
end

-- PLAYER SETTINGS ADD CO-OWNER
showPlayerSettingsAddPrompt = function(pid)
	local message = "Type the name of the character to add as co-owner"
	
	return tes3mp.InputDialog(pid, config.PlayerAddCoOwnerGUI, message, "")
end

-- PLAYER SETTINGS OWNED LIST
showPlayerSettingsOwnedList = function(pid)
	local message = "Выберите дом из списка:"
	local options = {}	
	local list = "* закрыть *\n"
	
	for houseName, v in pairs(housingData.houses) do
		if getHouseOwnerName(houseName) == getName(pid) then
			table.insert(options, houseName)
		end
	end
	for i=1, #options do
		list = list .. options[i]
		if not (i == #options) then
			list = list .. "\n"
		end
	end
	
	playerOwnedHouseList[getName(pid)] = options
	return tes3mp.ListBox(pid, config.PlayerOwnedHouseSelect, message, list)
end

local function onPlayerOwnedHouseSelect(pid, index)
	playerSelectedHouse[getName(pid)] = playerOwnedHouseList[getName(pid)][index]
	return
end

-- Главные настройки игрока
showPlayerSettingsMain = function(pid)
	local message = ""
	if playerSelectedHouse[getName(pid)] and getHouseOwnerName(playerSelectedHouse[getName(pid)]) ~= getName(pid) then
		playerSelectedHouse[getName(pid)] = nil
	end
	
	message = message .. "Выбранный дом: " .. (playerSelectedHouse[getName(pid)] or "None") .. ".\n"
	
	if playerSelectedHouse[getName(pid)] then
		local hdata = housingData.houses[playerSelectedHouse[getName(pid)]]
		
		message = message .. "В настоящее время дом "
		if isLocked(hdata.name) then
			message = message .. color.Red .. "Закрыт.\n"
		else
			message = message .. color.Green .. "Открыт.\n"
		end
	end
	
	message = message .. "\n"
	message = message .. color.Yellow .. "Для дальнейших действий вам необходимо" .. color.Green .. " выбрать дом" .. color.Yellow .. ". После этого вы можете " .. color.Green .. "добавить совладельца" .. color.Yellow .. ", учтите, он(а) сможет брать ваши вещи. Нажав на " .. color.Green ..  "Замок" .. color.Yellow .. " вы можете закрыть свой дом, тогда авантюристы не смогут его посещать. В качестве приятного бонуса вам доступен " .. color.Green .. "телепорт" .. color.Yellow .. " в ваш дом из любой точки мира.\n"

	return tes3mp.CustomMessageBox(pid, config.PlayerSettingGUI, message, "Выбрать дом;Добавить совладельца;Убрать совладельца;Замок;Телепорт;Продать дом;Закрыть")
end

local function onPlayerSettingsOwned(pid)
	showPlayerSettingsOwnedList(pid)
end

local function onPlayerSettingsAdd(pid)
	if playerSelectedHouse[getName(pid)] then
		showPlayerSettingsAddPrompt(pid)
	else
		return tes3mp.MessageBox(pid, -1, "Вы не выбрали дом.")
	end
end

local function onPlayerSelectRemove(pid)
	if playerSelectedHouse[getName(pid)] then
		showPlayerSettingsRemoveList(pid)
	else
		return tes3mp.MessageBox(pid, -1, "Вы не выбрали дом.")
	end
end

local function onPlayerSelectLock(pid)
	if playerSelectedHouse[getName(pid)] then
		housingData.owners[getName(pid)].houses[playerSelectedHouse[getName(pid)]].isLocked = (not housingData.owners[getName(pid)].houses[playerSelectedHouse[getName(pid)]].isLocked)
		Save()
		onLockStatusChange(playerSelectedHouse[getName(pid)])
	else
		return tes3mp.MessageBox(pid, -1, "Вы не выбрали дом.")
	end
	return showPlayerSettingsMain(pid)
end

local function onPlayerSelectWarp(pid)
	if not canWarp(pid) then
		local message
		if config.allowWarp == false then
			message = "На этом сервере отключена функция эта функция."
		else
			message = "В настоящее время вы не можете воспользоваться этой функцией."
		end
		return false, tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. message, false)
	end
	
	if playerSelectedHouse[getName(pid)] then
		local destinationCell
		local destinationPos
		
		local hdata = housingData.houses[playerSelectedHouse[getName(pid)]]
		-- Если нет определенного входа, нам придется немного повозиться.
		if not hdata.inside.cell then
			for cellName, v in pairs(hdata.cells) do
			    -- Назначаем первую попавшуюся ячейку целевой. Это означает, что иногда может меняться место их размещения.
				destinationCell = cellName
				break
			end
			-- Не имея ничего, с чем можно было бы работать, нам просто придется использовать позицию по умолчанию и надеяться на лучшее.
			destinationPos = {x = 0, y = 0, z = 0}
		else
			destinationCell = hdata.inside.cell
			destinationPos = hdata.inside.pos
		end
		
		warpPlayer(pid, destinationCell, destinationPos)
	else
		return tes3mp.MessageBox(pid, -1, "Вы не выбрали дом.")
	end
end

local function onPlayerSelectSell(pid)
	--TODO
	if playerSelectedHouse[getName(pid)] then
		showPlayerSellOptions(pid)
	else
		return tes3mp.MessageBox(pid, -1, "Вы не выбрали дом.")
	end
end

-- Список всех домов для игрока
showAllHousesList = function(pid)
	local playerName = getName(pid)
    local ownedHouseCount = 0
    for houseName, v in pairs(housingData.houses) do
        if getHouseOwnerName(houseName) == playerName then
            ownedHouseCount = ownedHouseCount + 1
        end
    end
    local message = "Выберите интересующий Вас дом:\n(Количетсво домов, доступных для покупки на игрока: " .. config.countHouse .. ")\nУ вас домов: " .. ownedHouseCount
    -- Генерируем список вариантов
    local options = {}	
    local list = "* закрыть *\n"
   
    for houseName, v in pairs(housingData.houses) do
        local ownerName = getHouseOwnerName(houseName)
        if ownerName then
            table.insert(options, houseName .. " (" .. ownerName .. ")")
        else
            table.insert(options, houseName .. " (В продаже)")
        end
    end
    for i=1, #options do
        list = list .. options[i]
        if not (i == #options) then
            list = list .. "\n"
        end
    end
    playerAllHouseList[getName(pid)] = options
    return tes3mp.ListBox(pid, config.PlayerAllHouseSelectGUI, message, list)
end


local function onPlayerAllHouseSelect(pid, index)
    if tonumber(index) == 0 or tonumber(index) == 18446744073709551615 then
        return
    end
    local selectedOption = playerAllHouseList[getName(pid)][index]
    local houseName = string.match(selectedOption, "^(.-) %(") or selectedOption
    if getHouseOwnerName(houseName) == getName(pid) then
        playerSelectedHouse[getName(pid)] = houseName
        return showPlayerSettingsMain(pid)
    else
        if getHouseOwnerName(houseName) then
            tes3mp.MessageBox(pid, -1, "Этот дом уже куплен.")
            return showAllHousesList(pid)
        end
        playerSelectedHouse[getName(pid)] = houseName
        return showHouseInfo(pid)
    end
end

-- PLAYER HOUSE CONTROL MAIN
showUserMain = function(pid)
    local message = "Это меню дома. Используйте 'Список домов' чтобы увидеть доступные дома, а так же информацию о стоимости. Используйте 'Быстрый телепорт' чтобы мгновенно попасть в свой дом. Используйте 'Изменить настройки дома' чтобы поменять на свое усмотрение."
    tes3mp.CustomMessageBox(pid, config.PlayerMainGUI, message, "Список домов;Быстрый телепорт;Изменить настройки дома;Назад;Закрыть")
end

local function onPlayerMainList(pid)
	showAllHousesList(pid)
end

local function onPlayerMainEdit(pid)
	showPlayerSettingsMain(pid)
end

local function onPlayerQuickWarp(pid)
    if not canWarp(pid) then
        local message
        if config.allowWarp == false then
            message = "На этом сервере отключена эта функция."
        else
            message = "В настоящее время вы не можете воспользоваться этой функцией."
        end
        return tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. message, false)
    end

    local playerName = getName(pid)
    local ownedHouses = {}
    for houseName, _ in pairs(housingData.houses) do
        if getHouseOwnerName(houseName) == playerName then
            table.insert(ownedHouses, houseName)
        end
    end

    if #ownedHouses == 1 then
        -- один дом – телепорт сразу
        local hdata = housingData.houses[ownedHouses[1]]
        local destinationCell, destinationPos
        if hdata.inside.cell then
            destinationCell = hdata.inside.cell
            destinationPos = hdata.inside.pos
        else
            for cellName, _ in pairs(hdata.cells) do
                destinationCell = cellName
                break
            end
            destinationPos = {x = 0, y = 0, z = 0}
        end
        warpPlayer(pid, destinationCell, destinationPos)
    elseif #ownedHouses > 1 then
        -- несколько домов: показать список своих домов для выбора
        Players[pid].quickWarpMode = true
        return showPlayerSettingsOwnedList(pid)
    else
        -- нет дома: открыть общий список для просмотра
        return showAllHousesList(pid)
    end
    return true
end
-- Информация о домах для игрока
showHouseInfo = function(pid)
	local message = ""
	local hdata
	if not playerSelectedHouse[getName(pid)] or not housingData.houses[playerSelectedHouse[getName(pid)]] then
		local pcell = tes3mp.GetCell(pid)
		if housingData.cells[pcell] and housingData.cells[pcell].house and housingData.houses[housingData.cells[pcell].house] then
			hdata = housingData.houses[housingData.cells[pcell].house]
			playerSelectedHouse[getName(pid)] = hdata.name
		end
	else
		hdata = housingData.houses[playerSelectedHouse[getName(pid)]]
	end
	
	if hdata then
		message = message .. getHouseInfoLong(hdata.name, true)
	else
		message = message .. "Дом не выбран."
		playerSelectedHouse[getName(pid)] = nil
	end

	return tes3mp.CustomMessageBox(pid, config.HouseInfoGUI, message, "Купить;Закрыть")
end

local function onHouseInfoBuy(pid)
    local hdata = housingData.houses[playerSelectedHouse[getName(pid)]]
    if hdata then
        -- Подсчитываем, сколько домов уже принадлежит игроку
        local playerName = getName(pid)
        local ownedHouseCount = 0
        for houseName, v in pairs(housingData.houses) do
            if getHouseOwnerName(houseName) == playerName then
                ownedHouseCount = ownedHouseCount + 1
            end
        end

        -- Проверяем, не достиг ли игрок лимита в два дома
        if ownedHouseCount >= config.countHouse then
            return tes3mp.MessageBox(pid, -1, "Домов доступно на одного игрока: " .. config.countHouse)
        end

        -- Продолжаем покупку, если игрок может купить дом
        if getHouseOwnerName(hdata.name) and getHouseOwnerName(hdata.name) == playerName then
            return tes3mp.MessageBox(pid, -1, "Этот дом уже ваш!")
        else
            if getPlayerGold(getName(pid)) < hdata.price then
                return tes3mp.MessageBox(pid, -1, "Не хватает денег")
            end
            -- Покупка дома
            addGold(getName(pid), -hdata.price)
            addHouseOwner(getName(pid), hdata.name)
            
            return tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Поздравляем, теперь вы счастливый обладатель дома " .. hdata.name .. "!\n")
        end
    else
        return tes3mp.MessageBox(pid, -1, "Не удалось найти выбранный дом.")
    end
end


-- ADMIN EDIT HOUSE OWNER
showHouseEditOwnerPrompt = function(pid)
	local message = "Enter 'none' to remove current owner"
	
	return tes3mp.InputDialog(pid, config.HouseEditOwnerGUI, message, "")
end

local function onHouseEditOwnerPrompt(pid, data)
	if data == nil or data == "" or string.lower(data) == "none" then
		--Do nothing
		removeHouseOwner(adminSelectedHouse[getName(pid)], true, "return")
	else
		if string.lower(data) == getHouseOwnerName(adminSelectedHouse[getName(pid)]) then
			--Player already owns this house... do nothing
		else
			removeHouseOwner(adminSelectedHouse[getName(pid)], true, "return")
			addHouseOwner(data, adminSelectedHouse[getName(pid)])
		end
	end
	return showHouseEditMain(pid)
end

-- ADMIN EDIT HOUSE PRICE
showHouseEditPricePrompt = function(pid)
	local message = "Enter new price"
	
	return tes3mp.InputDialog(pid, config.HouseEditPriceGUI, message, "")
end

local function onHouseEditPricePrompt(pid, data)
	local price
	if data == nil or data == "" or not tonumber(data) or tonumber(data) < 0 then
		price = config.defaultPrice
	else
		price = data
	end
	
	if housingData.houses[adminSelectedHouse[getName(pid)]] then
		setHousePrice(adminSelectedHouse[getName(pid)], price)
		return showHouseEditMain(pid)
	else
		tes3mp.MessageBox(pid,-1, "Your selected house doesn't seem to exist anymore!")
	end
end

-- ADMIN EDIT HOUSE MAIN
showHouseEditMain = function(pid)
	local message = getHouseInfoLong(adminSelectedHouse[getName(pid)], false)
	message = message .. "\n\n"
	
	message = message .. "'Установить место входа' В эту точку все телепортируются. 'Установить выход' место выхода игрока (или место куды вылетит игрок, если изгнан). Обе установки должны быть сделаны."
	
	message = message .. "\n\n"
	
	local hdata = housingData.houses[adminSelectedHouse[getName(pid)]]
	message = message .. "Назначенный вход: "
	if not hdata.inside.cell then
		message = message .. "None\n"
	else
		message = message .. "Cell - " .. hdata.inside.cell .. " | Pos - " .. math.floor(hdata.inside.pos.x + 0.5) .. ", " .. math.floor(hdata.inside.pos.y + 0.5) .. ", " .. math.floor(hdata.inside.pos.z + 0.5) .."\n"
	end
	message = message .. "Назначенный выход: "
	if not hdata.outside.cell then
		message = message .. "None\n"
	else
		message = message .. "Cell - " .. hdata.outside.cell .. " | Pos - " .. math.floor(hdata.outside.pos.x + 0.5) .. ", " .. math.floor(hdata.outside.pos.y + 0.5) .. ", " .. math.floor(hdata.outside.pos.z + 0.5) .."\n"
	end
	
	return tes3mp.CustomMessageBox(pid, config.HouseEditGUI, message, "Установить цену;Уст. Владельца;Установить дверь;Убрать дверь;Тут вход;Тут выходt;Удалить дом;закрыть")
end

local function onHouseEditPrice(pid)
	return showHouseEditPricePrompt(pid)
end

local function onHouseEditOwner(pid)
	return showHouseEditOwnerPrompt(pid)
end

local function onHouseEditDoor(pid)
	-- ЗАДАЧА
	return tes3mp.MessageBox(pid, -1, "Еще не реализовано. Для назначения двери требуется ручное редактирование файлов данных.")
end

local function onHouseEditRemoveDoor(pid)
	-- ЗАДАЧА
	return tes3mp.MessageBox(pid, -1, "Еще не реализовано. Для отмены назначения двери требуется ручное редактирование файлов данных.")
end

local function onHouseEditInside(pid)
	return assignHouseInside(adminSelectedHouse[getName(pid)], tes3mp.GetCell(pid), tes3mp.GetPosX(pid), tes3mp.GetPosY(pid), tes3mp.GetPosZ(pid)), showHouseEditMain(pid)
end

local function onHouseEditOutside(pid)
	return assignHouseOutside(adminSelectedHouse[getName(pid)], tes3mp.GetCell(pid), tes3mp.GetPosX(pid), tes3mp.GetPosY(pid), tes3mp.GetPosZ(pid)), showHouseEditMain(pid)
end

-- ADMIN EDIT CELL MAIN
showCellEditMain = function(pid)
	local cell = tes3mp.GetCell(pid)
	local message = ""
	--Generate Cell's entry if none exists
	if not housingData.cells[cell] then
		createNewCell(cell)
	end
	
	local cdata = housingData.cells[cell]
	
	--Cell name, Associated House, Owned Containers Status, Required Access Status. Description on buttons
	message = message .. "Имя " .. cdata.name .. "\n"
	message = message .. "Связанный дом: " .. (cdata.house or "none")  .. "\n"
	message = message .. "Контейнер владельца: " .. tostring(cdata.ownedContainers) .. "\n"
	message = message .. "Требуется доступ: " .. tostring(cdata.requiredAccess) .. "\n"
	message = message .. "Сброс настроек: " .. tostring(cdata.requiresResets) .. "\n"
	
	return tes3mp.CustomMessageBox(pid, config.CellEditGUI, message, "Прикрепить к дому;Убрать из дома;Сброс контейнеров;Сброс доступа;сброс настроек;закрыть")
end

local function onCellEditAssign(pid)
	local cell = tes3mp.GetCell(pid)
	local pname = getName(pid)
	
	if adminSelectedHouse[pname] and housingData.houses[adminSelectedHouse[pname]] then
		assignCellToHouse(cell, adminSelectedHouse[pname])
		return true, showCellEditMain(pid, adminSelectedHouse[pname])
	else
		if not adminSelectedHouse[pname] then
			tes3mp.MessageBox(pid,-1, "You need to have a house selected to add a cell to it.")
		else
			tes3mp.MessageBox(pid,-1, "Your selected house doesn't seem to exist anymore!")
		end
	end
end

local function onCellEditRemove(pid)
	local cell = tes3mp.GetCell(pid)
	local pname = getName(pid)
	
	if adminSelectedHouse[pname] and housingData.houses[adminSelectedHouse[pname]] then
		removeCellFromHouse(cell, adminSelectedHouse[pname])
		return true, showCellEditMain(pid)
	else
		if not adminSelectedHouse[pname] then
			tes3mp.MessageBox(pid,-1, "You need to have a house selected to remove a cell from it.")
		else
			tes3mp.MessageBox(pid,-1, "Your selected house doesn't seem to exist anymore!")
		end
	end
end

local function onCellEditContainers(pid)
	local cell = tes3mp.GetCell(pid)
	
	if housingData.cells[cell] then
		housingData.cells[cell].ownedContainers = (not housingData.cells[cell].ownedContainers)
		Save()
		return true, showCellEditMain(pid)
	else
		tes3mp.MessageBox(pid,-1, "Erm, couldn't find the cell. That should never happen.")
	end
end

local function onCellEditAccess(pid)
	local cell = tes3mp.GetCell(pid)
	
	if housingData.cells[cell] then
		housingData.cells[cell].requiredAccess = (not housingData.cells[cell].requiredAccess)
		Save()
		return true, showCellEditMain(pid)
	else
		tes3mp.MessageBox(pid,-1, "Erm, couldn't find the cell. That should never happen.")
	end
end

local function onCellEditResets(pid)
	local cell = tes3mp.GetCell(pid)
	
	if housingData.cells[cell] then
		housingData.cells[cell].requiresResets = (not housingData.cells[cell].requiresResets)
		Save()
		return true, showCellEditMain(pid)
	else
		tes3mp.MessageBox(pid,-1, "Erm, couldn't find the cell. That should never happen.")
	end
end

-- ADMIN SELECT HOUSE
showAdminHouseSelect = function(pid)
	local message = "Выберете дом из спискаt"
	
	--Generate a list of options
	local options = {}	
	local list = "* закрыть *\n"
	
	for houseName, v in pairs(housingData.houses) do
		table.insert(options, houseName)
	end
	for i=1, #options do
		list = list .. options[i]
		if not (i == #options) then
			list = list .. "\n"
		end
	end
	
	adminHouseList[getName(pid)] = options
	return tes3mp.ListBox(pid, config.AdminHouseSelectGUI, message, list)
end

local function onAdminHouseSelect(pid, index)
	adminSelectedHouse[getName(pid)] = adminHouseList[getName(pid)][index]
	return
end

-- АДМИН: Создание нового дома.
showHouseCreate = function(pid)
	return tes3mp.InputDialog(pid, config.AdminHouseCreateGUI, "Введите название нового дома:", "")
end

local function onHouseCreatePrompt(pid, data)
	-- ЗАДАЧА: Чеки?
	createNewHouse(data)
	adminSelectedHouse[getName(pid)] = data
end

-- АДМИН: Главная.
showAdminMain = function(pid)
	local message = ""
	if adminSelectedHouse[getName(pid)] then
		-- ЗАДАЧА: Проверить, действителен ли еще дом.
		message = message .. "Выбранный дом: " .. adminSelectedHouse[getName(pid)] .. "\n\n"
	end
	message = message .. "Нажми " .. color.Green .. "'Создать новый дом' " .. color.Default .. "- чтобы создать и выбрать дом, или " .. color.Green .. "'Выбрать дом' " .. color.Default .. "- чтобы выбрать один из существующих. " .. color.Green .. "'Изменить данные ячейки' " .. color.Default .. "- меняет данные конкретной ячейки, Если выбран дом, вы можете назначить ячейку. " .. color.Green .. "'Изменить данные дома' " .. color.Default .. "- меняет все сведения о доме."
	return tes3mp.CustomMessageBox(pid, config.AdminMainGUI, message, "Создать новый дом;Выбрать дом;Изменить данные;Изменить данные дома;закрыть")
end

local function onAdminMainCreate(pid)
	return showHouseCreate(pid)
end

local function onAdminMainSelect(pid)
	return showAdminHouseSelect(pid)
end

local function onAdminMainCellEdit(pid)
	return showCellEditMain(pid)
end

local function onAdminMainHouseEdit(pid)
	local pname = getName(pid)
	if not adminSelectedHouse[pname] or not housingData.houses[adminSelectedHouse[pname]] then
		-- У администратора не выбран дом, либо дом, который он выбрал, больше не существует.
		return tes3mp.MessageBox(pid,-1, "Пожалуйста, сначала выберите действительный дом.")
	else
		return showHouseEditMain(pid)
	end
end

-- Меню администратора.
Methods.OnGUIAction = function(pid, idGui, data)
	if idGui == config.AdminMainGUI then
		if tonumber(data) == 0 then
			print(tostring(pid))
			onAdminMainCreate(pid)
			return true
		elseif tonumber(data) == 1 then
			onAdminMainSelect(pid)
			return true
		elseif tonumber(data) == 2 then
			onAdminMainCellEdit(pid)
			return true
		elseif tonumber(data) == 3 then
			onAdminMainHouseEdit(pid)
			return true
		elseif tonumber(data) == 4 then
			return true
		end		
	elseif idGui == config.AdminHouseCreateGUI then -- Подсказка по названию дома.
		if data ~= nil and data ~= "" then
			onHouseCreatePrompt(pid, data)
		end
		return true, showAdminMain(pid)
	elseif idGui == config.AdminHouseSelectGUI then --Селектор дома администратора.
		if tonumber(data) == 0 or tonumber(data) == 18446744073709551615 then -- Закрыть/Ничего не выбрано.
			return true, showAdminMain(pid)
		else
			onAdminHouseSelect(pid, tonumber(data))
			return true, showAdminMain(pid)
		end
	elseif idGui == config.CellEditGUI then
		if tonumber(data) == 0 then
			onCellEditAssign(pid)
			return true
		elseif tonumber(data) == 1 then
			onCellEditRemove(pid)
			return true
		elseif tonumber(data) == 2 then
			onCellEditContainers(pid)
			return true
		elseif tonumber(data) == 3 then
			onCellEditAccess(pid)
			return true
		elseif tonumber(data) == 4 then
			onCellEditResets(pid)
			return true
		else
			return true, showAdminMain(pid)
		end
	elseif idGui == config.HouseEditGUI then
		if tonumber(data) == 0 then
			onHouseEditPrice(pid)
			return true
		elseif tonumber(data) == 1 then
			onHouseEditOwner(pid)
			return true
		elseif tonumber(data) == 2 then
			onHouseEditDoor(pid)
			return true
		elseif tonumber(data) == 3 then
			onHouseEditRemoveDoor(pid)
			return true
		elseif tonumber(data) == 4 then
			onHouseEditInside(pid)
			return true
		elseif tonumber(data) == 5 then
			onHouseEditOutside(pid)
			return true	
		elseif tonumber(data) == 6 then
		-- Удаляем окно подтверждения
			deleteHouse(adminSelectedHouse[getName(pid)])
	        adminSelectedHouse[getName(pid)] = nil
	        return true, showAdminMain(pid)
		else
			return true, showAdminMain(pid)
		end
	elseif idGui == config.HouseEditPriceGUI then
		onHouseEditPricePrompt(pid, data)
		return true
	elseif idGui == config.HouseEditOwnerGUI then
		onHouseEditOwnerPrompt(pid, data)
		return true
	elseif idGui == config.HouseInfoGUI then
		if tonumber(data) == 0 then
			onHouseInfoBuy(pid)
			return true
		else
			return true
		end
	elseif idGui == config.PlayerMainGUI then
		if tonumber(data) == 0 then
			onPlayerMainList(pid)
			return true
		elseif tonumber(data) == 1 then
            onPlayerQuickWarp(pid)
            return true
		elseif tonumber(data) == 2 then
			onPlayerMainEdit(pid)
			return true
		elseif tonumber(data) == 3 then
			local mainMenu = require("custom.playerMainMenu")
			mainMenu.Methods.showMainMenu(pid)
			return true
		end	
	elseif idGui == config.PlayerAllHouseSelectGUI then
		if tonumber(data) == 0 or tonumber(data) == 18446744073709551615 then
			return true, showUserMain(pid)
		else
			onPlayerAllHouseSelect(pid, tonumber(data))
			return true
		end
	elseif idGui == config.PlayerSettingGUI then
		if tonumber(data) == 0 then
			onPlayerSettingsOwned(pid)
			return true
		elseif tonumber(data) == 1 then
			onPlayerSettingsAdd(pid)
			return true
		elseif tonumber(data) == 2 then
			onPlayerSelectRemove(pid)
			return true
		elseif tonumber(data) == 3 then
			onPlayerSelectLock(pid)
			return true
		elseif tonumber(data) == 4 then
			onPlayerSelectWarp(pid)
			return true
		elseif tonumber(data) == 5 then
			onPlayerSelectSell(pid)
			return true
		else
			return true
		end	

	elseif idGui == config.PlayerOwnedHouseSelect then --Выбор дома, принадлежащего игроку.
		if tonumber(data) == 0 or tonumber(data) == 18446744073709551615 then -- Закрыть/Ничего не выбрано.
			return true, showPlayerSettingsMain(pid)
		else
			onPlayerOwnedHouseSelect(pid, tonumber(data))
			return true, showPlayerSettingsMain(pid)
		end
	elseif idGui == config.PlayerAddCoOwnerGUI then -- Совладелец игрока Добавить приглашение.
		if data ~= nil and data ~= "" then
            addCoOwner(playerSelectedHouse[getName(pid)], string.lower(data))
        end
        return true, showPlayerSettingsMain(pid)
	elseif idGui == config.PlayerRemoveCoOwnerGUI then -- Совладелец игрока Удалить Выбрать.
		if tonumber(data) == 0 or tonumber(data) == 18446744073709551615 then
			--Do nothing
			return true, showPlayerSettingsMain(pid)
		else
			onCoOwnerRemoveSelect(pid, tonumber(data))
			return true, showPlayerSettingsMain(pid)
		end
	elseif idGui == config.PlayerSellConfirmGUI then
		if tonumber(data) == 0 then -- Продать дом/Продать дом + мебель.
			if kanaFurniture ~= nil then
				onPlayerSellHouseAndFurniture(pid)
				return true
			else
				onPlayerSellHouse(pid)
				return true
			end
		elseif tonumber(data) == 1 then -- Отменить/Продать дом + Собрать мебель.
			if kanaFurniture ~= nil then
				onPlayerSellHouseAndCollect(pid)
				return true
			else
				return true, showPlayerSettingsMain(pid)
			end
		elseif tonumber(data) == 2 then -- [Невозможно]/Отмена.
			-- Этого можно достичь только в режиме kanaFurniture, поэтому проверять не нужно. Ничего не делаем.
			return true, showPlayerSettingsMain(pid)
		end
	end
end

Methods.OnUserCommand = function(pid)
	return showUserMain(pid)
end

Methods.OnInfoCommand = function(pid)
	return showHouseInfo(pid)
end

Methods.OnAdminCommand = function(pid)
	local rank = Players[pid].data.settings.staffRank
	if rank < config.requiredAdminRank then
		-- Недостаточно высокий ранг для использования меню администратора.
		return false
	end
	return showAdminMain(pid)	
end

local lastEnteredHouse = {}
Methods.OnPlayerCellChange = function(pid)
	if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
		local currentCell = tes3mp.GetCell(pid)
		-- Проверка запертых дверей.
		unlockChecks(currentCell)
		-- Если они входят в домашнюю ячейку.
		if housingData.cells[currentCell] and housingData.cells[currentCell].house ~= nil then
			local hdata = housingData.houses[housingData.cells[currentCell].house]
			local canEnter, enterReason = isAllowedEnter(pid, currentCell)
			-- Вход игрока в дом.
			if enterReason == "unowned" then -- Без владельца.
				if lastEnteredHouse[getName(pid)] ~= hdata.name then
					tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Вы вошли в дом " .. hdata.name .. ", доступный для покупки за " .. hdata.price .. " дрейков. Наберите " .. color.Yellow .. "/houseinfo" .. color.Warning .. " для просмотра информации.\n")
				end
				doLog(Players[pid].accountName .. " вошел в дом " .. hdata.name)
			elseif enterReason == "unlocked" then				
				if lastEnteredHouse[getName(pid)] ~= hdata.name then -- Дом открыт.
					if isOwner(getName(pid), hdata.name) or isCoOwner(getName(pid), hdata.name) then
                        tes3mp.SendMessage(pid, color.YellowGreen .. "Добро пожаловать домой, " .. Players[pid].accountName .. ".\n")						
					else
						tes3mp.SendMessage(pid, color.YellowGreen .. "Этот дом принадлежит игроку " .. getHouseOwnerName(hdata.name) .. ".\n")
					end
				end
				local logMessage = Players[pid].accountName .. " дом открыт " .. hdata.name
				if isOwner(getName(pid), hdata.name) then
					logMessage = logMessage .. " как владелец."
				elseif isCoOwner(getName(pid), hdata.name) then
					logMessage = logMessage .. " как совладелец."
				else
					logMessage = logMessage .. " как посетитель."
				end
				doLog(logMessage)
				-- Владелец/совладелец вошел.			
			elseif enterReason == "owner" or enterReason == "coowner" then
				if lastEnteredHouse[getName(pid)] ~= hdata.name then
					tes3mp.SendMessage(pid, color.YellowGreen .. "Добро пожаловать в дом, " .. Players[pid].accountName .. "\n.")
					if isLocked(hdata.name) then
					    tes3mp.MessageBox(pid, -1, color.Warning .. "Дом закрыт.")
					end
				end
				doLog(Players[pid].accountName .. " вошел в закрытый дом " .. hdata.name .. " как собственник/совладелец.")
			elseif enterReason == "admin" then -- Администратор вошел в запертый дом.
				tes3mp.SendMessage(pid, color.YellowGreen .. "Добро пожаловать в запертый дом, администратор.\n")
				doLog(Players[pid].accountName .. " вошел в закрытый дом " .. hdata.name .. " как администратор.")
			elseif enterReason == "access" then -- ХЗ кто вошел в дом.
				tes3mp.SendMessage(pid, color.YellowGreen .. "Вы вошли в закрытый дом " .. getHouseOwnerName(hdata.name) .. ", но вам разрешено войти. Уважайте " .. getHouseOwnerName(hdata.name) .. "чужую собственность, и выполняйте лишь нужное вам задание.")
				doLog(Players[pid].accountName .. " вошел в закрытый дом " .. hdata.name .. ".")
			elseif canEnter == false then
				tes3mp.MessageBox(pid, -1, color.Chocolate .. "Дом закрыт.")
				local destinationCell, destinationPos
				if hdata.outside.cell then -- Сохранения данные о выходе для этого дома.
					destinationCell = hdata.outside.cell
					destinationPos = hdata.outside.pos
				else
					-- Без каких-либо данных о выходе мы по умолчанию помещаем игроков обратно на точку возрождения.
					destinationCell = serverConfig.defaultSpawnCell
					destinationPos = {x = serverConfig.defaultSpawnPos[1], y = serverConfig.defaultSpawnPos[2], z = serverConfig.defaultSpawnPos[3]}
				end
				doLog(Players[pid].accountName .. " пытался войти в запертый дом " .. hdata.name .. ", но был выгнан, потому что у него нет разрешения там находиться.")
				warpPlayer(pid, destinationCell, destinationPos)
			end
			
			lastEnteredHouse[getName(pid)] = hdata.name
		else
			lastEnteredHouse[getName(pid)] = nil -- Не в жилом доме.
		end
	end	
end

Methods.OnObjectLock = function(pid, cellDescription)
	unlockChecks(cellDescription)
end

Methods.OnObjectDelete = function(eventStatus, pid, cellDescription, objects)
    if eventStatus and (eventStatus.validDefaultHandler == false or eventStatus.btwSecurityBlocked) then return end
    local houseName, _, houseOwner = getOwnedHouse(cellDescription)
    if not houseName then return end
    local cell = LoadedCells[cellDescription]
    local objectData = cell and cell.data.objectData or {}
    local owners = getPlacedItemOwners(cellDescription)
    if not canTakeHouseItems(pid, houseName, houseOwner) then
        local name = getName(pid)
        for uid in pairs(objects) do
            local object = objectData[uid]
            local owner = getPlacedItemOwner(object, owners[uid], houseOwner)
            if owner and owner ~= name and not (object and isSharedLibraryItem(object.refId)) then
                tes3mp.MessageBox(pid, -1, color.Red .. "Предмет принадлежит " .. adjustNameEndings(owner))
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end

    if Players[pid].libraryData_kanahousing then
        Players[pid].libraryData_kanahousing = nil
        local changed = false
        for _, object in pairs(objects) do
            if object.uniqueIndex and object.refId then
                object.refId = string.lower(object.refId)
                local objectData = cell and cell.data and cell.data.objectData[object.uniqueIndex]
                if objectData then
                    local item = {
                        refId = object.refId,
                        charge = -1,
                        enchantmentCharge = -1,
                        count = objectData.count or 1,
                        soul = ""
                    }
                    local newRefIndex = logicHandler.CreateObjectAtLocation(cellDescription, objectData.location, item, "place")
                    if newRefIndex then
                        local replacement = cell.data.objectData[newRefIndex]
                        if replacement then
                            replacement.btwHousingOwner = objectData.btwHousingOwner
                            replacement.droppedByPlayer = objectData.droppedByPlayer
                            if replacement.btwHousingOwner or replacement.droppedByPlayer then cell:Save() end
                        end
                        if owners[object.uniqueIndex] then
                            owners[newRefIndex] = owners[object.uniqueIndex]
                            changed = true
                        end
                    end
                    local indexItem = inventoryHelper.getItemIndex(Players[pid].data.inventory, object.refId)
                    if indexItem then
                        local inventoryItem = Players[pid].data.inventory[indexItem]
                        local invItem = {
                            refId = inventoryItem.refId,
                            charge = inventoryItem.charge,
                            enchantmentCharge = inventoryItem.enchantmentCharge,
                            count = objectData.count or 1,
                            soul = inventoryItem.soul
                        }
                        Players[pid]:LoadItemChanges({invItem}, enumerations.inventory.REMOVE)
                        Players[pid].data.inventory[indexItem].count = Players[pid].data.inventory[indexItem].count - invItem.count
                        if Players[pid].data.inventory[indexItem].count == 0 then
                            Players[pid].data.inventory[indexItem] = nil
                            tableHelper.cleanNils(Players[pid].data.inventory)
                        end
                    end
                end
            end
        end
        if changed then
            jsonInterface.save("custom/kanaHousing/" .. cellDescription .. ".json", owners)
        end
        local adjustedName = adjustNameEndings(getHouseOwnerName(houseName))
        tes3mp.MessageBox(pid, -1, color.Red .. "Книга принадлежит " .. adjustedName)
    end
end

local function removeDeletedItemOwners(eventStatus, _, cellDescription, objects)
    if eventStatus.validDefaultHandler == false then return end
    local owners = itemDataGlobal[cellDescription]
    local cell = LoadedCells[cellDescription]
    if not owners or not cell then return end
    local changed = false
    for uid in pairs(objects) do
        if owners[uid] and not cell.data.objectData[uid] then
            owners[uid] = nil
            changed = true
        end
    end
    if changed then
        jsonInterface.save("custom/kanaHousing/" .. cellDescription .. ".json", owners)
    end
end

Methods.OnObjectPlace = function(eventStatus, pid, cellDescription)
    if eventStatus and (eventStatus.validDefaultHandler == false or eventStatus.btwSecurityBlocked) then return end
    local houseName, _ = getIsInHouse(pid)
    if houseName and getHouseOwnerName(houseName) then
        local isHouseCell = false
        if housingData.houses[houseName] and housingData.houses[houseName].cells then
            for cellName, _ in pairs(housingData.houses[houseName].cells) do
                if cellName == cellDescription then
                    isHouseCell = true
                    break
                end
            end
        end
        if isHouseCell then
            if itemDataGlobal[cellDescription] == nil then
                itemDataGlobal[cellDescription] = jsonInterface.load("custom/kanaHousing/" .. cellDescription .. ".json") or {}
            end
            local playerName = getName(pid)
            local itemData = itemDataGlobal[cellDescription]
            for index = 0, tes3mp.GetObjectChangesSize() - 1 do
                local refIndex = tes3mp.GetObjectRefNumIndex(index) .. "-" .. tes3mp.GetObjectMpNum(index)
                itemData[refIndex] = playerName
            end
            jsonInterface.save("custom/kanaHousing/" .. cellDescription .. ".json", itemData)
            local count = 0
            for _ in pairs(itemDataGlobal[cellDescription]) do
                count = count + 1
            end
			local limitBonus = getHouseLimitBonus(pid)
			local currentLimit = config.maxObjectHouse + limitBonus
            if count >= currentLimit + 1 then
                local refIndex = tes3mp.GetObjectRefNumIndex(0) .. "-" .. tes3mp.GetObjectMpNum(0)
                local objectData = LoadedCells[cellDescription].data.objectData[refIndex]
                if objectData then
                    itemDataGlobal[cellDescription][refIndex] = nil
                    jsonInterface.save("custom/kanaHousing/" .. cellDescription .. ".json", itemDataGlobal[cellDescription])
                    local item = {
                        refId = objectData.refId,
                        charge = -1,
                        enchantmentCharge = -1,
                        count = LoadedCells[cellDescription].data.objectData[refIndex].count or 1,
                        soul = ""
                    }
                    table.insert(Players[pid].data.inventory, item)
                    Players[pid]:LoadItemChanges({item}, enumerations.inventory.ADD)
                    tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Вы разместили слишком много предметов (" .. currentLimit .. ")! Предмет возвращен в ваш инвентарь.\n", false)
                    tes3mp.ReadLastEvent()
                    tes3mp.SetObjectListPid(pid)
                    tes3mp.SetObjectListCell(cellDescription)
                    local splitIndex = refIndex:split("-")
                    tes3mp.SetObjectRefNum(splitIndex[1])
                    tes3mp.SetObjectMpNum(splitIndex[2])
                    tes3mp.AddObject()
                    tes3mp.SendObjectDelete(true)
                    LoadedCells[cellDescription].data.objectData[refIndex] = nil
                    LoadedCells[cellDescription]:Save()
                end
            end
        end
    end
end

Methods.OnContainer = function(eventStatus, pid, cellDescription, objects)
	local houseName, cdata = Methods.GetIsInHouse(pid)
	if houseName and getHouseOwnerName(houseName) then
		local playerName = string.lower(Players[pid].accountName)
		local isOwnerOrCoOwner = Methods.IsOwner(playerName, houseName) or Methods.IsCoOwner(playerName, houseName)
		if not isOwnerOrCoOwner then
			if tes3mp.GetObjectChangesSize() <= 0 then return end
			local refIndex = tes3mp.GetObjectRefNumIndex(0) .. "-" .. tes3mp.GetObjectMpNum(0)
			local container = LoadedCells[cellDescription].data.packets.container
			if container and tableHelper.containsValue(container, refIndex) then
				local objectData = LoadedCells[cellDescription].data.objectData[refIndex]
                if objectData and objectData.inventory then
                    for _, item in ipairs(objectData.inventory) do
						local newItem = {
                            refId = item.refId,
                            count = item.count,
                            charge = item.charge,
                            enchantmentCharge = item.enchantmentCharge,
                            soul = item.soul
                            }
						table.insert(Players[pid].data.inventory, newItem)
						Players[pid]:LoadItemChanges({newItem}, enumerations.inventory.ADD)
						LoadedCells[cellDescription].data.objectData[refIndex].inventory = {}
					    LoadedCells[cellDescription]:Save()
						for i, player in pairs(Players) do
							if player:IsLoggedIn() and player.data.location.cell == cellDescription then
								LoadedCells[cellDescription]:LoadContainers(i, LoadedCells[cellDescription].data.objectData, {refIndex})
							end
						end
						tes3mp.SendContainer(true, true)
                    end
                end
            end
			local consoleCommand = "TM"
			tes3mp.ClearObjectList()
			tes3mp.SetObjectListPid(pid)
			tes3mp.SetObjectListCell(Players[pid].data.location.cell)
			tes3mp.SetObjectListConsoleCommand(consoleCommand)
			tes3mp.SetPlayerAsObject(pid)
			tes3mp.AddObject()
			for x = 1, 2 do
				tes3mp.SendConsoleCommand(consoleCommand)
			end
			local itemNameOwner = itemOwner or getHouseOwnerName(houseName)
			local adjustedName = adjustNameEndings(itemNameOwner)
            tes3mp.MessageBox(pid, -1, color.Red .. "Контейнер принадлежит " .. adjustedName)
		end
	end
end

Methods.OnObjectActivate = function(eventStatus, pid, cellDescription, objects)
    if eventStatus and (eventStatus.validDefaultHandler == false or eventStatus.btwSecurityBlocked) then return end
    local houseName, cdata, houseOwner = getOwnedHouse(cellDescription)
    if not houseName then return end
    local cell = LoadedCells and LoadedCells[cellDescription]
    if not cell or not cell.data then return end
    local owners = getPlacedItemOwners(cellDescription)
    local playerName = getName(pid)
    local canTake, isAdmin = canTakeHouseItems(pid, houseName, houseOwner)
    local container = cell.data.packets.container
    local actorList = cell.data.packets.actorList
    local cellName = (cdata.name or cellDescription):gsub("[%c%s]+$", "")

    for refIndex, object in pairs(objects) do
        local stored = cell.data.objectData[refIndex]
        local refId = stored and stored.refId or object.refId
        local itemOwner = getPlacedItemOwner(stored, owners[refIndex], houseOwner)
        local isActor = actorList and tableHelper.containsValue(actorList, refIndex)
        local isContainer = container and tableHelper.containsValue(container, refIndex) and not isActor
        local isPrivateItem = itemOwner and itemOwner ~= playerName and not isSharedLibraryItem(refId)
        if not canTake and (isContainer or isActor or isPrivateItem) then
            local kind = isContainer and "Контейнер" or isActor and "Житель" or "Предмет"
            tes3mp.MessageBox(pid, -1, color.Red .. kind .. " принадлежит " .. adjustNameEndings(itemOwner or houseOwner))
            eventStatus.validDefaultHandler = false
            eventStatus.validCustomHandlers = false
            return eventStatus
        end
        if canTake then
            local role = isAdmin and "Администратор " or "Владелец/совладелец дома "
            doLog(role .. playerName .. " взял предмет с refId: " .. tostring(refId) .. " в " .. cellName .. ", который принадлежит " .. tostring(itemOwner))
        else
            doLog(playerName .. " взял разрешённую книгу refId: " .. tostring(refId) .. " в " .. cellName)
        end
    end
end

Methods.GetCellData = function(cell)
	return housingData.cells[cell] or false
end

Methods.GetHouseData = function(houseName)
	return housingData.houses[houseName] or false
end

Methods.GetOwnerData = function(ownerName)
	local oname = string.lower(ownerName)
	return housingData.owners[oname] or false
end

-- Если вы измените какие-либо данные HousingData с помощью внешних скриптов,
-- обязательно используйте это, чтобы впоследствии сохранить изменения.
Methods.Save = function()
	return Save()
end

Methods.CreateNewHouse = function(houseName)
	return createNewHouse(houseName)
end

Methods.CreateNewCell = function(cellDescription)
	return createNewCell(cellDescription)
end

Methods.CreateNewOwner = function(oname)
	return createNewOwner(oname)
end

Methods.GetHouseOwnerName = function(houseName)
	return getHouseOwnerName(houseName)
end

Methods.GetIsInHouse = function(pid)
	return getIsInHouse(pid)
end

Methods.IsOwner = function(pname, houseName)
	return isOwner(pname, houseName)
end

Methods.IsCoOwner = function(pname, houseName)
	return isCoOwner(pname, houseName)
end

Methods.IsLocked = function(houseName)
	return isLocked(houseName)
end

customCommandHooks.registerCommand("house", Methods.OnUserCommand)
customCommandHooks.registerCommand("housing", Methods.OnUserCommand)
customCommandHooks.registerCommand("adminhouse", Methods.OnAdminCommand)
customCommandHooks.registerCommand("adminhousing", Methods.OnAdminCommand)
customCommandHooks.registerCommand("houseinfo", Methods.OnInfoCommand)

customEventHooks.registerHandler("OnGUIAction", function(eventStatus, pid, idGui, data)
	if Methods.OnGUIAction(pid, idGui, data) then return end
end)

customEventHooks.registerHandler("OnServerPostInit", function(eventStatus)
	Methods.OnServerPostInit()
end)

customEventHooks.registerHandler("OnPlayerCellChange", function(eventStatus, pid)
	Methods.OnPlayerCellChange(pid)
end)

customEventHooks.registerHandler("OnObjectLock", function(eventStatus, pid, cellDescription)
	Methods.OnObjectLock(eventStatus, pid, cellDescription)
end)

customEventHooks.registerValidator("OnObjectDelete", function(eventStatus, pid, cellDescription, objects)
    return Methods.OnObjectDelete(eventStatus, pid, cellDescription, objects)
end)
customEventHooks.registerHandler("OnObjectDelete", removeDeletedItemOwners)

customEventHooks.registerHandler("OnObjectPlace", function(eventStatus, pid, cellDescription)
    Methods.OnObjectPlace(eventStatus, pid, cellDescription)
end)

customEventHooks.registerValidator("OnObjectActivate", function(eventStatus, pid, cellDescription, objects)
    return Methods.OnObjectActivate(eventStatus, pid, cellDescription, objects)
end)

customEventHooks.registerHandler("OnContainer", function(eventStatus, pid, cellDescription, objects)
    Methods.OnContainer(eventStatus, pid, cellDescription, objects)
end)

customEventHooks.registerValidator("OnObjectSpawn", function(eventStatus, pid, cellDescription, objects)
    local houseName, cdata = Methods.GetIsInHouse(pid)
    if houseName and getHouseOwnerName(houseName) then
		for uniqueIndex, object in pairs(objects) do
			if object.summon then
				return customEventHooks.makeEventStatus(false, false)
			end
		end
	end
end)

customEventHooks.registerHandler("OnPlayerCellChange", function(eventStatus, pid, playerPacket, previousCellDescription)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local houseName, cdata = Methods.GetIsInHouse(pid)
        if houseName and getHouseOwnerName(houseName) then
            local currentCellDescription = tes3mp.GetCell(pid)
            if LoadedCells[currentCellDescription] then
                local cell = LoadedCells[currentCellDescription]
                local removed = false
                for uniqueIndex, object in pairs(cell.data.objectData) do
                    if object.summon ~= nil then
                        tes3mp.SetObjectListPid(pid)
                        tes3mp.SetObjectListCell(currentCellDescription)
                        tes3mp.SetObjectRefNumIndex(uniqueIndex:match("^(.-)-"))
                        tes3mp.SetObjectMpNum(uniqueIndex:match("-(.+)$"))
                        tes3mp.AddObject()
                        removed = true
                        cell.data.objectData[uniqueIndex] = nil
                    end
                end
                if removed then
                    tes3mp.SendObjectDelete(true)
                    cell:Save()
                end
            end
        end
    end
    return eventStatus
end)

return Methods
