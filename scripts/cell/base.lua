require("patterns")
contentFixer = require("contentFixer")
tableHelper = require("tableHelper")
inventoryHelper = require("inventoryHelper")
packetBuilder = require("packetBuilder")
local BaseCell = class("BaseCell")
function BaseCell:__init(cellDescription)
    -- ▼ Defensive: если описание некорректно, превращаем в «пустую» ячейку
    --    вместо краша. Все методы будут работать, но ячейка бесполезна.
    if type(cellDescription) ~= "string" or cellDescription == "" then
        tes3mp.LogMessage(enumerations.log.ERROR,
            "[BaseCell] invalid cellDescription=" .. tostring(cellDescription) ..
            "\n" .. debug.traceback("", 2))
        cellDescription = "__INVALID_CELL__"   -- маркер-заглушка
    end
	
    self.data = { entry = { description = cellDescription, creationTime = os.time()}, loadState = { hasFullActorList = false, hasFullContainerData = false }, lastVisit = {}, objectData = {}, packets = {}, recordLinks = {}}
    self:EnsurePacketTables()
    self.description = cellDescription
    self.visitors = {}
    self.authority = nil
    self.isRequestingContainerData = false
    self.containerRequestPid = nil
    self.isRequestingActorList = false
    self.actorListRequestPid = nil
    self.isResetting = false
    self.unusableContainerUniqueIndexes = {}
    self.isExterior = false
    -- ▼ string.match уже гарантированно не упадёт: cellDescription точно string
    if string.match(cellDescription, patterns.exteriorCell) then
        self.isExterior = true
        local _, _, gridX, gridY = string.find(cellDescription, patterns.exteriorCell)
        self.gridX = tonumber(gridX)
        self.gridY = tonumber(gridY)
    end
end
function BaseCell:ContainsPosition(posX, posY)

    local cellSize = 8192
    if self.isExterior then
        local correctGridX = math.floor(posX / cellSize)
        local correctGridY = math.floor(posY / cellSize)
        if self.gridX ~= correctGridX or self.gridY ~= correctGridY then
            return false
        end
    end
    return true
end
function BaseCell:HasEntry()
    return self.hasEntry
end
function BaseCell:EnsurePacketTables()
    if self.data.packets == nil then self.data.packets = {} end
    for _, packetType in pairs(config.cellPacketTypes) do
        if self.data.packets[packetType] == nil then
            self.data.packets[packetType] = {}
        end
    end
end
function BaseCell:EnsurePacketValidity()
    for packetType, packetArray in pairs(self.data.packets) do
        for arrayIndex, uniqueIndex in pairs(self.data.packets[packetType]) do
            if self.data.objectData[uniqueIndex] == nil then
                tableHelper.removeValue(self.data.packets[packetType], uniqueIndex)
            end
        end
    end
end
function BaseCell:AddLinkToRecord(storeType, recordId, uniqueIndex)
    if self.data.recordLinks == nil then self.data.recordLinks = {} end
    local recordStore = RecordStores[storeType]
    if recordStore ~= nil then
        local recordLinks = self.data.recordLinks
        if recordLinks[storeType] == nil then recordLinks[storeType] = {} end
        if recordLinks[storeType][recordId] == nil then recordLinks[storeType][recordId] = {} end
        if not tableHelper.containsValue(self.data.recordLinks[storeType][recordId], uniqueIndex) then
            table.insert(self.data.recordLinks[storeType][recordId], uniqueIndex)
        end
        recordStore:AddLinkToCell(recordId, self)
        recordStore:QuicksaveToDrive()
    end
end
function BaseCell:RemoveLinkToRecord(storeType, recordId, uniqueIndex)
    local recordStore = RecordStores[storeType]
    if recordStore ~= nil then
        local recordLinks = self.data.recordLinks
        if recordLinks ~= nil and recordLinks[storeType] ~= nil and recordLinks[storeType][recordId] ~= nil then
            local linkIndex = tableHelper.getIndexByValue(recordLinks[storeType][recordId], uniqueIndex)
            if linkIndex ~= nil then
                recordLinks[storeType][recordId][linkIndex] = nil
            end
            local remainingIndexCount = tableHelper.getCount(recordLinks[storeType][recordId])
            if remainingIndexCount == 0 then
                recordLinks[storeType][recordId] = nil
                recordStore:RemoveLinkToCell(recordId, self)
                recordStore:QuicksaveToDrive()
            end
        end
    end
end
function BaseCell:ClearRecordLinks()
    for storeType, storeLinksTable in pairs(self.data.recordLinks) do
        local recordStore = RecordStores[storeType]
        if recordStore ~= nil then
            for recordId, uniqueIndexes in pairs(storeLinksTable) do
                for _, uniqueIndex in pairs(uniqueIndexes) do
                    self:RemoveLinkToRecord(storeType, recordId, uniqueIndex)
                end
            end
        end
    end
end
function BaseCell:GetVisitorCount()
    return tableHelper.getCount(self.visitors)
end
function BaseCell:AddVisitor(pid)
    if not tableHelper.containsValue(self.visitors, pid) then
        table.insert(self.visitors, pid)
        Players[pid]:AddCellLoaded(self.description)
        self:LoadGeneratedRecords(pid)
        local shouldSendInfo = false
        local lastVisitTimestamp = self.data.lastVisit[Players[pid].accountName]
        if lastVisitTimestamp == nil then
            shouldSendInfo = true
        elseif Players[pid].data.timestamps.lastLogin > lastVisitTimestamp then
            shouldSendInfo = true
        end
        if shouldSendInfo == true then
            contentFixer.FixCell(pid, self.description)
            self:LoadInitialCellData(pid)
        end
        self:LoadMomentaryCellData(pid)
        if not self:HasFullContainerData() and not self.isRequestingContainerData then
            self:RequestContainers(pid)
        end
        if not self:HasFullActorList() and not self.isRequestingActorList then
            self:RequestActorList(pid)
        end
    end
end
function BaseCell:RemoveVisitor(pid)
    if tableHelper.containsValue(self.visitors, pid) then
        tableHelper.removeValue(self.visitors, pid)
        Players[pid]:RemoveCellLoaded(self.description)
        self:SaveLastVisit(Players[pid].accountName)
        if self.isRequestingContainerData == true and self.containerRequestPid == pid then
            self.isRequestingContainerData = false
            self.containerRequestPid = nil
        end
        if self.isRequestingActorList == true and self.actorListRequestPid == pid then
            self.isRequestingActorList = false
            self.actorListRequestPid = nil
        end
    end
end
function BaseCell:GetAuthority()
    return self.authority
end
function BaseCell:SetAuthority(pid)
    self.authority = pid
    self:LoadActorAuthority(pid)
end
function BaseCell:ContainsObject(uniqueIndex)
    if self.data.objectData[uniqueIndex] ~= nil and self.data.objectData[uniqueIndex].refId ~= nil then
        return true
    end
    return false
end
function BaseCell:HasFullContainerData()
    if self.data.loadState.hasFullContainerData == true then
        return true
    end
    return false
end
function BaseCell:HasFullActorList()
    if self.data.loadState.hasFullActorList == true then
        return true
    end
    return false
end
function BaseCell:InitializeObjectData(uniqueIndex, refId)
    if uniqueIndex ~= nil and refId ~= nil and self.data.objectData[uniqueIndex] == nil then
        self.data.objectData[uniqueIndex] = {}
        self.data.objectData[uniqueIndex].refId = refId
    end
end
function BaseCell:DeleteObjectData(uniqueIndex)
    if self.data.objectData[uniqueIndex] == nil then
        return
    end
    local summon = self.data.objectData[uniqueIndex].summon
    if summon ~= nil then
        if summon.summoner.playerName ~= nil and logicHandler.IsPlayerNameLoggedIn(summon.summoner.playerName) then
            logicHandler.GetPlayerByName(summon.summoner.playerName).summons[uniqueIndex] = nil
        end
    end
    for packetIndex, packetType in pairs(self.data.packets) do
        tableHelper.removeValue(self.data.packets[packetIndex], uniqueIndex)
    end
    self.data.objectData[uniqueIndex] = nil
end
function BaseCell:MoveObjectData(uniqueIndex, newCell)
    if self.description == newCell.description then return end
    for packetIndex, packetType in pairs(self.data.packets) do
        if tableHelper.containsValue(self.data.packets[packetIndex], uniqueIndex) then
            table.insert(newCell.data.packets[packetIndex], uniqueIndex)
            tableHelper.removeValue(self.data.packets[packetIndex], uniqueIndex)
        end
    end
    newCell.data.objectData[uniqueIndex] = self.data.objectData[uniqueIndex]
    self.data.objectData[uniqueIndex] = nil
end
function BaseCell:SaveLastVisit(playerName)
    self.data.lastVisit[playerName] = os.time()
end
function BaseCell:SaveObjectsDeleted(objects)
    local temporaryLoadedCells = {}
    for uniqueIndex, object in pairs(objects) do
        local refId = object.refId
        local wasMovedHere = tableHelper.containsValue(self.data.packets.cellChangeFrom, uniqueIndex)
        if wasMovedHere == true then
            local originalCellDescription = self.data.objectData[uniqueIndex].cellChangeFrom
            if LoadedCells[originalCellDescription] == nil then
                logicHandler.LoadCell(originalCellDescription)
                table.insert(temporaryLoadedCells, originalCellDescription)
            end
            local originalCell = LoadedCells[originalCellDescription]
            originalCell:DeleteObjectData(uniqueIndex)
            table.insert(originalCell.data.packets.delete, uniqueIndex)
            originalCell:InitializeObjectData(uniqueIndex, refId)
            self:DeleteObjectData(uniqueIndex)
        else
            local wasPlacedHere = tableHelper.containsValue(self.data.packets.place, uniqueIndex) or
                tableHelper.containsValue(self.data.packets.spawn, uniqueIndex)
            self:DeleteObjectData(uniqueIndex)
            if not wasPlacedHere then
                table.insert(self.data.packets.delete, uniqueIndex)
                self:InitializeObjectData(uniqueIndex, refId)
            elseif logicHandler.IsGeneratedRecord(refId) then
                local recordStore = logicHandler.GetRecordStoreByRecordId(refId)
                if recordStore ~= nil then
                    self:RemoveLinkToRecord(recordStore.storeType, refId, uniqueIndex)
                end
            end
        end
    end
    for arrayIndex, originalCellDescription in pairs(temporaryLoadedCells) do
        logicHandler.UnloadCell(originalCellDescription)
    end
end
function BaseCell:SaveObjectsPlaced(objects)
    for uniqueIndex, object in pairs(objects) do
        local location = object.location
        if tableHelper.getCount(location) == 6 and tableHelper.usesNumericalValues(location) and
            self:ContainsPosition(location.posX, location.posY) then
            local refId = object.refId
            self:InitializeObjectData(uniqueIndex, refId)
            local count = object.count
            local charge = object.charge
            local enchantmentCharge = object.enchantmentCharge
            local soul = object.soul
            local goldValue = object.goldValue
            if count ~= 1 then
                self.data.objectData[uniqueIndex].count = count
            end
            if charge ~= -1 then
                self.data.objectData[uniqueIndex].charge = charge
            end
            if enchantmentCharge ~= -1 then
                self.data.objectData[uniqueIndex].enchantmentCharge = enchantmentCharge
            end
            if soul ~= "" then
               self.data.objectData[uniqueIndex].soul = soul
            end
            if goldValue ~= 1 then
                self.data.objectData[uniqueIndex].goldValue = goldValue
            end
            self.data.objectData[uniqueIndex].location = location
            self.data.objectData[uniqueIndex].scale = 1
            tableHelper.insertValueIfMissing(self.data.packets.scale, uniqueIndex)
            table.insert(self.data.packets.place, uniqueIndex)
            if logicHandler.IsGeneratedRecord(refId) then
                local recordStore = logicHandler.GetRecordStoreByRecordId(refId)
                if recordStore ~= nil then
                    self:AddLinkToRecord(recordStore.storeType, refId, uniqueIndex)
                end
            end
        end
    end
    self:QuicksaveToDrive()
end
function BaseCell:SaveObjectsSpawned(objects)
    for uniqueIndex, object in pairs(objects) do
        local location = object.location
        if tableHelper.getCount(location) == 6 and tableHelper.usesNumericalValues(location) and
            self:ContainsPosition(location.posX, location.posY) then
            local refId = object.refId
            self:InitializeObjectData(uniqueIndex, refId)
            self.data.objectData[uniqueIndex].location = location
            self.data.objectData[uniqueIndex].scale = 1
            tableHelper.insertValueIfMissing(self.data.packets.scale, uniqueIndex)
            if object.summon ~= nil then
                local summonDuration = object.summon.duration
                if summonDuration > 0 then
                    local summon = {}
                    summon.duration = object.summon.duration
                    summon.effectId = object.summon.effectId
                    summon.spellId = object.summon.spellId
                    summon.startTime = object.summon.startTime
                    summon.summoner = {}
                    local hasPlayerSummoner = object.summon.hasPlayerSummoner
                    if hasPlayerSummoner then
                        local summonerPid = object.summon.summoner.pid
                        summon.summoner.playerName = object.summon.summoner.playerName
                        Players[summonerPid].summons[uniqueIndex] = refId
                    else
                        summon.summoner.refId = object.summon.summoner.refId
                        summon.summoner.uniqueIndex = object.summon.summoner.uniqueIndex
                    end
                    self.data.objectData[uniqueIndex].summon = summon
                end
            end
            table.insert(self.data.packets.spawn, uniqueIndex)
            table.insert(self.data.packets.actorList, uniqueIndex)
            if logicHandler.IsGeneratedRecord(refId) then
                local recordStore = logicHandler.GetRecordStoreByRecordId(refId)
                if recordStore ~= nil then
                    self:AddLinkToRecord(recordStore.storeType, refId, uniqueIndex)
                end
            end
        end
    end
end
function BaseCell:SaveObjectsLocked(objects)
    for uniqueIndex, object in pairs(objects) do
        local refId = object.refId
        local lockLevel = object.lockLevel
        self:InitializeObjectData(uniqueIndex, refId)
        self.data.objectData[uniqueIndex].lockLevel = lockLevel
        tableHelper.insertValueIfMissing(self.data.packets.lock, uniqueIndex)
    end
end
function BaseCell:SaveObjectsMiscellaneous(objects)
    for uniqueIndex, object in pairs(objects) do
        local refId = object.refId
        self:InitializeObjectData(uniqueIndex, refId)
        self.data.objectData[uniqueIndex].goldPool = object.goldPool
        self.data.objectData[uniqueIndex].lastGoldRestockHour = object.lastGoldRestockHour
        self.data.objectData[uniqueIndex].lastGoldRestockDay = object.lastGoldRestockDay
        tableHelper.insertValueIfMissing(self.data.packets.miscellaneous, uniqueIndex)
    end
end
function BaseCell:SaveObjectTrapsTriggered(objects)
    for uniqueIndex, object in pairs(objects) do
        local refId = object.refId
        self:InitializeObjectData(uniqueIndex, refId)
        tableHelper.insertValueIfMissing(self.data.packets.trap, uniqueIndex)
    end
end
function BaseCell:SaveObjectsScaled(objects)
    for uniqueIndex, object in pairs(objects) do
        local refId = object.refId
        local scale = object.scale
        self:InitializeObjectData(uniqueIndex, refId)
        self.data.objectData[uniqueIndex].scale = scale
        tableHelper.insertValueIfMissing(self.data.packets.scale, uniqueIndex)
    end
end
function BaseCell:SaveObjectStates(objects)
    for uniqueIndex, object in pairs(objects) do
        local refId = object.refId
        local state = object.state
        self:InitializeObjectData(uniqueIndex, refId)
        self.data.objectData[uniqueIndex].state = state
        tableHelper.insertValueIfMissing(self.data.packets.state, uniqueIndex)
    end
end
function BaseCell:SaveDoorStates(objects)
    for uniqueIndex, object in pairs(objects) do
        local refId = object.refId
        local doorState = object.doorState
        self:InitializeObjectData(uniqueIndex, refId)
        self.data.objectData[uniqueIndex].doorState = doorState
        tableHelper.insertValueIfMissing(self.data.packets.doorState, uniqueIndex)
    end
end
function BaseCell:SaveClientScriptLocals(objects)
    for uniqueIndex, object in pairs(objects) do
        local refId = object.refId
        local variables = object.variables
        self:InitializeObjectData(uniqueIndex, refId)
        if self.data.objectData[uniqueIndex].variables == nil then
            self.data.objectData[uniqueIndex].variables = {}
        end
        for variableType, variableTable in pairs(object.variables) do
            if self.data.objectData[uniqueIndex].variables[variableType] == nil then
                self.data.objectData[uniqueIndex].variables[variableType] = {}
            end
            for internalIndex, value in pairs(variableTable) do
                self.data.objectData[uniqueIndex].variables[variableType][internalIndex] = value
            end
        end
        tableHelper.insertValueIfMissing(self.data.packets.clientScriptLocal, uniqueIndex)
    end
end
function BaseCell:SaveContainers(pid)
    tes3mp.ReadReceivedObjectList()
    tes3mp.CopyReceivedObjectListToStore()
    local packetOrigin = tes3mp.GetObjectListOrigin()
    local action = tes3mp.GetObjectListAction()
    local subAction = tes3mp.GetObjectListContainerSubAction()
    for objectIndex = 0, tes3mp.GetObjectListSize() - 1 do
        local uniqueIndex = tes3mp.GetObjectRefNum(objectIndex) .. "-" .. tes3mp.GetObjectMpNum(objectIndex)
        local refId = tes3mp.GetObjectRefId(objectIndex)
        self:InitializeObjectData(uniqueIndex, refId)
        tableHelper.insertValueIfMissing(self.data.packets.container, uniqueIndex)
        local inventory = self.data.objectData[uniqueIndex].inventory
        if inventory == nil or action == enumerations.container.SET then
            inventory = {}
        end
        for itemIndex = 0, tes3mp.GetContainerChangesSize(objectIndex) - 1 do
            local itemRefId = tes3mp.GetContainerItemRefId(objectIndex, itemIndex)
            local itemCount = tes3mp.GetContainerItemCount(objectIndex, itemIndex)
            local itemCharge = tes3mp.GetContainerItemCharge(objectIndex, itemIndex)
            local itemEnchantmentCharge = tes3mp.GetContainerItemEnchantmentCharge(objectIndex, itemIndex)
            local itemSoul = tes3mp.GetContainerItemSoul(objectIndex, itemIndex)
            local actionCount = tes3mp.GetContainerItemActionCount(objectIndex, itemIndex)
            if inventoryHelper.containsItem(inventory, itemRefId, itemCharge, itemEnchantmentCharge, itemSoul) then
                local foundIndex = inventoryHelper.getItemIndex(inventory, itemRefId, itemCharge,
                    itemEnchantmentCharge, itemSoul)
                local item = inventory[foundIndex]
                if action == enumerations.container.ADD then
                    item.count = item.count + itemCount
                elseif action == enumerations.container.REMOVE then
                    local newCount = item.count - actionCount
                    if newCount > 0 then
                        item.count = newCount
                    elseif newCount == 0 then
                        inventory[foundIndex] = nil
                    else
                        actionCount = item.count
                        tes3mp.SetContainerItemActionCountByIndex(objectIndex, itemIndex, actionCount)
                        inventory[foundIndex] = nil
                    end
                    if inventory[foundIndex] == nil and logicHandler.IsGeneratedRecord(itemRefId) then
                        local recordStore = logicHandler.GetRecordStoreByRecordId(itemRefId)
                        if recordStore ~= nil then
                            self:RemoveLinkToRecord(recordStore.storeType, itemRefId, uniqueIndex)
                        end
                    end
                end
            else
                if action == enumerations.container.REMOVE then
                    tes3mp.SetContainerItemActionCountByIndex(objectIndex, itemIndex, 0)
                else
                    inventoryHelper.addItem(inventory, itemRefId, itemCount, itemCharge, itemEnchantmentCharge, itemSoul)
                    if logicHandler.IsGeneratedRecord(itemRefId) then
                        local recordStore = logicHandler.GetRecordStoreByRecordId(itemRefId)
                        if recordStore ~= nil then
                            self:AddLinkToRecord(recordStore.storeType, itemRefId, uniqueIndex)
                        end
                    end
                end
            end
        end
        tableHelper.cleanNils(inventory)
        self.data.objectData[uniqueIndex].inventory = inventory
    end
    if subAction == enumerations.containerSub.REPLY_TO_REQUEST then
        tes3mp.SendContainer(true, true)
    elseif packetOrigin == enumerations.packetOrigin.CLIENT_SCRIPT_LOCAL or
        packetOrigin == enumerations.packetOrigin.CLIENT_SCRIPT_GLOBAL or
        packetOrigin == enumerations.packetOrigin.CLIENT_DIALOGUE then
        tes3mp.SendContainer(true, true)
    else
        tes3mp.SendContainer(true, false)
    end
    self:QuicksaveToDrive()
    if self.isRequestingContainerData == true and self.containerRequestPid == pid and
        subAction == enumerations.containerSub.REPLY_TO_REQUEST then
        self.isRequestingContainerData = false
        self.data.loadState.hasFullContainerData = true
    end
end
function BaseCell:SaveActorsByPacketType(packetType, actors)
    if packetType == "ActorList" then
        self:SaveActorList(actors)
    elseif packetType == "ActorEquipment" then
        self:SaveActorEquipment(actors)
    elseif packetType == "ActorSpellsActive" then
        self:SaveActorSpellsActive(actors)
    elseif packetType == "ActorDeath" then
        self:SaveActorDeath(actors)
    end    
end
function BaseCell:SaveObjectsByPacketType(packetType, objects)
    if packetType == "ObjectPlace" then
        self:SaveObjectsPlaced(objects)
    elseif packetType == "ObjectSpawn" then
        self:SaveObjectsSpawned(objects)
    elseif packetType == "ObjectDelete" then
        self:SaveObjectsDeleted(objects)
    elseif packetType == "ObjectLock" then
        self:SaveObjectsLocked(objects)
    elseif packetType == "ObjectMiscellaneous" then
        self:SaveObjectsMiscellaneous(objects)
    elseif packetType == "ObjectTrap" then
        self:SaveObjectTrapsTriggered(objects)
    elseif packetType == "ObjectScale" then
        self:SaveObjectsScaled(objects)
    elseif packetType == "ObjectState" then
        self:SaveObjectStates(objects)
    elseif packetType == "DoorState" then
        self:SaveDoorStates(objects)
    elseif packetType == "ClientScriptLocal" then
        self:SaveClientScriptLocals(objects)
    end
end
function BaseCell:SaveActorList(actors)
    for uniqueIndex, actor in pairs(actors) do
        self:InitializeObjectData(uniqueIndex, actor.refId)
        tableHelper.insertValueIfMissing(self.data.packets.actorList, uniqueIndex)
    end
    self:QuicksaveToDrive()
    if self.isRequestingActorList == true then
        self.isRequestingActorList = false
        self.data.loadState.hasFullActorList = true
    end
end
function BaseCell:SaveActorPositions()
    tes3mp.ReadCellActorList(self.description)
    local actorListSize = tes3mp.GetActorListSize()
    if actorListSize == 0 then
        return
    end
    for objectIndex = 0, actorListSize - 1 do
        local uniqueIndex = tes3mp.GetActorRefNum(objectIndex) .. "-" .. tes3mp.GetActorMpNum(objectIndex)
        if tes3mp.DoesActorHavePosition(objectIndex) == true and self:ContainsObject(uniqueIndex) then
            self.data.objectData[uniqueIndex].location = { posX = tes3mp.GetActorPosX(objectIndex), posY = tes3mp.GetActorPosY(objectIndex), posZ = tes3mp.GetActorPosZ(objectIndex), rotX = tes3mp.GetActorRotX(objectIndex), rotY = tes3mp.GetActorRotY(objectIndex), rotZ = tes3mp.GetActorRotZ(objectIndex)}
            tableHelper.insertValueIfMissing(self.data.packets.position, uniqueIndex)
        end
    end
end
function BaseCell:SaveActorStatsDynamic()
    tes3mp.ReadCellActorList(self.description)
    local actorListSize = tes3mp.GetActorListSize()
    if actorListSize == 0 then
        return
    end
    for objectIndex = 0, actorListSize - 1 do
        local uniqueIndex = tes3mp.GetActorRefNum(objectIndex) .. "-" .. tes3mp.GetActorMpNum(objectIndex)
        if tes3mp.DoesActorHaveStatsDynamic(objectIndex) == true and self:ContainsObject(uniqueIndex) then
            self.data.objectData[uniqueIndex].stats = { healthBase = tes3mp.GetActorHealthBase(objectIndex), healthCurrent = tes3mp.GetActorHealthCurrent(objectIndex), healthModified = tes3mp.GetActorHealthModified(objectIndex), magickaBase = tes3mp.GetActorMagickaBase(objectIndex), magickaCurrent = tes3mp.GetActorMagickaCurrent(objectIndex), magickaModified = tes3mp.GetActorMagickaModified(objectIndex), fatigueBase = tes3mp.GetActorFatigueBase(objectIndex), fatigueCurrent = tes3mp.GetActorFatigueCurrent(objectIndex), fatigueModified = tes3mp.GetActorFatigueModified(objectIndex)}
            tableHelper.insertValueIfMissing(self.data.packets.statsDynamic, uniqueIndex)
        end
    end
end
function BaseCell:SaveActorEquipment(actors)
    for uniqueIndex, actor in pairs(actors) do
        if self:ContainsObject(uniqueIndex) then
            self.data.objectData[uniqueIndex].equipment = {}
            for equipmentIndex, item in pairs(actor.equipment) do
                self.data.objectData[uniqueIndex].equipment[equipmentIndex] = item
            end
            tableHelper.insertValueIfMissing(self.data.packets.equipment, uniqueIndex)
        end
    end
    self:QuicksaveToDrive()
end
function BaseCell:SaveActorSpellsActive(actors)
    for uniqueIndex, actor in pairs(actors) do
        if self:ContainsObject(uniqueIndex) then
            local action = actor.spellActiveChangesAction
            if action == enumerations.spellbook.SET or self.data.objectData[uniqueIndex].spellsActive == nil then
                self.data.objectData[uniqueIndex].spellsActive = {}
            end
            for spellId, spellInstances in pairs(actor.spellsActive) do
                if action == enumerations.spellbook.SET or action == enumerations.spellbook.ADD then
                    if self.data.objectData[uniqueIndex].spellsActive[spellId] == nil then
                        self.data.objectData[uniqueIndex].spellsActive[spellId] = {}
                    end
                    for _, spellInstanceValues in pairs(spellInstances) do
                        local spellInstanceIndex
                        if spellInstanceValues.stackingState then
                            spellInstanceIndex = tableHelper.getUnusedNumericalIndex(
                                self.data.objectData[uniqueIndex].spellsActive[spellId])
                        else
                            spellInstanceIndex = 1
                        end
                        self.data.objectData[uniqueIndex].spellsActive[spellId][spellInstanceIndex] = { displayName = spellInstanceValues.displayName, stackingState = spellInstanceValues.stackingState, effects = tableHelper.deepCopy(spellInstanceValues.effects), startTime = os.time()}
                        if spellInstanceValues.caster ~= nil then
                            self.data.objectData[uniqueIndex].spellsActive[spellId][spellInstanceIndex].caster = { playerName = spellInstanceValues.caster.playerName, refId = spellInstanceValues.caster.refId, uniqueIndex = spellInstanceValues.caster.uniqueIndex }
                        end
                    end
                elseif action == enumerations.spellbook.REMOVE then
                    if self.data.objectData[uniqueIndex].spellsActive[spellId] ~= nil then
                        self.data.objectData[uniqueIndex].spellsActive[spellId][1] = nil
                        if tableHelper.getCount(self.data.objectData[uniqueIndex].spellsActive[spellId]) == 0 then
                            self.data.objectData[uniqueIndex].spellsActive[spellId] = nil
                        end
                    end
                end
            end
            if action == enumerations.spellbook.REMOVE then
                tableHelper.cleanNils(self.data.objectData[uniqueIndex].spellsActive)
            end
            if tableHelper.getCount(self.data.objectData[uniqueIndex].spellsActive) > 0 then
                tableHelper.insertValueIfMissing(self.data.packets.spellsActive, uniqueIndex)
            else
                tableHelper.removeValue(self.data.packets.spellsActive, uniqueIndex)
            end
        end
    end
    self:QuicksaveToDrive()
end
function BaseCell:SaveActorDeath(actors)
    if self.data.packets.death == nil then
        self.data.packets.death = {}
    end
    for uniqueIndex, actor in pairs(actors) do
        if self:ContainsObject(uniqueIndex) then
            self.data.objectData[uniqueIndex].deathState = actor.deathState
            if actor.killer.pid ~= nil then
                self.data.objectData[uniqueIndex].killer = { playerName = actor.killer.playerName }
            elseif actor.killerName ~= "" then
                self.data.objectData[uniqueIndex].killer = { refId = actor.killer.refId, uniqueIndex = actor.killer.uniqueIndex}
            end
            tableHelper.insertValueIfMissing(self.data.packets.death, uniqueIndex)
        end
    end
    self:QuicksaveToDrive()
end
function BaseCell:SaveActorCellChanges(pid)
    local temporaryLoadedCells = {}
    tes3mp.ReadReceivedActorList()
    for actorIndex = 0, tes3mp.GetActorListSize() - 1 do
        local uniqueIndex = tes3mp.GetActorRefNum(actorIndex) .. "-" .. tes3mp.GetActorMpNum(actorIndex)
        local newCellDescription = tes3mp.GetActorCell(actorIndex)
        if newCellDescription == self.description then
            if LoadedCells[newCellDescription] == nil then
                logicHandler.LoadCell(newCellDescription)
                table.insert(temporaryLoadedCells, newCellDescription)
            end
            local newCell = LoadedCells[newCellDescription]
            if self.data.objectData[uniqueIndex] ~= nil then
                if tableHelper.containsValue(self.data.packets.spawn, uniqueIndex) == true then
                    local refId = self.data.objectData[uniqueIndex].refId
                    if logicHandler.IsGeneratedRecord(refId) then
                        local recordStore = logicHandler.GetRecordStoreByRecordId(refId)
                        if recordStore ~= nil then
                            newCell:AddLinkToRecord(recordStore.storeType, refId, uniqueIndex)
                            self:RemoveLinkToRecord(recordStore.storeType, refId, uniqueIndex)
                        end
                        for _, visitorPid in pairs(newCell.visitors) do
                            if pid ~= visitorPid then
                                recordStore:LoadGeneratedRecords(visitorPid, recordStore.data.generatedRecords, { refId })
                            end
                        end
                    end
                    for _, player in pairs(Players) do
                        if pid ~= player.pid and not tableHelper.containsValue(self.visitors, player.pid) then
                            self:LoadActorPackets(player.pid, self.data.objectData, { uniqueIndex })
                        end
                    end
                    self:MoveObjectData(uniqueIndex, newCell)
                elseif tableHelper.containsValue(self.data.packets.cellChangeFrom, uniqueIndex) == true then
                    local originalCellDescription = self.data.objectData[uniqueIndex].cellChangeFrom
                    if originalCellDescription == newCellDescription then
                        self:MoveObjectData(uniqueIndex, newCell)
                        tableHelper.removeValue(newCell.data.packets.cellChangeTo, uniqueIndex)
                        tableHelper.removeValue(newCell.data.packets.cellChangeFrom, uniqueIndex)
                        newCell.data.objectData[uniqueIndex].cellChangeTo = nil
                        newCell.data.objectData[uniqueIndex].cellChangeFrom = nil
                    else
                        self:MoveObjectData(uniqueIndex, newCell)
                        if LoadedCells[originalCellDescription] == nil then
                            logicHandler.LoadCell(originalCellDescription)
                            table.insert(temporaryLoadedCells, originalCellDescription)
                        end
                        local originalCell = LoadedCells[originalCellDescription]
                        if originalCell.data.objectData[uniqueIndex] ~= nil then
                            originalCell.data.objectData[uniqueIndex].cellChangeTo = newCellDescription
                        end
                    end
                elseif self.data.objectData[uniqueIndex].cellChangeTo ~= newCellDescription then
                    self:MoveObjectData(uniqueIndex, newCell)
                    table.insert(self.data.packets.cellChangeTo, uniqueIndex)
                    if self.data.objectData[uniqueIndex] == nil then
                        self.data.objectData[uniqueIndex] = {}
                    end
                    self.data.objectData[uniqueIndex].cellChangeTo = newCellDescription
                    table.insert(newCell.data.packets.cellChangeFrom, uniqueIndex)
                    newCell.data.objectData[uniqueIndex].cellChangeFrom = self.description
                end
                if newCell.data.objectData[uniqueIndex] ~= nil then
                    newCell.data.objectData[uniqueIndex].location = { posX = tes3mp.GetActorPosX(actorIndex), posY = tes3mp.GetActorPosY(actorIndex), posZ = tes3mp.GetActorPosZ(actorIndex), rotX = tes3mp.GetActorRotX(actorIndex), rotY = tes3mp.GetActorRotY(actorIndex), rotZ = tes3mp.GetActorRotZ(actorIndex)}
                end
            end
        end
    end
    for arrayIndex, newCellDescription in pairs(temporaryLoadedCells) do
        logicHandler.UnloadCell(newCellDescription)
    end
    self:QuicksaveToDrive()
end
function BaseCell:LoadActorPackets(pid, objectData, uniqueIndexArray)
    local packets = self.data.packets
    self:LoadObjectsDeleted(pid, objectData, tableHelper.getValueOverlap(uniqueIndexArray, packets.delete))
    self:LoadObjectsSpawned(pid, objectData, tableHelper.getValueOverlap(uniqueIndexArray, packets.spawn))
    self:LoadObjectsScaled(pid, objectData, tableHelper.getValueOverlap(uniqueIndexArray, packets.scale))
    self:LoadContainers(pid, objectData, tableHelper.getValueOverlap(uniqueIndexArray, packets.container))
    self:LoadActorPositions(pid, objectData, tableHelper.getValueOverlap(uniqueIndexArray, packets.position))
    self:LoadActorDeath(pid, objectData, tableHelper.getValueOverlap(uniqueIndexArray, packets.statsDynamic))
    self:LoadActorStatsDynamic(pid, objectData, tableHelper.getValueOverlap(uniqueIndexArray, packets.statsDynamic))
    self:LoadActorEquipment(pid, objectData, tableHelper.getValueOverlap(uniqueIndexArray, packets.equipment))
    self:LoadActorAI(pid, objectData, tableHelper.getValueOverlap(uniqueIndexArray, packets.ai))
end
function BaseCell:LoadObjectsDeleted(pid, objectData, uniqueIndexArray, forEveryone)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        packetBuilder.AddObjectDelete(uniqueIndex, objectData[uniqueIndex])
        objectCount = objectCount + 1
    end
    if objectCount > 0 then
        tes3mp.SendObjectDelete(forEveryone)
    end
end
function BaseCell:LoadObjectsPlaced(pid, objectData, uniqueIndexArray, forEveryone)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        if objectData[uniqueIndex] ~= nil then
            local location = objectData[uniqueIndex].location
            if type(location) == "table" and tableHelper.getCount(location) == 6 and
                tableHelper.usesNumericalValues(location) and
                self:ContainsPosition(location.posX, location.posY) then
                packetBuilder.AddObjectPlace(uniqueIndex, objectData[uniqueIndex])
                objectCount = objectCount + 1
            else
                objectData[uniqueIndex] = nil
                tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
            end
            if objectCount >= 3000 then
                tes3mp.SendObjectPlace()    
                tes3mp.ClearObjectList()
                tes3mp.SetObjectListPid(pid)
                tes3mp.SetObjectListCell(self.description)
                objectCount = 0
            end
        end
    end
    if objectCount > 0 then
        tes3mp.SendObjectPlace(forEveryone)
    end
end
function BaseCell:LoadObjectsSpawned(pid, objectData, uniqueIndexArray, forEveryone)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        if objectData[uniqueIndex] ~= nil then
            local location = objectData[uniqueIndex].location
            if type(location) == "table" and tableHelper.getCount(location) == 6 and
                tableHelper.usesNumericalValues(location) and
                self:ContainsPosition(location.posX, location.posY) then
                local shouldSkip = false
                local summon = objectData[uniqueIndex].summon
                if summon ~= nil then
                    local currentTime = os.time()
                    local finishTime = summon.startTime + summon.duration
                    if currentTime >= finishTime then
                        self:DeleteObjectData(uniqueIndex)
                        shouldSkip = true
                    elseif summon.summoner.playerName ~= nil then
                        if not logicHandler.IsPlayerNameLoggedIn(summon.summoner.playerName) then
                            shouldSkip = true
                        end
                    elseif summon.summoner.uniqueIndex == nil then
                        shouldSkip = true
                    end
                end

                if not shouldSkip then
                    packetBuilder.AddObjectSpawn(uniqueIndex, objectData[uniqueIndex])
                    objectCount = objectCount + 1
                end
            else
                objectData[uniqueIndex] = nil
                tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
            end
        end
    end
    if objectCount > 0 then
        tes3mp.SendObjectSpawn(forEveryone)
    end
end
function BaseCell:LoadObjectsLocked(pid, objectData, uniqueIndexArray, forEveryone)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        if objectData[uniqueIndex] ~= nil and objectData[uniqueIndex].refId ~= nil and
            objectData[uniqueIndex].lockLevel ~= nil then
            packetBuilder.AddObjectLock(uniqueIndex, objectData[uniqueIndex])
            objectCount = objectCount + 1
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if objectCount > 0 then
        tes3mp.SendObjectLock(forEveryone)
    end
end
function BaseCell:LoadObjectsMiscellaneous(pid, objectData, uniqueIndexArray, forEveryone)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        if objectData[uniqueIndex] ~= nil and objectData[uniqueIndex].refId ~= nil and
            objectData[uniqueIndex].goldPool ~= nil then
            local lastGoldRestockHour = objectData[uniqueIndex].lastGoldRestockHour
            local lastGoldRestockDay = objectData[uniqueIndex].lastGoldRestockDay
            if lastGoldRestockHour == nil or lastGoldRestockDay == nil then
                objectData[uniqueIndex].lastGoldRestockHour = 0
                objectData[uniqueIndex].lastGoldRestockDay = 0
            end
            packetBuilder.AddObjectMiscellaneous(uniqueIndex, objectData[uniqueIndex])
            objectCount = objectCount + 1
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if objectCount > 0 then
        tes3mp.SendObjectMiscellaneous(forEveryone)
    end
end
function BaseCell:LoadObjectTrapsTriggered(pid, objectData, uniqueIndexArray, forEveryone)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        if objectData[uniqueIndex] ~= nil then
            packetBuilder.AddObjectTrap(uniqueIndex, objectData[uniqueIndex])
            objectCount = objectCount + 1
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if objectCount > 0 then
        tes3mp.SendObjectTrap(forEveryone)
    end
end
function BaseCell:LoadObjectsScaled(pid, objectData, uniqueIndexArray, forEveryone)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        if objectData[uniqueIndex] ~= nil and objectData[uniqueIndex].refId ~= nil and
            objectData[uniqueIndex].scale ~= nil then
            packetBuilder.AddObjectScale(uniqueIndex, objectData[uniqueIndex])
            objectCount = objectCount + 1
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if objectCount > 0 then
        tes3mp.SendObjectScale(forEveryone)
    end
end
function BaseCell:LoadObjectStates(pid, objectData, uniqueIndexArray, forEveryone)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        if objectData[uniqueIndex] ~= nil and objectData[uniqueIndex].refId ~= nil and
            objectData[uniqueIndex].state ~= nil then
            packetBuilder.AddObjectState(uniqueIndex, objectData[uniqueIndex])
            objectCount = objectCount + 1
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if objectCount > 0 then
        tes3mp.SendObjectState(forEveryone)
    end
end
function BaseCell:LoadDoorStates(pid, objectData, uniqueIndexArray, forEveryone)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        if objectData[uniqueIndex] ~= nil then
            packetBuilder.AddDoorState(uniqueIndex, objectData[uniqueIndex])
            objectCount = objectCount + 1
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if objectCount > 0 then
        tes3mp.SendDoorState(forEveryone)
    end
end
function BaseCell:LoadClientScriptLocals(pid, objectData, uniqueIndexArray, forEveryone)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        packetBuilder.AddClientScriptLocal(uniqueIndex, objectData[uniqueIndex])
        objectCount = objectCount + 1
    end
    if objectCount > 0 then
        tes3mp.SendClientScriptLocal(forEveryone)
    end
end
function BaseCell:LoadContainers(pid, objectData, uniqueIndexArray)
    local objectCount = 0
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        local splitIndex = uniqueIndex:split("-")
        tes3mp.SetObjectRefNum(splitIndex[1])
        tes3mp.SetObjectMpNum(splitIndex[2])
        if self:ContainsObject(uniqueIndex) and objectData[uniqueIndex].inventory ~= nil then
            tes3mp.SetObjectRefId(objectData[uniqueIndex].refId)
            for itemIndex, item in pairs(objectData[uniqueIndex].inventory) do
                if item.enchantmentCharge == nil then
                    item.enchantmentCharge = -1
                end
                if item.soul == nil then
                    item.soul = ""
                end
                tes3mp.SetContainerItemRefId(item.refId)
                tes3mp.SetContainerItemCount(item.count)
                tes3mp.SetContainerItemCharge(item.charge)
                tes3mp.SetContainerItemEnchantmentCharge(item.enchantmentCharge)
                tes3mp.SetContainerItemSoul(item.soul)
                tes3mp.AddContainerItem()
            end
            tes3mp.AddObject()
            objectCount = objectCount + 1
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if objectCount > 0 then
        tes3mp.SetObjectListAction(0)
        tes3mp.SendContainer()
    end
end
function BaseCell:LoadObjectsByPacketType(packetType, pid, objectData, uniqueIndexArray, forEveryone)
    if packetType == "ObjectPlace" then
        self:LoadObjectsPlaced(pid, objectData, uniqueIndexArray, forEveryone)
    elseif packetType == "ObjectSpawn" then
        self:LoadObjectsSpawned(pid, objectData, uniqueIndexArray, forEveryone)
    elseif packetType == "ObjectDelete" then
        self:LoadObjectsDeleted(pid, objectData, uniqueIndexArray, forEveryone)
    elseif packetType == "ObjectLock" then
        self:LoadObjectsLocked(pid, objectData, uniqueIndexArray, forEveryone)
    elseif packetType == "ObjectMiscellaneous" then
        self:LoadObjectsMiscellaneous(pid, objectData, uniqueIndexArray, forEveryone)
    elseif packetType == "ObjectTrap" then
        self:LoadObjectTrapsTriggered(pid, objectData, uniqueIndexArray, forEveryone)
    elseif packetType == "ObjectScale" then
        self:LoadObjectsScaled(pid, objectData, uniqueIndexArray, forEveryone)
    elseif packetType == "ObjectState" then
        self:LoadObjectStates(pid, objectData, uniqueIndexArray, forEveryone)
    elseif packetType == "DoorState" then
        self:LoadDoorStates(pid, objectData, uniqueIndexArray, forEveryone)
    elseif packetType == "ClientScriptLocal" then
        self:LoadClientScriptLocals(pid, objectData, uniqueIndexArray, forEveryone)
    end
end
function BaseCell:LoadActorList(pid, objectData, uniqueIndexArray)
    local actorCount = 0
    tes3mp.ClearActorList()
    tes3mp.SetActorListPid(pid)
    tes3mp.SetActorListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        local splitIndex = uniqueIndex:split("-")
        tes3mp.SetActorRefNum(splitIndex[1])
        tes3mp.SetActorMpNum(splitIndex[2])
        if self:ContainsObject(uniqueIndex) then
            tes3mp.SetActorRefId(objectData[uniqueIndex].refId)
            actorCount = actorCount + 1
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if actorCount > 0 then
        tes3mp.SetActorListAction(0)
        tes3mp.SendActorList()
    end
end
function BaseCell:LoadActorAuthority(pid)
    tes3mp.ClearActorList()
    tes3mp.SetActorListPid(pid)
    tes3mp.SetActorListCell(self.description)
    tes3mp.SendActorAuthority()
end
function BaseCell:LoadActorPositions(pid, objectData, uniqueIndexArray)
    local actorCount = 0
    tes3mp.ClearActorList()
    tes3mp.SetActorListPid(pid)
    tes3mp.SetActorListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        local splitIndex = uniqueIndex:split("-")
        tes3mp.SetActorRefNum(splitIndex[1])
        tes3mp.SetActorMpNum(splitIndex[2])
        if self:ContainsObject(uniqueIndex) then
            local location = objectData[uniqueIndex].location
            if tableHelper.getCount(location) == 6 and tableHelper.usesNumericalValues(location) and
                self:ContainsPosition(location.posX, location.posY) then
                tes3mp.SetActorPosition(location.posX, location.posY, location.posZ)
                tes3mp.SetActorRotation(location.rotX, location.rotY, location.rotZ)
                tes3mp.AddActor()
                actorCount = actorCount + 1
            end
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if actorCount > 0 then
        tes3mp.SendActorPosition()
    end
end
function BaseCell:LoadActorStatsDynamic(pid, objectData, uniqueIndexArray)
    local actorCount = 0
    tes3mp.ClearActorList()
    tes3mp.SetActorListPid(pid)
    tes3mp.SetActorListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        local splitIndex = uniqueIndex:split("-")
        tes3mp.SetActorRefNum(splitIndex[1])
        tes3mp.SetActorMpNum(splitIndex[2])
        if self:ContainsObject(uniqueIndex) and objectData[uniqueIndex].stats ~= nil then
            local stats = objectData[uniqueIndex].stats
            tes3mp.SetActorHealthBase(stats.healthBase)
            tes3mp.SetActorHealthCurrent(stats.healthCurrent)
            tes3mp.SetActorHealthModified(stats.healthModified)
            tes3mp.SetActorMagickaBase(stats.magickaBase)
            tes3mp.SetActorMagickaCurrent(stats.magickaCurrent)
            tes3mp.SetActorMagickaModified(stats.magickaModified)
            tes3mp.SetActorFatigueBase(stats.fatigueBase)
            tes3mp.SetActorFatigueCurrent(stats.fatigueCurrent)
            tes3mp.SetActorFatigueModified(stats.fatigueModified)
            tes3mp.AddActor()
            actorCount = actorCount + 1
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if actorCount > 0 then
        tes3mp.SendActorStatsDynamic()
    end
end
function BaseCell:LoadActorEquipment(pid, objectData, uniqueIndexArray)
    local actorCount = 0
    tes3mp.ClearActorList()
    tes3mp.SetActorListPid(pid)
    tes3mp.SetActorListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        local splitIndex = uniqueIndex:split("-")
        tes3mp.SetActorRefNum(splitIndex[1])
        tes3mp.SetActorMpNum(splitIndex[2])
        if self:ContainsObject(uniqueIndex) and objectData[uniqueIndex].equipment ~= nil then
            local equipment = objectData[uniqueIndex].equipment
            for itemIndex = 0, tes3mp.GetEquipmentSize() - 1 do
                local currentItem = equipment[itemIndex]
                if currentItem ~= nil then
                    if currentItem.enchantmentCharge == nil then
                        currentItem.enchantmentCharge = -1
                    end
                    tes3mp.EquipActorItem(itemIndex, currentItem.refId, currentItem.count, currentItem.charge, currentItem.enchantmentCharge)
                else
                    tes3mp.UnequipActorItem(itemIndex)
                end
            end
            tes3mp.AddActor()

            actorCount = actorCount + 1
        else 
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if actorCount > 0 then
        tes3mp.SendActorEquipment()
    end
end
function BaseCell:LoadActorSpellsActive(pid, objectData, uniqueIndexArray)
    local actorCount = 0
    tes3mp.ClearActorList()
    tes3mp.SetActorListPid(pid)
    tes3mp.SetActorListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        local splitIndex = uniqueIndex:split("-")
        tes3mp.SetActorRefNum(splitIndex[1])
        tes3mp.SetActorMpNum(splitIndex[2])
        if self:ContainsObject(uniqueIndex) and objectData[uniqueIndex].spellsActive ~= nil then
            packetBuilder.AddActorSpellsActive(uniqueIndex, objectData[uniqueIndex].spellsActive,
                enumerations.spellbook.SET)

            actorCount = actorCount + 1
        else 
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if actorCount > 0 then
        tes3mp.SendActorSpellsActiveChanges()
    end
end

function BaseCell:LoadActorDeath(pid, objectData, uniqueIndexArray)
    local actorCount = 0
    tes3mp.ClearActorList()
    tes3mp.SetActorListPid(pid)
    tes3mp.SetActorListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        local splitIndex = uniqueIndex:split("-")
        tes3mp.SetActorRefNum(splitIndex[1])
        tes3mp.SetActorMpNum(splitIndex[2])
        if self:ContainsObject(uniqueIndex) and objectData[uniqueIndex].deathState ~= nil then
            if objectData[uniqueIndex].stats == nil or objectData[uniqueIndex].stats.healthCurrent < 1 then
                tes3mp.SetActorDeathState(objectData[uniqueIndex].deathState)
                tes3mp.SetActorDeathInstant(true)
                tes3mp.AddActor()
                actorCount = actorCount + 1
            else
                tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
            end
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if actorCount > 0 then
        tes3mp.SendActorDeath()
    end    
end
function BaseCell:LoadActorAI(pid, objectData, uniqueIndexArray)
    local actorCount = 0
    local sharedPacketUniqueIndexes = {}
    tes3mp.ClearActorList()
    tes3mp.SetActorListPid(pid)
    tes3mp.SetActorListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(uniqueIndexArray) do
        local splitIndex = uniqueIndex:split("-")
        tes3mp.SetActorRefNum(splitIndex[1])
        tes3mp.SetActorMpNum(splitIndex[2])
        if self:ContainsObject(uniqueIndex) and objectData[uniqueIndex].ai ~= nil then
            local ai = objectData[uniqueIndex].ai
            local targetPid
            if ai.targetPlayer ~= nil then
                if logicHandler.IsPlayerNameLoggedIn(ai.targetPlayer) then
                    targetPid = logicHandler.GetPlayerByName(ai.targetPlayer).pid
                end
            end
            local isValid = true
            if targetPid == nil and ai.targetUniqueIndex == nil then
                if ai.action == enumerations.ai.ACTIVATE or ai.action == enumerations.ai.COMBAT or
                    ai.action == enumerations.ai.ESCORT or ai.action == enumerations.ai.FOLLOW then
                    isValid = false
                end
            end
            if isValid then
                if pid == targetPid then
                    table.insert(sharedPacketUniqueIndexes, uniqueIndex)
                else
                    packetBuilder.AddAIActor(uniqueIndex, targetPid, ai)
                    actorCount = actorCount + 1
                end
            end
        else
            tableHelper.removeValue(uniqueIndexArray, uniqueIndex)
        end
    end
    if actorCount > 0 then
        tes3mp.SendActorAI(false)
    end
    if tableHelper.getCount(sharedPacketUniqueIndexes) > 0 then
        tes3mp.ClearActorList()
        tes3mp.SetActorListPid(pid)
        tes3mp.SetActorListCell(self.description)
        for arrayIndex, uniqueIndex in pairs(sharedPacketUniqueIndexes) do
            local splitIndex = uniqueIndex:split("-")
            tes3mp.SetActorRefNum(splitIndex[1])
            tes3mp.SetActorMpNum(splitIndex[2])
            local ai = objectData[uniqueIndex].ai
            packetBuilder.AddAIActor(uniqueIndex, pid, ai)
        end
        tes3mp.SendActorAI(true)
    end
end
function BaseCell:LoadActorCellChanges(pid, objectData)
    local temporaryLoadedCells = {}
    local actorCount = 0
    tes3mp.ClearActorList()
    tes3mp.SetActorListPid(pid)
    tes3mp.SetActorListCell(self.description)
    for arrayIndex, uniqueIndex in pairs(self.data.packets.cellChangeTo) do
        if objectData[uniqueIndex] ~= nil and objectData[uniqueIndex].cellChangeTo ~= nil then
            local newCellDescription = objectData[uniqueIndex].cellChangeTo
            tes3mp.SetActorCell(newCellDescription)
            local splitIndex = uniqueIndex:split("-")
            tes3mp.SetActorRefNum(splitIndex[1])
            tes3mp.SetActorMpNum(splitIndex[2])
            if LoadedCells[newCellDescription] == nil then
                logicHandler.LoadCell(newCellDescription)
                table.insert(temporaryLoadedCells, newCellDescription)
            end
            if LoadedCells[newCellDescription].data.objectData[uniqueIndex] ~= nil then
                local location = LoadedCells[newCellDescription].data.objectData[uniqueIndex].location
                if tableHelper.getCount(location) == 6 and tableHelper.usesNumericalValues(location) and
                    LoadedCells[newCellDescription]:ContainsPosition(location.posX, location.posY) then
                    tes3mp.SetActorPosition(location.posX, location.posY, location.posZ)
                    tes3mp.SetActorRotation(location.rotX, location.rotY, location.rotZ)
                    tes3mp.AddActor()
                    actorCount = actorCount + 1
                end
            else
                objectData[uniqueIndex] = nil
                tableHelper.removeValue(self.data.packets.cellChangeTo, uniqueIndex)
            end
        else
            tableHelper.removeValue(self.data.packets.cellChangeTo, uniqueIndex)
        end
    end
    if actorCount > 0 then
        tes3mp.SendActorCellChange()
    end
    for arrayIndex, newCellDescription in pairs(temporaryLoadedCells) do
        logicHandler.UnloadCell(newCellDescription)
    end
    local cellChangesFrom = {}
    for arrayIndex, uniqueIndex in pairs(self.data.packets.cellChangeFrom) do
        if objectData[uniqueIndex] ~= nil and objectData[uniqueIndex].cellChangeFrom ~= nil then
            local originalCellDescription = objectData[uniqueIndex].cellChangeFrom
            if cellChangesFrom[originalCellDescription] == nil then
                cellChangesFrom[originalCellDescription] = {}
            end
            table.insert(cellChangesFrom[originalCellDescription], uniqueIndex)
        else
            tableHelper.removeValue(self.data.packets.cellChangeFrom, uniqueIndex)
        end
    end
    local actorCount = 0
    for originalCellDescription, actorArray in pairs(cellChangesFrom) do
        tes3mp.ClearActorList()
        tes3mp.SetActorListPid(pid)
        tes3mp.SetActorListCell(originalCellDescription)
        for arrayIndex, uniqueIndex in pairs(actorArray) do
            local splitIndex = uniqueIndex:split("-")
            tes3mp.SetActorRefNum(splitIndex[1])
            tes3mp.SetActorMpNum(splitIndex[2])
            tes3mp.SetActorCell(self.description)
            local location = objectData[uniqueIndex].location
            if tableHelper.getCount(location) == 6 and tableHelper.usesNumericalValues(location) and
                self:ContainsPosition(location.posX, location.posY) then
                tes3mp.SetActorPosition(location.posX, location.posY, location.posZ)
                tes3mp.SetActorRotation(location.rotX, location.rotY, location.rotZ)
                tes3mp.AddActor()
                actorCount = actorCount + 1
            end
        end
        if actorCount > 0 then
            tes3mp.SendActorCellChange()
        end
    end
end
function BaseCell:RequestContainers(pid, requestUniqueIndexes)
    self.isRequestingContainerData = true
    self.containerRequestPid = pid
    tes3mp.ClearObjectList()
    tes3mp.SetObjectListPid(pid)
    tes3mp.SetObjectListCell(self.description)
    tes3mp.SetObjectListAction(enumerations.container.REQUEST)
    tes3mp.SetObjectListContainerSubAction(enumerations.containerSub.NONE)
    if requestUniqueIndexes ~= nil and type(requestUniqueIndexes) == "table" then
        for arrayIndex, uniqueIndex in pairs(requestUniqueIndexes) do
            local splitIndex = uniqueIndex:split("-")
            tes3mp.SetObjectRefNum(splitIndex[1])
            tes3mp.SetObjectMpNum(splitIndex[2])
            if self.data.objectData[uniqueIndex] ~= nil and self.data.objectData[uniqueIndex].refId ~= nil then
                tes3mp.SetObjectRefId(self.data.objectData[uniqueIndex].refId)
            end
            tes3mp.AddObject()
        end
    end
    tes3mp.SendContainer()
end
function BaseCell:RequestActorList(pid)
    self.isRequestingActorList = true
    self.actorListRequestPid = pid
    tes3mp.ClearActorList()
    tes3mp.SetActorListPid(pid)
    tes3mp.SetActorListCell(self.description)
    tes3mp.SetActorListAction(3)
    tes3mp.SendActorList()
end
function BaseCell:LoadInitialCellData(pid)
    self:EnsurePacketTables()
    self:EnsurePacketValidity()
    if self.data.loadState == nil then
        self.data.loadState = { hasFullActorList = false, hasFullContainerData = false }
    end
    local objectData = self.data.objectData
    local packets = self.data.packets
    self:LoadObjectsDeleted(pid, objectData, packets.delete)
    self:LoadObjectsPlaced(pid, objectData, packets.place)
    self:LoadObjectsSpawned(pid, objectData, packets.spawn)
    self:LoadObjectsLocked(pid, objectData, packets.lock)
    self:LoadObjectTrapsTriggered(pid, objectData, packets.trap)
    self:LoadObjectsScaled(pid, objectData, packets.scale)
    self:LoadObjectsMiscellaneous(pid, objectData, packets.miscellaneous)
    self:LoadObjectStates(pid, objectData, packets.state)
    self:LoadDoorStates(pid, objectData, packets.doorState)
    self:LoadClientScriptLocals(pid, objectData, packets.clientScriptLocal)
    self:LoadContainers(pid, objectData, packets.container)
    self:LoadActorCellChanges(pid, objectData)
    self:LoadActorDeath(pid, objectData, packets.death)
    self:LoadActorEquipment(pid, objectData, packets.equipment)
    self:LoadActorSpellsActive(pid, objectData, packets.spellsActive)
    self:LoadActorAI(pid, objectData, packets.ai)
end
function BaseCell:LoadMomentaryCellData(pid)
    local objectData = self.data.objectData
    local packets = self.data.packets
    self:LoadActorPositions(pid, objectData, packets.position)
    self:LoadActorStatsDynamic(pid, objectData, packets.statsDynamic)
end
function BaseCell:LoadGeneratedRecords(pid)
    if self.data.recordLinks == nil then self.data.recordLinks = {} end
    local recordLinks = self.data.recordLinks
    for storeType, recordList in pairs(recordLinks) do
        local recordStore = RecordStores[storeType]
        if recordStore ~= nil then
            recordStore:LoadGeneratedRecords(pid, recordStore.data.generatedRecords,
                tableHelper.getArrayFromIndexes(recordList))
        end
    end
end
return BaseCell
