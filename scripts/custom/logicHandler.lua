tableHelper = require("tableHelper")
fileHelper = require("fileHelper")
inventoryHelper = require("inventoryHelper")
contentFixer = require("contentFixer")
menuHelper = require("menuHelper")
dataTableBuilder = require("dataTableBuilder")
packetBuilder = require("packetBuilder")
packetReader = require("packetReader")

local logicHandler = {}

Players = {}
LoadedCells = {}
RecordStores = {}
WorldInstance = nil
ObjectLoops = {}
Menus = {}

for _, menuFile in ipairs(config.menuHelperFiles) do
    require("menu/" .. menuFile)
end

logicHandler.InitializeWorld = function()
    WorldInstance = World()

    -- Если в мире есть запись данных, загрузите ее.
    if WorldInstance:HasEntry() then
        WorldInstance:LoadFromDrive()
        WorldInstance:EnsureCoreVariablesExist()
        WorldInstance:EnsureTimeDataExists()

        -- Получить текущий mpNum из загруженного мира.
        tes3mp.SetCurrentMpNum(WorldInstance:GetCurrentMpNum())

        customEventHooks.triggerHandlers("OnWorldReload", customEventHooks.makeEventStatus(true, true), {})

    -- В противном случае создайте для него файл данных.
    else
        WorldInstance:CreateEntry()
    end
end

logicHandler.CheckPlayerValidity = function(pid, targetPid)

    local valid = false
    local sendMessage = true

    if pid == nil then
        sendMessage = false
    end

    if targetPid == nil or type(tonumber(targetPid)) ~= "number" then

        if sendMessage then
            local message = "Пожалуйста, укажите ID игрока.\n"
            tes3mp.SendMessage(pid, message, false)
        end

        return false
    end

    targetPid = tonumber(targetPid)

    if targetPid >= 0 and Players[targetPid] ~= nil and Players[targetPid]:IsLoggedIn() then
        valid = true
    end

    if not valid then
        if sendMessage then
            local message = color.Red .. "[Сервер]: " .. color.Warning .. "Этот игрок не авторизован!\n"
            tes3mp.SendMessage(pid, message, false)
        end
    end

    return valid
end

-- Получите представление «Имя (pid)» игрока, используемого в чате.
logicHandler.GetChatName = function(pid)
    if pid == nil then
        return "Незалогинившийся игрок (nil)"
    end

    if Players[pid] ~= nil then
        return Players[pid].name .. " (" .. pid .. ")"
    else
        return "Незалогинившийся игрок (" .. pid .. ")"
    end
end

-- Получите массив имен чатов, соответствующий массиву идентификаторов игроков.
logicHandler.GetChatNames = function(pidArray)

    local chatNames = {}

    for _, pid in pairs(pidArray) do
        table.insert(chatNames, logicHandler.GetChatName(pid))
    end

    return chatNames
end

-- Перебрать таблицу пидов и найти в ней игрока с самым низким пингом.
logicHandler.GetLowestPingPid = function(pidArray)

    local lowestPing
    local lowestPingPid

    for _, pid in pairs(pidArray) do

        local currentPing = tes3mp.GetAvgPing(pid)

        if lowestPing == nil or currentPing < lowestPing then
            lowestPing = currentPing
            lowestPingPid = pid
        end
    end

    return lowestPingPid
end

logicHandler.IsNameAllowed = function(inputName)

    if type(config.disallowedNameStrings) == "table" then
        for _, disallowedNameString in pairs(config.disallowedNameStrings) do

            if string.find(string.lower(inputName), string.lower(disallowedNameString)) ~= nil then

                return false
            end
        end
    end

    return true
end

-- Проверьте, есть ли уже игрок с таким именем на сервере.
logicHandler.IsPlayerNameLoggedIn = function(newName)

    -- Убедитесь, что мы также проверяем имя учетной записи, которое в конечном итоге будет у этого нового игрока.
    local newAccountName = fileHelper.fixFilename(newName)

    for pid, player in pairs(Players) do
        if player:IsLoggedIn() then
            if string.lower(player.name) == string.lower(newName) then
                return true
            elseif string.lower(player.accountName) == string.lower(newAccountName) then
                return true
            end
        end
    end

    return false
end

logicHandler.IsPlayerAllowedConsole = function(pid)

    local player = Players[pid]

    if player ~= nil and player:IsLoggedIn() then

        if player:IsAdmin() or player.data.settings.consoleAllowed == true then
            return true
        elseif player.data.settings.consoleAllowed == "default" and config.allowConsole then
            return true
        end
    end
	
    return false
end

-- Получите объект Player либо онлайн-игрока, либо оффлайн-игрока.
logicHandler.GetPlayerByName = function(targetName)

    -- Проверьте, находится ли игрок онлайн.
    for iteratorPid, player in pairs(Players) do
        if string.lower(targetName) == string.lower(player.accountName) then
            return player
        end
    end

    -- Если они не в сети, попробуйте загрузить файл их учетной записи.
    local targetPlayer = Player(nil, targetName)

    if targetPlayer:HasAccount() == true then
        targetPlayer:LoadFromDrive()
        return targetPlayer
    else
        return nil
    end
end

logicHandler.BanPlayer = function(pid, targetName)

    -- Забанить игроков на основании имен их учетных записей,
	-- т. е. на основе имен файлов, используемых для их файлов JSON,
	-- в которых были заменены недопустимые символы.
    local accountName = fileHelper.fixFilename(targetName)

    if not tableHelper.containsValue(banList.playerNames, string.lower(accountName)) then
        local targetPlayer = logicHandler.GetPlayerByName(targetName)

        if targetPlayer ~= nil then
            table.insert(banList.playerNames, string.lower(accountName))
            SaveBanList()

            tes3mp.SendMessage(pid, "Все IP-адреса, сохраненные для " .. targetName .. " сейчас заблокированы.\n", false)

            for index, ipAddress in pairs(targetPlayer.data.ipAddresses) do
                tes3mp.BanAddress(ipAddress)
            end
        else
            tes3mp.SendMessage(pid, targetName .. " не имеет учетной записи на этом сервере.\n", false)
        end
    else
        tes3mp.SendMessage(pid, targetName .. " уже был заблокирован.\n", false)
    end
end

logicHandler.UnbanPlayer = function(pid, targetName)
    if tableHelper.containsValue(banList.playerNames, string.lower(targetName)) == true then
        tableHelper.removeValue(banList.playerNames, string.lower(targetName))
        SaveBanList()

        local targetPlayer = logicHandler.GetPlayerByName(targetName)

        if targetPlayer ~= nil then
            tes3mp.SendMessage(pid, "Все IP-адреса, сохраненные для " .. targetName .. " теперь разбанены.\n", false)

            for index, ipAddress in pairs(targetPlayer.data.ipAddresses) do
                tes3mp.UnbanAddress(ipAddress)
            end
        else
            tes3mp.SendMessage(pid, targetName .. " не имеет аккаунта на этом сервере, но удален из листа блокировки.\n", false)
        end
    else
        tes3mp.SendMessage(pid, targetName .. " не заблокирован.\n", false)
    end
end

logicHandler.TeleportToPlayer = function(pid, originPid, targetPid)
    if (not logicHandler.CheckPlayerValidity(pid, originPid)) or
        (not logicHandler.CheckPlayerValidity(pid, targetPid)) then
        return
    elseif tonumber(originPid) == tonumber(targetPid) then
        return
    end

    local originPlayerName = Players[tonumber(originPid)].name
    local targetPlayerName = Players[tonumber(targetPid)].name
    local originCell = tes3mp.GetCell(originPid)
    local targetCell = tes3mp.GetCell(targetPid)
    local targetPos = { tes3mp.GetPosX(targetPid), tes3mp.GetPosY(targetPid), tes3mp.GetPosZ(targetPid) }
    local targetRot = { tes3mp.GetRotX(targetPid), tes3mp.GetRotZ(targetPid) }

    tes3mp.SetCell(originPid, targetCell)
    tes3mp.SendCell(originPid)

    tes3mp.SetPos(originPid, targetPos[1], targetPos[2], targetPos[3])
    tes3mp.SetRot(originPid, targetRot[1], targetRot[2])
    tes3mp.SendPos(originPid)
end

logicHandler.GetConnectedPlayerCount = function()

    local playerCount = 0

    for pid, player in pairs(Players) do
        if player:IsLoggedIn() then
            playerCount = playerCount + 1
        end
    end

    return playerCount
end

logicHandler.GetLoadedCellCount = function()

    return tableHelper.getCount(LoadedCells)
end

logicHandler.GetLoadedRegionCount = function()

    local regionCount = 0

    for key, value in pairs(WorldInstance.storedRegions) do
        if WorldInstance:GetRegionVisitorCount(key) > 0 then
            regionCount = regionCount + 1
        end
    end

    return regionCount
end

logicHandler.PrintPlayerPosition = function(pid, targetPid)
    if not logicHandler.CheckPlayerValidity(pid, targetPid) then
        return
    end
    local message = ""
    local targetPlayerName = Players[tonumber(targetPid)].name
    local targetCell = ""
    local targetPos = { tes3mp.GetPosX(targetPid), tes3mp.GetPosY(targetPid), tes3mp.GetPosZ(targetPid) }
    targetCell = tes3mp.GetCell(targetPid)

    message = targetPlayerName .. " (" .. targetPid .. ") is in " .. targetCell .. " at [" .. targetPos[1] .. " " .. targetPos[2] .. " " .. targetPos[3] .. "]\n"
    tes3mp.SendMessage(pid, message, false)
end

logicHandler.PushPlayerList = function(pls)
    Players = pls
end

logicHandler.AuthCheck = function(pid)
    if Players[pid] ~= nil then
        if Players[pid]:IsLoggedIn() then
            return true
        end
        local playerName = logicHandler.GetChatName(pid)
        tes3mp.SendMessage(pid, playerName .. color.Chocolate .. " не смог зайти на сервер.\n", true)
        Players[pid]:Kick()
        Players[pid] = nil
        return false
    else
        tes3mp.LogMessage(enumerations.log.INFO, "Player with pid " .. pid .. " does not exist but auth check was called with " .. "pid.")
        return false
    end
end

logicHandler.DoesPacketOriginRequireLoadedCell = function(packetOrigin)

    if packetOrigin == enumerations.packetOrigin.CLIENT_GAMEPLAY then
        return true
    end

    return false
end

logicHandler.IsPacketFromConsole = function(packetOrigin)

    if packetOrigin == enumerations.packetOrigin.CLIENT_CONSOLE then
        return true
    end

    return false
end

logicHandler.IsPacketFromClientScript = function(packetOrigin)

    if packetOrigin == enumerations.packetOrigin.CLIENT_SCRIPT_LOCAL or
        packetOrigin == enumerations.packetOrigin.CLIENT_SCRIPT_GLOBAL then
        return true
    end

    return false
end

logicHandler.SendClientScriptDisables = function(pid, forEveryone)

    tes3mp.ClearRecords()
    tes3mp.SetRecordType(enumerations.recordType["SCRIPT"])
    local recordCount = 0

    for _, scriptId in pairs(config.disabledClientScriptIds) do
        packetBuilder.AddScriptRecord(scriptId, { scriptText = "begin " .. scriptId .. "\n" .. "end " .. scriptId .. "\n" })
        recordCount = recordCount + 1
    end

    if recordCount > 0 then
        tes3mp.SendRecordDynamic(pid, forEveryone, false)
    end
end

logicHandler.SendClientScriptSettings = function(pid, forEveryone)

    tes3mp.ClearSynchronizedClientScriptIds()

    for _, scriptId in pairs(config.synchronizedClientScriptIds) do
        tes3mp.AddSynchronizedClientScriptId(scriptId)
    end

    tes3mp.ClearSynchronizedClientGlobalIds()

    for _, variableCategory in pairs({"personal", "quest", "kills", "factionRanks",
        "factionExpulsion", "worldwide"}) do

        for _, globalId in pairs(clientVariableScopes.globals[variableCategory]) do
            -- Глобальные идентификаторы в клиенте хранятся в нижнем регистре,
			-- поэтому убедитесь, что мы и здесь сделали их строчными.
            tes3mp.AddSynchronizedClientGlobalId(string.lower(globalId))
        end
    end

    tes3mp.SendClientScriptSettings(pid, forEveryone)
end

logicHandler.SendConfigCollisionOverrides = function(pid, forEveryone)

    tes3mp.ClearEnforcedCollisionRefIds()

    for _, refId in pairs(config.enforcedCollisionRefIds) do
        tes3mp.AddEnforcedCollisionRefId(refId)
    end

    tes3mp.SendWorldCollisionOverride(pid, forEveryone)
end

-- Создание объектов с вновь назначенными уникальными индексами в определенной ячейке,
-- где параметр objectToCreate представляет собой массив таблиц с refId и
-- ключами местоположения, а packageType имеет значение «spawn» или «place».
logicHandler.CreateObjects = function(cellDescription, objectsToCreate, packetType)

    local uniqueIndexes = {}
    local generatedRecordIdsPerType = {}
    local unloadCellAtEnd = false
    local shouldSendPacket = false

    -- Если нужная ячейка не загружена, загрузите ее временно.
    if LoadedCells[cellDescription] == nil then
        logicHandler.LoadCell(cellDescription)
        unloadCellAtEnd = true
    end

    local cell = LoadedCells[cellDescription]

    -- Отправляйте пакет только в том случае, если на сервере есть игроки, которым можно его отправить.
    if tableHelper.getCount(Players) > 0 then
        shouldSendPacket = true
        tes3mp.ClearObjectList()
    end

    for _, object in pairs(objectsToCreate) do

        local refId = object.refId
        local count = object.count
        local charge = object.charge
        local enchantmentCharge = object.enchantmentCharge
        local soul = object.soul
        local location = object.location

        local mpNum = WorldInstance:GetCurrentMpNum() + 1
        local uniqueIndex =  0 .. "-" .. mpNum
        local isValid = true

        -- Этот объект основан на сгенерированной записи? Если это так, то здесь и ниже требуется особое обращение.
        if logicHandler.IsGeneratedRecord(refId) then

            local recordType = logicHandler.GetRecordTypeByRecordId(refId)

            if RecordStores[recordType] ~= nil then

                -- Добавьте ссылку на эту сгенерированную запись в ячейку, в которую она помещается.
                cell:AddLinkToRecord(recordType, refId, uniqueIndex)

                if generatedRecordIdsPerType[recordType] == nil then
                    generatedRecordIdsPerType[recordType] = {}
                end

                if shouldSendPacket and not tableHelper.containsValue(generatedRecordIdsPerType[recordType], refId) then
                    table.insert(generatedRecordIdsPerType[recordType], refId)
                end
            else
                isValid = false
                tes3mp.LogMessage(enumerations.log.ERROR, "Attempt at creating object " .. refId .. " based on non-existent generated record")
            end
        end

        if isValid then

            table.insert(uniqueIndexes, uniqueIndex)
            WorldInstance:SetCurrentMpNum(mpNum)
            tes3mp.SetCurrentMpNum(mpNum)

            cell:InitializeObjectData(uniqueIndex, refId)
            cell.data.objectData[uniqueIndex].location = location

            if packetType == "place" then
                table.insert(cell.data.packets.place, uniqueIndex)
            elseif packetType == "spawn" then
                table.insert(cell.data.packets.spawn, uniqueIndex)
                table.insert(cell.data.packets.actorList, uniqueIndex)
            end

            -- Есть ли игроки на сервере? Если да, то инициализируем список объектов
			-- для первого найденного и просто отправляем всем соответствующий пакет.
            if shouldSendPacket then

                local pid = tableHelper.getAnyValue(Players).pid
                tes3mp.SetObjectListPid(pid)
                tes3mp.SetObjectListCell(cellDescription)
                tes3mp.SetObjectRefId(refId)
                tes3mp.SetObjectRefNum(0)
                tes3mp.SetObjectMpNum(mpNum)

                if packetType == "place" then
                    tes3mp.SetObjectCount(count)
                    tes3mp.SetObjectCharge(charge)
                    tes3mp.SetObjectEnchantmentCharge(enchantmentCharge)
                    tes3mp.SetObjectSoul(soul)
                end

                tes3mp.SetObjectPosition(location.posX, location.posY, location.posZ)
                tes3mp.SetObjectRotation(location.rotX, location.rotY, location.rotZ)
                tes3mp.AddObject()
            end
        end
    end

    if shouldSendPacket then

        -- Убедитесь, что у посетителей этой ячейки есть записи, необходимые для созданных нами объектов.
        for priorityLevel, recordStoreTypes in ipairs(config.recordStoreLoadOrder) do
            for _, recordType in ipairs(recordStoreTypes) do
                if generatedRecordIdsPerType[recordType] ~= nil then

                    local recordStore = RecordStores[recordType]

                    if recordStore ~= nil then

                        local idArray = generatedRecordIdsPerType[recordType]

                        for _, visitorPid in pairs(cell.visitors) do
                            recordStore:LoadGeneratedRecords(visitorPid, recordStore.data.generatedRecords, idArray)
                        end
                    end
                end
            end
        end

        if packetType == "place" then
            tes3mp.SendObjectPlace(true)
        elseif packetType == "spawn" then
            tes3mp.SendObjectSpawn(true)
        end
    end

    cell:Save()

    if unloadCellAtEnd then
        logicHandler.UnloadCell(cellDescription)
    end

    return uniqueIndexes
end

logicHandler.CreateObjectAtLocation = function(cellDescription, location, objectData, packetType)

    local objects = {}
    table.insert(objects, {
        location = location,
        refId = objectData.refId,
        count = objectData.count,
        charge = objectData.charge,
        enchantmentCharge = objectData.enchantmentCharge,
        soul = objectData.soul,
        packetType = packetType
        }
    )

    local objectUniqueIndex = logicHandler.CreateObjects(cellDescription, objects, packetType)[1]
    return objectUniqueIndex
end

logicHandler.CreateObjectAtPlayer = function(pid, objectData, packetType)

    local cell = tes3mp.GetCell(pid)
    local location = {
        posX = tes3mp.GetPosX(pid), posY = tes3mp.GetPosY(pid), posZ = tes3mp.GetPosZ(pid),
        rotX = tes3mp.GetRotX(pid), rotY = 0, rotZ = tes3mp.GetRotZ(pid)
    }

    local objectUniqueIndex = logicHandler.CreateObjectAtLocation(cell, location, objectData, packetType)
    return objectUniqueIndex
end

logicHandler.DeleteObject = function(pid, cellDescription, uniqueIndex, forEveryone)

    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(cellDescription)
    packetBuilder.AddObjectDelete(uniqueIndex, {})
    tes3mp.SendObjectDelete(forEveryone)

    if forEveryone then
        -- Если нужная ячейка не загружена, загрузите ее временно.
        if LoadedCells[cellDescription] == nil then
            logicHandler.LoadCell(cellDescription)
            unloadCellAtEnd = true
        end

        LoadedCells[cellDescription]:DeleteObjectData(uniqueIndex)

        if tonumber(uniqueIndex:split("-")[1]) > 0 then
            table.insert(LoadedCells[cellDescription].data.packets.delete, uniqueIndex)
        end

        if unloadCellAtEnd then
            logicHandler.UnloadCell(cellDescription)
        end        
    end
end

logicHandler.DeleteObjectForPlayer = function(pid, objectCellDescription, objectUniqueIndex)
    logicHandler.DeleteObject(pid, objectCellDescription, objectUniqueIndex, false)
end

logicHandler.DeleteObjectForEveryone = function(objectCellDescription, objectUniqueIndex)
    logicHandler.DeleteObject(tableHelper.getAnyValue(Players).pid, objectCellDescription, objectUniqueIndex, true)
end

logicHandler.ActivateObjectForPlayer = function(pid, objectCellDescription, objectUniqueIndex)

    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(objectCellDescription)

    local splitIndex = objectUniqueIndex:split("-")
    tes3mp.SetObjectRefNum(splitIndex[1])
    tes3mp.SetObjectMpNum(splitIndex[2])
    tes3mp.SetObjectActivatingPid(pid)

    tes3mp.AddObject()
    tes3mp.SendObjectActivate()
end

logicHandler.RunConsoleCommandOnPlayer = function(pid, consoleCommand, forEveryone)

    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(Players[pid].data.location.cell)
    tes3mp.SetObjectListConsoleCommand(consoleCommand)
    tes3mp.SetPlayerAsObject(pid)
    tes3mp.AddObject()

    -- В зависимости от того, что это за консольная команда, вы можете отправлять
	-- ее всем игрокам, а можете и не хотеть; поэкспериментируй, если не уверен.
    tes3mp.SendConsoleCommand(forEveryone)
end

logicHandler.RunConsoleCommandOnObjects = function(pid, consoleCommand, cellDescription, objectUniqueIndexes, forEveryone)

    tes3mp.LogMessage(enumerations.log.INFO, "Running " .. consoleCommand .. " in cell " .. cellDescription .. " on object(s) " ..
        tableHelper.concatenateArrayValues(objectUniqueIndexes, 1, ", "))

    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(cellDescription)
    tes3mp.SetObjectListConsoleCommand(consoleCommand)

    -- Установите состояние объекта, чтобы устранить недосмотр, упомянутый ниже.
    tes3mp.SetObjectState(true)

    for _, uniqueIndex in pairs(objectUniqueIndexes) do
        local splitIndex = uniqueIndex:split("-")
        tes3mp.SetObjectRefNum(splitIndex[1])
        tes3mp.SetObjectMpNum(splitIndex[2])

        tes3mp.AddObject()
    end

    -- По недосмотру пакеты консольных команд не включают в себя ячейку
	-- для связанных с ними объектов; в результате вместо этого используется
	-- последняя ячейка, полученная игроками в несвязанном объектном пакете,
	-- поэтому для этого отправьте им фиктивный пакет.
    tes3mp.SendObjectState(forEveryone, false)
    tes3mp.SendConsoleCommand(forEveryone, false)
end

logicHandler.RunConsoleCommandOnObject = function(pid, consoleCommand, cellDescription, objectUniqueIndex, forEveryone)
    logicHandler.RunConsoleCommandOnObjects(pid, consoleCommand, cellDescription, {objectUniqueIndex}, forEveryone)
end

logicHandler.IsGeneratedRecord = function(recordId)

    if string.find(string.lower(recordId), string.lower(config.generatedRecordIdPrefix)) ~= nil then
        return true
    end

    return false
end

logicHandler.GetRecordTypeByRecordId = function(recordId)

    local isGenerated = logicHandler.IsGeneratedRecord(recordId)

    if isGenerated then
        local recordType = string.match(recordId, "_(%a+)_")

        if RecordStores[recordType] ~= nil then
            return recordType
        end
    end

    for priorityLevel, recordStoreTypes in ipairs(config.recordStoreLoadOrder) do
        for _, storeType in ipairs(recordStoreTypes) do

            if isGenerated and RecordStores[storeType].data.generatedRecords[recordId] ~= nil then
                return storeType
            elseif RecordStores[storeType].data.permanentRecords[recordId] ~= nil then
                return storeType
            end
        end
    end

    return nil
end

logicHandler.GetRecordStoreByRecordId = function(recordId)

    local recordType = logicHandler.GetRecordTypeByRecordId(recordId)
    return RecordStores[recordType]
end

logicHandler.ExchangeGeneratedRecords = function(pid, otherPidsArray, cellDescription)

    local player = Players[pid]
    if player == nil or player.data == nil or not player:IsLoggedIn() then
        return
    end

    local peers = {}
    for _, otherPid in pairs(otherPidsArray) do
        local otherPlayer = Players[otherPid]
        if otherPid ~= pid and otherPlayer ~= nil and otherPlayer.data ~= nil and otherPlayer:IsLoggedIn()
            and (cellDescription == nil or (otherPlayer.cellsLoaded ~= nil
                and tableHelper.containsValue(otherPlayer.cellsLoaded, cellDescription))) then
            peers[#peers + 1] = otherPid
        end
    end
    if #peers == 0 then
        return
    end

    local playerLinks = player.data.recordLinks
    for _, recordStoreTypes in ipairs(config.recordStoreLoadOrder) do
        for _, storeType in ipairs(recordStoreTypes) do
            local recordStore = RecordStores[storeType]
            local records = playerLinks and playerLinks[storeType]

            for _, otherPid in ipairs(peers) do
                local otherLinks = Players[otherPid].data.recordLinks
                if otherLinks ~= nil and otherLinks[storeType] ~= nil then
                    recordStore:LoadGeneratedRecords(pid, recordStore.data.generatedRecords, otherLinks[storeType])
                end

                if records ~= nil then
                    recordStore:LoadGeneratedRecords(otherPid, recordStore.data.generatedRecords, records)
                end
            end
        end
    end
end

logicHandler.GetCellContainingActor = function(actorUniqueIndex)

    for cellDescription, cell in pairs(LoadedCells) do

        if tableHelper.containsValue(cell.data.packets.actorList, actorUniqueIndex) then
            return cell
        end
    end

    return nil
end

logicHandler.SetAIForActor = function(cell, actorUniqueIndex, action, targetPid, targetUniqueIndex, posX, posY, posZ, distance, duration, shouldRepeat)

    if cell ~= nil and actorUniqueIndex ~= nil then

        local aiData = dataTableBuilder.BuildAIData(targetPid, targetUniqueIndex, action,
            posX, posY, posZ, distance, duration, shouldRepeat)

        -- Сохраните этот пакет AI в objectData актера в его ячейке, но только если
		-- связанное действие не АКТИВИРОВАТЬ, потому что мы не хотим, чтобы активация
		-- происходила каждый раз, когда кто-то загружает ячейку.
        if action ~= enumerations.ai.ACTIVATE and cell.data.objectData[actorUniqueIndex] ~= nil then

            cell.data.objectData[actorUniqueIndex].ai = aiData
            tableHelper.insertValueIfMissing(cell.data.packets.ai, actorUniqueIndex)
            cell:QuicksaveToDrive()
        end

        -- Инициализировать пакет для текущего органа власти ячейки.
        -- If a stale/non-existent authority somehow survived an abnormal disconnect,
        -- repair it on demand instead of running a periodic background scan.
        local pid = cell.authority
        if logicHandler.IsCellAuthorityValid ~= nil and
            not logicHandler.IsCellAuthorityValid(cell.description, pid) then
            pid = logicHandler.ReassignCellAuthority(cell.description, nil, "authority required for actor AI")
        end

        if pid ~= nil then
            tes3mp.ClearActorList()
            tes3mp.SetActorListPid(pid)
            tes3mp.SetActorListCell(cell.description)

            packetBuilder.AddAIActor(actorUniqueIndex, targetPid, aiData)

            -- Если орган управления ячейки уходит, мы хотим, чтобы новый орган управления ячейки
		    -- возобновил этот пакет AI, поэтому мы отправляем пакет всем посетителям ячейки,
		    -- т. е. sendToOtherVisitors имеет значение true, а SkipAttachedPlayer имеет значение false.
            tes3mp.SendActorAI(true, false)
        else
            tes3mp.LogAppend(enumerations.log.WARN, "- Skipping ActorAI send in " ..
                cell.description .. " because there is no valid cell authority")
        end

    else
        tes3mp.LogAppend(enumerations.log.ERROR, "Invalid input for logicHandler.SetAIForActor()!")
    end
end

logicHandler.IsCellLoaded = function(cellDescription)

    return LoadedCells[cellDescription] ~= nil
end

logicHandler.SetCellAuthority = function(pid, cellDescription)
    LoadedCells[cellDescription]:SetAuthority(pid)
end

logicHandler.LoadRecordStore = function(storeType)

    if RecordStores[storeType] == nil then

        RecordStores[storeType] = RecordStore(storeType)

        -- Если в этом хранилище записей есть запись данных, загрузите ее.
        if RecordStores[storeType]:HasEntry() then
            RecordStores[storeType]:LoadFromDrive()
            RecordStores[storeType]:EnsureDataStructure()
        else
		    -- В противном случае создайте для него файл данных.
            RecordStores[storeType]:CreateEntry()
        end
    end
end

logicHandler.LoadCell = function(cellDescription)
    if type(cellDescription) ~= "string" or cellDescription == "" then
        tes3mp.LogMessage(enumerations.log.ERROR,
            "[LoadCell] invalid cellDescription=" .. tostring(cellDescription) ..
            "\n" .. debug.traceback("", 2))
        return nil
    end
    if LoadedCells[cellDescription] == nil then
        LoadedCells[cellDescription] = Cell(cellDescription)
        if LoadedCells[cellDescription]:HasEntry() then
            LoadedCells[cellDescription]:LoadFromDrive()
        else
            LoadedCells[cellDescription]:CreateEntry()
        end
    else
        LoadedCells[cellDescription]:SaveActorPositions()
        LoadedCells[cellDescription]:SaveActorStatsDynamic()
    end
end

-- BTW Sticky Cell Authority
-- A cell authority is assigned once and remains locked while that player is a
-- valid, logged-in visitor of the cell. New visitors never take authority for
-- latency reasons. Reassignment happens only after the current authority
-- becomes invalid or leaves the cell.
logicHandler.invalidCellAuthorityPids = {}

logicHandler.SetCellAuthorityPlayerInvalid = function(pid, isInvalid)
    if isInvalid then
        logicHandler.invalidCellAuthorityPids[pid] = true
    else
        logicHandler.invalidCellAuthorityPids[pid] = nil
    end
end

logicHandler.IsCellAuthorityValid = function(cellDescription, pid)

    local cell = LoadedCells[cellDescription]

    if cell == nil or pid == nil then
        return false
    end

    if Players[pid] == nil or not Players[pid]:IsLoggedIn() then
        return false
    end

    if logicHandler.invalidCellAuthorityPids[pid] == true then
        return false
    end

    return tableHelper.containsValue(cell.visitors, pid)
end

logicHandler.GetFirstValidCellVisitor = function(cellDescription, excludedPid)

    local cell = LoadedCells[cellDescription]
    if cell == nil then
        return nil
    end

    -- RemoveVisitor leaves gaps in the load order.
    local firstIndex, firstPid
    for index, visitorPid in pairs(cell.visitors) do
        if visitorPid ~= excludedPid and (firstIndex == nil or index < firstIndex)
            and logicHandler.IsCellAuthorityValid(cellDescription, visitorPid) then
            firstIndex, firstPid = index, visitorPid
        end
    end

    return firstPid
end

logicHandler.ReassignCellAuthority = function(cellDescription, excludedPid, reason)

    local cell = LoadedCells[cellDescription]
    if cell == nil then
        return nil
    end

    local currentAuthorityPid = cell:GetAuthority()

    -- Keep a valid authority locked.
    if currentAuthorityPid ~= excludedPid and
        logicHandler.IsCellAuthorityValid(cellDescription, currentAuthorityPid) then
        return currentAuthorityPid
    end

    local newAuthorityPid = logicHandler.GetFirstValidCellVisitor(cellDescription, excludedPid)

    if newAuthorityPid ~= nil then
        cell:SetAuthority(newAuthorityPid)
        tes3mp.LogMessage(enumerations.log.INFO, "Sticky authority of cell " .. cellDescription ..
            " reassigned to " .. logicHandler.GetChatName(newAuthorityPid) ..
            (reason ~= nil and (" (" .. reason .. ")") or ""))
    else
        -- Do not call SetAuthority(nil), because that would attempt to send an
        -- ActorAuthority packet with an invalid attached player.
        cell.authority = nil
    end

    return newAuthorityPid
end

logicHandler.ReleaseCellAuthorityForPlayer = function(pid, reason)

    for cellDescription, cell in pairs(LoadedCells) do
        if cell:GetAuthority() == pid then
            if cell.isResetting == false then
                logicHandler.ReassignCellAuthority(cellDescription, pid, reason or "authority became invalid")
            else
                cell.authority = nil
            end
        end
    end
end

logicHandler.DetachPlayerFromCells = function(pid)

    local player = Players[pid]
    for _, cell in pairs(LoadedCells) do
        if tableHelper.containsValue(cell.visitors, pid) then
            if player ~= nil then
                cell:RemoveVisitor(pid)
            else
                tableHelper.removeValue(cell.visitors, pid)
                if cell.containerRequestPid == pid then
                    cell.isRequestingContainerData = false
                    cell.containerRequestPid = nil
                end
                if cell.actorListRequestPid == pid then
                    cell.isRequestingActorList = false
                    cell.actorListRequestPid = nil
                end
            end
        end
    end

    logicHandler.ReleaseCellAuthorityForPlayer(pid, "authority disconnected or logged out")
end

logicHandler.RestoreCellAuthorityForPlayer = function(pid)

    local player = Players[pid]
    if player == nil or not player:IsLoggedIn() then
        return
    end

    for _, cellDescription in pairs(player.cellsLoaded) do
        local cell = LoadedCells[cellDescription]
        if cell ~= nil and cell.isResetting == false then
            local authPid = cell:GetAuthority()

            if authPid == nil then
                if tableHelper.containsValue(cell.visitors, pid) then
                    cell:SetAuthority(pid)
                end
            elseif not logicHandler.IsCellAuthorityValid(cellDescription, authPid) then
                logicHandler.ReassignCellAuthority(cellDescription, nil, "authority was invalid after resurrection")
            end
        end
    end
end

logicHandler.LoadCellForPlayer = function(pid, cellDescription)

    logicHandler.LoadCell(cellDescription)

    -- Record that this player has the cell loaded
    LoadedCells[cellDescription]:AddVisitor(pid)

    local authPid = LoadedCells[cellDescription]:GetAuthority()

    -- First valid visitor becomes authority. Once assigned, authority is sticky:
    -- later visitors never replace it because of lower ping.
    if authPid == nil then
        if LoadedCells[cellDescription].isResetting == false then
            LoadedCells[cellDescription]:SetAuthority(pid)
        else
            tes3mp.LogAppend(enumerations.log.WARN, "- Ignoring setting of authority to " .. pid ..
                " because of ongoing cell reset")
        end
    elseif not logicHandler.IsCellAuthorityValid(cellDescription, authPid) then
        logicHandler.ReassignCellAuthority(cellDescription, nil, "previous authority was invalid")
    end
end

logicHandler.UnloadCell = function(cellDescription)

    if LoadedCells[cellDescription] ~= nil then

        LoadedCells[cellDescription]:SaveToDrive()
        LoadedCells[cellDescription] = nil
    end
end

logicHandler.UnloadCellForPlayer = function(pid, cellDescription)

    if LoadedCells[cellDescription] ~= nil then

        -- No longer record that this player has the cell loaded
        LoadedCells[cellDescription]:RemoveVisitor(pid)
        LoadedCells[cellDescription]:SaveActorPositions()
        LoadedCells[cellDescription]:SaveActorStatsDynamic()
        LoadedCells[cellDescription]:QuicksaveToDrive()

        local cell = LoadedCells[cellDescription]

        -- Sticky authority is changed only when the current authority actually
        -- leaves or is no longer a valid visitor. No ping comparison is used.
        if cell.isResetting == false then
            if cell:GetAuthority() == pid then
                logicHandler.ReassignCellAuthority(cellDescription, pid, "authority left cell")
            elseif cell:GetAuthority() ~= nil and
                not logicHandler.IsCellAuthorityValid(cellDescription, cell:GetAuthority()) then
                logicHandler.ReassignCellAuthority(cellDescription, nil, "authority became invalid")
            end
        elseif cell:GetAuthority() == pid then
            cell.authority = nil
        end
    end
end

logicHandler.LoadRegionForPlayer = function(pid, regionName, isTeleported)

    if regionName == "" then return end

    tes3mp.LogMessage(enumerations.log.INFO, "Loading region " .. regionName .. " for " ..
        logicHandler.GetChatName(pid))

    -- Record that this player has the region loaded
    WorldInstance:AddRegionVisitor(pid, regionName)
    local authPid = WorldInstance:GetRegionAuthority(regionName)

    -- Set the latest known weather for this player; if isTeleported is true, the weather
    -- will be forced, i.e. set instantly to how it is for the authority
    WorldInstance:LoadRegionWeather(regionName, pid, false, isTeleported)

    -- If the region's authority is nil, set this player as the authority
    if authPid == nil then
        WorldInstance:SetRegionAuthority(pid, regionName)
    else
        -- If the player has been teleported here, we'll be receiving an update for this weather
        -- from the region authority, so store this new visitor in the forcedUpdatePids for when
        -- that packet arrives
        if isTeleported then
            WorldInstance:AddForcedWeatherUpdatePid(pid, regionName)

        -- Only set this new visitor as the authority if they haven't been teleported here and
        -- their ping is noticeably lower than that of the current authority
        elseif not isTeleported and
            tes3mp.GetAvgPing(pid) < (tes3mp.GetAvgPing(authPid) - config.pingDifferenceRequiredForAuthority) then
            tes3mp.LogMessage(enumerations.log.WARN, "Player " .. logicHandler.GetChatName(pid) ..
                " took over authority from player " .. logicHandler.GetChatName(authPid) ..
                " in region " .. regionName .. " for latency reasons")
            WorldInstance:SetRegionAuthority(pid, regionName)
        end
    end
end

logicHandler.UnloadRegionForPlayer = function(pid, regionName)

    if regionName == "" then return end

    if WorldInstance.storedRegions[regionName] ~= nil then

        tes3mp.LogMessage(enumerations.log.INFO, "Unloading region " .. regionName .. " for " .. logicHandler.GetChatName(pid))

        -- No longer record that this player has the region loaded
        WorldInstance:RemoveRegionVisitor(pid, regionName)

        -- If this player was the region's authority, set another player
        -- as the authority
        if WorldInstance:GetRegionAuthority(regionName) == pid then

            local visitors = WorldInstance.storedRegions[regionName].visitors

            if tableHelper.getCount(visitors) > 0 then
                local newAuthorityPid = logicHandler.GetLowestPingPid(visitors)
                WorldInstance:SetRegionAuthority(newAuthorityPid, regionName)
            else
                WorldInstance.storedRegions[regionName].authority = nil
            end
        end
    end
end

logicHandler.ResetCell = function(pid, cellDescription)

    tes3mp.SendMessage(pid, "Resetting cell " .. cellDescription .. "\n")

    -- If the desired cell is not loaded, load it temporarily
    if LoadedCells[cellDescription] == nil then
        logicHandler.LoadCell(cellDescription)
        unloadCellAtEnd = true
    end

    LoadedCells[cellDescription].isResetting = true
    LoadedCells[cellDescription].data.objectData = {}
    LoadedCells[cellDescription].data.packets = {}
    LoadedCells[cellDescription]:EnsurePacketTables()
    LoadedCells[cellDescription].data.loadState.hasFullActorList = false
    LoadedCells[cellDescription].data.loadState.hasFullContainerData = false
    LoadedCells[cellDescription]:ClearRecordLinks()

    -- Unload a temporarily loaded cell
    if unloadCellAtEnd then
        logicHandler.UnloadCell(cellDescription)
    end

    tes3mp.ClearCellsToReset()
    tes3mp.AddCellToReset(cellDescription)
    tes3mp.SendCellReset(pid, true)
end

return logicHandler
