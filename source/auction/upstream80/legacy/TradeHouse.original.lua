-------------------
-- CONFIGURATION --
-------------------
local DecorateScript = require("custom.DecorateScript").Decorate

local cfg = {
    MainGUI = 070223,
    InvGUI = 070224,
    BuyGUI = 070225,
    StkGUI = 070226,
    BuyOptionsGUI = 070227,
    StkOptionsGUI = 070228,
    EditPriceGUI = 070229,
    CurrencyChoiceGUI = 070230,
    PhysicalItemGUI = 070231,
    PhysicalPriceGUI = 070232,
    ConfirmBuyGUI = 070233,
    QuantityGUI = 070234,
    ReturnMenu = "",
    allowedCell = "Balmora, Dralasa Nithryon: Pawnbroker"
}

disallowedDropCells = { "Dark Nebula Chamber", "Twilight Test" }

-- ========== ЗАКЛИНАНИЯ ТОРГОВЛИ (Tiers) ==========
local tradeTierBonuses = {
    ["trade_tier_1"] = 2,
    ["trade_tier_2"] = 3,
    ["trade_tier_3"] = 4,
    ["trade_tier_4"] = 5,
    ["trade_tier_5"] = 6,
    ["trade_tier_6"] = 7,
    ["trade_tier_7"] = 8,
    ["trade_tier_8"] = 8,
    ["trade_tier_9"] = 10,
    ["trade_tier_10"] = 11
}

local function GetMaxItems(pid)
    local baseLimit = 1
    local player = Players[pid]
    if not player or not player.data or not player.data.spellbook then return baseLimit end
    local spellbook = player.data.spellbook
    local bestBonus = 0
    for spellId, bonus in pairs(tradeTierBonuses) do
        if tableHelper.containsValue(spellbook, spellId) and bonus > bestBonus then
            bestBonus = bonus
        end
    end
    return baseLimit + bestBonus
end

----------------
-- TRADUCTION --
----------------
local trad = {
    MaxItemBuy = "Вы достигли максимального количества предметов на продажу: ",
    MaxItemStock = "Вы достигли максимального количества предметов на складе: ",
    NoGold = "У вас нет необходимой валюты.\n",
    NoBuy = "Вы не можете позволить себе этот предмет.\n",
    MainMenu = color.SkyBlue .. "ДОБРО ПОЖАЛОВАТЬ В ТОРГОВЫЙ ДОМ.\n\n"
        .. color.Red .. " ВАЖНО: Не выкладывайте предметы из инвентаря на пол — они БУДУТ УДАЛЕНЫ! Используйте только меню " .. color.Yellow .. "/trade" .. color.SkyBlue .. ".\n\n"
        .. color.SkyBlue .. "\nИнвентарь:\n" .. color.White .. "просмотр предметов в инвентаре.\n\n"
        .. color.SkyBlue .. "Магазин:\n" .. color.White .. "показать предметы на продажу.\n\n"
        .. color.SkyBlue .. "Склад:\n" .. color.White .. "список ваших ожидающих предметов.\n",
    MainChoice = "Инвентарь;Магазин;Склад;Назад;Закрыть",
    Count = " | Количество : ",
    SelectWait = "Выберите предмет, который хотите выставить на склад.\n",
    SelectBuy = "Выберите предмет, который хотите купить или забрать.\n",
    BuyTime = "\n Продаж активных : ",
    Return = "* Назад *\n",
    Item = "Предмет : ",
    BuyOptionChoice = "Купить/Забрать;Назад",
    BuyByPlayer = "Этот предмет только что купил другой игрок.\n",
    Price = " | Цена : ",
    SelectStock = "Выберите предмет на складе для редактирования.\n",
    Stock = "Склад : ",
    SelectStockChoice = "Изменить цену;Продать;Вернуть в инвентарь;Назад",
    NewPrice = "Введите новую цену : ",
    WrongCell = "Торговля возможна только в Торговом доме!\n",
    SetPrice = "Установить цену",
    ClearPrice = "Снять цену",
    BuyItem = "Купить",
    TakeBack = "Забрать",
    Exit = "Выход",
    PricePrompt = "Введите цену для предмета:",
    OwnerCantBuy = "Вы не можете купить свой собственный предмет.\n",
    ConfirmPurchase = "Купить %s (Количество: %d) за %d %s?\n",
    Yes = "Да",
    No = "Нет",
    PurchaseCancelled = "Покупка отменена.\n",
    PurchaseSuccess = "Вы купили %s (Количество: %d) за %d %s.\n",
    ItemAlreadySold = "Этот предмет уже куплен.\n",
    ItemTakenBack = "Вы забрали свой предмет обратно.\n",
    ChooseCurrency = "Что вы хотите получить за предмет:",
    CurrencyLabel = " | Валюта : ",
    EnterQuantity = "Введите количество (макс. %d):",
}

-- ========== СПИСОК ВАЛЮТ ==========
local currencies = {
    { id = "gold_001",                name = "Дрейков" },
    { id = "clas_pieces",             name = "Обрывков двемеров" },
    { id = "w_wave_orb",              name = "Золотых сфер" },
	{ id = "arm_orb",                 name = "Кристалл магии" },
    { id = "aaa_nerevar_fallen_39_2", name = "Сфер испытаний" }
}

-- ========== ПЕРЕВОД НАЗВАНИЙ ПРЕДМЕТОВ ==========
local itemNameLookupFile = "custom/MarketPlace/itemNamesLookup.json"
local itemNameLookup = {}

-- ========== ЧЁРНЫЙ СПИСОК ПРЕДМЕТОВ + ==========
local QUESTS_ITEMS_FILE = "custom/quests_items.json"
local questItems = {}   -- set для быстрого поиска по refId

local function loadQuestItems()
    questItems = {}
    local data = jsonInterface.load(QUESTS_ITEMS_FILE)
    if data then
        for _, item in ipairs(data) do
            if item.refId then
                questItems[string.lower(item.refId)] = true
            end
        end
        tes3mp.LogMessage(enumerations.log.INFO, "[TradeHouse] Загружено квестовых предметов: " .. tableHelper.getCount(questItems))
    else
        tes3mp.LogMessage(enumerations.log.WARN, "[TradeHouse] Файл квестовых предметов не найден, создан пустой")
        jsonInterface.save(QUESTS_ITEMS_FILE, {})
    end
end

local function isQuestItem(refId)
    return questItems[refId and string.lower(refId)] == true
end

-- ========== ЧЁРНЫЙ СПИСОК ПРЕДМЕТОВ - ==========

local function loadItemNameLookup()
    local data = jsonInterface.load(itemNameLookupFile)
    if data then
        itemNameLookup = data
        tes3mp.LogMessage(enumerations.log.INFO, "[TradeHouse] Загружено переводов: " .. tableHelper.getCount(itemNameLookup))
    else
        itemNameLookup = {}
        jsonInterface.save(itemNameLookupFile, itemNameLookup)
        tes3mp.LogMessage(enumerations.log.WARN, "[TradeHouse] Файл переводов не найден, создан пустой")
    end
end

local function getItemDisplayName(refId)
    return itemNameLookup[refId] or refId
end

local function getCurrencyName(currencyId)
    for _, c in ipairs(currencies) do
        if c.id == currencyId then return c.name end
    end
    return currencyId
end

local function getPlayerCurrencyAmount(pid, currencyId)
    local inv = Players[pid].data.inventory
    for _, item in pairs(inv) do
        if item.refId == currencyId then
            return item.count or 0
        end
    end
    return 0
end

local function removeCurrencyFromPlayer(pid, currencyId, amount)
    local inv = Players[pid].data.inventory
    for i, item in pairs(inv) do
        if item.refId == currencyId then
            if item.count >= amount then
                item.count = item.count - amount
                if item.count <= 0 then
                    inv[i] = nil
                end
                Players[pid]:QuicksaveToDrive()
                Players[pid]:LoadInventory()
                return true
            else
                return false
            end
        end
    end
    return false
end

local function addCurrencyToPlayer(targetName, currencyId, amount)
    local pid = nil
    for p, player in pairs(Players) do
        if string.lower(player.accountName) == string.lower(targetName) then
            pid = p
            break
        end
    end
    if pid and Players[pid]:IsLoggedIn() then
        local inv = Players[pid].data.inventory
        local found = false
        for i, item in pairs(inv) do
            if item.refId == currencyId then
                item.count = (item.count or 0) + amount
                found = true
                break
            end
        end
        if not found then
            table.insert(inv, { refId = currencyId, count = amount, charge = -1 })
        end
        Players[pid]:QuicksaveToDrive()
        Players[pid]:LoadInventory()
    else
        local accountName = fileHelper.fixFilename(targetName)
        local accountFile = tes3mp.GetCaseInsensitiveFilename(tes3mp.GetModDir() .. "/player/", accountName .. ".json")
        if accountFile ~= "invalid" then
            local playerData = jsonInterface.load("player/" .. accountFile)
            local found = false
            for i, item in pairs(playerData.inventory) do
                if item.refId == currencyId then
                    item.count = (item.count or 0) + amount
                    found = true
                    break
                end
            end
            if not found then
                table.insert(playerData.inventory, { refId = currencyId, count = amount, charge = -1 })
            end
            local config = require("config")
            jsonInterface.save("player/" .. accountFile, playerData, config.playerKeyOrder)
        end
    end
end

--------------
-- VARIABLE --
--------------
local playerInventoryOptions = {}
local playerBuyOptions = {}
local playerStockOptions = {}
local playerStockChoice = {}
local HdvList = {}
local HdvInv = {}
local ItemPrices = {}
local SELECTED = {}
local pendingPurchase = {}
local tempCurrencyChoice = {}

-- ========== ОПРЕДЕЛЕНИЕ МЕБЕЛИ ==========
local furnitureRefIds = {}
local function isFurnitureItem(refId)
    if not refId then return false end
    return furnitureRefIds[refId] == true
end

local function loadFurnitureList()
    local decorate = package.loaded["custom.DecorateScript"]
    if decorate and decorate.furnitureRefIds then
        furnitureRefIds = decorate.furnitureRefIds
    elseif _G.furnitureRefIds then
        furnitureRefIds = _G.furnitureRefIds
    else
        furnitureRefIds = {}
    end
end

--------------
-- БАЗОВЫЕ ФУНКЦИИ --
--------------
local function GetName(pid)
    return string.lower(Players[pid].accountName)
end

local function SaveHdvInv()
    jsonInterface.save("custom/MarketPlace/HdvInv.json", HdvInv)
end

local function SaveHdvList()
    jsonInterface.save("custom/MarketPlace/HdvList.json", HdvList)
end

local function LoadHdvList()
    HdvList = jsonInterface.load("custom/MarketPlace/HdvList.json")
    if HdvList == nil then
        HdvList = {}
        SaveHdvList()
    end
end

local function LoadHdvInv()
    HdvInv = jsonInterface.load("custom/MarketPlace/HdvInv.json")
    if HdvInv == nil then
        HdvInv = {}
        SaveHdvInv()
    end
end

local function SaveItemPrices()
    jsonInterface.save("custom/MarketPlace/ItemPrices.json", ItemPrices)
end

local function LoadItemPrices()
    ItemPrices = jsonInterface.load("custom/MarketPlace/ItemPrices.json")
    if ItemPrices == nil then
        ItemPrices = {}
        SaveItemPrices()
    end
    -- Автоматическое исправление цен (преобразование в число)
    local fixed = false
    for cell, items in pairs(ItemPrices) do
        for idx, data in pairs(items) do
            if data.price then
                local num = tonumber(data.price)
                if num and num ~= data.price then
                    data.price = num
                    fixed = true
                end
            end
        end
    end
    if fixed then
        SaveItemPrices()
        tes3mp.LogMessage(enumerations.log.INFO, "[TradeHouse] Исправлены цены в ItemPrices.json")
    end
end

-- Управление ценами (с валютой)
local function setItemPrice(cell, uniqueIndex, price, owner, currency)
    price = tonumber(price) or 0
    if price > 0 then
        local pid = nil
        for p, player in pairs(Players) do
            if string.lower(player.accountName) == owner then
                pid = p
                break
            end
        end
        if pid then
            local currentCount = 0
            if ItemPrices[cell] then
                for _, data in pairs(ItemPrices[cell]) do
                    if data.owner == owner and data.price > 0 then
                        currentCount = currentCount + 1
                    end
                end
            end
            local maxItems = GetMaxItems(pid)
            if currentCount >= maxItems then
                tes3mp.SendMessage(pid, color.SkyBlue .. string.format("Вы не можете выставить больше %d предметов на продажу (текущий лимит).\n", maxItems) .. color.Default, false)
                return false
            end
        end
    end
    if not ItemPrices[cell] then ItemPrices[cell] = {} end
    ItemPrices[cell][uniqueIndex] = { price = price, owner = owner, currency = currency }
    SaveItemPrices()
    return true
end

local function getItemPrice(cell, uniqueIndex)
    local data = ItemPrices[cell] and ItemPrices[cell][uniqueIndex]
    if data then
        return tonumber(data.price) or 0
    end
    return nil
end

local function getItemOwner(cell, uniqueIndex)
    if ItemPrices[cell] and ItemPrices[cell][uniqueIndex] then
        return ItemPrices[cell][uniqueIndex].owner
    end
    return nil
end

local function getItemCurrency(cell, uniqueIndex)
    if ItemPrices[cell] and ItemPrices[cell][uniqueIndex] then
        return ItemPrices[cell][uniqueIndex].currency or "gold_001"
    end
    return "gold_001"
end

local function clearItemPrice(cell, uniqueIndex)
    if ItemPrices[cell] and ItemPrices[cell][uniqueIndex] then
        ItemPrices[cell][uniqueIndex] = nil
        if next(ItemPrices[cell]) == nil then
            ItemPrices[cell] = nil
        end
        SaveItemPrices()
    end
end

-- Регистрация нового предмета
local function registerDroppedItem(pid, cell, uniqueIndex, refId, count)
    -- Запрет квестовых предметов
    if isQuestItem(refId) then
        tes3mp.SendMessage(pid, color.Red .. "Этот предмет нельзя размещать в торговом зале.\n" .. color.Default, false)
        return false
    end
    if isFurnitureItem(refId) then
        return false
    end
    local owner = GetName(pid)
    setItemPrice(cell, uniqueIndex, 0, owner, "gold_001")
    return true
end

local function addItemToPlayer(pid, refId, count)
    local itemLoc = inventoryHelper.getItemIndex(Players[pid].data.inventory, refId, -1)
    if itemLoc then
        Players[pid].data.inventory[itemLoc].count = Players[pid].data.inventory[itemLoc].count + count
    else
        table.insert(Players[pid].data.inventory, { refId = refId, count = count, charge = -1 })
    end
    Players[pid]:QuicksaveToDrive()
    Players[pid]:LoadInventory()
end

local function removePhysicalItem(cell, uniqueIndex)
    local needUnload = false
    if not LoadedCells[cell] then
        logicHandler.LoadCell(cell)
        needUnload = true
    end
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(-1)
    tes3mp.SetObjectListCell(cell)
    local splitIdx = uniqueIndex:split("-")
    tes3mp.SetObjectRefNum(splitIdx[1])
    tes3mp.SetObjectMpNum(splitIdx[2])
    tes3mp.AddObject()
    tes3mp.SendObjectState(true)
    if LoadedCells[cell] then
        LoadedCells[cell]:DeleteObjectData(uniqueIndex)
    end
    clearItemPrice(cell, uniqueIndex)
    if needUnload then
        logicHandler.UnloadCell(cell)
    end
end

local function takeBackPhysicalItem(pid, cell, uniqueIndex)
    local priceData = ItemPrices[cell] and ItemPrices[cell][uniqueIndex]
    if not priceData or priceData.owner ~= GetName(pid) then
        tes3mp.SendMessage(pid, color.SkyBlue .. "Вы не можете забрать этот предмет.\n" .. color.Default, false)
        return
    end
    local obj = LoadedCells[cell].data.objectData[uniqueIndex]
    if not obj then return end
    addItemToPlayer(pid, obj.refId, obj.count or 1)
    removePhysicalItem(cell, uniqueIndex)
    tes3mp.SendMessage(pid, color.SkyBlue .. trad.ItemTakenBack .. color.Default, false)
    tes3mp.PlaySpeech(pid, "Close.wav")
end

-- ========== ФУНКЦИИ ДЛЯ СКЛАДА И ВИТРИНЫ ==========
local function getAvailablePlayerInventoryStock(pid)
    local options = {}
    for _, item in pairs(Players[pid].data.inventory) do
        if item and item.refId ~= "" then
            table.insert(options, item)
        end
    end
    table.sort(options, function(a,b) return a.refId < b.refId end)
    return options
end

local function getHdvFurnitureStock(pid)
    local options = {}
    for playerName, data in pairs(HdvList) do
        for _, item in ipairs(data) do
            table.insert(options, item)
        end
    end
    table.sort(options, function(a,b) return a.refId < b.refId end)
    return options
end

local function getHdvInventoryStock(pid)
    local options = {}
    local playerName = GetName(pid)
    if not HdvInv[playerName] then return options end
    for _, item in ipairs(HdvInv[playerName]) do
        table.insert(options, item)
    end
    table.sort(options, function(a,b) return a.refId < b.refId end)
    return options
end

local function editPrice(pid, item, price, currency)
    local playerName = GetName(pid)
    local newprice = tonumber(price) or 0
    for i, v in ipairs(HdvInv[playerName]) do
        if v.refId == item.refId then
            HdvInv[playerName][i].price = newprice
            if currency then HdvInv[playerName][i].currency = currency end
            SaveHdvInv()
            break
        end
    end
end

local function addHdv(pid, item)
    local playerName = GetName(pid)
	if isQuestItem(item.refId) then
        tes3mp.SendMessage(pid, color.Red .. "Этот предмет нельзя выставлять на продажу.\n" .. color.Default, false)
        return
    end
    local maxBuy = GetMaxItems(pid)
    if not HdvInv[playerName] then return end
    local existingIndex = nil
    for i, v in ipairs(HdvInv[playerName]) do
        if v.refId == item.refId then
            existingIndex = i
            break
        end
    end
    if existingIndex and tableHelper.getCount(HdvList[playerName]) < maxBuy then
        local newItem = tableHelper.copy(HdvInv[playerName][existingIndex])
        if not HdvList[playerName] then HdvList[playerName] = {} end
        table.insert(HdvList[playerName], newItem)
        table.remove(HdvInv[playerName], existingIndex)
        SaveHdvList()
        SaveHdvInv()
    else
        tes3mp.SendMessage(pid, color.SkyBlue .. trad.MaxItemBuy .. maxBuy .. color.Default .. "\n", false)
    end
end

local function itemAdd(pid, item, count, price, currency)
    local playerName = GetName(pid)
    if not HdvInv[playerName] then HdvInv[playerName] = {} end
	if isQuestItem(item.refId) then
        tes3mp.SendMessage(pid, color.Red .. "Этот предмет нельзя выставлять на продажу.\n" .. color.Default, false)
        return
    end
    local removedCount = count
    local existingIndex = nil
    for index, slot in pairs(Players[pid].data.inventory) do
        if slot.refId == item.refId then
            existingIndex = index
            break
        end
    end
    local maxStock = GetMaxItems(pid)
    if existingIndex and tableHelper.getCount(HdvInv[playerName]) < maxStock then
        local inventoryItem = Players[pid].data.inventory[existingIndex]
        local newItem = {
            refId = inventoryItem.refId,
            displayName = getItemDisplayName(inventoryItem.refId),
            price = tonumber(price) or 0,
            currency = currency or "gold_001",
            count = removedCount,
            owner = playerName
        }
        inventoryItem.count = inventoryItem.count - removedCount
        if inventoryItem.count < 1 then
            Players[pid].data.inventory[existingIndex] = nil
        end
        local itemref = { refId = newItem.refId, count = removedCount, charge = -1, soul = "" }
        Players[pid]:QuicksaveToDrive()
        Players[pid]:LoadItemChanges({itemref}, enumerations.inventory.REMOVE)
        table.insert(HdvInv[playerName], newItem)
        SaveHdvInv()
    else
        tes3mp.SendMessage(pid, color.SkyBlue .. trad.MaxItemStock .. maxStock .. color.Default .. "\n", false)
    end
end

local function addItemPlayer(pid, item, data)
    local playerName = GetName(pid)
    local existingIndex = nil
    local existingPlayer = nil
    for targetPlayerName, slot in pairs(data) do
        for index, slotItem in ipairs(slot) do
            if slotItem.refId == item.refId and slotItem.owner == item.owner then
                existingIndex = index
                existingPlayer = targetPlayerName
                break
            end
        end
        if existingPlayer then break end
    end
    if existingIndex and existingPlayer then
        local newItem = data[existingPlayer][existingIndex]
        table.remove(data[existingPlayer], existingIndex)
        addItemToPlayer(pid, newItem.refId, newItem.count)
        SaveHdvList()
        SaveHdvInv()
    end
end

local function sellPhysicalFromStock(pid, item)
    local playerName = GetName(pid)
	if isQuestItem(item.refId) then
        tes3mp.SendMessage(pid, color.Red .. "Этот предмет нельзя выставлять на продажу.\n" .. color.Default, false)
        return
    end
    if not HdvInv[playerName] then return end
    local stockIndex = nil
    for i, v in ipairs(HdvInv[playerName]) do
        if v.refId == item.refId and v.owner == playerName then
            stockIndex = i
            break
        end
    end
    if not stockIndex then
        tes3mp.SendMessage(pid, color.SkyBlue .. "Предмет не найден на складе.\n" .. color.Default, false)
        return
    end
    local stockItem = HdvInv[playerName][stockIndex]
    local price = tonumber(stockItem.price) or 0
    if price <= 0 then
        tes3mp.SendMessage(pid, color.SkyBlue .. "Цена должна быть больше 0.\n" .. color.Default, false)
        return
    end
    local currency = stockItem.currency or "gold_001"
    
    local currentCount = 0
    local cell = cfg.allowedCell
    if ItemPrices[cell] then
        for _, data in pairs(ItemPrices[cell]) do
            if data.owner == playerName and data.price > 0 then
                currentCount = currentCount + 1
            end
        end
    end
    local maxItems = GetMaxItems(pid)
    if currentCount >= maxItems then
        tes3mp.SendMessage(pid, color.SkyBlue .. string.format("Вы не можете выложить больше %d предметов на продажу (текущий лимит).\n", maxItems) .. color.Default, false)
        return
    end
    
    table.remove(HdvInv[playerName], stockIndex)
    SaveHdvInv()
    
    local needUnload = false
    if not LoadedCells[cell] then
        logicHandler.LoadCell(cell)
        needUnload = true
    end
    local posX = tes3mp.GetPosX(pid)
    local posY = tes3mp.GetPosY(pid)
    local posZ = tes3mp.GetPosZ(pid)
    local rotX = tes3mp.GetRotX(pid)
    local rotZ = tes3mp.GetRotZ(pid)
    local location = { posX = posX, posY = posY, posZ = posZ + 10, rotX = rotX, rotY = 0, rotZ = rotZ }
    
    local objData = { refId = stockItem.refId, count = stockItem.count, charge = -1, enchantmentCharge = -1, soul = -1 }
    local uniqueIndex = logicHandler.CreateObjectAtLocation(cell, location, objData, "place")
    
    if LoadedCells[cell] and LoadedCells[cell].data.objectData[uniqueIndex] then
        if LoadedCells[cell].data.objectData[uniqueIndex].count ~= stockItem.count then
            LoadedCells[cell].data.objectData[uniqueIndex].count = stockItem.count
            LoadedCells[cell]:Save()
            for onlinePid, player in pairs(Players) do
                if player:IsLoggedIn() and player.data.location.cell == cell then
                    tes3mp.ClearObjectList()
                    tes3mp.SetObjectListPid(onlinePid)
                    tes3mp.SetObjectListCell(cell)
                    local splitIdx = uniqueIndex:split("-")
                    tes3mp.SetObjectRefNum(splitIdx[1])
                    tes3mp.SetObjectMpNum(splitIdx[2])
                    tes3mp.SetObjectRefId(stockItem.refId)
                    tes3mp.SetObjectPosition(location.posX, location.posY, location.posZ)
                    tes3mp.SetObjectRotation(location.rotX, location.rotY, location.rotZ)
                    tes3mp.SetObjectCount(stockItem.count)
                    tes3mp.AddObject()
                    tes3mp.SendObjectPlace(true)
                end
            end
        end
    end
    
    setItemPrice(cell, uniqueIndex, price, playerName, currency)
    
    if DecorateScript and DecorateScript.SetSelectedObject then
        DecorateScript.SetSelectedObject(pid, uniqueIndex)
    end
    
    if needUnload then
        logicHandler.UnloadCell(cell)
    end
    
    tes3mp.PlaySpeech(pid, "Close.wav")
    tes3mp.SendMessage(pid, color.SkyBlue .. "\nПредмет выложен на продажу в торговом зале.\n" .. color.Default, false)
    tes3mp.LogMessage(enumerations.log.WARN, string.format("[Выкладка] %s выложил %s за %d %s", GetName(pid), stockItem.refId, price, getCurrencyName(currency)))
end

-- ========== ПОКУПКА ==========
local function initiatePhysicalPurchase(pid, cell, uniqueIndex)
    local priceData = ItemPrices[cell] and ItemPrices[cell][uniqueIndex]
    if not priceData or priceData.price <= 0 then
        tes3mp.SendMessage(pid, color.SkyBlue .. trad.BuyByPlayer .. color.Default, false)
        return
    end
    local owner = priceData.owner
    local price = tonumber(priceData.price) or 0
    local currency = priceData.currency or "gold_001"
    local buyerName = GetName(pid)
    if buyerName == owner then
        tes3mp.MessageBox(pid, -1, trad.OwnerCantBuy)
        return
    end
    local itemName = LoadedCells[cell] and LoadedCells[cell].data.objectData[uniqueIndex] and LoadedCells[cell].data.objectData[uniqueIndex].refId or "предмет"
    local displayName = getItemDisplayName(itemName)
    local currencyName = getCurrencyName(currency)
    local currencyAmount = getPlayerCurrencyAmount(pid, currency)
    if currencyAmount < price then
        tes3mp.MessageBox(pid, -1, string.format("Для покупки предмета %s требуется %d %s.", displayName, price, currencyName))
        return
    end
    local count = LoadedCells[cell].data.objectData[uniqueIndex].count or 1
    pendingPurchase[pid] = {
        isPhysical = true,
        cell = cell,
        uniqueIndex = uniqueIndex,
        price = price,
        owner = owner,
        currency = currency,
        itemName = itemName,
        count = count
    }
    local confirmMsg = string.format(trad.ConfirmPurchase, displayName, count, price, currencyName)
    tes3mp.CustomMessageBox(pid, cfg.ConfirmBuyGUI, confirmMsg, trad.Yes .. ";" .. trad.No)
end

local function executePhysicalPurchase(pid)
    local pending = pendingPurchase[pid]
    if not pending or not pending.isPhysical then return end
    local cell = pending.cell
    local uniqueIndex = pending.uniqueIndex
    local price = pending.price
    local owner = pending.owner
    local currency = pending.currency
    local itemName = pending.itemName
    local count = pending.count
    local displayName = getItemDisplayName(itemName)

    if not (ItemPrices[cell] and ItemPrices[cell][uniqueIndex]) then
        tes3mp.SendMessage(pid, color.SkyBlue .. trad.ItemAlreadySold .. color.Default, false)
        pendingPurchase[pid] = nil
        return
    end
    if not (LoadedCells[cell] and LoadedCells[cell].data.objectData[uniqueIndex]) then
        tes3mp.SendMessage(pid, color.SkyBlue .. trad.ItemAlreadySold .. color.Default, false)
        pendingPurchase[pid] = nil
        return
    end

    if not removeCurrencyFromPlayer(pid, currency, price) then
        tes3mp.MessageBox(pid, -1, trad.NoGold)
        pendingPurchase[pid] = nil
        return
    end
    addItemToPlayer(pid, itemName, count)
    addCurrencyToPlayer(owner, currency, price)
    removePhysicalItem(cell, uniqueIndex)
    local currencyName = getCurrencyName(currency)
    tes3mp.SendMessage(pid, color.SkyBlue .. string.format(trad.PurchaseSuccess, displayName, count, price, currencyName) .. color.Default, false)
    local sellerPid = nil
    for p, player in pairs(Players) do
        if string.lower(player.accountName) == owner then
            sellerPid = p
            break
        end
    end
    if sellerPid and Players[sellerPid]:IsLoggedIn() then
        tes3mp.SendMessage(sellerPid, color.SkyBlue .. string.format("%s купил ваш предмет %s (Количество: %d) за %d %s.\n", GetName(pid), displayName, count, price, currencyName) .. color.Default, false)
        tes3mp.LogMessage(enumerations.log.WARN, string.format("[Продажа] %s купил ваш предмет %s за %d %s", GetName(pid), itemName, price, currencyName))
        tes3mp.PlaySpeech(pid, "Buying.wav")
    end
    pendingPurchase[pid] = nil
end

local function initiateVirtualPurchase(pid, itemData)
    local price = tonumber(itemData.price) or 0
    local owner = itemData.owner
    local currency = itemData.currency or "gold_001"
    local itemName = itemData.refId
    local count = itemData.count
    if GetName(pid) == owner then
        tes3mp.MessageBox(pid, -1, trad.OwnerCantBuy)
        return
    end
    local displayName = getItemDisplayName(itemName)
    local currencyName = getCurrencyName(currency)
    local currencyAmount = getPlayerCurrencyAmount(pid, currency)
    if currencyAmount < price then
        tes3mp.MessageBox(pid, -1, string.format("Для покупки предмета %s требуется %d %s.", displayName, price, currencyName))
        return
    end
    pendingPurchase[pid] = {
        isPhysical = false,
        itemData = itemData,
        price = price,
        owner = owner,
        currency = currency,
        itemName = itemName,
        count = count
    }
    local confirmMsg = string.format(trad.ConfirmPurchase, displayName, count, price, currencyName)
    tes3mp.CustomMessageBox(pid, cfg.ConfirmBuyGUI, confirmMsg, trad.Yes .. ";" .. trad.No)
end

local function executeVirtualPurchase(pid)
    local pending = pendingPurchase[pid]
    if not pending or pending.isPhysical then return end
    local itemData = pending.itemData
    local price = pending.price
    local owner = pending.owner
    local currency = pending.currency
    local itemName = pending.itemName
    local count = pending.count
    local displayName = getItemDisplayName(itemName)

    local found = false
    local existingPlayer = nil
    local existingIndex = nil
    for targetPlayerName, data in pairs(HdvList) do
        for idx, slot in ipairs(data) do
            if slot.refId == itemName and slot.owner == owner and slot.price == price and (slot.currency or "gold_001") == currency then
                found = true
                existingPlayer = targetPlayerName
                existingIndex = idx
                break
            end
        end
        if found then break end
    end
    if not found then
        tes3mp.SendMessage(pid, color.SkyBlue .. trad.ItemAlreadySold .. color.Default, false)
        pendingPurchase[pid] = nil
        return
    end
    if not removeCurrencyFromPlayer(pid, currency, price) then
        tes3mp.MessageBox(pid, -1, trad.NoGold)
        pendingPurchase[pid] = nil
        return
    end
    addItemToPlayer(pid, itemName, count)
    addCurrencyToPlayer(owner, currency, price)
    table.remove(HdvList[existingPlayer], existingIndex)
    if #HdvList[existingPlayer] == 0 then HdvList[existingPlayer] = nil end
    SaveHdvList()
    local currencyName = getCurrencyName(currency)
    tes3mp.SendMessage(pid, color.SkyBlue .. string.format(trad.PurchaseSuccess, displayName, count, price, currencyName) .. color.Default, false)
    local sellerPid = nil
    for p, player in pairs(Players) do
        if string.lower(player.accountName) == owner then
            sellerPid = p
            break
        end
    end
    if sellerPid and Players[sellerPid]:IsLoggedIn() then
        tes3mp.SendMessage(sellerPid, color.SkyBlue .. string.format("%s купил ваш предмет %s (Количество: %d) за %d %s.\n", GetName(pid), displayName, count, price, currencyName) .. color.Default, false)
        tes3mp.LogMessage(enumerations.log.WARN, string.format("[Продажа] %s купил ваш предмет %s за %d %s", GetName(pid), itemName, price, currencyName))
        tes3mp.PlaySpeech(pid, "Buying.wav")
    end
    pendingPurchase[pid] = nil
end

-- GUI для физического предмета (установка/снятие цены)
local function showPhysicalItemGUI(pid, cell, uniqueIndex)
    local playerName = GetName(pid)
    local owner = getItemOwner(cell, uniqueIndex)
    local price = getItemPrice(cell, uniqueIndex) or 0
    local currency = getItemCurrency(cell, uniqueIndex)
    local isOwner = (owner == playerName)

    local obj = LoadedCells[cell].data.objectData[uniqueIndex]
    local displayName = getItemDisplayName(obj.refId)
    local count = obj.count or 1
    local currencyName = getCurrencyName(currency)
    
    local message = "Предмет: " .. displayName .. "\n"
    message = message .. "Количество: " .. count .. "\n"
    if price > 0 then
        message = message .. "Цена: " .. price .. " " .. currencyName
    else
        message = message .. "Цена не установлена"
    end

    local options = ""
    if isOwner then
        if price > 0 then
            options = trad.ClearPrice .. ";" .. trad.Exit
        else
            options = trad.SetPrice .. ";" .. trad.Exit
        end
    else
        if price > 0 then
            options = trad.BuyItem .. ";" .. trad.Exit
        else
            options = trad.Exit
        end
    end

    SELECTED[playerName] = { cell = cell, uniqueIndex = uniqueIndex }
    tes3mp.CustomMessageBox(pid, cfg.PhysicalItemGUI, message, options)
end

-- Показать выбор валюты
local function showCurrencyChoice(pid, callbackContext)
    local optionsStr = ""
    for i, c in ipairs(currencies) do
        optionsStr = optionsStr .. c.name
        if i < #currencies then optionsStr = optionsStr .. ";" end
    end
    tempCurrencyChoice[pid] = callbackContext
    tes3mp.CustomMessageBox(pid, cfg.CurrencyChoiceGUI, trad.ChooseCurrency, optionsStr)
end

-------------
-- GUI ОСНОВНОЙ --
-------------
local MarketPlace = {}

MarketPlace.OnServerPostInit = function(eventStatus)
    loadItemNameLookup()
    loadFurnitureList()
    LoadHdvList()
    LoadHdvInv()
    LoadItemPrices()
	loadQuestItems()      -- <-- добавляем
end

MarketPlace.OnPlayerAuthentified = function(eventStatus, pid)
    local PlayerName = GetName(pid)
    if not HdvInv[PlayerName] then
        HdvInv[PlayerName] = {}
        SaveHdvInv()
    end
    if not HdvList[PlayerName] then
        HdvList[PlayerName] = {}
        SaveHdvList()
    end
end

MarketPlace.showMainGUI = function(pid)
    tes3mp.CustomMessageBox(pid, cfg.MainGUI, trad.MainMenu, trad.MainChoice)
end

MarketPlace.showInventoryGUI = function(pid)
    local playerName = GetName(pid)
    local options = getAvailablePlayerInventoryStock(pid)
    local list = trad.Return
    for i = 1, #options do
        list = list .. getItemDisplayName(options[i].refId) .. trad.Count .. (options[i].count or 1)
        if i ~= #options then list = list .. "\n" end
    end
    playerInventoryOptions[playerName] = { opt = options }
    tes3mp.ListBox(pid, cfg.InvGUI, color.SkyBlue .. trad.SelectWait .. color.Default, list)
end

MarketPlace.showBuyGUI = function(pid)
    local playerName = GetName(pid)
    local currencyInfo = ""
    for _, c in ipairs(currencies) do
        local amount = getPlayerCurrencyAmount(pid, c.id)
        currencyInfo = currencyInfo .. c.name .. ": " .. amount .. "  "
    end
    local virtualItems = getHdvFurnitureStock(pid)
    local physicalItems = {}
    local cell = cfg.allowedCell
    if ItemPrices[cell] then
        for uniqueIndex, data in pairs(ItemPrices[cell]) do
            if data.price > 0 and LoadedCells[cell] and LoadedCells[cell].data.objectData[uniqueIndex] then
                local obj = LoadedCells[cell].data.objectData[uniqueIndex]
                table.insert(physicalItems, {
                    refId = obj.refId,
                    displayName = getItemDisplayName(obj.refId),
                    price = tonumber(data.price) or 0,
                    currency = data.currency or "gold_001",
                    owner = data.owner,
                    count = obj.count or 1,
                    uniqueIndex = uniqueIndex,
                    isPhysical = true
                })
            end
        end
    end
    local allItems = {}
    for _, v in ipairs(virtualItems) do
        table.insert(allItems, {
            refId = v.refId,
            displayName = getItemDisplayName(v.refId),
            price = tonumber(v.price) or 0,
            currency = v.currency or "gold_001",
            owner = v.owner,
            count = v.count,
            isPhysical = false,
            data = v
        })
    end
    for _, p in ipairs(physicalItems) do
        table.insert(allItems, p)
    end
    table.sort(allItems, function(a,b) return a.refId < b.refId end)

    local list = trad.Return
    for i = 1, #allItems do
        local currencyName = getCurrencyName(allItems[i].currency)
        list = list .. string.sub(allItems[i].displayName, 1, 20) .. " | Кол: " .. allItems[i].count .. " | " .. allItems[i].price .. " " .. currencyName .. " | " .. allItems[i].owner
        if i ~= #allItems then list = list .. "\n" end
    end
    playerBuyOptions[playerName] = { opt = allItems }
    local maxBuy = GetMaxItems(pid)
    local message = color.SkyBlue .. trad.SelectBuy
        .. color.Yellow .. "\n" .. currencyInfo
        .. color.White .. trad.BuyTime .. tableHelper.getCount(HdvList[playerName]) .. " | " .. maxBuy
    tes3mp.ListBox(pid, cfg.BuyGUI, message, list)
end

MarketPlace.showBuyOptionsGUI = function(pid, loc)
    local playerName = GetName(pid)
    local choice = playerBuyOptions[playerName].opt[loc]
    if not choice then
        tes3mp.SendMessage(pid, color.SkyBlue .. trad.BuyByPlayer .. color.Default, false)
        return
    end
    if choice.isPhysical and choice.owner == playerName then
        local confirmMsg = "Забрать " .. choice.displayName .. " обратно в инвентарь?"
        tes3mp.CustomMessageBox(pid, cfg.ConfirmBuyGUI, confirmMsg, trad.Yes .. ";" .. trad.No)
        pendingPurchase[pid] = { takeBack = true, cell = cfg.allowedCell, uniqueIndex = choice.uniqueIndex }
        return
    end
    if choice.isPhysical then
        initiatePhysicalPurchase(pid, cfg.allowedCell, choice.uniqueIndex)
    else
        initiateVirtualPurchase(pid, choice.data)
    end
end

MarketPlace.showStockGUI = function(pid)
    local playerName = GetName(pid)
    local options = getHdvInventoryStock(pid)
    local list = trad.Return
    for i = 1, #options do
        local currencyName = getCurrencyName(options[i].currency or "gold_001")
        list = list .. getItemDisplayName(options[i].refId) .. trad.Price .. options[i].price .. " " .. currencyName .. trad.Count .. options[i].count
        if i ~= #options then list = list .. "\n" end
    end
    playerStockOptions[playerName] = { opt = options }
    local maxStock = GetMaxItems(pid)
    local message = color.SkyBlue .. trad.SelectStock .. color.White .. trad.Stock .. tableHelper.getCount(HdvInv[playerName]) .. " | " .. maxStock
    tes3mp.ListBox(pid, cfg.StkGUI, message, list)
end

MarketPlace.showViewOptionsGUI = function(pid, loc)
    local playerName = GetName(pid)
    local choice = playerStockOptions[playerName].opt[loc]
    playerStockChoice[playerName] = choice
    local currencyName = getCurrencyName(choice.currency or "gold_001")
    local message = getItemDisplayName(choice.refId) .. "\nЦена: " .. choice.price .. " " .. currencyName
    tes3mp.CustomMessageBox(pid, cfg.StkOptionsGUI, message, trad.SelectStockChoice)
end

MarketPlace.showEditPricePrompt = function(pid)
    tes3mp.InputDialog(pid, cfg.EditPriceGUI, trad.NewPrice, "")
end

MarketPlace.OnGUIAction = function(eventStatus, pid, idGui, data)
    local playerName = GetName(pid)

    if idGui == cfg.MainGUI then
        local choice = tonumber(data)
        if choice == 0 then
            MarketPlace.showInventoryGUI(pid)
        elseif choice == 1 then
            MarketPlace.showBuyGUI(pid)
        elseif choice == 2 then
            MarketPlace.showStockGUI(pid)
        elseif choice == 3 then
            Players[pid].currentCustomMenu = cfg.ReturnMenu
            menuHelper.DisplayMenu(pid, Players[pid].currentCustomMenu)
        end

    elseif idGui == cfg.InvGUI then
        if tonumber(data) == 0 or tonumber(data) == 18446744073709551615 then
            MarketPlace.showMainGUI(pid)
        else
            local choice = playerInventoryOptions[playerName].opt[tonumber(data)]
            if choice then
                tempCurrencyChoice[pid] = { stage = "quantity", item = choice, maxCount = choice.count }
                tes3mp.InputDialog(pid, cfg.QuantityGUI, string.format(trad.EnterQuantity, choice.count), "")
            else
                MarketPlace.showMainGUI(pid)
            end
        end

    elseif idGui == cfg.QuantityGUI then
        local ctx = tempCurrencyChoice[pid]
        if ctx and ctx.stage == "quantity" then
            local amount = tonumber(data)
            if amount and amount > 0 and amount <= ctx.maxCount then
                ctx.amount = amount
                ctx.stage = "price"
                tes3mp.InputDialog(pid, cfg.EditPriceGUI, trad.NewPrice, "")
            else
                tes3mp.SendMessage(pid, color.SkyBlue .. "Некорректное количество.\n" .. color.Default, false)
                MarketPlace.showMainGUI(pid)
            end
        else
            MarketPlace.showMainGUI(pid)
        end

    elseif idGui == cfg.EditPriceGUI then
        local ctx = tempCurrencyChoice[pid]
        if ctx and ctx.stage == "price" then
            local price = tonumber(data)
            if price and price >= 0 then
                ctx.price = price
                ctx.stage = "currency"
                showCurrencyChoice(pid, ctx)
            else
                tes3mp.SendMessage(pid, color.SkyBlue .. "Некорректная цена.\n" .. color.Default, false)
                MarketPlace.showMainGUI(pid)
            end
        else
            local choice = playerStockChoice[playerName]
            if choice then
                local newPrice = tonumber(data)
                if newPrice and newPrice >= 0 then
                    editPrice(pid, choice, newPrice, nil)
                    MarketPlace.showStockGUI(pid)
                else
                    tes3mp.SendMessage(pid, color.SkyBlue .. "Некорректная цена.\n" .. color.Default, false)
                    MarketPlace.showStockGUI(pid)
                end
            else
                MarketPlace.showStockGUI(pid)
            end
        end

    elseif idGui == cfg.CurrencyChoiceGUI then
        local ctx = tempCurrencyChoice[pid]
        if ctx then
            local idx = tonumber(data)
            if idx ~= nil and idx >= 0 and idx < #currencies then
                local selectedCurrency = currencies[idx + 1].id
                if ctx.stage == "currency" then
                    itemAdd(pid, ctx.item, ctx.amount, ctx.price, selectedCurrency)
                    MarketPlace.showMainGUI(pid)
                elseif ctx.stage == "edit_currency" then
                    editPrice(pid, ctx.item, ctx.price, selectedCurrency)
                    MarketPlace.showStockGUI(pid)
                elseif ctx.stage == "chooseCurrency" then
                    local success = setItemPrice(ctx.cell, ctx.uniqueIndex, ctx.price, playerName, selectedCurrency)
                    if success then
                        tes3mp.SendMessage(pid, color.SkyBlue .. "Цена установлена: " .. ctx.price .. " " .. getCurrencyName(selectedCurrency) .. ".\n" .. color.Default, false)
                    end
                    SELECTED[playerName] = nil
                end
            else
                if ctx.stage == "currency" or ctx.stage == "edit_currency" then
                    MarketPlace.showMainGUI(pid)
                end
            end
            tempCurrencyChoice[pid] = nil
        end

    elseif idGui == cfg.BuyGUI then
        if tonumber(data) == 0 or tonumber(data) == 18446744073709551615 then
            MarketPlace.showMainGUI(pid)
        else
            MarketPlace.showBuyOptionsGUI(pid, tonumber(data))
        end

    elseif idGui == cfg.ConfirmBuyGUI then
        local choice = tonumber(data)
        if choice == 0 then
            if pendingPurchase[pid] and pendingPurchase[pid].takeBack then
                takeBackPhysicalItem(pid, pendingPurchase[pid].cell, pendingPurchase[pid].uniqueIndex)
                pendingPurchase[pid] = nil
                MarketPlace.showBuyGUI(pid)
                return
            end
            if pendingPurchase[pid] then
                if pendingPurchase[pid].isPhysical then
                    executePhysicalPurchase(pid)
                else
                    executeVirtualPurchase(pid)
                end
            end
        else
            tes3mp.SendMessage(pid, color.SkyBlue .. trad.PurchaseCancelled .. color.Default, false)
            pendingPurchase[pid] = nil
        end
        MarketPlace.showBuyGUI(pid)

    elseif idGui == cfg.StkGUI then
        if tonumber(data) == 0 or tonumber(data) == 18446744073709551615 then
            MarketPlace.showMainGUI(pid)
        else
            MarketPlace.showViewOptionsGUI(pid, tonumber(data))
        end

    elseif idGui == cfg.StkOptionsGUI then
        local choice = playerStockChoice[playerName]
        if not choice then
            MarketPlace.showStockGUI(pid)
            return
        end
        local opt = tonumber(data)
        if opt == 0 then
            tempCurrencyChoice[pid] = { stage = "edit_currency", item = choice, price = choice.price }
            tes3mp.InputDialog(pid, cfg.EditPriceGUI, trad.NewPrice, tostring(choice.price))
        elseif opt == 1 then
            sellPhysicalFromStock(pid, choice)
            MarketPlace.showStockGUI(pid)
        elseif opt == 2 then
            addItemPlayer(pid, choice, HdvInv)
            MarketPlace.showStockGUI(pid)
        else
            MarketPlace.showStockGUI(pid)
        end

    elseif idGui == cfg.PhysicalItemGUI then
        local selected = SELECTED[playerName]
        if not selected then return end
        local cell = selected.cell
        local uniqueIndex = selected.uniqueIndex
        local option = tonumber(data)
        local isOwner = (getItemOwner(cell, uniqueIndex) == playerName)
        local price = getItemPrice(cell, uniqueIndex)

        if isOwner then
            if (not price or price == 0) and option == 0 then
                SELECTED[playerName] = { cell = cell, uniqueIndex = uniqueIndex, stage = "setPrice" }
                tes3mp.InputDialog(pid, cfg.PhysicalPriceGUI, trad.PricePrompt, "")
            elseif price and price > 0 and option == 0 then
                tes3mp.SendMessage(pid, color.SkyBlue .. "Снять цену можно только через меню магазина (кнопка 'Забрать').\n" .. color.Default, false)
            end
        else
            if price and price > 0 and option == 0 then
                initiatePhysicalPurchase(pid, cell, uniqueIndex)
            end
        end
        SELECTED[playerName] = nil

    elseif idGui == cfg.PhysicalPriceGUI then
        local selected = SELECTED[playerName]
        if selected and selected.stage == "setPrice" then
            local newPrice = tonumber(data)
            if newPrice and newPrice > 0 then
                selected.price = newPrice
                selected.stage = "chooseCurrency"
                showCurrencyChoice(pid, selected)
            else
                tes3mp.SendMessage(pid, color.SkyBlue .. "Некорректная цена.\n" .. color.Default, false)
                SELECTED[playerName] = nil
            end
        end
    end
end

-- ========== ОБРАБОТЧИКИ СОБЫТИЙ ==========
customEventHooks.registerValidator("OnObjectPlace", function(eventStatus, pid, cellDescription, objects)
    -- Проверяем запрещённые ячейки по частичному совпадению
    for _, forbiddenCell in ipairs(disallowedDropCells) do
        if string.find(cellDescription, forbiddenCell, 1, true) then
            tes3mp.SendMessage(pid, color.Red .. "В этой локации нельзя выкладывать предметы.\n", false)
            return customEventHooks.makeEventStatus(false, false)
        end
    end
    -- Разрешённая торговая ячейка
    if cellDescription == cfg.allowedCell then
        for _, obj in pairs(objects) do
		    if isQuestItem(obj.refId) then
                tes3mp.SendMessage(pid, color.Red .. "Этот предмет нельзя размещать в торговом зале.\n", false)
                return customEventHooks.makeEventStatus(false, false)
            end
            registerDroppedItem(pid, cellDescription, obj.uniqueIndex, obj.refId, obj.count or 1)
        end
    end
    return eventStatus
end)

customEventHooks.registerValidator("OnObjectActivate", function(eventStatus, pid, cellDescription, objects, players)
    if cellDescription == cfg.allowedCell then
        for _, obj in pairs(objects) do
            local uniqueIndex = obj.uniqueIndex
            local priceData = ItemPrices[cellDescription] and ItemPrices[cellDescription][uniqueIndex]
            if priceData then
                if priceData.owner == GetName(pid) then
                    showPhysicalItemGUI(pid, cellDescription, uniqueIndex)
                    return customEventHooks.makeEventStatus(false, false)
                elseif priceData.price > 0 then
                    initiatePhysicalPurchase(pid, cellDescription, uniqueIndex)
                    return customEventHooks.makeEventStatus(false, false)
                end
            end
        end
    end
    return eventStatus
end)

customEventHooks.registerValidator("OnObjectDelete", function(eventStatus, pid, cellDescription, objects)
    if cellDescription == cfg.allowedCell then
        local playerName = GetName(pid)
        for _, obj in pairs(objects) do
            local uniqueIndex = obj.uniqueIndex
            local priceData = ItemPrices[cellDescription] and ItemPrices[cellDescription][uniqueIndex]
            if priceData and priceData.price > 0 and priceData.owner ~= playerName then
                tes3mp.SendMessage(pid, color.SkyBlue .. "Вы не можете убрать чужой предмет на продажу.\n" .. color.Default, false)
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end
    return eventStatus
end)

-- Команда /trade
local function hdvCommand(pid)
    local currentCell = tes3mp.GetCell(pid)
    if currentCell ~= cfg.allowedCell then
        tes3mp.SendMessage(pid, color.SkyBlue .. trad.WrongCell .. color.Default, false)
        return
    end
    MarketPlace.showMainGUI(pid)
end
customCommandHooks.registerCommand("trade", hdvCommand)

------------
--  EVENT --
------------
customEventHooks.registerHandler("OnServerPostInit", MarketPlace.OnServerPostInit)
customEventHooks.registerHandler("OnPlayerAuthentified", MarketPlace.OnPlayerAuthentified)
customEventHooks.registerHandler("OnGUIAction", MarketPlace.OnGUIAction)

return MarketPlace