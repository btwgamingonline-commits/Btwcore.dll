local eventHandler = {}
DisconnectedPlayers = {}
commandHandler = require("commandHandler")

local consoleKickMessage = " Нарушил правила сервера.\n"

eventHandler.InitializeDefaultValidators = function()

    -- Don't validate object deletions for currently unusable containers (such as
    -- dying actors whose corpses players try to dispose of too early)
    --
    -- Additionally, don't delete objects mentioned in config.disallowedDeleteRefIds
    customEventHooks.registerValidator("OnObjectDelete", function(eventStatus, pid, cellDescription, objects)

        local cell = LoadedCells[cellDescription]
        local unusableContainerUniqueIndexes = cell.unusableContainerUniqueIndexes

        for uniqueIndex, object in pairs(objects) do

            if tableHelper.containsValue(unusableContainerUniqueIndexes, uniqueIndex) then
                return customEventHooks.makeEventStatus(false, false)
            elseif tableHelper.containsValue(config.disallowedDeleteRefIds, object.refId) then
                tes3mp.LogAppend(enumerations.log.INFO, "- Rejected attempt at deleting " .. object.refId .. 
                    " " .. object.uniqueIndex .. " because it is disallowed in the server config")
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end)

    -- Don't create objects mentioned in config.disallowedCreateRefIds
    local defaultCreationValidator = function(eventStatus, pid, cellDescription, objects)

        for uniqueIndex, object in pairs(objects) do

            if tableHelper.containsValue(config.disallowedCreateRefIds, object.refId) then
                tes3mp.LogAppend(enumerations.log.INFO, "- Rejected attempt at creating " .. object.refId .. 
                    " " .. object.uniqueIndex .. " because it is disallowed in the server config")
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end

    customEventHooks.registerValidator("OnObjectPlace", defaultCreationValidator)
    customEventHooks.registerValidator("OnObjectSpawn", defaultCreationValidator)

    -- Don't validate scales larger than the maximum set in the config
    customEventHooks.registerValidator("OnObjectScale", function(eventStatus, pid, cellDescription, objects)

        for uniqueIndex, object in pairs(objects) do

            if object.scale >= config.maximumObjectScale then
                tes3mp.LogAppend(enumerations.log.INFO, "- Rejected attempt at setting scale of " .. object.refId .. 
                    " " .. object.uniqueIndex .. " to " .. object.scale .. " because it exceeds the server's " ..
                    "maximum of " .. config.maximumObjectScale)
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end)

    -- Don't change lock levels for objects mentioned in config.disallowedLockRefIds
    customEventHooks.registerValidator("OnObjectLock", function(eventStatus, pid, cellDescription, objects, targetPlayers)

        for uniqueIndex, object in pairs(objects) do

            if tableHelper.containsValue(config.disallowedLockRefIds, object.refId) then
                tes3mp.LogAppend(enumerations.log.INFO, "- Rejected attempt at changing lock for " .. object.refId .. 
                    " " .. object.uniqueIndex .. " because it is disallowed in the server config")
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end)

    -- Don't change traps for objects mentioned in config.disallowedTrapRefIds
    customEventHooks.registerValidator("OnObjectTrap", function(eventStatus, pid, cellDescription, objects, targetPlayers)

        for uniqueIndex, object in pairs(objects) do

            if tableHelper.containsValue(config.disallowedTrapRefIds, object.refId) then
                tes3mp.LogAppend(enumerations.log.INFO, "- Rejected attempt at changing trap for " .. object.refId .. 
                    " " .. object.uniqueIndex .. " because it is disallowed in the server config")
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end)

    -- Don't change states for objects mentioned in config.disallowedStateRefIds
    customEventHooks.registerValidator("OnObjectState", function(eventStatus, pid, cellDescription, objects, targetPlayers)

        for uniqueIndex, object in pairs(objects) do

            if tableHelper.containsValue(config.disallowedStateRefIds, object.refId) then
                tes3mp.LogAppend(enumerations.log.INFO, "- Rejected attempt at changing state for " .. object.refId .. 
                    " " .. object.uniqueIndex .. " because it is disallowed in the server config")
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end)

    -- Don't change door states for objects mentioned in config.disallowedDoorStateRefIds
    customEventHooks.registerValidator("OnDoorState", function(eventStatus, pid, cellDescription, objects, targetPlayers)

        for uniqueIndex, object in pairs(objects) do

            if tableHelper.containsValue(config.disallowedDoorStateRefIds, object.refId) then
                tes3mp.LogAppend(enumerations.log.INFO, "- Rejected attempt at changing door state for " .. object.refId .. 
                    " " .. object.uniqueIndex .. " because it is disallowed in the server config")
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end)

    -- Don't activate objects that are supposed to already be deleted according to the
    -- server, preventing item duping
    --
    -- Additionally, don't activate objects mentioned in config.disallowedActivateRefIds
    customEventHooks.registerValidator("OnObjectActivate", function(eventStatus, pid, cellDescription, objects, targetPlayers)

        for uniqueIndex, object in pairs(objects) do

            local debugMessage = "- Rejected attempt at activating " .. object.refId .. " " ..
                object.uniqueIndex .. " because it"
            local splitIndex = uniqueIndex:split("-")
            local refNum = tonumber(splitIndex[1])
            local mpNum = tonumber(splitIndex[2])

            -- If this is a preexisting object from the data files, make sure it doesn't
            -- have a Delete packet recorded for it
            if refNum ~= 0 and tableHelper.containsValue(LoadedCells[cellDescription].data.packets.delete, uniqueIndex) then
                tes3mp.LogAppend(enumerations.log.INFO, debugMessage .. " is a preexisting object that is already "
                    .. "tracked as being deleted")
                return customEventHooks.makeEventStatus(false, false)
            elseif mpNum ~= 0 and LoadedCells[cellDescription].data.objectData[uniqueIndex] == nil then
                tes3mp.LogAppend(enumerations.log.INFO, debugMessage .. " is a server-created object that is "
                    .. "no longer supposed to exist")
                return customEventHooks.makeEventStatus(false, false)
            elseif tableHelper.containsValue(config.disallowedActivateRefIds, object.refId) then
                tes3mp.LogAppend(enumerations.log.INFO, debugMessage .. " is disallowed in the server config")
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end)

    -- Ignore packets with global variables that are listed under clientVariableScopes.globals.ignored
    customEventHooks.registerValidator("OnClientScriptGlobal", function(eventStatus, pid, variables)

        for id, variable in pairs(variables) do
            if tableHelper.containsValue(clientVariableScopes.globals.ignored, id) then
                tes3mp.LogAppend(enumerations.log.INFO, "- Ignoring attempt at setting global variable " .. id ..
                    " because it is listed as an ignored variable in clientVariableScopes")
                return customEventHooks.makeEventStatus(false, false)
            end
        end
    end)

end

eventHandler.InitializeDefaultHandlers = function()

    -- Upon receiving an actor death:
    -- 1) Add 1 to the kill count for its ID and send it to players
    -- 2) Add it to the cell's currently unusable containers
    -- 3) Request its container
    -- Note: points 2 and 3 are temporary and will be handled better when
    --       servers load up .esm data by default.
    customEventHooks.registerHandler("OnActorDeath", function(eventStatus, pid, cellDescription, actors)
        if eventStatus.validDefaultHandler == false or eventStatus.validCustomHandlers == false or not next(actors) then return end
        local cell = LoadedCells[cellDescription]
        local kills = WorldInstance.data.kills
        local changed, containers = {}, {}

        for uniqueIndex, actor in pairs(actors) do
            local refId = actor.refId
            kills[refId] = (kills[refId] or 0) + 1
            changed[refId] = true

            -- Event handlers may have already removed the actor's body.
            if cell.data.objectData[uniqueIndex] or (uniqueIndex:sub(1, 2) ~= "0-" and
                not tableHelper.containsValue(cell.data.packets.delete, uniqueIndex)) then
                tableHelper.insertValueIfMissing(cell.unusableContainerUniqueIndexes, uniqueIndex)
                containers[#containers + 1] = uniqueIndex
            end
        end

        WorldInstance:QuicksaveToDrive()
        tes3mp.ClearKillChanges()
        for refId in pairs(changed) do tes3mp.AddKill(refId, kills[refId]) end
        tes3mp.SendWorldKillCount(pid, true)

        if #containers > 0 then cell:RequestContainers(pid, containers) end
    end)

    -- Upon accepting an object placement, request its container if it has one
    customEventHooks.registerHandler("OnObjectPlace", function(eventStatus, pid, cellDescription, objects)

        local containerUniqueIndexesRequested = {}
        local cell = LoadedCells[cellDescription]

        for uniqueIndex, object in pairs(objects) do
            if object.hasContainer == true then
                table.insert(containerUniqueIndexesRequested, uniqueIndex)
            end
        end

        if not tableHelper.isEmpty(containerUniqueIndexesRequested) then
            cell:RequestContainers(pid, containerUniqueIndexesRequested)
        end
    end)

    -- Upon accepting an object spawn, request its container
    customEventHooks.registerHandler("OnObjectSpawn", function(eventStatus, pid, cellDescription, objects)

        local cell = LoadedCells[cellDescription]
        cell:RequestContainers(pid, tableHelper.getArrayFromIndexes(objects))
    end)

    -- Don't allow state spam from clients
    customEventHooks.registerHandler("OnObjectState", function(eventStatus, pid, cellDescription, objects)

        local cell = LoadedCells[cellDescription]

        for uniqueIndex, object in pairs(objects) do

            if object.state == false then
                local player = Players[pid]

                if player.stateSpam == nil then player.stateSpam = {} end

                -- Track the number of ObjectState packets received from this player that have attempted
                -- to disable this object
                if player.stateSpam[uniqueIndex] == nil then
                    player.stateSpam[uniqueIndex] = 0
                else
                    player.stateSpam[uniqueIndex] = player.stateSpam[uniqueIndex] + 1
                    
                    -- Kick a player that continues the spam
                    if player.stateSpam[uniqueIndex] >= 25 then
                        player:Kick()
                        tes3mp.LogAppend(enumerations.log.INFO, "- Kicked player " .. logicHandler.GetChatName(pid) ..
                            " for continuing state spam")
                    -- If the player has sent 5 false object states for the same uniqueIndex, delete the object
                    elseif player.stateSpam[uniqueIndex] >= 5 then
                        logicHandler.DeleteObjectForPlayer(pid, cellDescription, uniqueIndex)
                        tes3mp.LogAppend(enumerations.log.INFO, "- Deleting state spam object")
                    end
                end
            end
        end
    end)

    -- Print object activations and send an ObjectActivate packet back to the player
    customEventHooks.registerHandler("OnObjectActivate", function(eventStatus, pid, cellDescription, objects, targetPlayers)

        if eventStatus.validDefaultHandler == false then return end

        local debugMessage = nil

        for uniqueIndex, object in pairs(objects) do
            debugMessage = "- "
            debugMessage = debugMessage .. uniqueIndex .. " has been activated by "

            if object.activatingPid == nil then
                debugMessage = debugMessage .. object.activatingRefId .. " " .. object.activatingUniqueIndex
            else
                debugMessage = debugMessage .. logicHandler.GetChatName(object.activatingPid)
            end

            tes3mp.LogAppend(enumerations.log.INFO, debugMessage)
        end

        for targetPid, targetPlayer in pairs(targetPlayers) do
            debugMessage = "- "
            debugMessage = debugMessage .. logicHandler.GetChatName(targetPid) .. " has been activated by "

            if targetPlayer.activatingPid == nil then
                debugMessage = debugMessage .. targetPlayer.activatingRefId .. " " .. targetPlayer.activatingUniqueIndex
            else
                debugMessage = debugMessage .. logicHandler.GetChatName(targetPlayer.activatingPid)
            end

            tes3mp.LogAppend(enumerations.log.INFO, debugMessage)
        end

        tes3mp.CopyReceivedObjectListToStore()
        -- Objects can't be activated clientside without the server's approval, so we send
        -- the packet back to the player who sent it, but we avoid sending it to other
        -- players because OpenMW barely has any code for handling activations not from
        -- the local player
        -- i.e. sendToOtherPlayers is false and skipAttachedPlayer is false
        tes3mp.SendObjectActivate(false, false)
    end)

    -- Print object hits
    customEventHooks.registerHandler("OnObjectHit", function(eventStatus, pid, cellDescription, objects, targetPlayers)

        if eventStatus.validDefaultHandler == false then return end

        local debugMessage = nil

        for uniqueIndex, object in pairs(objects) do
            debugMessage = "- "

            if object.hittingPid == nil then
                debugMessage = debugMessage .. object.hittingRefId .. " " .. object.hittingUniqueIndex
            else
                debugMessage = debugMessage .. logicHandler.GetChatName(object.hittingPid)
            end

            if object.hit.success == true then
                debugMessage = debugMessage .. " has successfully hit "
            else
                debugMessage = debugMessage .. " has missed hitting "
            end

            debugMessage = debugMessage .. object.refId .. " " .. uniqueIndex

            tes3mp.LogAppend(enumerations.log.INFO, debugMessage)
        end

        for targetPid, targetPlayer in pairs(targetPlayers) do
            debugMessage = "- "

            if targetPlayer.hittingPid == nil then
                debugMessage = debugMessage .. targetPlayer.hittingRefId .. " " .. targetPlayer.hittingUniqueIndex
            else
                debugMessage = debugMessage .. logicHandler.GetChatName(targetPlayer.hittingPid)
            end

            if targetPlayer.hit.success == true then
                debugMessage = debugMessage .. " has successfully hit "
            else
                debugMessage = debugMessage .. " has missed hitting "
            end

            debugMessage = debugMessage .. logicHandler.GetChatName(targetPid)

            tes3mp.LogAppend(enumerations.log.VERBOSE, debugMessage)
        end
    end)

    -- Print object sounds and send an ObjectSound packet to other players
    customEventHooks.registerHandler("OnObjectSound", function(eventStatus, pid, cellDescription, objects, targetPlayers)

        if eventStatus.validDefaultHandler == false then return end

        local debugMessage = nil

        for uniqueIndex, object in pairs(objects) do
            debugMessage = "- " .. uniqueIndex .. " played sound " .. object.soundId

            tes3mp.LogAppend(enumerations.log.INFO, debugMessage)
        end

        for targetPid, targetPlayer in pairs(targetPlayers) do
            debugMessage = "- " .. logicHandler.GetChatName(targetPid) .. " played sound " .. targetPlayer.soundId

            tes3mp.LogAppend(enumerations.log.INFO, debugMessage) 
        end

        tes3mp.CopyReceivedObjectListToStore()
        -- Sounds are played unilaterally clientside before being sent to the server, so we
        -- send the packet to other players, but we avoid sending it to the original player
        -- i.e. sendToOtherPlayers is true and skipAttachedPlayer is true
        tes3mp.SendObjectSound(true, true)
    end)

    -- Print object restocking and send an ObjectRestock packet back to the player
    customEventHooks.registerHandler("OnObjectRestock", function(eventStatus, pid, cellDescription, objects)

        if eventStatus.validDefaultHandler == false then return end

        local debugMessage = nil

        for uniqueIndex, object in pairs(objects) do
            tes3mp.LogAppend(enumerations.log.INFO, "- Accepting restock request for " .. object.refId .. " " .. uniqueIndex)
        end

        tes3mp.CopyReceivedObjectListToStore()
        -- Objects can't be restocked clientside without the server's approval, so we send
        -- the packet back to the player who sent it, but we avoid sending it to other
        -- players because the Container packet resulting from the restocking will get
        -- sent to them instead
        -- i.e. sendToOtherPlayers is false and skipAttachedPlayer is false
        tes3mp.SendObjectRestock(false, false)
    end)

    -- Print object dialogue choice and send an ObjectDialogueChoice packet back to the player
    customEventHooks.registerHandler("OnObjectDialogueChoice", function(eventStatus, pid, cellDescription, objects)

        if eventStatus.validDefaultHandler == false then return end

        local debugMessage = nil

        for uniqueIndex, object in pairs(objects) do
            tes3mp.LogAppend(enumerations.log.INFO, "- Accepting dialogue choice type " ..
                tableHelper.getIndexByValue(enumerations.dialogueChoice, object.dialogueChoiceType) ..
                " for " .. object.refId .. " " .. uniqueIndex)

            if object.dialogueChoiceType == enumerations.dialogueChoice.TOPIC then
                tes3mp.LogAppend(enumerations.log.INFO, "- topic was " .. object.dialogueTopic)
            end
        end

        tes3mp.CopyReceivedObjectListToStore()
        -- Dialogue choices cannot be triggered clientside without the server's approval,
        -- so we send the packet back to the player who sent it, but we avoid sending it to
        -- other players
        -- i.e. sendToOtherPlayers is false and skipAttachedPlayer is false
        tes3mp.SendObjectDialogueChoice(false, false)
    end)

end
 -- ========== АВТОЛОГИН ПО IP (с задержкой 3 секунды) ==========
-- RC230: account-local failure and lifecycle helpers. No change to login policy.
local autoLoginSerial230=0
local disconnectSeen230={}
local function report230(operation,pid)
    if tes3mp and type(tes3mp.LogMessage)=="function" then
        pcall(tes3mp.LogMessage,3,"[BTW230 lifecycle] "..operation.." pid="..tostring(pid))
    end
end
local function safe230(label,pid,fn,...)
    if type(fn)~="function" then report230(label,pid);return false end
    local ok,result=pcall(fn,...)
    if not ok then report230(label,pid) end
    return ok,result
end
local function retire230(id)
    if id==nil then return end
    local timer=rawget(_G,"BTWTimerCompat230")
    if timer then timer.Retire(id) elseif tes3mp.StopTimer then pcall(tes3mp.StopTimer,id) end
end
local function rejectAccount230(p,pid,label)
    report230(label,pid)
    if Players and Players[pid]==p and p then
        p._btwLoadFailed230=true;p.loggedIn=false
        if not p._btwNameGuardRejected then
            if tes3mp.SendMessage then pcall(tes3mp.SendMessage,pid,"Не удалось безопасно загрузить персонажа. Обратитесь к администратору.\n",false) end
            if tes3mp.Kick then pcall(tes3mp.Kick,pid) end
        end
    end
    return false
end
local function loadAccount230(pid)
    local p=Players and Players[pid]
    if not p then return false end
    local ok,result=safe230("account read failed",pid,p.LoadFromDrive,p)
    if not ok or result==false or Players[pid]~=p or p._btwNameGuardRejected or type(p.data)~="table" then
        return rejectAccount230(p,pid,"account unavailable")
    end
    for _,field in ipairs({"login","settings","character","stats","attributes","skills","location","inventory","equipment","spellbook"}) do
        if type(p.data[field])~="table" then return rejectAccount230(p,pid,"invalid account document") end
    end
    if type(p.data.login.passwordSalt)~="string" or type(p.data.login.passwordHash)~="string" or
        (p.data.timestamps~=nil and type(p.data.timestamps)~="table") or
        (p.data.ipAddresses~=nil and type(p.data.ipAddresses)~="table") then
        return rejectAccount230(p,pid,"invalid account document")
    end
    p._btwLoadFailed230=nil
    return true
end
local function finishLogin230(pid)
    local p=Players and Players[pid]
    if not p or p._btwLoadFailed230 or p._btwNameGuardRejected then return false end
    local ok,result=safe230("login initialization failed",pid,p.FinishLogin,p)
    if not ok then return rejectAccount230(p,pid,"login initialization failed") end
    return result~=false and Players[pid]==p and not p._btwNameGuardRejected and p:IsLoggedIn()
end
function DelayedAutoLogin(pid,accountName,generation)
    local p=Players and Players[pid]
    if not p or p.accountName~=accountName or p.autoLoginGeneration230~=generation or
        not p.autoLoginTimerId or p:IsLoggedIn() then return end
    retire230(p.autoLoginTimerId);p.autoLoginTimerId=nil;p.autoLoginGeneration230=nil
    if not finishLogin230(pid) then return end
    p:Message(config.chatWindowInstructions)
    if not WorldInstance:HasRunStartupScripts() then p:Message(config.startupScriptsInstructions) end
end
 -- ========== АВТОЛОГИН ПО IP (OnPlayerConnect) ==========
eventHandler.OnPlayerConnect = function(pid, playerName)
    disconnectSeen230[pid]=nil
    Players[pid] = Player(pid, playerName)
    local connection230=Players[pid]
    Players[pid].name = playerName
    logicHandler.SetCellAuthorityPlayerInvalid(pid, false)
    local eventStatus = customEventHooks.triggerValidators("OnPlayerConnect", {pid})
    if eventStatus.validDefaultHandler and Players[pid]==connection230 then
        -- Отправьте запись экземпляра ячейки возрождения сейчас, чтобы она успела прибыть.
        if config.useInstancedSpawn == true and config.instancedSpawn ~= nil then
            spawnUsed = tableHelper.shallowCopy(config.instancedSpawn)
            local originalCellDescription = spawnUsed.cellDescription
            spawnUsed.cellDescription = originalCellDescription .. " - Instance for " .. playerName
            tes3mp.ClearRecords()
            tes3mp.SetRecordType(enumerations.recordType["CELL"])
            packetBuilder.AddCellRecord(spawnUsed.cellDescription, {baseId = originalCellDescription})
            tes3mp.SendRecordDynamic(pid, false, false)
        end
        -- Загрузить постоянные записи с высоким приоритетом.
        for _, storeType in ipairs(config.recordStoreLoadOrder[1]) do
            local recordStore = RecordStores[storeType]
            -- Загрузите все постоянные записи в этом хранилище записей.
            recordStore:LoadRecords(pid, recordStore.data.permanentRecords, tableHelper.getArrayFromIndexes(recordStore.data.permanentRecords))
        end
        tes3mp.SetDifficulty(pid, config.difficulty)
        tes3mp.SetConsoleAllowed(pid, config.allowConsole)
        tes3mp.SetBedRestAllowed(pid, config.allowBedRest)
        tes3mp.SetWildernessRestAllowed(pid, config.allowWildernessRest)
        tes3mp.SetWaitAllowed(pid, config.allowWait)
        tes3mp.SetPhysicsFramerate(pid, config.physicsFramerate)
        tes3mp.SetEnforcedLogLevel(pid, config.enforcedLogLevel)
        tes3mp.SendSettings(pid)
		
        logicHandler.SendClientScriptDisables(pid, false)
        logicHandler.SendClientScriptSettings(pid, false)
		
        tes3mp.SetPlayerCollisionState(config.enablePlayerCollision)
        tes3mp.SetActorCollisionState(config.enableActorCollision)
        tes3mp.SetPlacedObjectCollisionState(config.enablePlacedObjectCollision)
        tes3mp.UseActorCollisionForPlacedObjects(config.useActorCollisionForPlacedObjects)
        logicHandler.SendConfigCollisionOverrides(pid, false)
        WorldInstance:LoadTime(pid, false)
        local message = color.GreenYellow .. logicHandler.GetChatName(pid) .. " в игре.\n"
        local ipAddress = tes3mp.GetIP(pid)
        Players[pid].ipAddress = ipAddress
        if pidsByIpAddress[ipAddress] == nil then 
            pidsByIpAddress[ipAddress] = {}
        end
        local absNumber = math.abs(config.maxClientsPerIP) % 100
        local lastDigit = absNumber % 10
        local characterForm = "персонажей"  -- Сокращение кода для определения формы слова
        if absNumber > 10 and absNumber < 20 then
            characterForm = "персонажей"
        elseif lastDigit > 1 and lastDigit < 5 then
            characterForm = "персонажа"
        elseif lastDigit == 1 then
            characterForm = "персонаж"
        end
        if tableHelper.getCount(pidsByIpAddress[ipAddress]) + 1 > config.maxClientsPerIP then
            local otherPlayerNames = {}
            for _, otherPid in pairs(pidsByIpAddress[ipAddress]) do
                table.insert(otherPlayerNames, logicHandler.GetChatName(otherPid))
            end
            tes3mp.Kick(pid)
            Players[pid] = nil
            return
        else
            table.insert(pidsByIpAddress[ipAddress], pid)
            -- Определение и отправка соответствующего сообщения в зависимости от количества подключений с данного IP
            local otherPlayerNames = {}
            for _, otherPid in pairs(pidsByIpAddress[ipAddress]) do
                if otherPid ~= pid then  -- Исключаем самого себя из списка
                    table.insert(otherPlayerNames, logicHandler.GetChatName(otherPid))
                end
            end
            if #otherPlayerNames > 0 then
                message = color.GreenYellow .. logicHandler.GetChatName(pid) .. " зашел в игру.\n"
            else
                message = color.GreenYellow .. logicHandler.GetChatName(pid) .. " зашел в игру.\n"
            end
            tes3mp.SendMessage(pid, message, true)
        end
        -- ========== АВТОЛОГИН ПО IP (с задержкой 1 секунды) ==========
        if Players[pid]:HasAccount() then
		    if not loadAccount230(pid) then return end
            local currentIp = tes3mp.GetIP(pid)
            local knownIps = Players[pid].data.ipAddresses or {}
            local ipAlreadyKnown = false
            for _, ip in ipairs(knownIps) do
                if ip == currentIp then
                    ipAlreadyKnown = true
                    break
                end
            end
            if ipAlreadyKnown then
                -- Проверка бана
                if tableHelper.containsValue(banList.playerNames, string.lower(Players[pid].accountName)) then
                    Players[pid]:SaveIpAddress()
                    Players[pid]:Message(Players[pid].accountName .. " Заблокирован.\n")
                    tes3mp.BanAddress(currentIp)
                    return
                end
                -- Автологин с задержкой 3 секунды для полной прогрузки персонажа
                autoLoginSerial230=autoLoginSerial230%2147483646+1
                Players[pid].autoLoginGeneration230=autoLoginSerial230
                local autoLoginTimerId = tes3mp.CreateTimerEx("DelayedAutoLogin", time.seconds(1), "isi", pid, Players[pid].accountName,autoLoginSerial230)
                if type(autoLoginTimerId)~="number" or autoLoginTimerId<0 then
                    Players[pid].autoLoginGeneration230=nil;guiHelper.ShowLogin(pid);return
                end
                Players[pid].autoLoginTimerId = autoLoginTimerId
                tes3mp.StartTimer(autoLoginTimerId)
                tes3mp.SendMessage(pid, color.Green .. "Загрузка персонажа...\n", false)
                return
            else
                -- Новый IP – запрашиваем пароль
                local loginMsg = color.Green .. "Вы успешно авторизовались.\n"
                tes3mp.SendMessage(pid, loginMsg, false)
                guiHelper.ShowLogin(pid)
            end
        else
            -- Новый аккаунт – регистрация
            local regMsg = color.Green .. "Вы успешно авторизовались.\n"
            tes3mp.SendMessage(pid, regMsg, false)
            guiHelper.ShowRegister(pid)
        end
    end
    customEventHooks.triggerHandlers("OnPlayerConnect", eventStatus, {pid})
end

eventHandler.OnPlayerDisconnect = function(pid)
    if disconnectSeen230[pid] then return end
    disconnectSeen230[pid]=true
    local p=Players and Players[pid]
    local name=p and tostring(p.name or p.accountName or "Игрок") or "Игрок"
    if DisconnectedPlayers then DisconnectedPlayers[pid]=name end
    if p and tes3mp.SendMessage then pcall(tes3mp.SendMessage,pid,color.Green..name.." вышел из игры.\n",true) end

    -- Release the transient connection state even for rejected/nonlogged
    -- accounts and even when an optional custom cleanup callback failed.
    if pidsByIpAddress then
        for address,visitors in pairs(pidsByIpAddress) do
            if type(visitors)=="table" then
                tableHelper.removeValue(visitors,pid)
                if not next(visitors) then pidsByIpAddress[address]=nil end
            end
        end
    end
    local status=customEventHooks.makeEventStatus(true,true)
    if p then
        for _,field in ipairs({"autoLoginTimerId","loginTimerId","resurrectTimerId"}) do
            retire230(p[field]);p[field]=nil
        end
        p.autoLoginGeneration230=nil
        safe230("invalidate authority",pid,logicHandler.SetCellAuthorityPlayerInvalid,pid,true)
        local logged=p:IsLoggedIn()
        if logged then status=customEventHooks.triggerValidators("OnPlayerDisconnect",{pid}) end
        if logged and status.validDefaultHandler and not p._btwLoadFailed230 and not p._btwNameGuardRejected then
            local saveOk=true
            local timestamps=type(p.data)=="table" and p.data.timestamps
            if type(timestamps)=="table" and type(timestamps.lastLogin)=="number" then
                timestamps.lastDisconnect=os.time()
                timestamps.lastSessionDuration=math.max(0,os.time()-timestamps.lastLogin)
            else saveOk=false;report230("invalid session timestamps",pid) end
            if not safe230("active spell cleanup",pid,p.UpdateActiveSpellTimes,p) then saveOk=false end
            if not safe230("summon cleanup",pid,p.DeleteSummons,p) then saveOk=false end
            if p.confiscationTargetName then
                local ok,target=safe230("confiscation cleanup",pid,logicHandler.GetPlayerByName,p.confiscationTargetName)
                if ok and target then safe230("release confiscation",pid,target.SetConfiscationState,target,false) end
                p.confiscationTargetName=nil
            end
            local ok,cellPacket=safe230("read final cell",pid,packetReader.GetPlayerPacketTables,pid,"PlayerCellChange")
            if ok and type(cellPacket)=="table" and type(cellPacket.location)=="table" and
                type(cellPacket.location.cell)=="string" and cellPacket.location.cell~="" then
                if not safe230("save final cell",pid,p.SaveCell,p,cellPacket) then saveOk=false end
            end
            local readOk,statsPacket=safe230("read final stats",pid,packetReader.GetPlayerPacketTables,pid,"PlayerStatsDynamic")
            local validStats=readOk and type(statsPacket)=="table" and type(statsPacket.stats)=="table"
            if validStats then
                for _,field in ipairs({"healthBase","healthCurrent","magickaBase","magickaCurrent","fatigueBase","fatigueCurrent"}) do
                    local value=statsPacket.stats[field]
                    if type(value)~="number" or value~=value or math.abs(value)==math.huge then validStats=false;break end
                end
            end
            if validStats and not safe230("save final stats",pid,p.SaveStatsDynamic,p,statsPacket) then saveOk=false end
            -- A missing final packet does not replace the last valid saved
            -- values. A failed data mutation must not persist a broken record.
            if saveOk then safe230("save player",pid,p.SaveToDrive,p) end
        end

        local cells={}
        for _,description in pairs(p.cellsLoaded or {}) do cells[#cells+1]=description end
        for _,description in ipairs(cells) do
            local cellStatus=customEventHooks.triggerValidators("OnCellUnload",{pid,description})
            if cellStatus.validDefaultHandler then safe230("unload cell",pid,logicHandler.UnloadCellForPlayer,pid,description) end
            local cell=LoadedCells and LoadedCells[description]
            if cell and type(cell.visitors)=="table" and tableHelper.containsValue(cell.visitors,pid) then
                safe230("remove stale visitor",pid,cell.RemoveVisitor,cell,pid)
            end
            customEventHooks.triggerHandlers("OnCellUnload",cellStatus,{pid,description})
        end
        safe230("release authority",pid,logicHandler.ReleaseCellAuthorityForPlayer,pid,"player disconnected")
        if WorldInstance and type(WorldInstance.storedRegions)=="table" then
            local regions={}
            for region,info in pairs(WorldInstance.storedRegions) do
                if type(info)=="table" and type(info.visitors)=="table" and tableHelper.containsValue(info.visitors,pid) then regions[#regions+1]=region end
            end
            for _,region in ipairs(regions) do
                local ok=safe230("unload region",pid,logicHandler.UnloadRegionForPlayer,pid,region)
                local info=WorldInstance.storedRegions[region]
                if not ok and info and type(info.visitors)=="table" and tableHelper.containsValue(info.visitors,pid) then
                    safe230("remove stale region visitor",pid,WorldInstance.RemoveRegionVisitor,WorldInstance,pid,region)
                end
            end
        end
        safe230("destroy player runtime",pid,p.Destroy,p)
        if Players[pid]==p then Players[pid]=nil end
    end
    customEventHooks.triggerHandlers("OnPlayerDisconnect",status,{pid})
    if DisconnectedPlayers then DisconnectedPlayers[pid]=nil end
    -- Save once for the actual last departing connection, not for duplicate
    -- disconnect callbacks or a PID that never had a Player object.
    if p and Players and not next(Players) and WorldInstance then
        safe230("save world",pid,WorldInstance.SaveToDrive,WorldInstance)
        for _,store in pairs(RecordStores or {}) do
            safe230("clean record store",pid,store.DeleteUnlinkedRecords,store)
            safe230("save record store",pid,store.SaveToDrive,store)
        end
    end
end

eventHandler.OnGUIAction = function(pid, idGui, data)
    if Players[pid] ~= nil then
        local connection230=Players[pid]
        local missingData230=data==nil
        data = tostring(data) -- data can be numeric, but we should convert it to a string
        local eventStatus = customEventHooks.triggerValidators("OnGUIAction", {pid, idGui, data})
        if Players[pid]~=connection230 then return false end
        if eventStatus.validDefaultHandler then
          if Players[pid]:IsLoggedIn() then
			if idGui == guiHelper.ID.CHAT_GLOBAL then
			  Players[pid].chatType = "global"
			  tes3mp.SendMessage(pid, color.Green .. "[Система] " .. color.White .. "Вы переключились на общий чат.\n", false)
			elseif idGui == guiHelper.ID.CHAT_LOCAL then
  			  Players[pid].chatType = "local"
  			  tes3mp.SendMessage(pid, color.Green .. "[Система] " .. color.White .. "Вы переключились на локальный чат.\n", false)
			elseif idGui == guiHelper.ID.CHAT_ROLEPLAY then
  			  Players[pid].chatType = "roleplay"
   			  tes3mp.SendMessage(pid, color.Green .. "[Система] " .. color.White .. "Вы переключились на РП чат.\n", false)
		    elseif idGui == guiHelper.ID.CHAT_PM then
 			  Players[pid].chatType = "msg"
   			  tes3mp.SendMessage(pid, color.Green .. "[Система] " .. color.White .. "Вы переключились на личный чат.\n", false)
			end  -- <-- ВОТ ЭТОГО end НЕ ХВАТАЛ
            if idGui == config.customMenuIds.confiscate and Players[pid].confiscationTargetName ~= nil then
                    local targetName = Players[pid].confiscationTargetName
                    local targetPlayer = logicHandler.GetPlayerByName(targetName)
                    -- Because the window's item index starts from 0 while the Lua table for
                    -- inventories starts from 1, adjust the former here
                    local selected=tonumber(data)
                    if not targetPlayer or not targetPlayer.data or type(targetPlayer.data.inventory)~="table" or
                        not selected or selected<0 or selected%1~=0 then
                        if targetPlayer then safe230("release confiscation",pid,targetPlayer.SetConfiscationState,targetPlayer,false) end
                        Players[pid].confiscationTargetName=nil
                        return false
                    end
                    local inventoryItemIndex = selected + 1
                    local item = targetPlayer.data.inventory[inventoryItemIndex]
                    if item ~= nil then
                        inventoryHelper.addItem(Players[pid].data.inventory, item.refId, item.count, item.charge, item.enchantmentCharge, item.soul)
                        Players[pid]:LoadItemChanges({item}, enumerations.inventory.ADD)
                        -- If the item is equipped by the target, unequip it first
                        if inventoryHelper.containsItem(targetPlayer.data.equipment, item.refId, item.charge) then
                            local equipmentItemIndex = inventoryHelper.getItemIndex(targetPlayer.data.equipment,
                                item.refId, item.charge)
                            targetPlayer.data.equipment[equipmentItemIndex] = nil
                        end
                        targetPlayer.data.inventory[inventoryItemIndex] = nil
                        tableHelper.cleanNils(targetPlayer.data.inventory)
                        Players[pid]:Message("Ваш " .. item.refId .. " был конфискован " .. targetName .. "\n")
                        if targetPlayer:IsLoggedIn() then
                            targetPlayer:LoadItemChanges({item}, enumerations.inventory.REMOVE)
                        end
                    else
                        Players[pid]:Message("Invalid item index\n")
                    end
                    targetPlayer:SetConfiscationState(false)
                    targetPlayer:QuicksaveToDrive()
                    Players[pid].confiscationTargetName = nil
                elseif idGui == config.customMenuIds.menuHelper and Players[pid].currentCustomMenu ~= nil then
                    local selected=tonumber(data)
                    if not selected or selected<0 or selected%1~=0 or type(Players[pid].displayedMenuButtons)~="table" then return false end
                    local buttonIndex = selected + 1
                    local buttonPressed = Players[pid].displayedMenuButtons[buttonIndex]
                    if buttonPressed==nil then return false end
                    local destination = menuHelper.GetButtonDestination(pid, buttonPressed)
                    if type(destination)~="table" then return false end
                    Players[pid].previousCustomMenu = Players[pid].currentCustomMenu
                    menuHelper.ProcessEffects(pid, destination.effects)
                    if destination.targetMenu ~= nil then
                        menuHelper.DisplayMenu(pid, destination.targetMenu)
                        Players[pid].currentCustomMenu = destination.targetMenu
                    end
                end
            else
                if idGui == guiHelper.ID.LOGIN then
                    if missingData230 then
					    message = color.Red .. "Неверный пароль!\n"
                        Players[pid]:Message(message)
                        guiHelper.ShowLogin(pid)
                        return
                    end
                    if not loadAccount230(pid) then return false end
                    local passwordSalt = Players[pid].data.login.passwordSalt
                    if Players[pid].data.login.passwordHash ~= tes3mp.GetSHA256Hash(data .. passwordSalt) then
					    message = color.Red .. "Неверный пароль!\n"
                        Players[pid]:Message(message)
                        guiHelper.ShowLogin(pid)
                        return
                    end
                    -- Is this player on the banlist? If so, store their new IP and ban them
                    if tableHelper.containsValue(banList.playerNames, string.lower(Players[pid].accountName)) == true then
                        Players[pid]:SaveIpAddress()

                        Players[pid]:Message(Players[pid].accountName .. "Вы натворили что-то не очень хорошее.\n")
                        tes3mp.BanAddress(tes3mp.GetIP(pid))
                    else
                        if not finishLogin230(pid) then return false end
                        message = color.Green .. "Вы успешно зашли в игру.\n" .. config.chatWindowInstructions
                        Players[pid]:Message(message)
                        if WorldInstance:HasRunStartupScripts() == false then
                            Players[pid]:Message(config.startupScriptsInstructions)
                        end
                    end
                elseif idGui == guiHelper.ID.REGISTER then
                    if Players[pid]:HasAccount() then
                        local address=tes3mp.GetIP(pid)
                        if type(address)=="string" and address~="" and address~="UNASSIGNED_SYSTEM_ADDRESS" then
                            table.insert(banList.ipAddresses,address)
                            SaveBanList()
                            tes3mp.BanAddress(address)
                        else tes3mp.Kick(pid) end
                        return
                    elseif missingData230 then
                        Players[pid]:Message("Введите пароль от учетной записи...\n")
                        guiHelper.ShowRegister(pid)
                        return
                    end
                    Players[pid]:Register(data)
					message = color.Green .. "Вы успешно зарегестрировались.\n".. config.chatWindowInstructions
					Players[pid]:Message(message)
                    if WorldInstance:HasRunStartupScripts() == false then
                        Players[pid]:Message(config.startupScriptsInstructions)
                    end
                end
            end
        end
        customEventHooks.triggerHandlers("OnGUIAction", eventStatus, {pid, idGui, data})
    end
    return false
end

-- ========== НАСТРОЙКИ ЛОГИРОВАНИЯ ==========
local useFirstColor = true
local chatLogCache = {}
local chatLogTimer = nil
local CHAT_LOG_FILE = "custom/chatLog.json"
local SAVE_INTERVAL = time.seconds(config.btwChatLogFlushSeconds or 30)
local chatRpgCache = {fractions = {}}
local chatRpgCacheLoadedAt = 0

local function getRpgDataForChat()
    -- teamGroup/fractionsWars keep the live table in the global rpgData variable.
    -- Prefer that in-memory state and only touch disk as a rare fallback.
    if type(_G.rpgData) == "table" then
        return _G.rpgData
    end

    local now = os.time()
    if (now - chatRpgCacheLoadedAt) >= 30 then
        chatRpgCache = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
        chatRpgCacheLoadedAt = now
    end
    return chatRpgCache
end

local function saveChatLog()
    if #chatLogCache == 0 then
        return true
    end

    local batch = chatLogCache
    chatLogCache = {}

    if not jsonInterface.appendJsonLines(CHAT_LOG_FILE, batch) then
        -- Keep unsaved entries in RAM for the next attempt.
        for _, entry in ipairs(batch) do
            table.insert(chatLogCache, entry)
        end
        return false
    end

    return true
end

function chatLogFlush()
    saveChatLog()
    if chatLogTimer then
        tes3mp.RestartTimer(chatLogTimer, SAVE_INTERVAL)
    end
end

-- ========== ОСНОВНОЙ ОБРАБОТЧИК ЗАПИСИ СООБЩЕНИЙ ==========
eventHandler.OnPlayerSendMessage = function(pid, message)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local eventStatus = customEventHooks.triggerValidators("OnPlayerSendMessage", {pid, message})
        if eventStatus.validDefaultHandler then
            local fraction
            local playerName = Players[pid].accountName
            local rpgData = getRpgDataForChat()

            if playerName then
                for fracName, fracData in pairs(rpgData.fractions or {}) do
                    if fracData.master == playerName then
                        fraction = fracName
                        break
                    end
                    for _, memberName in ipairs(fracData.members or {}) do
                        if memberName == playerName then
                            fraction = fracName
                            break
                        end
                        if fraction then break end
                    end
                end
            end

            local engFraction = color.fractionToEng[fraction] or ""
            local fractionColor = color[engFraction] or color.Player

            if message:sub(1, 1) == '/' then
                local command = (message:sub(2, #message)):split(" ")
                commandHandler.ProcessCommand(pid, command)
            else
                -- *** ЛОГИРОВАНИЕ – только нужные поля ***
                local entry = {
                    playerName = playerName,
                    chatType = Players[pid].chatType or "global",
                    message = message
                }
                table.insert(chatLogCache, entry)
                if #chatLogCache >= 100 then saveChatLog() end

                local chatType = Players[pid].chatType or "global"
                if chatType == "global" then
                    local formattedMessage = color.Red .. "[Г] " .. fractionColor .. logicHandler.GetChatName(pid) .. ": " .. color.White .. message .. "\n"
                    for targetPid, player in pairs(Players) do
                        if player:IsLoggedIn() and player.globalChatEnabled then
                            tes3mp.SendMessage(targetPid, formattedMessage, false)
                        end
                    end
                elseif chatType == "local" then
                    local cellDescription = Players[pid].data.location.cell
                    if logicHandler.IsCellLoaded(cellDescription) == true then
                        local formattedMessage = color.Red .. "[Л] " .. fractionColor .. logicHandler.GetChatName(pid) .. ": " .. color.White .. message .. "\n"
                        for _, visitorPid in pairs(LoadedCells[cellDescription].visitors) do
                            if Players[visitorPid].localChatEnabled then
                                tes3mp.SendMessage(visitorPid, formattedMessage, false)
                            end
                        end
                    end
                elseif chatType == "roleplay" then
                    local cellDescription = Players[pid].data.location.cell
                    if logicHandler.IsCellLoaded(cellDescription) == true then
                        local isAnonymous = (message:sub(1,2) == "__")
                        if not isAnonymous and not message:find("_") then
                            tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Используйте \"_\" для вставки имени или \"__\" для анонимного сообщения!\n", false)
                        else
                            local displayMessage, prefix
                            if isAnonymous then
                                local raw = message:gsub("^__", "")
                                displayMessage = raw:gsub("_", "")
                                prefix = "[Анон]"
                            else
                                displayMessage = message:gsub("_", Players[pid].accountName)
                                prefix = "[РП]"
                            end
                            for _, visitorPid in pairs(LoadedCells[cellDescription].visitors) do
                                if isAnonymous then
                                    local coloredMessage = color.Warning .. displayMessage .. color.Default
                                    if Players[visitorPid].chatType ~= "roleplay" then
                                        tes3mp.SendMessage(visitorPid, color.Red .. prefix .. " " .. coloredMessage .. "\n", false)
                                    else
                                        tes3mp.SendMessage(visitorPid, coloredMessage .. "\n", false)
                                    end
                                else
                                    if Players[visitorPid].useFirstColor == nil then
                                        Players[visitorPid].useFirstColor = true
                                    end
                                    local chosenColor = Players[visitorPid].useFirstColor and "#D2F7AD" or "#ADF5F7"
                                    local coloredMessage = chosenColor .. displayMessage .. color.Default
                                    if Players[visitorPid].chatType ~= "roleplay" then
                                        tes3mp.SendMessage(visitorPid, color.Red .. "[РП] " .. coloredMessage .. "\n", false)
                                    else
                                        tes3mp.SendMessage(visitorPid, coloredMessage .. "\n", false)
                                    end
                                    Players[visitorPid].useFirstColor = not Players[visitorPid].useFirstColor
                                end
                            end
                        end
                    end
                elseif chatType == "msg" then
                    local targetPid = Players[pid].msgTarget
                    if targetPid ~= nil and logicHandler.CheckPlayerValidity(pid, targetPid) then
                        local message1 = color.HotPink .. "> " .. logicHandler.GetChatName(targetPid) .. ": " .. message .. "\n"
                        local message2 = color.HotPink .. logicHandler.GetChatName(pid) .. ": " .. message .. "\n"
                        tes3mp.SendMessage(pid, message1, false)
                        tes3mp.SendMessage(targetPid, message2, false)
                    else
                        tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Неверный pid игрока для личного чата.\n", false)
                    end
                end
            end
        end
        customEventHooks.triggerHandlers("OnPlayerSendMessage", eventStatus, {pid, message})
    end
end

-- ========== ИНИЦИАЛИЗАЦИЯ ЗАПИСИ ЧАТА ==========
customEventHooks.registerHandler("OnServerPostInit", function()
    if not chatLogTimer then
        chatLogTimer = tes3mp.CreateTimerEx("chatLogFlush", SAVE_INTERVAL, "")
        tes3mp.StartTimer(chatLogTimer)
    end
end)

customEventHooks.registerHandler("OnServerExit", function()
    if chatLogTimer then
        tes3mp.StopTimer(chatLogTimer)
        chatLogTimer = nil
    end
    saveChatLog()
end)
-- ========== ИНИЦИАЛИЗАЦИЯ ЗАПИСИ КОНЕЦ ==========

eventHandler.OnPlayerEndCharGen = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local eventStatus = customEventHooks.triggerValidators("OnPlayerEndCharGen", {pid})
        if eventStatus.validDefaultHandler then
            Players[pid]:EndCharGen()
        end
        customEventHooks.triggerHandlers("OnPlayerEndCharGen", eventStatus, {pid})
        customEventHooks.triggerHandlers("OnPlayerAuthentified", eventStatus, {pid})
    end
end

eventHandler.OnGenericPlayerEvent = function(pid, packetType)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local playerPacket = packetReader.GetPlayerPacketTables(pid, packetType)
        local eventStatus = customEventHooks.triggerValidators("On" .. packetType, {pid, playerPacket})
        if eventStatus.validDefaultHandler then
            Players[pid]:SaveDataByPacketType(packetType, playerPacket)
        end
        customEventHooks.triggerHandlers("On" .. packetType, eventStatus, {pid, playerPacket})
    end
end

eventHandler.OnPlayerAttribute = function(pid)
    eventHandler.OnGenericPlayerEvent(pid, "PlayerAttribute")
end

eventHandler.OnPlayerSkill = function(pid)
    eventHandler.OnGenericPlayerEvent(pid, "PlayerSkill")
end

eventHandler.OnPlayerLevel = function(pid)
    eventHandler.OnGenericPlayerEvent(pid, "PlayerLevel")
end

eventHandler.OnPlayerShapeshift = function(pid)
    eventHandler.OnGenericPlayerEvent(pid, "PlayerShapeshift")
end

eventHandler.OnPlayerEquipment = function(pid)
    eventHandler.OnGenericPlayerEvent(pid, "PlayerEquipment")
end

eventHandler.OnPlayerInventory = function(pid)
    eventHandler.OnGenericPlayerEvent(pid, "PlayerInventory")
end

eventHandler.OnPlayerSpellbook = function(pid)
    eventHandler.OnGenericPlayerEvent(pid, "PlayerSpellbook")
end

eventHandler.OnPlayerCooldowns = function(pid)
    eventHandler.OnGenericPlayerEvent(pid, "PlayerCooldowns")
end

eventHandler.OnPlayerQuickKeys = function(pid)
    eventHandler.OnGenericPlayerEvent(pid, "PlayerQuickKeys")
end

eventHandler.OnPlayerSpellsActive = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local playerPacket = packetReader.GetPlayerPacketTables(pid, "PlayerSpellsActive")

        local eventStatus = customEventHooks.triggerValidators("OnPlayerSpellsActive", {pid, playerPacket})
        if eventStatus.validDefaultHandler then
            Players[pid]:SaveSpellsActive(playerPacket)

            -- Send this PlayerSpellsActive packet to other players (sendToOthersPlayers is true),
            -- but skip sending it to the player we got it from (skipAttachedPlayer is true)
            tes3mp.SendSpellsActiveChanges(pid, true, true)
        end
        customEventHooks.triggerHandlers("OnPlayerSpellsActive", eventStatus, {pid, playerPacket})
    end
end

eventHandler.OnPlayerCellChange = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then

        local playerPacket = packetReader.GetPlayerPacketTables(pid, "PlayerCellChange")
        local currentCellDescription = playerPacket.location.cell

        if not tableHelper.containsValue(config.forbiddenCells, currentCellDescription) then
            local previousCellDescription = Players[pid].data.location.cell
            
            local eventStatus = customEventHooks.triggerValidators("OnPlayerCellChange",
                {pid, playerPacket, previousCellDescription})
            
            if eventStatus.validDefaultHandler then
                -- If this player is changing their region, add them to the visitors of the new
                -- region while removing them from the visitors of their old region
                if tes3mp.IsChangingRegion(pid) then
                    local regionName = string.lower(tes3mp.GetRegion(pid))

                    if regionName ~= "" then

                        local debugMessage = logicHandler.GetChatName(pid) .. " имеет "

                        local hasFinishedInitialTeleportation = Players[pid].hasFinishedInitialTeleportation
                        local previousCellIsStillLoaded = tableHelper.containsValue(Players[pid].cellsLoaded,
                            previousCellDescription)

                        -- Возможно, нас телепортировали в ячейку, которую мы уже загрузили при появлении на сервере, поэтому проверьте также, не является ли это первой сменой ячейки игрока с момента присоединения.
                        local isTeleported = not previousCellIsStillLoaded or not hasFinishedInitialTeleportation

                        if isTeleported then
                            debugMessage = debugMessage .. "Телепортирован"
                        else
                            debugMessage = debugMessage .. "Перешел"
                        end

                        debugMessage = debugMessage .. " в " .. regionName .. "\n"
                        tes3mp.LogMessage(enumerations.log.INFO, debugMessage)

                        logicHandler.LoadRegionForPlayer(pid, regionName, isTeleported)
                    end

                    local previousRegionName = Players[pid].data.location.regionName

                    if previousRegionName ~= nil and previousRegionName ~= regionName then
                        logicHandler.UnloadRegionForPlayer(pid, previousRegionName)
                    end

                    Players[pid].data.location.regionName = regionName
                    Players[pid].hasFinishedInitialTeleportation = true
                end

                Players[pid]:SaveCell(packetReader.GetPlayerPacketTables(pid, "PlayerCellChange"))
                Players[pid]:SaveStatsDynamic(packetReader.GetPlayerPacketTables(pid, "PlayerStatsDynamic"))
                Players[pid]:QuicksaveToDrive()

                -- Exchange generated records with the other players who have this cell loaded
                if LoadedCells[currentCellDescription] ~= nil then
                    logicHandler.ExchangeGeneratedRecords(pid, LoadedCells[currentCellDescription].visitors)
                end

                if config.shareMapExploration == true then
                    WorldInstance:SaveMapExploration(pid)
                    WorldInstance:QuicksaveToDrive()
                end
            end
            
            customEventHooks.triggerHandlers("OnPlayerCellChange", eventStatus,
                {pid, playerPacket, previousCellDescription})
        else
            Players[pid].data.location.posX = tes3mp.GetPreviousCellPosX(pid)
            Players[pid].data.location.posY = tes3mp.GetPreviousCellPosY(pid)
            Players[pid].data.location.posZ = tes3mp.GetPreviousCellPosZ(pid)
            Players[pid]:LoadCell()
            tes3mp.MessageBox(pid, -1, "Ты еще не готов, Неревар.")
        end
    end
end

eventHandler.OnPlayerDeath = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local eventStatus = customEventHooks.triggerValidators("OnPlayerDeath", {pid})
        if eventStatus.validDefaultHandler then
            -- Mark the player invalid before running death logic, so even if a
            -- custom death handler does extra work this PID cannot be selected
            -- as actor authority.
            logicHandler.SetCellAuthorityPlayerInvalid(pid, true)
            logicHandler.ReleaseCellAuthorityForPlayer(pid, "authority player died")
            Players[pid]:ProcessDeath()
        end
        customEventHooks.triggerHandlers("OnPlayerDeath", eventStatus, {pid})
    end
end

eventHandler.OnPlayerJournal = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then

        local playerPacket = packetReader.GetPlayerPacketTables(pid, "PlayerJournal")

        local eventStatus = customEventHooks.triggerValidators("OnPlayerJournal", {pid, playerPacket})
        if eventStatus.validDefaultHandler then
            if config.shareJournal == true then
                WorldInstance:SaveJournal(playerPacket)
                tes3mp.SendJournalChanges(pid, true, true)
            else
                Players[pid]:SaveJournal(playerPacket)
            end
        end
        customEventHooks.triggerHandlers("OnPlayerJournal", eventStatus, {pid, playerPacket})
    end
end

eventHandler.OnPlayerFaction = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then

        local action = tes3mp.GetFactionChangesAction(pid)
        
        local eventStatus = customEventHooks.triggerValidators("OnPlayerFaction", {pid, action})
        
        if eventStatus.validDefaultHandler then
            if action == enumerations.faction.RANK then
                if config.shareFactionRanks == true then

                    WorldInstance:SaveFactionRanks(pid)
                    tes3mp.SendFactionChanges(pid, true, true)
                else
                    Players[pid]:SaveFactionRanks()
                end
            elseif action == enumerations.faction.EXPULSION then
                if config.shareFactionExpulsion == true then

                    WorldInstance:SaveFactionExpulsion(pid)
                    tes3mp.SendFactionChanges(pid, true, true)
                else
                    Players[pid]:SaveFactionExpulsion()
                end
            elseif action == enumerations.faction.REPUTATION then
                if config.shareFactionReputation == true then
                    WorldInstance:SaveFactionReputation(pid)

                    -- As above, send this to everyone other than the original sender
                    tes3mp.SendFactionChanges(pid, true, true)
                else
                    Players[pid]:SaveFactionReputation()
                end
            end
        end
        
        customEventHooks.triggerHandlers("OnPlayerFaction", eventStatus, {pid, action})
    end
end

eventHandler.OnPlayerTopic = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local eventStatus = customEventHooks.triggerValidators("OnPlayerTopic", {pid})
        
        if eventStatus.validDefaultHandler then
            if config.shareTopics == true then
                WorldInstance:SaveTopics(pid)
                -- Send this PlayerTopic packet to other players (sendToOthersPlayers is true),
                -- but skip sending it to the player we got it from (skipAttachedPlayer is true)
                tes3mp.SendTopicChanges(pid, true, true)
            else
                Players[pid]:SaveTopics()
            end
        end
        
        customEventHooks.triggerHandlers("OnPlayerTopic", eventStatus, {pid})
    end
end

eventHandler.OnPlayerBounty = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        
        local eventStatus = customEventHooks.triggerValidators("OnPlayerBounty", {pid})
        
        if eventStatus.validDefaultHandler then
            if config.shareBounty == true then
                WorldInstance:SaveBounty(pid)

                -- Bounty packets are special in that they are always sent
                -- to all players, but only affect their target player on
                -- any given client
                --
                -- To set the same bounty for each LocalPlayer, we need
                -- to separately set each player as the target and
                -- send the packet
                local bountyValue = tes3mp.GetBounty(pid)

                for playerIndex, player in pairs(Players) do
                    if player.pid ~= pid then
                        tes3mp.SetBounty(player.pid, bountyValue)
                        tes3mp.SendBounty(player.pid)
                    end
                end
            else
                Players[pid]:SaveBounty()
            end
        end
        
        customEventHooks.triggerHandlers("OnPlayerBounty", eventStatus, {pid})
    end
end

eventHandler.OnPlayerReputation = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local eventStatus = customEventHooks.triggerValidators("OnPlayerReputation", {pid})
        
        if eventStatus.validDefaultHandler then
            if config.shareReputation == true then

                WorldInstance:SaveReputation(pid)
                -- Send this PlayerReputation packet to other players (sendToOthersPlayers is true),
                -- but skip sending it to the player we got it from (skipAttachedPlayer is true)
                tes3mp.SendReputation(pid, true, true)
            else
                Players[pid]:SaveReputation()
            end
        
        end
        customEventHooks.triggerHandlers("OnPlayerReputation", eventStatus, {pid})
    end
end

eventHandler.OnPlayerBook = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local eventStatus = customEventHooks.triggerValidators("OnPlayerBook", {pid})
        if eventStatus.validDefaultHandler then
            Players[pid]:AddBooks()
        end
        customEventHooks.triggerHandlers("OnPlayerBook", eventStatus, {pid})
    end
end

eventHandler.OnPlayerItemUse = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local itemRefId = tes3mp.GetUsedItemRefId(pid)
        local eventStatus = customEventHooks.triggerValidators("OnPlayerItemUse", {pid, itemRefId})
        
        if eventStatus.validDefaultHandler then
            tes3mp.SendItemUse(pid)
        end
        customEventHooks.triggerHandlers("OnPlayerItemUse", eventStatus, {pid, itemRefId})
    end
end

eventHandler.OnPlayerMiscellaneous = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local changeType = tes3mp.GetMiscellaneousChangeType(pid)

        if changeType == enumerations.miscellaneous.MARK_LOCATION then
            local eventStatus = customEventHooks.triggerValidators("OnPlayerMarkLocation", {pid})
            if eventStatus.validDefaultHandler then
                Players[pid]:SaveMarkLocation()
            end
            customEventHooks.triggerHandlers("OnPlayerMarkLocation", eventStatus, {pid})
        elseif changeType == enumerations.miscellaneous.SELECTED_SPELL then
            local eventStatus = customEventHooks.triggerValidators("OnPlayerSelectedSpell", {pid})
            if eventStatus.validDefaultHandler then
                Players[pid]:SaveSelectedSpell()
            end
            customEventHooks.triggerHandlers("OnPlayerSelectedSpell", eventStatus, {pid})
        end
    end
end

eventHandler.OnCellLoad = function(pid, cellDescription)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local eventStatus = customEventHooks.triggerValidators("OnCellLoad", {pid, cellDescription})
        if eventStatus.validDefaultHandler then
            logicHandler.LoadCellForPlayer(pid, cellDescription)
        end
        customEventHooks.triggerHandlers("OnCellLoad", eventStatus, {pid, cellDescription})
    end
end

eventHandler.OnCellUnload = function(pid, cellDescription)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local eventStatus = customEventHooks.triggerValidators("OnCellUnload", {pid, cellDescription})
        if eventStatus.validDefaultHandler then
            logicHandler.UnloadCellForPlayer(pid, cellDescription)
        end
        customEventHooks.triggerHandlers("OnCellUnload", eventStatus, {pid, cellDescription})
    end
end

eventHandler.OnCellDeletion = function(cellDescription)
    local eventStatus = customEventHooks.triggerValidators("OnCellDeletion", {cellDescription})
    if eventStatus.validDefaultHandler then
        logicHandler.UnloadCell(cellDescription)
    end
    customEventHooks.triggerHandlers("OnCellDeletion", eventStatus, {cellDescription})
end

eventHandler.OnGenericActorEvent = function(pid, cellDescription, packetType)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        if LoadedCells[cellDescription] ~= nil then
            tes3mp.ReadReceivedActorList()
            local actors = packetReader.GetActorPacketTables(packetType).actors
            local eventStatus = customEventHooks.triggerValidators("On" .. packetType,
                {pid, cellDescription, actors})
            if eventStatus.validDefaultHandler then
                LoadedCells[cellDescription]:SaveActorsByPacketType(packetType, actors)
            end
            customEventHooks.triggerHandlers("On" .. packetType, eventStatus, {pid, cellDescription, actors})
        end
    else
        tes3mp.Kick(pid)
    end
end

eventHandler.OnActorList = function(pid, cellDescription)
    eventHandler.OnGenericActorEvent(pid, cellDescription, "ActorList")
end

eventHandler.OnActorEquipment = function(pid, cellDescription)
    eventHandler.OnGenericActorEvent(pid, cellDescription, "ActorEquipment")
end

eventHandler.OnActorSpellsActive = function(pid, cellDescription)
    eventHandler.OnGenericActorEvent(pid, cellDescription, "ActorSpellsActive")
end

eventHandler.OnActorAI = function(pid, cellDescription)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        if LoadedCells[cellDescription] ~= nil then
            local eventStatus = customEventHooks.triggerValidators("OnActorAI", {pid, cellDescription})
            if eventStatus.validDefaultHandler then
                tes3mp.ReadReceivedActorList()
                tes3mp.CopyReceivedActorListToStore()
                tes3mp.SendActorAI(true, true)
            end
            customEventHooks.triggerHandlers("OnActorAI", eventStatus, {pid, cellDescription})
        end
    else
        tes3mp.Kick(pid)
    end
end

eventHandler.OnActorDeath = function(pid, cellDescription)

    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        if LoadedCells[cellDescription] ~= nil then

            tes3mp.ReadReceivedActorList()
            local actors = packetReader.GetActorPacketTables("ActorDeath").actors

            local eventStatus = customEventHooks.triggerValidators("OnActorDeath", {pid, cellDescription, actors})

            if eventStatus.validDefaultHandler then

                for uniqueIndex, actor in pairs(actors) do
                    local deathReason = "committed suicide"
                    local debugMessage = "- " .. uniqueIndex .. ", deathReason: "

                    if actor.killer.pid ~= nil then
                        deathReason = "убит игроком " .. logicHandler.GetChatName(actor.killer.pid)
                    elseif actor.killer.name ~= "" then
                        deathReason = "убит НПС " .. actor.killer.refId .. " " .. actor.killer.uniqueIndex
                    end

                    tes3mp.LogAppend(enumerations.log.INFO, debugMessage .. deathReason)
                end

                LoadedCells[cellDescription]:SaveActorsByPacketType("ActorDeath", actors)
            end
            customEventHooks.triggerHandlers("OnActorDeath", eventStatus, {pid, cellDescription, actors})
        end
    end
end

eventHandler.OnActorCellChange = function(pid, cellDescription)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local isCellLoaded = LoadedCells[cellDescription] ~= nil

        if not isCellLoaded then
            logicHandler.LoadCell(cellDescription)
        end

        local eventStatus = customEventHooks.triggerValidators("OnActorCellChange", {pid, cellDescription})
        if eventStatus.validDefaultHandler then
            LoadedCells[cellDescription]:SaveActorCellChanges(pid)
        end
        customEventHooks.triggerHandlers("OnActorCellChange", eventStatus, {pid, cellDescription})

        if not isCellLoaded then
            logicHandler.UnloadCell(cellDescription)
        end
    else
        tes3mp.Kick(pid)
    end
end

eventHandler.OnGenericObjectEvent = function(pid, cellDescription, packetType)

    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then

        tes3mp.ReadReceivedObjectList()
        local packetOrigin = tes3mp.GetObjectListOrigin()
        local clientScript
        tes3mp.LogAppend(enumerations.log.INFO, "- packetOrigin was " ..
            tableHelper.getIndexByValue(enumerations.packetOrigin, packetOrigin))

        if logicHandler.IsPacketFromConsole(packetOrigin) and not logicHandler.IsPlayerAllowedConsole(pid) then
            tes3mp.Kick(pid)
            tes3mp.SendMessage(pid, logicHandler.GetChatName(pid) .. consoleKickMessage, true)
            return
        elseif logicHandler.IsPacketFromClientScript(packetOrigin) then
            clientScript = tes3mp.GetObjectListClientScript()
            tes3mp.LogAppend(enumerations.log.INFO, "- clientScript was " .. clientScript)
        end

        local isCellLoaded = LoadedCells[cellDescription] ~= nil

        if not isCellLoaded and logicHandler.DoesPacketOriginRequireLoadedCell(packetOrigin) then
            tes3mp.LogMessage(enumerations.log.WARN, "Invalid " .. packetType .. logicHandler.GetChatName(pid) .. " неверный набор плагинов " .. cellDescription)
            return
        end

        local packetTables = packetReader.GetObjectPacketTables(packetType)
        local objects = packetTables.objects
        local targetPlayers = packetTables.players

        if not tableHelper.isEmpty(objects) or not tableHelper.isEmpty(targetPlayers) then

            if not isCellLoaded then
                logicHandler.LoadCell(cellDescription)
            end

            local eventStatus = customEventHooks.triggerValidators("On" .. packetType,
                {pid, cellDescription, objects, targetPlayers})

            if eventStatus.validDefaultHandler then

                local debugMessage = "Accepted " .. packetType .. " from " .. logicHandler.GetChatName(pid) ..
                    " about " .. cellDescription .. " for "

                if not tableHelper.isEmpty(objects) then
                    debugMessage = debugMessage .. "objects: "
                    local includeComma = false

                    for uniqueIndex, object in pairs(objects) do
                        if includeComma then debugMessage = debugMessage .. ", " end
                        debugMessage = debugMessage .. object.refId .. " " .. uniqueIndex
                        includeComma = true
                    end
                end

                if not tableHelper.isEmpty(targetPlayers) then
                    local chatNames = logicHandler.GetChatNames(tableHelper.getArrayFromIndexes(targetPlayers))
                    debugMessage = debugMessage .. "игрок: " .. tableHelper.concatenateArrayValues(chatNames, 1, ", ")
                end

                tes3mp.LogMessage(enumerations.log.INFO, debugMessage)
                
                LoadedCells[cellDescription]:SaveObjectsByPacketType(packetType, objects)
                LoadedCells[cellDescription]:LoadObjectsByPacketType(packetType, pid, objects,
                    tableHelper.getArrayFromIndexes(objects), true)
            end

            customEventHooks.triggerHandlers("On" .. packetType, eventStatus,
                {pid, cellDescription, objects, targetPlayers})

            if not isCellLoaded then
                logicHandler.UnloadCell(cellDescription)
            end
        end
    else
        tes3mp.Kick(pid)
    end
end

eventHandler.OnObjectActivate = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectActivate")
end

eventHandler.OnObjectHit = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectHit")
end

eventHandler.OnObjectSound = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectSound")
end

eventHandler.OnObjectPlace = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectPlace")
end

eventHandler.OnObjectSpawn = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectSpawn")
end

eventHandler.OnObjectDelete = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectDelete")
end

eventHandler.OnObjectLock = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectLock")
end

eventHandler.OnObjectDialogueChoice = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectDialogueChoice")
end

eventHandler.OnObjectMiscellaneous = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectMiscellaneous")
end

eventHandler.OnObjectRestock = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectRestock")
end

eventHandler.OnObjectTrap = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectTrap")
end

eventHandler.OnObjectScale = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectScale")
end

eventHandler.OnObjectState = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ObjectState")
end

eventHandler.OnDoorState = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "DoorState")
end

eventHandler.OnClientScriptLocal = function(pid, cellDescription)
    eventHandler.OnGenericObjectEvent(pid, cellDescription, "ClientScriptLocal")
end

eventHandler.OnConsoleCommand = function(pid, cellDescription)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then

        tes3mp.ReadReceivedObjectList()

        local packetTables = packetReader.GetObjectPacketTables("ConsoleCommand")
        local objects = packetTables.objects
        local targetPlayers = packetTables.players
        local consoleCommand = tes3mp.GetObjectListConsoleCommand()

        local eventStatus = customEventHooks.triggerValidators("OnConsoleCommand", {pid, cellDescription, consoleCommand,
            objects, targetPlayers})

        if eventStatus.validDefaultHandler then

            local debugMessage = "Accepted ConsoleCommand from " .. logicHandler.GetChatName(pid) ..
                " about " .. cellDescription

            debugMessage = debugMessage .. "\n- consoleCommand: " .. consoleCommand

            for uniqueIndex, object in pairs(objects) do
                debugMessage = debugMessage .. "\n- object target: " .. object.refId .. " " .. uniqueIndex
            end

            for targetPid, targetPlayer in pairs(targetPlayers) do
                debugMessage = debugMessage .. "\n- player target: " .. logicHandler.GetChatName(targetPid)
            end

           tes3mp.LogMessage(enumerations.log.INFO, debugMessage)
        end

        customEventHooks.triggerHandlers("OnConsoleCommand", eventStatus, {pid, cellDescription, consoleCommand,
            objects, targetPlayers})
    else
        tes3mp.Kick(pid)
    end
end

eventHandler.OnContainer = function(pid, cellDescription)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then

        tes3mp.ReadReceivedObjectList()
        local packetOrigin = tes3mp.GetObjectListOrigin()
        tes3mp.LogAppend(enumerations.log.INFO, "- packetOrigin was " ..
            tableHelper.getIndexByValue(enumerations.packetOrigin, packetOrigin))

        if logicHandler.IsPacketFromConsole(packetOrigin) and not logicHandler.IsPlayerAllowedConsole(pid) then
            tes3mp.Kick(pid)
            tes3mp.SendMessage(pid, logicHandler.GetChatName(pid) .. consoleKickMessage, true)
            return
        end

        local isCellLoaded = LoadedCells[cellDescription] ~= nil

        if not config.allowOnContainerForUnloadedCells and  not isCellLoaded and logicHandler.DoesPacketOriginRequireLoadedCell(packetOrigin) then
             tes3mp.LogMessage(enumerations.log.WARN, "Invalid Container: " .. logicHandler.GetChatName(pid) ..
                " used impossible packetOrigin for unloaded " .. cellDescription)
            return
        end

        local isAllowed = true
        local rejectedObjects = {}

        -- Don't allow container changes in currently dying actors
        local unusableContainerUniqueIndexes = {}

        if isCellLoaded then
            unusableContainerUniqueIndexes = LoadedCells[cellDescription].unusableContainerUniqueIndexes
        end

        local subAction = tes3mp.GetObjectListContainerSubAction()
        
        local objects = {}

        for index = 0, tes3mp.GetObjectListSize() - 1 do
            local object = {}
            object.refId = tes3mp.GetObjectRefId(index)
            object.uniqueIndex = tes3mp.GetObjectRefNum(index) .. "-" .. tes3mp.GetObjectMpNum(index)            

            if tableHelper.containsValue(unusableContainerUniqueIndexes, object.uniqueIndex) then

                if subAction == enumerations.containerSub.REPLY_TO_REQUEST then
                    tableHelper.removeValue(unusableContainerUniqueIndexes, object.uniqueIndex)
                    table.insert(objects, object)
                else
                    table.insert(rejectedObjects, object.refId .. " " .. object.uniqueIndex)
                    isAllowed = false

                    Players[pid]:Message( color.Red .. "Идет загрузка сервера...\n")
                end
            else
                table.insert(objects, object)
            end
        end

        if isAllowed then
            local eventStatus = customEventHooks.triggerValidators("OnContainer", {pid, cellDescription, objects})
            if eventStatus.validDefaultHandler then
                local useTemporaryLoad = false

                if not isCellLoaded then
                    logicHandler.LoadCell(cellDescription)
                    useTemporaryLoad = true
                end

                -- Don't sync this packet here; BaseCell():SaveContainers will have to
                -- deal with it
                LoadedCells[cellDescription]:SaveContainers(pid)

                if useTemporaryLoad then
                    logicHandler.UnloadCell(cellDescription)
                end
            end
            customEventHooks.triggerHandlers("OnContainer", eventStatus, {pid, cellDescription, objects})
        end
    else
        tes3mp.Kick(pid)
    end
end

eventHandler.OnVideoPlay = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then

        tes3mp.ReadReceivedObjectList()
        local packetOrigin = tes3mp.GetObjectListOrigin()
        tes3mp.LogAppend(enumerations.log.INFO, "- packetOrigin was " ..
            tableHelper.getIndexByValue(enumerations.packetOrigin, packetOrigin))

        if logicHandler.IsPacketFromConsole(packetOrigin) and not logicHandler.IsPlayerAllowedConsole(pid) then
            tes3mp.Kick(pid)
            tes3mp.SendMessage(pid, logicHandler.GetChatName(pid) .. consoleKickMessage, true)
            return
        end

        if config.shareVideos == true then
            local videos = {}

            for i = 0, tes3mp.GetObjectListSize() - 1 do
                local videoFilename = tes3mp.GetVideoFilename(i)
                table.insert(videos, videoFilename)
                tes3mp.LogAppend(enumerations.log.WARN, "- videoFilename " .. videoFilename)
            end
            local eventStatus = customEventHooks.triggerValidators("OnVideoPlay", {pid, videos})
            if eventStatus.validDefaultHandler then
                tes3mp.CopyReceivedObjectListToStore()
                tes3mp.SendVideoPlay(true, true)
            end
            customEventHooks.triggerHandlers("OnVideoPlay", eventStatus, {pid, videos})
        end
    end
end

eventHandler.OnRecordDynamic = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        tes3mp.ReadReceivedWorldstate()

        local recordNumericalType = tes3mp.GetRecordType(pid)

        -- Iterate through the records in the RecordDynamic packet and only sync and save them
        -- if all their names are allowed
        local isAllowed = true
        local rejectedRecords = {}

        local recordArray = packetReader.GetRecordDynamicArray(pid)
        local recordTable = {}
        
        if recordNumericalType ~= enumerations.recordType.ENCHANTMENT then            
            for _, record in pairs(recordArray) do
                if not logicHandler.IsNameAllowed(record.name) then
                    isAllowed = false

                    Players[pid]:Message("Вам не разрешено создавать запись с таким именем  " .. record.name .. "\n")
                end
            end
        end

        if not isAllowed then
            return
        end

        local storeType = string.lower(tableHelper.getIndexByValue(enumerations.recordType, recordNumericalType))
        local recordStore = RecordStores[storeType]
        local isEnchantable

        if recordStore == nil then
            return
        else
            isEnchantable = tableHelper.containsValue(config.enchantableRecordTypes, storeType)
        end
        
        local eventStatus = customEventHooks.triggerValidators("OnRecordDynamic", {pid, recordArray, storeType})
        
        if eventStatus.validDefaultHandler then

            for _, record in ipairs(recordArray) do

                local recordId

                -- Is there already a record exactly like this one, icon and model aside?
                -- If so, we'll just reuse it the way OpenMW would
                if storeType == "potion" then

                    recordId = recordStore:GetMatchingRecordId(record, recordStore.data.generatedRecords,
                        Players[pid].data.recordLinks[storeType], {"icon", "model", "quantity"}, true, 25)
                end

                if recordId == nil then
                    recordId = recordStore:GenerateRecordId()
                end

                if storeType == "enchantment" then
                    -- We need to store this enchantment's original client-generated id
                    -- on this player so we can match it with its server-generated correct
                    -- id once the player sends the record of the enchanted item they've
                    -- used it on
                    Players[pid].unresolvedEnchantments[record.clientsideEnchantmentId] = recordId
                    record.clientsideEnchantmentId = nil
                end

                recordTable[recordId] = record
            end

            recordStore:SaveGeneratedRecords(recordTable)
            recordStore:LoadGeneratedRecords(pid, recordTable, tableHelper.getArrayFromIndexes(recordTable), true)

            for _, player in pairs(Players) do
                for recordId, record in pairs(recordTable) do
                    table.insert(player.generatedRecordsReceived, recordId)
                end
            end

            -- Add the final spell to the player's spellbook
            if storeType == "spell" then

                tes3mp.ClearSpellbookChanges(pid)
                tes3mp.SetSpellbookChangesAction(pid, enumerations.spellbook.ADD)

                for recordId, record in pairs(recordTable) do
                    table.insert(Players[pid].data.spellbook, recordId)
                    tes3mp.AddSpell(pid, recordId)

                    Players[pid]:AddLinkToRecord(storeType, recordId)
                end

                recordStore:QuicksaveToDrive()
                Players[pid]:QuicksaveToDrive()
                tes3mp.SendSpellbookChanges(pid)

            -- Add the final items to the player's inventory
            elseif storeType == "potion" or isEnchantable then

                local enchantmentStore

                if isEnchantable then enchantmentStore = RecordStores["enchantment"] end

                local itemArray = {}

                for recordId, record in pairs(recordTable) do

                    local item = { refId = recordId, count = record.quantity, charge = -1, enchantmentCharge = -1, soul = "" }
                    inventoryHelper.addItem(Players[pid].data.inventory, item.refId, item.count, item.charge,
                        item.enchantmentCharge, item.soul)
                    table.insert(itemArray, item)

                    Players[pid]:AddLinkToRecord(storeType, recordId)

                    -- If this is an enchantable item record, add a link to it from its associated
                    -- enchantment record
                    if isEnchantable then
                        enchantmentStore:AddLinkToRecord(record.enchantmentId,
                            recordId, storeType)
                    end
                end

                if isEnchantable then enchantmentStore:QuicksaveToDrive() end

                recordStore:QuicksaveToDrive()
                Players[pid]:QuicksaveToDrive()
                Players[pid]:LoadItemChanges(itemArray, enumerations.inventory.ADD)
            end
            
        end
        customEventHooks.triggerHandlers("OnRecordDynamic", eventStatus, {pid, recordTable, storeType})
    end
end

eventHandler.OnWorldKillCount = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local eventStatus = customEventHooks.triggerValidators("OnWorldKillCount", {pid})
        if eventStatus.validDefaultHandler then
            WorldInstance:SaveKills(pid)
            tes3mp.CopyReceivedWorldstateToStore()

            -- Send this WorldKillCount packet to other players (sendToOthersPlayers is true),
            -- but skip sending it to the player we got it from (skipAttachedPlayer is true)
            tes3mp.SendWorldKillCount(pid, true, true)
        end
        customEventHooks.triggerHandlers("OnWorldKillCount", eventStatus, {pid})
        
    end
end

eventHandler.OnWorldMap = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then

        tes3mp.ReadReceivedWorldstate()
        local mapTileArray = packetReader.GetWorldMapTileArray()

        local eventStatus = customEventHooks.triggerValidators("OnWorldMap", {pid, mapTileArray})
        if eventStatus.validDefaultHandler then
            WorldInstance:SaveMapTiles(mapTileArray)

            if config.shareMapExploration == true then
                tes3mp.CopyReceivedWorldstateToStore()

                -- Send this WorldMap packet to other players (sendToOthersPlayers is true),
                -- but skip sending it to the player we got it from (skipAttachedPlayer is true)
                tes3mp.SendWorldMap(pid, true, true)
            end
        end
        customEventHooks.triggerHandlers("OnWorldMap", eventStatus, {pid, mapTileArray})
    end
end

eventHandler.OnWorldWeather = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
        local eventStatus = customEventHooks.triggerValidators("OnWorldWeather", {pid})
        if eventStatus.validDefaultHandler then
            tes3mp.ReadReceivedWorldstate()

            local regionName = string.lower(tes3mp.GetWeatherRegion())

            -- Track current weather in each region
            if WorldInstance.storedRegions[regionName] ~= nil then
                WorldInstance:SaveRegionWeather(regionName)
            end

            -- Go through the other players on the server and send them this weather update
            for _, otherPlayer in pairs(Players) do

                local otherPid = otherPlayer.pid

                -- Ignore the player we got the weather from
                if otherPid ~= pid then

                    -- If this player has been marked as requiring a force weather update for
                    -- this region, provide them with one
                    if WorldInstance:IsForcedWeatherUpdatePid(otherPid, regionName) then
                        WorldInstance:LoadRegionWeather(regionName, otherPid, false, true)
                        WorldInstance:RemoveForcedWeatherUpdatePid(otherPid, regionName)
                    else
                        WorldInstance:LoadRegionWeather(regionName, otherPid, false, false)
                    end
                end
            end
        end
        customEventHooks.triggerHandlers("OnWorldWeather", eventStatus, {pid})
    end
end

eventHandler.OnClientScriptGlobal = function(pid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then

        tes3mp.ReadReceivedWorldstate()

        local variables = packetReader.GetClientScriptGlobalPacketTable()
        local eventStatus = customEventHooks.triggerValidators("OnClientScriptGlobal", {pid, variables})
        
        if eventStatus.validDefaultHandler then

            local shouldSync = false

            -- Iterate through the global IDs in the ClientScriptGlobal packet and only sync and save them
            -- when applicable
            for id, variable in pairs(variables) do

                local isKillSync, isQuestSync, isFactionRanksSync, isFactionExpulsionSync, isWorldwideSync =
                    false, false, false, false, false

                isKillSync = tableHelper.containsCaseInsensitiveString(clientVariableScopes.globals.kills, id)

                if not isKillSync then
                    isQuestSync = config.shareJournal == true and
                        tableHelper.containsCaseInsensitiveString(clientVariableScopes.globals.quest, id)
                end

                if not isQuestSync then
                    isFactionRanksSync = config.shareFactionRanks == true and
                        tableHelper.containsCaseInsensitiveString(clientVariableScopes.globals.factionRanks, id)
                end

                if not isFactionRanksSync then
                    isFactionExpulsionSync = config.shareFactionExpulsion == true and
                        tableHelper.containsCaseInsensitiveString(clientVariableScopes.globals.factionExpulsion, id)
                end

                if not isFactionExpulsionSync then
                    isWorldwideSync = tableHelper.containsCaseInsensitiveString(clientVariableScopes.globals.worldwide, id)
                end

                if isKillSync or isQuestSync or isFactionRanksSync or isFactionExpulsionSync or isWorldwideSync then
                    WorldInstance:SaveClientScriptGlobal(variables)
                    shouldSync = true
                else
                    Players[pid]:SaveClientScriptGlobal(variables)
                end
            end

            if shouldSync then
                tes3mp.CopyReceivedWorldstateToStore()
                tes3mp.SendClientScriptGlobal(pid, true, true)
            end
        end
        
        customEventHooks.triggerHandlers("OnClientScriptGlobal", eventStatus, {pid, variables})
    else
        tes3mp.Kick(pid)
    end
end

eventHandler.OnMpNumIncrement = function(currentMpNum)
    WorldInstance:SetCurrentMpNum(currentMpNum)
end

eventHandler.OnLoginTimeExpiration = function(pid, accountName)
    if Players[pid] ~= nil and Players[pid].accountName == accountName then
        local eventStatus = customEventHooks.triggerValidators("OnLoginTimeExpiration", {pid})
        if eventStatus.validDefaultHandler then
            logicHandler.AuthCheck(pid)
        end
        customEventHooks.triggerHandlers("OnLoginTimeExpiration", eventStatus, {pid})
    end
end

eventHandler.OnDeathTimeExpiration = function(pid, accountName)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() and Players[pid].accountName == accountName then
        retire230(Players[pid].resurrectTimerId);Players[pid].resurrectTimerId=nil
        local eventStatus = customEventHooks.triggerValidators("OnDeathTimeExpiration", {pid})
        if eventStatus.validDefaultHandler then
            Players[pid]:Resurrect()
            logicHandler.SetCellAuthorityPlayerInvalid(pid, false)

            -- If the dead player had been the only visitor, its cells have no
            -- authority until resurrection. Restore only missing/invalid authority;
            -- never take it away from another valid visitor.
            logicHandler.RestoreCellAuthorityForPlayer(pid)
        end
        customEventHooks.triggerHandlers("OnDeathTimeExpiration", eventStatus, {pid})
    end
end

eventHandler.OnObjectLoopTimeExpiration = function(loopIndex)
    if ObjectLoops[loopIndex] ~= nil then

        local loop = ObjectLoops[loopIndex]
        local pid = loop.targetPid
        local loopEnded = false

        if Players[pid] ~= nil and Players[pid]:IsLoggedIn() and
            Players[pid].accountName == loop.targetName then
            
            local eventStatus = customEventHooks.triggerValidators("OnObjectLoopTimeExpiration", {pid, loopIndex})
            if eventStatus.validDefaultHandler then

                if loop.packetType == "place" or loop.packetType == "spawn" then
                    logicHandler.CreateObjectAtPlayer(pid, dataTableBuilder.BuildObjectData(loop.refId), loop.packetType)
                elseif loop.packetType == "console" then
                    logicHandler.RunConsoleCommandOnPlayer(pid, loop.consoleCommand)
                end

                loop.count = loop.count - 1

                if loop.count > 0 then
                    ObjectLoops[loopIndex] = loop
                    tes3mp.RestartTimer(loop.timerId, loop.interval)
                else
                    loopEnded = true
                end
            end
            customEventHooks.triggerHandlers("OnObjectLoopTimeExpiration", eventStatus, {pid, loopIndex})
        else
            loopEnded = true
        end

        if loopEnded == true then
            ObjectLoops[loopIndex] = nil
        end
    end
end

return eventHandler
