local config = {
    FurnGUI = 31000,
    BuyGUI = 31001, 
    InventoryGUI = 31002,
    InventoryOptionsGUI = 31003,
    ViewGUI = 31004,
    ViewOptionsGUI = 31005,
    sellbackModifier = 0.7,
    whitelist = false,
    MainId = 31360,
    MoveId = 31361,
    RotateMoveId = 31362,
    RotateId = 31363,
    AdjustId = 31364,
    PromptId = 31365,
    containerDataPath = "custom/containerData.json"
}

local trad = {
    optMain = "Перемещение кнопками;Крутить кнопками;Переместить координатами;Крутить координатами;Динамическое перемещение;Увеличить;Уменьшить;Закрыть",
    nooption = "Нельзя манипулировать предметом",
    placeobjet = "Объект на земле",
    warningcell = "Объект вне разрешенной зоны!",
    rotx = "Ось X",
    roty = "Ось Y", 
    rotz = "Ось Z",
    movn = "Вперед/назад",
    move = "Вправо/влево",
    movup = "Вверх/вниз",
    up = "Вверх",
    down = "Вниз",
    east = "Вправо",
    west = "Влево",
    north = "Вперед",
    sud = "Назад",
    bigger = "Увеличить",
    Lower = "Уменьшить"
}

local furnitureData = { 
    {name = "Рюкзак (емкость 1000)", refId = "box_loh_1", price = 300000}, {name = "Принадлежности (емкость 1000)", refId = "box_loh_2", price = 300000}, {name = "Стойка для мечей (емкость 20000)", refId = "box_loh_3", price = 6000000}, {name = "Стойка для копий (емкость 20000)", refId = "box_loh_4", price = 6000000}, {name = "Стойка для посохов (емкость 20000)", refId = "box_loh_5", price = 6000000}, {name = "Алхимия (емкость 5000)", refId = "box_loh_6", price = 1500000}, {name = "Отмычки (емкость 500)", refId = "box_loh_7", price = 150000}, {name = "Броня (емкость 30000)", refId = "box_loh_8", price = 9000000}, {name = "Специи (емкость 3000)", refId = "box_loh_9", price = 900000}, {name = "Маленький окованный сундук (емкость 50000)", refId = "box_loh_10", price = 15000000}, {name = "Комод (емкость 10000)", refId = "box_loh_11", price = 3000000}, {name = "Ящик (емкость 3000)", refId = "box_loh_12", price = 900000}, {name = "Предметы на продажу (емкость 50000)", refId = "box_loh_13", price = 15000000}, {name = "Шкаф (емкость 20000)", refId = "box_loh_14", price = 6000000}, {name = "Сундук (емкость 20000)", refId = "box_loh_15", price = 6000000}, {name = "Сундучок (емкость 1000)", refId = "box_loh_16", price = 300000}, {name = "Комод (прямой) (емкость 20000)", refId = "box_loh_17", price = 6000000}, {name = "Украшенный шкаф (емкость 30000)", refId = "box_loh_18", price = 9000000}, {name = "Стальной ящик (емкость 5000)", refId = "box_loh_19", price = 1500000}, {name = "Деревянный навесной шкаф (емкость 5000)", refId = "box_loh_20", price = 1500000}, {name = "Ящик (емкость 3000)", refId = "box_loh_21", price = 900000}, {name = "Деревянный украшенный сундук (емкость 30000)", refId = "box_loh_22", price = 9000000}, {name = "Бочка (емкость 3000)", refId = "box_loh_23", price = 900000}, {name = "Ящики и бочки (емкость 15000)", refId = "box_loh_24", price = 4500000}, {name = "Ящики бочки и мешки (емкость 10000)", refId = "box_loh_25", price = 3000000}, {name = "Книжная полка (полная) (емкость 5000)", refId = "box_loh_26", price = 1500000}, {name = "Груда черепов (емкость 1500)", refId = "box_loh_27", price = 450000}, {name = "Вещи на столе (маленький сейф) (емкость 8000)", refId = "box_loh_28", price = 2400000}, {name = "Вещи на столе (книга фонарь) (емкость 5000)", refId = "box_loh_29", price = 1500000}, {name = "Нордская резная урна (емкость 9000)", refId = "box_loh_30", price = 2700000}, {name = "Окованный деревянный сундук (емкость 30000)", refId = "box_loh_31", price = 9000000}, {name = "Деревянный сундук с замком (емкость 35000)", refId = "box_loh_32", price = 10500000}, {name = "Груда книг (емкость 10000)", refId = "box_loh_33", price = 3000000}, {name = "Каменный Черный Сундук (емкость 80000)", refId = "box_loh_34", price = 24000000}, {name = "Сундук с одеждой (емкость 30000)", refId = "box_loh_35", price = 9000000}, {name = "Письменный стол (емкость 11000)", refId = "box_loh_36", price = 3300000}, {name = "Железный резной сундук (емкость 60000)", refId = "box_loh_37", price = 18000000}, {name = "Хранилище (поддержка 200000)", refId = "box_don_1", price = 60000000}, {name = "Хранилище (поддержка 200000)", refId = "box_don_2", price = 60000000}, {name = "Кокон паука-даэдра (поддержка 290000)", refId = "box_don_3", price = 87000000}, {name = "Реликварий (поддержка 250000)", refId = "box_don_4", price = 75000000}, {name = "Плоть Обливиона (поддержка 350000)", refId = "box_don_5", price = 105000000}, {name = "Резной каменный сундук (поддержка 150000)", refId = "box_don_6", price = 45000000}, {name = "Саркофаг (поддержка 300000)", refId = "box_don_7", price = 90000000}, {name = "Вычурный сундук с позолотой (поддержка 170000)", refId = "box_don_8", price = 51000000}, {name = "Вычурный шкаф с позолотой (поддержка 190000)", refId = "box_don_9", price = 57000000}, {name = "Большой резной сундук (поддержка 180000)", refId = "box_don_10", price = 54000000}, {name = "Резной золоченый сундук (поддержка 240000)", refId = "box_don_11", price = 72000000}, {name = "Малый резной сундук (поддержка 160000)", refId = "box_don_12", price = 48000000}, {name = "Даэдрическая урна (поддержка 280000)", refId = "box_don_13", price = 84000000}, {name = "Даэдрический Сундук (поддержка 310000)", refId = "box_don_14", price = 93000000}, {name = "Великая Плоть Обливиона (поддержка 400000)", refId = "box_don_15", price = 120000000}, {name = "Велойтиский сундук (поддержка 370000)", refId = "box_don_16", price = 111000000}, {name = "Гроб (поддержка 290000)", refId = "box_don_17", price = 87000000}, {name = "Дорогой гроб (поддержка 300000)", refId = "box_don_18", price = 90000000}, {name = "Недийская урна (поддержка 170000)", refId = "box_don_19", price = 51000000}, {name = "Недийский сундук (поддержка 240000)", refId = "box_don_20", price = 72000000}, {name = "Сундук из Цветных Комнат (поддержка 260000)", refId = "box_don_21", price = 78000000}, {name = "Дорогой письменный стол (поддержка 110000)", refId = "box_don_22", price = 33000000}
}

-- Инициализация кэша мебели
local furnitureRefIds
local function InitializeFurnitureCache()
    furnitureRefIds = {}
    for _, data in ipairs(furnitureData) do
        furnitureRefIds[data.refId] = true
    end
end

InitializeFurnitureCache()
local playerSelectedObject = {}
local playerCurrentMode = {}
local playersTab = {}
local playerViewOptions = {}
local playerViewChoice = {}
local playerInventoryOptions = {}
local playerInventoryChoice = {}
local playerBuyOptions = {}
local FurnitureSystem = {}
local DecorateScript = {}

local function GetName(pid)
    return Players[pid] and string.lower(Players[pid].accountName) or ""
end

local function EnsureFurnitureData()
    if not WorldInstance.data.customVariables.kanaFurniture then
        WorldInstance.data.customVariables.kanaFurniture = {
            placed = {},
            inventories = {}
        }
        WorldInstance:Save()
    end
    return WorldInstance.data.customVariables.kanaFurniture
end

local containerCache
local function EnsureContainerData()
    if containerCache then return containerCache end
    local ok, data = pcall(jsonInterface.load, config.containerDataPath)
    assert(ok and (data == nil or type(data) == "table"), "Invalid furniture container JSON; existing data retained")
    if data == nil then
        data = {}
        assert(jsonInterface.save(config.containerDataPath, data) ~= false, "Cannot create furniture container data")
    end
    containerCache = data
    return containerCache
end

local function SaveContainerData(data)
    assert(jsonInterface.save(config.containerDataPath, data) ~= false, "Cannot save furniture container data")
    containerCache = data
end

local function GetContainerKey(cell, refIndex)
    return cell .. "|" .. refIndex
end

local function UpdateContainerInventory(cell, refIndex, refId, inventory)
    local containerData = EnsureContainerData()
    local key = GetContainerKey(cell, refIndex)
    
    containerData[key] = {
        refId = refId,
        inventory = inventory or {},
        lastUpdate = os.time(),
        cell = cell,
        refIndex = refIndex
    }
    
    SaveContainerData(containerData)
end

local function RemoveContainerData(cell, refIndex)
    local containerData = EnsureContainerData()
    local key = GetContainerKey(cell, refIndex)
    
    if containerData[key] then
        containerData[key] = nil
        SaveContainerData(containerData)
    end
end

local function GetContainerData(cell, refIndex)
    local containerData = EnsureContainerData()
    local key = GetContainerKey(cell, refIndex)
    return containerData[key]
end

local function GetObject(refIndex, cell)
    if not refIndex or not cell then return false end
    if not LoadedCells[cell] then return false end
    if not LoadedCells[cell].data.objectData[refIndex] then return false end
    
    return LoadedCells[cell].data.objectData[refIndex]
end

local function SafeGetObject(refIndex, cell)
    local success, result = pcall(GetObject, refIndex, cell)
    return success and result or false
end

local function IsFurnitureContainer(refId)
    if not refId or not furnitureRefIds then return false end
    return furnitureRefIds[refId] or false
end

local function OnContainerHandler(status, pid, cellDescription, objects)
    if status and (status.validDefaultHandler == false or status.btwSecurityBlocked) then return end
    local cell = LoadedCells and LoadedCells[cellDescription]
    if not cell or not cell.data then return end
    -- CoreScripts has already applied the accepted packet; use its parsed UID table.
    for uid in pairs(objects or {}) do
        local object = cell.data.objectData[uid]
        if object and IsFurnitureContainer(object.refId) then
            UpdateContainerInventory(cellDescription, uid, object.refId, object.inventory or {})
        end
    end
end

local function getFurnitureInventoryTable()
    local data = EnsureFurnitureData()
    return data.inventories
end

local function getPlacedTable()
    local data = EnsureFurnitureData()
    return data.placed
end

local function SaveFurnitureData()
    WorldInstance:Save()
end

local function addPlaced(refIndex, cell, pname, refId)
    local placed = getPlacedTable()
    if not placed[cell] then placed[cell] = {} end
    placed[cell][refIndex] = {owner = pname, refId = refId}
    SaveFurnitureData()
end

local function removePlaced(refIndex, cell)
    local placed = getPlacedTable()
    if placed[cell] then
        placed[cell][refIndex] = nil
        SaveFurnitureData()
    end
end

local function getPlaced(cell)
    local placed = getPlacedTable()
    return placed[cell] or {}
end

local function addFurnitureItem(pname, refId, count)
    local inventories = getFurnitureInventoryTable()
    if not inventories[pname] then inventories[pname] = {} end
    inventories[pname][refId] = (inventories[pname][refId] or 0) + count
    if inventories[pname][refId] <= 0 then inventories[pname][refId] = nil end
    SaveFurnitureData()
end

local function getFurnitureData(refId)
    for _, data in ipairs(furnitureData) do
        if data.refId == refId then return data end
    end
    return nil
end

local function getPlayerGold(pid)
    local goldIndex = inventoryHelper.getItemIndex(Players[pid].data.inventory, "gold_001", -1)
    return goldIndex and Players[pid].data.inventory[goldIndex].count or 0
end

local function changePlayerGold(pid, amount)
    local inventory = Players[pid].data.inventory
    local found = false
    
    for _, item in pairs(inventory) do
        if item.refId == "gold_001" then
            item.count = math.max(0, item.count + amount)
            found = true
            break
        end
    end
    
    if not found and amount > 0 then
        table.insert(inventory, {refId = "gold_001", count = amount, charge = -1})
    end
    
    local operation = amount > 0 and enumerations.inventory.ADD or enumerations.inventory.REMOVE
    Players[pid]:LoadItemChanges({{refId = "gold_001", count = math.abs(amount), charge = -1}}, operation)
    Players[pid]:Save()
end

local function getSellValue(baseValue)
    return math.max(1, math.floor(baseValue * config.sellbackModifier))
end

local function getPlayerFurnitureInventory(pname)
    local inventories = getFurnitureInventoryTable()
    if not inventories[pname] then inventories[pname] = {} end
    return inventories[pname]
end

local function getSortedPlayerFurnitureInventory(pid)
    local pname = GetName(pid)
    local inv = getPlayerFurnitureInventory(pname)
    local sorted = {}
    
    for refId, amount in pairs(inv) do
        local data = getFurnitureData(refId)
        if data then
            table.insert(sorted, {
                name = data.name,
                count = amount,
                refId = refId,
                price = data.price
            })
        end
    end
    
    table.sort(sorted, function(a, b) return a.name < b.name end)
    return sorted
end

local function placeFurniture(refId, location, cell, pid)
    local mpNum = WorldInstance:GetCurrentMpNum() + 1
    WorldInstance:SetCurrentMpNum(mpNum)
    
    local refIndex = "0-" .. mpNum
    
    if not LoadedCells[cell] then 
        tes3mp.LogMessage(2, "Ячейка " .. cell .. " не загружена для размещения мебели")
        return nil 
    end
    
    LoadedCells[cell]:InitializeObjectData(refIndex, refId)
    
    LoadedCells[cell].data.objectData[refIndex].location = {
        posX = location.x, 
        posY = location.y, 
        posZ = location.z,
        rotX = location.rotX or 0, 
        rotY = location.rotY or 0, 
        rotZ = location.rotZ or 0
    }
    
    LoadedCells[cell].data.objectData[refIndex].scale = location.scale or 1.0

    if IsFurnitureContainer(refId) then
        local containerData = GetContainerData(cell, refIndex)
        if containerData and containerData.inventory then
            LoadedCells[cell].data.objectData[refIndex].inventory = containerData.inventory
        else
            LoadedCells[cell].data.objectData[refIndex].inventory = {}
            UpdateContainerInventory(cell, refIndex, refId, {})
        end
    end
    
    table.insert(LoadedCells[cell].data.packets.place, refIndex)
    
    LoadedCells[cell]:Save()
    
    for onlinePid, player in pairs(Players) do
        if player:IsLoggedIn() and player.data.location.cell == cell then
            tes3mp.ClearObjectList()
            tes3mp.SetObjectListPid(onlinePid)
            tes3mp.SetObjectListCell(cell)
            tes3mp.SetObjectRefNum(0)
            tes3mp.SetObjectMpNum(mpNum)
            tes3mp.SetObjectRefId(refId)
            tes3mp.SetObjectPosition(location.x, location.y, location.z)
            tes3mp.SetObjectRotation(location.rotX or 0, location.rotY or 0, location.rotZ or 0)
            tes3mp.SetObjectScale(location.scale or 1.0)
            tes3mp.AddObject()
            tes3mp.SendObjectPlace(true)
        end
    end
    return refIndex
end

local function removeFurniture(refIndex, cell)
    if not LoadedCells[cell] then return end
    if not LoadedCells[cell]:ContainsObject(refIndex) then return end
    
    local object = GetObject(refIndex, cell)
    if object and IsFurnitureContainer(object.refId) then
        RemoveContainerData(cell, refIndex)
    end
    
    local splitIndex = refIndex:split("-")
    
    LoadedCells[cell]:DeleteObjectData(refIndex)
    
    table.insert(LoadedCells[cell].data.packets.delete, refIndex)
    
    LoadedCells[cell]:Save()
    
    for onlinePid, player in pairs(Players) do
        if player:IsLoggedIn() and player.data.location.cell == cell then
            tes3mp.ClearObjectList()
            tes3mp.SetObjectListPid(onlinePid)
            tes3mp.SetObjectListCell(cell)
            tes3mp.SetObjectRefNum(tonumber(splitIndex[1]))
            tes3mp.SetObjectMpNum(tonumber(splitIndex[2]))
            tes3mp.AddObject()
            tes3mp.SendObjectDelete(true)
        end
    end
end

function FurnitureSystem.ShowMainMenu(pid)
    local greetings = {
        "О чужеземец! Я предлагаю тебе утварь для твоего дома.",
        "Твои владения ждут украшений. Что изволишь?",
        "Золото в обмен на дары. Выбирай мудро."
    }
    local randomGreeting = greetings[math.random(#greetings)]
    
    local message = color.White .. randomGreeting .. "\n\n" .. 
                   color.SkyBlue .. "Контейнеры при перемещении будут" .. color.Red .. " ОЧИЩЕНЫ:\n\n" .. 
                   color.Green .. "Купить" .. color.White .. " - обрести утварь для дома\n\n" .. 
                   color.Green .. "Инвентарь" .. color.White .. " - сокровища, коими ты владеешь\n\n" .. 
                   color.Green .. "Обзор" .. color.White .. " - осмотреть имущество\n\n" .. 
                   color.SkyBlue .. "Команды: " .. color.Green .. "/мебель" .. color.White .. " - это меню, " .. 
                   color.Green .. "/dh" .. color.White .. " - для расстановки!"
    
    tes3mp.CustomMessageBox(pid, config.FurnGUI, message, "Купить;Инвентарь;Обзор;Закрыть")
end

function FurnitureSystem.ShowBuyMenu(pid)
    local list = "Закрыть\n"
    playerBuyOptions[GetName(pid)] = furnitureData
    
    for i, item in ipairs(furnitureData) do
        list = list .. item.name .. " (" .. item.price .. " золота)\n"
    end
    
    tes3mp.ListBox(pid, config.BuyGUI, "Выбери сокровище:", list)
end

function FurnitureSystem.OnBuyChoice(pid, choiceIndex)
    if choiceIndex == 0 then return end
    
    local pname = GetName(pid)
    local item = playerBuyOptions[pname] and playerBuyOptions[pname][choiceIndex]
    if not item then return end
    
    local playerGold = getPlayerGold(pid)
    if playerGold < item.price then
        tes3mp.MessageBox(pid, -1, "Недостаточно золота для " .. item.name .. "!")
        return
    end
    
    changePlayerGold(pid, -item.price)
    addFurnitureItem(pname, item.refId, 1)
    tes3mp.MessageBox(pid, -1, "Вы купили " .. item.name .. " за " .. item.price .. " дрейков!")
    FurnitureSystem.ShowMainMenu(pid)
end

function FurnitureSystem.ShowInventoryMenu(pid)
    local items = getSortedPlayerFurnitureInventory(pid)
    local list = "Закрыть\n"
    playerInventoryOptions[GetName(pid)] = items
    
    for i, item in ipairs(items) do
        list = list .. item.name .. " (" .. item.count .. ")\n"
    end
    
    if #items == 0 then list = list .. "Инвентарь пуст" end
    tes3mp.ListBox(pid, config.InventoryGUI, "Твои сокровища:", list)
end

function FurnitureSystem.OnInventoryChoice(pid, choiceIndex)
    if choiceIndex == 0 then return end
    local pname = GetName(pid)
    local items = playerInventoryOptions[pname]
    local item = items and items[choiceIndex]
    if not item then return end
    
    playerInventoryChoice[pname] = item
    local message = item.name .. "\nЦена: " .. item.price .. " золота\nЦена продажи: " .. getSellValue(item.price) .. " золота"
    tes3mp.CustomMessageBox(pid, config.InventoryOptionsGUI, message, "Разместить;Продать;Закрыть")
end

function RemoveDummyObject(pid, cellDescription, uniqueIndex)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    local cell = LoadedCells[cellDescription]
    if not cell then return end
    for onlinePid, player in pairs(Players) do
        if player:IsLoggedIn() and player.data.location.cell == cellDescription then
            tes3mp.ClearObjectList()
            tes3mp.SetObjectListPid(onlinePid)
            tes3mp.SetObjectListCell(cellDescription)
            local splitIdx = uniqueIndex:split("-")
            tes3mp.SetObjectRefNum(tonumber(splitIdx[1]))
            tes3mp.SetObjectMpNum(tonumber(splitIdx[2]))
            tes3mp.AddObject()
            tes3mp.SendObjectDelete(true)
        end
    end
    cell:DeleteObjectData(uniqueIndex)
    cell:Save()
end

function FurnitureSystem.OnInventoryPlace(pid)
    local pname = GetName(pid)
    local item = playerInventoryChoice[pname]
    if not item then return end

    local kanaHousing = require("custom.kanaHousing")
    local houseName = kanaHousing.GetIsInHouse(pid)
    
    if not houseName then
        tes3mp.MessageBox(pid, -1, "Вы должны находиться в доме, чтобы разместить мебель.")
        return
    end
    
    local houseOwner = kanaHousing.GetHouseOwnerName(houseName)
    if not houseOwner then
        tes3mp.MessageBox(pid, -1, "Этот дом не имеет владельца.")
        return
    end
    
    local playerName = string.lower(Players[pid].accountName)
    local isOwnerOrCoOwner = kanaHousing.IsOwner(playerName, houseName) or kanaHousing.IsCoOwner(playerName, houseName)
    
    if not isOwnerOrCoOwner then
        tes3mp.MessageBox(pid, -1, "Размещать мебель можно только в своём доме.")
        return
    end

    local cell = tes3mp.GetCell(pid)
    
    local pos = {
        x = tes3mp.GetPosX(pid), 
        y = tes3mp.GetPosY(pid), 
        z = tes3mp.GetPosZ(pid),
        rotX = 0, 
        rotY = 0, 
        rotZ = 0,
        scale = 1.0
    }
    
    local refIndex = placeFurniture(item.refId, pos, cell, pid)
    
    if refIndex then
        addFurnitureItem(pname, item.refId, -1)
        addPlaced(refIndex, cell, pname, item.refId)
		
		    -- === ВРЕМЕННАЯ ЗАГЛУШКА ДЛЯ ОБНОВЛЕНИЯ КЛИЕНТА ===
    local dummyCell = cell
    local dummyPos = {
        posX = pos.x,
        posY = pos.y,
        posZ = pos.z - 500,
        rotX = 0,
        rotY = 0,
        rotZ = 0
    }
       local dummyUid = logicHandler.CreateObjectAtLocation(dummyCell, dummyPos,
        { refId = "gold_005", count = 1, charge = -1, enchantmentCharge = -1, soul = "" }, "place")
    if dummyUid then
        local dummyTimer = tes3mp.CreateTimerEx("RemoveDummyObject", time.seconds(3), "iss", pid, dummyCell, dummyUid)
        tes3mp.StartTimer(dummyTimer)
    end
    -- === КОНЕЦ ЗАГЛУШКИ ===
		
        DecorateScript.SetSelectedObject(pid, refIndex)
        tes3mp.MessageBox(pid, -1, item.name .. " размещен! Используй /dh для настройки.")
    else
        tes3mp.MessageBox(pid, -1, "Ошибка при размещении.")
    end
end

function FurnitureSystem.OnInventorySell(pid)
    local pname = GetName(pid)
    local item = playerInventoryChoice[pname]
    if not item then return end
    
    local sellPrice = getSellValue(item.price)
    changePlayerGold(pid, sellPrice)
    addFurnitureItem(pname, item.refId, -1)
    tes3mp.MessageBox(pid, -1, "Продано за " .. sellPrice .. " дрейков!")
    FurnitureSystem.ShowInventoryMenu(pid)
end

function FurnitureSystem.ShowViewMenu(pid)
    local pname = GetName(pid)
    local cell = tes3mp.GetCell(pid)
    local placed = getPlaced(cell)
    local playerItems = {}
    local list = "Закрыть\n"
    
    for refIndex, data in pairs(placed) do
        if data.owner == pname then
            local obj = SafeGetObject(refIndex, cell)
            if obj then
                local furnData = getFurnitureData(data.refId)
                if furnData then
                    local pos = obj.location
                    list = list .. furnData.name .. " (X:" .. math.floor(pos.posX) .. " Y:" .. math.floor(pos.posY) .. " Z:" .. math.floor(pos.posZ) .. ")\n"
                    table.insert(playerItems, {refIndex = refIndex, refId = data.refId, name = furnData.name, price = furnData.price})
                end
            end
        end
    end
    
    if #playerItems == 0 then list = list .. "Нет размещенной мебели" end
    playerViewOptions[pname] = playerItems
    tes3mp.ListBox(pid, config.ViewGUI, "Твоя мебель:", list)
end

function FurnitureSystem.OnViewChoice(pid, choiceIndex)
    if choiceIndex == 0 then return end
    local pname = GetName(pid)
    local items = playerViewOptions[pname]
    local item = items and items[choiceIndex]
    if not item then return end
    
    playerViewChoice[pname] = item
    local message = item.name .. "\nЦена продажи: " .. getSellValue(item.price) .. " золота"
    tes3mp.CustomMessageBox(pid, config.ViewOptionsGUI, message, "Выбрать;Забрать;Продать;Закрыть")
end

function FurnitureSystem.OnViewSelect(pid)
    local pname = GetName(pid)
    local item = playerViewChoice[pname]
    if not item then return end
    
    local cell = tes3mp.GetCell(pid)
    local obj = SafeGetObject(item.refIndex, cell)
    if obj then
        DecorateScript.SetSelectedObject(pid, item.refIndex)
        tes3mp.MessageBox(pid, -1, "Предмет выбран! КОНТЕЙНЕР БУДЕТ ОЧИЩЕН! Используй /dh для перемещения.")
    else
        tes3mp.MessageBox(pid, -1, "Предмет не найден.")
    end
end


function FurnitureSystem.OnViewPutAway(pid)
    local pname = GetName(pid)
    local item = playerViewChoice[pname]
    if not item then return end
    
    local cell = tes3mp.GetCell(pid)
    local obj = SafeGetObject(item.refIndex, cell)
    if obj then
        removeFurniture(item.refIndex, cell)
        removePlaced(item.refIndex, cell)
        addFurnitureItem(pname, item.refId, 1)
        tes3mp.MessageBox(pid, -1, item.name .. " убран в инвентарь.")
    else
        tes3mp.MessageBox(pid, -1, "Предмет не найден.")
    end
end

function FurnitureSystem.OnViewSell(pid)
    local pname = GetName(pid)
    local item = playerViewChoice[pname]
    if not item then return end
    
    local cell = tes3mp.GetCell(pid)
    local obj = SafeGetObject(item.refIndex, cell)
    if obj then
        local sellPrice = getSellValue(item.price)
        changePlayerGold(pid, sellPrice)
        removeFurniture(item.refIndex, cell)
        removePlaced(item.refIndex, cell)
        tes3mp.MessageBox(pid, -1, "Продано за " .. sellPrice .. " дрейков!")
    else
        tes3mp.MessageBox(pid, -1, "Предмет не найден.")
    end
end

function DecorateScript.SetSelectedObject(pid, refIndex)
    playerSelectedObject[GetName(pid)] = refIndex
end

local tradeCell = "Balmora, Dralasa Nithryon: Pawnbroker"

local function canDecorateHere(pid, cell)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return false end
    if cell == tradeCell then return true end
    local housing = require("custom.kanaHousing")
    local house = housing.GetIsInHouse(pid)
    local owner = house and housing.GetHouseOwnerName(house)
    if not owner then return false end
    local name = GetName(pid)
    return owner == name or housing.IsCoOwner(name, house)
end

local function getMovableObject(pid, cell, uniqueIndex)
    local object = SafeGetObject(uniqueIndex, cell)
    if object and object.location and
        (not object.btwHousingOwner or object.btwHousingOwner == GetName(pid)) then
        return object
    end
end

function DecorateScript.OnConfirmedDrop(pid, cellDescription, uniqueIndex)
    local cell = tes3mp.GetCell(pid)
    if cell == cellDescription and getMovableObject(pid, cell, uniqueIndex) and canDecorateHere(pid, cell) then
        DecorateScript.SetSelectedObject(pid, uniqueIndex)
    end
end

local function DeleteObject(pid, cellDescription, uniqueIndex, forEveryone)
    if not LoadedCells[cellDescription] then return end
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(cellDescription)
    local splitIndex = uniqueIndex:split("-")
    tes3mp.SetObjectRefNum(tonumber(splitIndex[1]))
    tes3mp.SetObjectMpNum(tonumber(splitIndex[2]))
    tes3mp.AddObject()
    tes3mp.SendObjectDelete(forEveryone)
end

local function ResendPlace(pid, uniqueIndex, cellDescription, forEveryone)
    if not LoadedCells[cellDescription] then return end
    local object = LoadedCells[cellDescription].data.objectData[uniqueIndex]
    if not object then return end
    
    DeleteObject(pid, cellDescription, uniqueIndex, forEveryone)
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(cellDescription)
    
    tes3mp.SetObjectScale(object.scale or 1)
    
    if object.inventory then
        for _, item in pairs(object.inventory) do
            tes3mp.SetContainerItemRefId(item.refId)
            tes3mp.SetContainerItemCount(item.count)
            tes3mp.SetContainerItemCharge(item.charge)
            tes3mp.AddContainerItem()
        end
    end
    
    packetBuilder.AddObjectPlace(uniqueIndex, object)
    tes3mp.SendObjectPlace(forEveryone)
    tes3mp.SendObjectScale(forEveryone)
    if object.inventory then tes3mp.SendContainer(forEveryone) end
end

function DelayedResendPlace(pid, uniqueIndex, cellDescription, forEveryone)
    if not LoadedCells[cellDescription] then return end
    
    local object = LoadedCells[cellDescription].data.objectData[uniqueIndex]
    if not object then return end
    
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(cellDescription)
    
    tes3mp.SetObjectScale(object.scale or 1)
    
    if object.inventory then
        for _, item in pairs(object.inventory) do
            tes3mp.SetContainerItemRefId(item.refId)
            tes3mp.SetContainerItemCount(item.count)
            tes3mp.SetContainerItemCharge(item.charge)
            tes3mp.AddContainerItem()
        end
    end
    
    packetBuilder.AddObjectPlace(uniqueIndex, object)
    tes3mp.SendObjectPlace(forEveryone)
    tes3mp.SendObjectScale(forEveryone)
    
    if object.inventory then 
        tes3mp.SendContainer(forEveryone) 
    end
    
    LoadedCells[cellDescription]:Save()
end

local function sendTransform(pid, cell, uid, object, moved, rotated, scaled)
    local ref, mp = uid:match("^(%d+)%-(%d+)$")
    if not ref then return end
    local location = object.location
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(cell)
    tes3mp.SetObjectRefNum(tonumber(ref))
    tes3mp.SetObjectMpNum(tonumber(mp))
    tes3mp.SetObjectRefId(object.refId)
    if moved then tes3mp.SetObjectPosition(location.posX, location.posY, location.posZ) end
    if rotated then tes3mp.SetObjectRotation(location.rotX, location.rotY, location.rotZ) end
    if scaled then tes3mp.SetObjectScale(object.scale) end
    tes3mp.AddObject()
    if moved then tes3mp.SendObjectMove(true, false) end
    if rotated then tes3mp.SendObjectRotate(true, false) end
    if scaled then tes3mp.SendObjectScale(true, false) end
end

function DecorateScript.showMainGUI(pid)
    local currentCell = tes3mp.GetCell(pid)
    
    -- Если игрок в торговой ячейке — разрешаем перемещение без проверки дома
    if currentCell == tradeCell then
        local pname = GetName(pid)
        local selected = playerSelectedObject[pname]
        local object = getMovableObject(pid, currentCell, selected)
        local message = ""
        
        if object then
            local scale = object.scale or 1.0
            message = color.Green .. "Предмет выбран\n\n" .. color.Red .. "Контейнеры при перемещении будут ОЧИЩЕНЫ:\n\n" ..
                     color.White .. "Размер: " .. color.Yellow .. scale .. "\n" ..
                     color.White .. "Позиция: " .. color.Yellow .. math.floor(object.location.posX) .. ", " .. math.floor(object.location.posY) .. ", " .. math.floor(object.location.posZ)
        else
            message = color.Red .. "Предмет не выбран (Содержимое контейнера удалится) \n" ..
                     color.White .. "Разместите предмет и используйте /dh"
        end
        
        tes3mp.CustomMessageBox(pid, config.MainId, message, trad.optMain)
        return
    end
    
    -- Старая логика для обычных домов (требуется нахождение в своём доме)
    local kanaHousing = require("custom.kanaHousing")
    local houseName = kanaHousing.GetIsInHouse(pid)
    if houseName and kanaHousing.GetHouseOwnerName(houseName) then
        local pname = GetName(pid)
        
        if canDecorateHere(pid, currentCell) and not playersTab[pname] then
            local selected = playerSelectedObject[pname]
            local object = getMovableObject(pid, currentCell, selected)
            if not object then
                selected = kanaHousing.GetNearestPlacedItem(pid, currentCell)
                DecorateScript.SetSelectedObject(pid, selected)
                object = getMovableObject(pid, currentCell, selected)
            end
            local message = ""
            
            if object then
                local scale = object.scale or 1.0
                message = color.Green .. "Предмет выбран\n\n" .. color.Red .. "Контейнеры при перемещении будут ОЧИЩЕНЫ:\n\n" ..
                         color.White .. "Размер: " .. color.Yellow .. scale .. "\n" ..
                         color.White .. "Позиция: " .. color.Yellow .. math.floor(object.location.posX) .. ", " .. math.floor(object.location.posY) .. ", " .. math.floor(object.location.posZ)
            else
                message = color.Red .. "Предмет не выбран (Содержимое контейнера удалится) \n" ..
                         color.White .. "Разместите предмет и используйте /dh"
            end
            
            tes3mp.CustomMessageBox(pid, config.MainId, message, trad.optMain)
        end
    else
        tes3mp.MessageBox(pid, -1, "Команда доступна только в вашем доме")
    end
end

local function showMoveGUI(pid)
    local pname = GetName(pid)
    local selected = playerSelectedObject[pname]
    local object = SafeGetObject(selected, tes3mp.GetCell(pid))
    local message = ""
    
    if object then
        local posX = math.floor(object.location.posX * 100 + 0.5) / 100
        local posY = math.floor(object.location.posY * 100 + 0.5) / 100
        local posZ = math.floor(object.location.posZ * 100 + 0.5) / 100
        message = color.Warning .. "Перемещение кнопками, шаг" .. color.Yellow .. " 10" .. color.Warning .. ".\n\n"
        message = message .. "Текущие координаты:\n"
        message = message .. "X: " .. color.Yellow .. posX .. color.Warning .. "\n"
        message = message .. "Y: " .. color.Yellow .. posY .. color.Warning .. "\n"
        message = message .. "Z: " .. color.Yellow .. posZ .. color.Warning .. "\n"
    else
        message = color.Warning .. "Предмет для перемещения отсутствует.\n" .. color.Red .. "КОНТЕЙНЕР БУДЕТ ОЧИЩЕН! .\n\n"
    end
    tes3mp.CustomMessageBox(pid, config.MoveId, message, "Вверх;Вниз;Влево;Вправо;Вперед;Назад;Закрыть")
end

local function showRotateGUI(pid)
    local pname = GetName(pid)
    local selected = playerSelectedObject[pname]
    local object = SafeGetObject(selected, tes3mp.GetCell(pid))
    local message = ""
    
    if object then
        local rotX = math.floor(math.deg(object.location.rotX) * 100 + 0.5) / 100
        local rotY = math.floor(math.deg(object.location.rotY) * 100 + 0.5) / 100
        local rotZ = math.floor(math.deg(object.location.rotZ) * 100 + 0.5) / 100
        message = color.Warning .. "Вращение кнопками, шаг" .. color.Yellow .. " 10" .. color.Warning .. " градусов.\n\n"
        message = message .. "Текущие углы:\n"
        message = message .. "X: " .. color.Yellow .. rotX .. color.Warning .. "°\n"
        message = message .. "Y: " .. color.Yellow .. rotY .. color.Warning .. "°\n"
        message = message .. "Z: " .. color.Yellow .. rotZ .. color.Warning .. "°\n"
    else
        message = color.Warning .. "Предмет для вращения отсутствует.\n" .. color.Red .. "КОНТЕЙНЕР БУДЕТ ОЧИЩЕН!.\n\n"
    end
    tes3mp.CustomMessageBox(pid, config.RotateMoveId, message, "Вперед;Назад;Влево;Вправо;Против часовой;По часовой;Закрыть")
end

local function showAdjustGUI(pid)
    local pname = GetName(pid)
    local selected = playerSelectedObject[pname]
    local object = SafeGetObject(selected, tes3mp.GetCell(pid))
    local message = ""
    
    if object then
        local posX = math.floor(object.location.posX * 100 + 0.5) / 100
        local posY = math.floor(object.location.posY * 100 + 0.5) / 100
        local posZ = math.floor(object.location.posZ * 100 + 0.5) / 100
        message = color.Warning .. "Изменение положения по координатам:\n\n"
        message = message .. "X: " .. color.Yellow .. posX .. color.Warning .. "\n"
        message = message .. "Y: " .. color.Yellow .. posY .. color.Warning .. "\n"
        message = message .. "Z: " .. color.Yellow .. posZ .. color.Warning .. "\n"
    else
        message = color.Warning .. "Предмет отсутствует.\n" .. color.Red .. "КОНТЕЙНЕР БУДЕТ ОЧИЩЕН! .\n\n"
    end
    tes3mp.CustomMessageBox(pid, config.AdjustId, message, "Сдвинуть вперед/назад;Сдвинуть вправо/влево;Сдвинуть вверх/вниз;Закрыть")
end

local function showPromptGUI(pid)
    local message = color.Warning .. "[" .. (playerCurrentMode[GetName(pid)] or "") .. "] - Введите значение:"
    tes3mp.InputDialog(pid, config.PromptId, message, "")
end

local function onEnterPrompt(pid, data)
    local cell = tes3mp.GetCell(pid)
    local pname = GetName(pid)
    local mode = playerCurrentMode[pname]
    data = tonumber(data) or 0
    if data ~= data or math.abs(data) == math.huge then return false end
    local uid = playerSelectedObject[pname]
    local object = getMovableObject(pid, cell, uid)
    
    if not object then
        tes3mp.MessageBox(pid, -1, color.Red .. "Предмет не выбран.  КОНТЕЙНЕР БУДЕТ ОЧИЩЕН!.")
        return false
    end
    
    local scaling = object.scale or 1
    local location = object.location
    local x, y, z = location.posX, location.posY, location.posZ
    local rx, ry, rz = location.rotX, location.rotY, location.rotZ
    
    if mode == trad.rotx then
        local curDegrees = math.deg(object.location.rotX)
        local newDegrees = (curDegrees + data) % 360
        object.location.rotX = math.rad(newDegrees)
    elseif mode == trad.roty then
        local curDegrees = math.deg(object.location.rotY)
        local newDegrees = (curDegrees + data) % 360
        object.location.rotY = math.rad(newDegrees)
    elseif mode == trad.rotz then
        local curDegrees = math.deg(object.location.rotZ)
        local newDegrees = (curDegrees + data) % 360
        object.location.rotZ = math.rad(newDegrees)
    elseif mode == trad.movn then
        object.location.posY = object.location.posY + data
    elseif mode == trad.move then
        object.location.posX = object.location.posX + data
    elseif mode == trad.movup then
        object.location.posZ = object.location.posZ + data
    elseif mode == trad.up then
        object.location.posZ = object.location.posZ + 10
    elseif mode == trad.down then
        object.location.posZ = object.location.posZ - 10
    elseif mode == trad.east then
        object.location.posX = object.location.posX + 10
    elseif mode == trad.west then
        object.location.posX = object.location.posX - 10
    elseif mode == trad.north then
        object.location.posY = object.location.posY + 10
    elseif mode == trad.sud then
        object.location.posY = object.location.posY - 10
    elseif mode == trad.bigger then
        if scaling < 1.5 then object.scale = scaling + 0.1 end
    elseif mode == trad.Lower then
        if scaling > 0.6 then object.scale = scaling - 0.1 end
    end
    
    local moved = x ~= location.posX or y ~= location.posY or z ~= location.posZ
    local rotated = rx ~= location.rotX or ry ~= location.rotY or rz ~= location.rotZ
    local scaled = scaling ~= (object.scale or 1)
    if not moved and not rotated and not scaled then return end
    LoadedCells[cell]:Save()
    if (moved and not tes3mp.SendObjectMove) or (rotated and not tes3mp.SendObjectRotate) or
        (scaled and not tes3mp.SendObjectScale) then
        ResendPlace(pid, uid, cell, true)
    else
        sendTransform(pid, cell, uid, object, moved, rotated, scaled)
    end
end

local dragSessions = {}
local function finishDrag(pid, disconnecting)
    local d = dragSessions[pid]
    if not d or not d.active then return end
    local player, name, cell, dirty = d.player, d.name, d.cell, d.dirty
    d.active, d.dirty = false, false
    d.player, d.name, d.cell, d.uid, d.last = nil, nil, nil, nil, nil
    tes3mp.StopTimer(d.timer)
    playersTab[name] = nil
    if dirty and LoadedCells[cell] then LoadedCells[cell]:Save() end
    if not disconnecting and Players[pid] == player then
        logicHandler.RunConsoleCommandOnPlayer(pid, "tb", false)
    end
end

function StartDrop(pid)
    local d = dragSessions[pid]
    if not d or not d.active then return end
    if Players[pid] ~= d.player or not d.player:IsLoggedIn() or tes3mp.GetCell(pid) ~= d.cell then
        finishDrag(pid); return
    end
    DecorateScript.moveObject(pid)
end

local function beginDrag(pid)
    local name = GetName(pid)
    local d = dragSessions[pid]
    if d and d.active then finishDrag(pid) end
    if not d then
        local timer = tes3mp.CreateTimerEx("StartDrop", 150, "i", pid)
        if type(timer) ~= "number" or timer < 0 then return false end
        d = { timer = timer }
        dragSessions[pid] = d
    end
    d.player, d.name, d.cell = Players[pid], name, tes3mp.GetCell(pid)
    d.uid, d.active, d.dirty, d.polls = playerSelectedObject[name], true, false, 0
    d.last = nil
    playersTab[name] = true
    logicHandler.RunConsoleCommandOnPlayer(pid, "tb", false)
    tes3mp.RestartTimer(d.timer, 100)
    return true
end

function DecorateScript.moveObject(pid)
    local d = dragSessions[pid]
    if not d or not d.active or Players[pid] ~= d.player then return end
    local object = getMovableObject(pid, d.cell, d.uid)
    if not object or not object.location then finishDrag(pid); return end
    local az, ax = tes3mp.GetRotZ(pid), tes3mp.GetRotX(pid)
    local x = 200 * math.sin(az) + tes3mp.GetPosX(pid)
    local y = 200 * math.cos(az) + tes3mp.GetPosY(pid)
    local z = math.max(tes3mp.GetPosZ(pid), 200 * math.sin(-ax) + tes3mp.GetPosZ(pid) + 100)
    local l = object.location
    local rx, ry, rz = l.rotX or 0, l.rotY or 0, l.rotZ or 0
    local draw = tes3mp.GetDrawState(pid)
    if draw == 1 then rz = (rz + math.rad(0.5)) % (2 * math.pi)
    elseif draw == 2 then rx = (rx + math.rad(0.5)) % (2 * math.pi) end
    local last = d.last
    local moved = not last or math.abs(x-last[1]) > 0.05 or math.abs(y-last[2]) > 0.05 or math.abs(z-last[3]) > 0.05
    local rotated = not last or rx ~= last[4] or ry ~= last[5] or rz ~= last[6]
    if moved or rotated then
        l.posX, l.posY, l.posZ, l.rotX, l.rotY, l.rotZ = x, y, z, rx, ry, rz
        sendTransform(pid, d.cell, d.uid, object, moved, rotated, false)
        d.last, d.dirty = {x,y,z,rx,ry,rz}, true
    end
    d.polls = d.polls + 1
    -- Bounded persistence (2 s), plus an immediate final save; no disk write per tick.
    if d.dirty and d.polls % 20 == 0 then LoadedCells[d.cell]:Save(); d.dirty = false end
    if tes3mp.GetSneakState(pid) then
        tes3mp.MessageBox(pid,-1,trad.placeobjet); finishDrag(pid)
    else tes3mp.RestartTimer(d.timer,100) end
end

customEventHooks.registerValidator("OnPlayerDisconnect", function(_, pid)
    local name = GetName(pid)
    -- Keep the native timer slot reusable for the next connection on this PID.
    finishDrag(pid, true)
    playerSelectedObject[name], playerCurrentMode[name], playersTab[name] = nil, nil, nil
    playerViewOptions[name], playerViewChoice[name] = nil, nil
    playerInventoryOptions[name], playerInventoryChoice[name], playerBuyOptions[name] = nil, nil, nil
end)
customEventHooks.registerHandler("OnPlayerDisconnect", function(_, pid) finishDrag(pid, true) end)
customEventHooks.registerHandler("OnPlayerCellChange", function(_,pid) finishDrag(pid) end)
customEventHooks.registerHandler("OnServerExit", function()
    for pid, session in pairs(dragSessions) do
        finishDrag(pid, true)
        if tes3mp.FreeTimer then tes3mp.FreeTimer(session.timer) end
        dragSessions[pid] = nil
    end
end)

function DecorateScript.OnGUIAction(eventStatus, pid, idGui, data)
    if idGui < config.MainId or idGui > config.PromptId then return end
    if eventStatus and (eventStatus.validDefaultHandler == false or eventStatus.btwSecurityBlocked) then return end
    if not canDecorateHere(pid, tes3mp.GetCell(pid)) then return end
    local pname = GetName(pid)
    if idGui ~= config.PromptId then data = tonumber(data); if data == nil or data < 0 then return end end
    
    if idGui == config.MainId then
        if data == 0 then showMoveGUI(pid)
        elseif data == 1 then showRotateGUI(pid)
        elseif data == 2 then showAdjustGUI(pid)
        elseif data == 3 then 
            playerCurrentMode[pname] = trad.rotx
            showPromptGUI(pid)
        elseif data == 4 then
            local selected = playerSelectedObject[pname]
            local object = getMovableObject(pid, tes3mp.GetCell(pid), selected)
            if object and beginDrag(pid) then
                tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Используй CTRL чтобы положить предмет, F/R чтобы вращать.\n", false)
            end
        elseif data == 5 then
            playerCurrentMode[pname] = trad.bigger
            onEnterPrompt(pid, 0)
            DecorateScript.showMainGUI(pid)
        elseif data == 6 then
            playerCurrentMode[pname] = trad.Lower
            onEnterPrompt(pid, 0)
            DecorateScript.showMainGUI(pid)
        end
    elseif idGui == config.MoveId then
        if data == 0 then 
            playerCurrentMode[pname] = trad.up
            onEnterPrompt(pid, 0)
        elseif data == 1 then 
            playerCurrentMode[pname] = trad.down
            onEnterPrompt(pid, 0)
        elseif data == 2 then 
            playerCurrentMode[pname] = trad.west
            onEnterPrompt(pid, 0)
        elseif data == 3 then 
            playerCurrentMode[pname] = trad.east
            onEnterPrompt(pid, 0)
        elseif data == 4 then 
            playerCurrentMode[pname] = trad.north
            onEnterPrompt(pid, 0)
        elseif data == 5 then 
            playerCurrentMode[pname] = trad.sud
            onEnterPrompt(pid, 0)
        end
        if data == 6 then DecorateScript.showMainGUI(pid) else showMoveGUI(pid) end
    elseif idGui == config.RotateMoveId then
        if data == 0 then 
            playerCurrentMode[pname] = trad.rotx
            onEnterPrompt(pid, 10)
        elseif data == 1 then 
            playerCurrentMode[pname] = trad.rotx
            onEnterPrompt(pid, -10)
        elseif data == 2 then 
            playerCurrentMode[pname] = trad.roty
            onEnterPrompt(pid, 10)
        elseif data == 3 then 
            playerCurrentMode[pname] = trad.roty
            onEnterPrompt(pid, -10)
        elseif data == 4 then 
            playerCurrentMode[pname] = trad.rotz
            onEnterPrompt(pid, 10)
        elseif data == 5 then 
            playerCurrentMode[pname] = trad.rotz
            onEnterPrompt(pid, -10)
        end
        if data == 6 then DecorateScript.showMainGUI(pid) else showRotateGUI(pid) end
    elseif idGui == config.AdjustId then
        if data == 0 then playerCurrentMode[pname] = trad.movn
        elseif data == 1 then playerCurrentMode[pname] = trad.move
        elseif data == 2 then playerCurrentMode[pname] = trad.movup
        end
        if data ~= 3 then showPromptGUI(pid) else DecorateScript.showMainGUI(pid) end
    elseif idGui == config.PromptId then
        if data ~= nil and data ~= "" and tonumber(data) then onEnterPrompt(pid, data) end
        DecorateScript.showMainGUI(pid)
    end
    
    return eventStatus
end

function FurnitureSystem.OnGUIAction(eventStatus, pid, idGui, data)
    if idGui < config.FurnGUI or idGui > config.ViewOptionsGUI then return end
    data = tonumber(data); if data == nil or data < 0 then return end
    
    if idGui == config.FurnGUI then
        if data == 0 then FurnitureSystem.ShowBuyMenu(pid)
        elseif data == 1 then FurnitureSystem.ShowInventoryMenu(pid)
        elseif data == 2 then FurnitureSystem.ShowViewMenu(pid)
        end
    elseif idGui == config.BuyGUI then 
        FurnitureSystem.OnBuyChoice(pid, data)
    elseif idGui == config.InventoryGUI then 
        FurnitureSystem.OnInventoryChoice(pid, data)
    elseif idGui == config.InventoryOptionsGUI then
        if data == 0 then FurnitureSystem.OnInventoryPlace(pid)
        elseif data == 1 then FurnitureSystem.OnInventorySell(pid)
        end
    elseif idGui == config.ViewGUI then 
        FurnitureSystem.OnViewChoice(pid, data)
    elseif idGui == config.ViewOptionsGUI then
        if data == 0 then FurnitureSystem.OnViewSelect(pid)
        elseif data == 1 then FurnitureSystem.OnViewPutAway(pid)
        elseif data == 2 then FurnitureSystem.OnViewSell(pid)
        end
    end
    
    return eventStatus
end

local decorateIgnoredRefIds = {
    ["gold_005"]="dummy",
    ["gold_001"]="reward",
    ["clas_pieces"]="reward",
    ["w_wave_orb"]="reward",
    ["arm_orb"]="reward",
    ["aaa_nerevar_fallen_39_2"]="reward",
}

function DecorateScript.OnObjectPlace(eventStatus, pid, cellDescription, objects)
    if eventStatus and (eventStatus.validDefaultHandler == false or eventStatus.btwSecurityBlocked) then return end
    local cell = LoadedCells and LoadedCells[cellDescription]
    if not cell or not cell.data or not cell.data.objectData then return eventStatus end
    local bestUid, bestMp
    for uid in pairs(objects or {}) do
        local obj = cell.data.objectData[uid]
        if obj and obj.refId and not decorateIgnoredRefIds[obj.refId] then
            local _, mp = uid:match("^(%d+)%-(%d+)$"); mp = tonumber(mp) or -1
            if not bestMp or mp > bestMp then bestUid, bestMp = uid, mp end
        end
    end
    if bestUid then DecorateScript.SetSelectedObject(pid, bestUid) end
    return eventStatus
end

function DecorateScript.OnPlayerCellChange(eventStatus, pid, playerPacket, previousCellDescription)
    playerSelectedObject[GetName(pid)] = nil
    if playersTab[GetName(pid)] then
        logicHandler.RunConsoleCommandOnPlayer(pid, "tb", false)
        playersTab[GetName(pid)] = nil
    end
    return eventStatus
end

function FurnitureSystem.OnServerPostInit(eventStatus)
    InitializeFurnitureCache() -- Инициализируем кэш первым делом
    EnsureFurnitureData()
    EnsureContainerData()
    return eventStatus
end

customEventHooks.registerHandler("OnServerPostInit", FurnitureSystem.OnServerPostInit)
customEventHooks.registerHandler("OnGUIAction", FurnitureSystem.OnGUIAction)
customEventHooks.registerHandler("OnGUIAction", DecorateScript.OnGUIAction)
customEventHooks.registerHandler("OnObjectPlace", DecorateScript.OnObjectPlace)
customEventHooks.registerHandler("OnPlayerCellChange", DecorateScript.OnPlayerCellChange)
customEventHooks.registerHandler("OnContainer", OnContainerHandler)
customCommandHooks.registerCommand("мебель", FurnitureSystem.ShowMainMenu)
customCommandHooks.registerCommand("furniture", FurnitureSystem.ShowMainMenu)
customCommandHooks.registerCommand("dh", DecorateScript.showMainGUI)

customCommandHooks.registerCommand("savecontainers", function(pid)
    local cell = tes3mp.GetCell(pid)
    local placed = getPlaced(cell)
    local savedCount = 0
    
    for refIndex, data in pairs(placed) do
        if IsFurnitureContainer(data.refId) then
            local objectData = GetObject(refIndex, cell)
            if objectData and objectData.inventory then
                UpdateContainerInventory(cell, refIndex, data.refId, objectData.inventory)
                savedCount = savedCount + 1
            end
        end
    end
end)

showFurGUI = FurnitureSystem.ShowMainMenu

return {
    Furniture = FurnitureSystem,
    Decorate = DecorateScript
}
