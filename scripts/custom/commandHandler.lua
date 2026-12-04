local commandHandler = {}
function commandHandler.ProcessCommand(pid, cmd)
    if cmd[1] == nil then
        local message = "Пожалуйста, используйте команду после символа /.\n"
        tes3mp.SendMessage(pid, color.Error .. message .. color.Default, false)
        return false
    else
        cmd[1] = string.lower(cmd[1])
    end
    local serverOwner = false
    local admin = false
    local moderator = false

    if Players[pid]:IsServerOwner() then
        serverOwner = true
        admin = true
        moderator = true
    elseif Players[pid]:IsAdmin() then
        admin = true
        moderator = true
    elseif Players[pid]:IsModerator() then
        moderator = true
    end
    if (cmd[1] == "teleport" or cmd[1] == "tp") and moderator then
        if cmd[2] ~= "all" then
            logicHandler.TeleportToPlayer(pid, cmd[2], pid)
        else
            for iteratorPid, player in pairs(Players) do
                if iteratorPid ~= pid then
                    if player:IsLoggedIn() then
                        logicHandler.TeleportToPlayer(pid, iteratorPid, pid)
                    end
                end
            end
        end
    elseif (cmd[1] == "teleportto" or cmd[1] == "tpto") and moderator then
        logicHandler.TeleportToPlayer(pid, pid, cmd[2])
    elseif (cmd[1] == "setauthority" or cmd[1] == "setauth") and moderator and #cmd > 2 then
        if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
            local cellDescription = tableHelper.concatenateFromIndex(cmd, 3)
            cellDescription = string.gsub(cellDescription, '"', '')
            if logicHandler.IsCellLoaded(cellDescription) == true then
                local targetPid = tonumber(cmd[2])
                logicHandler.SetCellAuthority(targetPid, cellDescription)
            else
                tes3mp.SendMessage(pid, "Ячейка \"" .. cellDescription .. "\" не загружена!\n", false)
            end
        end
    elseif cmd[1] == "kick" and moderator then
        if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
            local targetPid = tonumber(cmd[2])
            local message
            if Players[targetPid]:IsAdmin() then
            elseif Players[targetPid]:IsModerator() and not admin then
            else
                Players[targetPid]:Kick()
            end
        end
    elseif cmd[1] == "addadmin" and serverOwner then
        if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
            local targetPid = tonumber(cmd[2])
            local targetName = Players[targetPid].name
            local message

            if Players[targetPid]:IsAdmin() then
                message = targetName .. " уже администратор.\n"
                tes3mp.SendMessage(pid, message, false)
            else
                message = targetName .. " был повышен до администратора!\n"
                tes3mp.SendMessage(pid, message, true)
                Players[targetPid].data.settings.staffRank = 2
                Players[targetPid]:QuicksaveToDrive()
            end
        end
    elseif cmd[1] == "removeadmin" and serverOwner then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local targetName = Players[targetPid].name
        local message

        if Players[targetPid]:IsServerOwner() then
            message = "Невозможно понизить " .. targetName .. ", потому что он является владельцем сервера.\n"
            tes3mp.SendMessage(pid, message, false)
        elseif Players[targetPid]:IsAdmin() then
            message = targetName .. " понижен в должности с администратора до модератора!\n"
            tes3mp.SendMessage(pid, message, true)
            Players[targetPid].data.settings.staffRank = 1
            Players[targetPid]:QuicksaveToDrive()
        else
            message = targetName .. " не является администратором.\n"
            tes3mp.SendMessage(pid, message, false)
        end
    end
elseif cmd[1] == "addmoderator" and admin then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local targetName = Players[targetPid].name
        local message
        if Players[targetPid]:IsAdmin() then
            message = targetName .. " уже администратор.\n"
            tes3mp.SendMessage(pid, message, false)
        elseif Players[targetPid]:IsModerator() then
            message = targetName .. " уже модератор.\n"
            tes3mp.SendMessage(pid, message, false)
        else
            message = targetName .. " был повышен до модератора!\n"
            tes3mp.SendMessage(pid, message, true)
            Players[targetPid].data.settings.staffRank = 1
            Players[targetPid]:QuicksaveToDrive()
        end
    end
elseif cmd[1] == "removemoderator" and admin then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local targetName = Players[targetPid].name
        local message
        if Players[targetPid]:IsAdmin() then
            message = "Невозможно понизить " .. targetName .. ", потому что он администратор.\n"
            tes3mp.SendMessage(pid, message, false)
        elseif Players[targetPid]:IsModerator() then
            Players[targetPid].data.settings.staffRank = 0
            Players[targetPid]:QuicksaveToDrive()
        else
            message = targetName .. " не является модератором.\n"
            tes3mp.SendMessage(pid, message, false)
        end
    end
elseif cmd[1] == "setrace" and admin then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local newRace = tableHelper.concatenateFromIndex(cmd, 3)

        Players[targetPid].data.character.race = newRace
        tes3mp.SetRace(targetPid, newRace)
        tes3mp.SetResetStats(targetPid, false)
        tes3mp.SendBaseInfo(targetPid)
    end
elseif cmd[1] == "sethead" and admin then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local newHead = tableHelper.concatenateFromIndex(cmd, 3)

        Players[targetPid].data.character.head = newHead
        tes3mp.SetHead(targetPid, newHead)
        tes3mp.SetResetStats(targetPid, false)
        tes3mp.SendBaseInfo(targetPid)
    end
elseif cmd[1] == "sethair" and admin then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local newHair = tableHelper.concatenateFromIndex(cmd, 3)

        Players[targetPid].data.character.hair = newHair
        tes3mp.SetHair(targetPid, newHair)
        tes3mp.SetResetStats(targetPid, false)
        tes3mp.SendBaseInfo(targetPid)
    end
elseif cmd[1] == "setmomentum" and moderator then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local xValue = tonumber(cmd[3])
        local yValue = tonumber(cmd[4])
        local zValue = tonumber(cmd[5])
        if type(xValue) == "number" and type(yValue) == "number" and
           type(zValue) == "number" then
            tes3mp.SetMomentum(targetPid, xValue, yValue, zValue)
            tes3mp.SendMomentum(targetPid)
        else
            tes3mp.SendMessage(pid, "Неверные аргументы. Используйте /setmomentum <pid> <x> <y> <z>.\n", false)
        end
    end
elseif cmd[1] == "setext" and admin then
    local x,y=tonumber(cmd[2]),tonumber(cmd[3])
    if not x or not y or x%1~=0 or y%1~=0 or x < -2147483648 or x > 2147483647 or y < -2147483648 or y > 2147483647 then
        tes3mp.SendMessage(pid,"/setext X Y: укажите целые координаты ячейки.\n",false)
        return
    end
    tes3mp.SetExteriorCell(pid,x,y)
    tes3mp.SendCell(pid)
elseif cmd[1] == "getpos" and moderator then
    logicHandler.PrintPlayerPosition(pid, cmd[2])
elseif cmd[1] == "setscale" and admin then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local targetName = ""
        local scale = cmd[3]
        if type(tonumber(scale)) == "number" then
            scale = tonumber(scale)
        else
             tes3mp.SendMessage(pid, "Неверный аргумент. Используйте /setscale <pid> <значение>.\n", false)
             return false
        end
        Players[targetPid]:SetScale(scale)
        Players[targetPid]:LoadShapeshift()
        tes3mp.SendMessage(pid, "Размер для " .. Players[targetPid].name .. " сейчас " .. scale .. ".\n", false)
        if targetPid ~= pid then
            tes3mp.SendMessage(targetPid, "Ваш размер " .. scale .. "\n", false)
        end
    end
elseif cmd[1] == "setwerewolf" and admin then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local targetName = ""
        local state = ""
        if cmd[3] == "on" then
            Players[targetPid]:SetWerewolfState(true)
            state = " включено.\n"
        elseif cmd[3] == "off" then
            Players[targetPid]:SetWerewolfState(false)
            state = " выключено.\n"
        else
             tes3mp.SendMessage(pid, "Неверный аргумент. Используйте /setwerewolf <pid> on/off.\n", false)
             return false
        end
        Players[targetPid]:LoadShapeshift()
        tes3mp.SendMessage(pid, "Состояние оборотня для " .. Players[targetPid].name .. state, false)
        if targetPid ~= pid then
            tes3mp.SendMessage(targetPid, "Состояние оборотня" .. state, false)
        end
    end
elseif cmd[1] == "disguise" and admin then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local creatureRefId = tableHelper.concatenateFromIndex(cmd, 3)
        Players[targetPid].data.shapeshift.creatureRefId = creatureRefId
        tes3mp.SetCreatureRefId(targetPid, creatureRefId)
        tes3mp.SendShapeshift(targetPid)
        if creatureRefId == "" then
            creatureRefId = "ничто"
        end
        tes3mp.SendMessage(pid, Players[targetPid].accountName .. " теперь скрыт как " .. creatureRefId .. ".\n", false)
        if targetPid ~= pid then
            tes3mp.SendMessage(targetPid, "Теперь вы скрыты как " .. creatureRefId .. ".\n", false)
        end
    end
elseif cmd[1] == "usecreaturename" and admin then
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local nameState
        if cmd[3] == "on" then
            nameState = true
        elseif cmd[3] == "off" then
            nameState = false
        else
             tes3mp.SendMessage(pid, "Неверный аргумент. Используйте /usecreaturename <pid> on/off.\n", false)
             return false
        end
        Players[targetPid].data.shapeshift.displayCreatureName = nameState
        tes3mp.SetCreatureNameDisplayState(targetPid, nameState)
        tes3mp.SendShapeshift(targetPid)
    end
elseif cmd[1] == "sethour" and moderator then
    local inputValue = tonumber(cmd[2])
    if type(inputValue) == "number" then
        if inputValue == 24 then
            inputValue = 0
        end
        if inputValue >= 0 and inputValue < 24 then
            WorldInstance.data.time.hour = inputValue
            WorldInstance:QuicksaveToDrive()
            WorldInstance:LoadTime(pid, true)
            hourCounter = inputValue
        else
            tes3mp.SendMessage(pid, "В сутках нет столько часов.\n", false)
        end
    end
elseif cmd[1] == "setday" and moderator then
    local inputValue = tonumber(cmd[2])
    if type(inputValue) == "number" then
        local daysInMonth = WorldInstance.monthLengths[WorldInstance.data.time.month]
        if inputValue <= daysInMonth then
            WorldInstance.data.time.day = inputValue
            WorldInstance:QuicksaveToDrive()
            WorldInstance:LoadTime(pid, true)
        else
            tes3mp.SendMessage(pid, "В текущем месяце всего " .. daysInMonth .. " дней.\n", false)
        end
    end
elseif cmd[1] == "setmonth" and moderator then
    local inputValue = tonumber(cmd[2])
    if type(inputValue) == "number" then
        WorldInstance.data.time.month = inputValue
        WorldInstance:QuicksaveToDrive()
        WorldInstance:LoadTime(pid, true)
    end
elseif cmd[1] == "settimescale" and moderator then
    local inputPeriod = string.lower(tostring(cmd[2]))
    local inputValue = tonumber(cmd[3])
    if tableHelper.containsValue({"day", "night", "both"}, inputPeriod) and type(inputValue) == "number" then
        if inputPeriod == "day" or inputPeriod == "both" then
            WorldInstance.data.time.dayTimeScale = inputValue
        end
        if inputPeriod == "night" or inputPeriod == "both" then
            WorldInstance.data.time.nightTimeScale = inputValue
        end
        WorldInstance:QuicksaveToDrive()
        WorldInstance:UpdateFrametimeMultiplier()
        WorldInstance:LoadTime(pid, true)
    else
        tes3mp.SendMessage(pid, "Неверный ввод! Пожалуйста, используйте /settimescale day/night/both <значение>.\n", false)
    end
elseif cmd[1] == "load" and admin then
    local scriptName = cmd[2]
    if scriptName == nil then
        Players[pid]:Message("Используйте /load <scriptName>\n")
    else
        local wasLoaded = false
        if package.loaded[scriptName] then
            Players[pid]:Message(scriptName .. " уже был загружен, поэтому он перезагружается.\n")
            wasLoaded = true
        end
        local result
        if wasLoaded then
                local scriptPath = package.searchpath(scriptName, package.path)
                result = dofile(scriptPath)
                for key, value in pairs(package.loaded[scriptName]) do
                    if result[key] == nil then
                        package.loaded[scriptName][key] = nil
                    end
                end
                for key, value in pairs(result) do
                    package.loaded[scriptName][key] = value
                end
            else
                result = prequire(scriptName)
            end
            if result then
                Players[pid]:Message(scriptName .. " успешно загружен.\n")
            else
                Players[pid]:Message(scriptName .. " не найден.\n")
            end
        end
    elseif cmd[1] == "storeconsole" and cmd[2] ~= nil and cmd[3] ~= nil and admin then
        if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
            local targetPid = tonumber(cmd[2])
            Players[targetPid].storedConsoleCommand = tableHelper.concatenateFromIndex(cmd, 3)
            tes3mp.SendMessage(pid, "Эта консольная команда теперь сохранена для игрока " .. targetPid .. ".\n", false)
        end
    elseif cmd[1] == "runconsole" and cmd[2] ~= nil and admin then
        if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
            local targetPid = tonumber(cmd[2])
            if Players[targetPid].storedConsoleCommand == nil then
                tes3mp.SendMessage(pid, "Для игрока " .. targetPid ..
                    " нет сохраненной консольной команды. Пожалуйста, сначала выполните /storeconsole.\n", false)
            else
                local consoleCommand = Players[targetPid].storedConsoleCommand
                logicHandler.RunConsoleCommandOnPlayer(targetPid, consoleCommand)
                local count = tonumber(cmd[3])
                if count ~= nil and count > 1 then
                    count = count - 1
                    local interval = 1
                    if tonumber(cmd[4]) ~= nil and tonumber(cmd[4]) > 1 then
                        interval = tonumber(cmd[4])
                    end
                    local loopIndex = tableHelper.getUnusedNumericalIndex(ObjectLoops)
                    local timerId = tes3mp.CreateTimerEx("OnObjectLoopTimeExpiration", interval, "i", loopIndex)
                    ObjectLoops[loopIndex] = {packetType = "console", timerId = timerId, interval = interval, count = count, targetPid = targetPid, targetName = Players[targetPid].accountName, consoleCommand = consoleCommand}
                    tes3mp.StartTimer(timerId)
                end
            end
        end
    elseif (cmd[1] == "placeat" or cmd[1] == "spawnat") and cmd[2] ~= nil and cmd[3] ~= nil and admin then
        if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
            local targetPid = tonumber(cmd[2])
            local refId = tableHelper.concatenateFromIndex(cmd, 3)
            local packetType
            if cmd[1] == "placeat" then
                packetType = "place"
            elseif cmd[1] == "spawnat" then
                packetType = "spawn"
            end
            logicHandler.CreateObjectAtPlayer(targetPid, dataTableBuilder.BuildObjectData(refId), packetType)
        end
    elseif (cmd[1] == "anim" or cmd[1] == "a") and cmd[2] ~= nil then
        local isValid = animHelper.PlayAnimation(pid, cmd[2])
        if not isValid then
            local validList = animHelper.GetValidList(pid)
            tes3mp.SendMessage(pid, "Это недопустимая анимация. Попробуйте одну из следующих:\n" .. validList .. "\n", false)
        end
    elseif cmd[1] == "speech" or cmd[1] == "s" then
        local isValid = false
        if cmd[2] ~= nil and cmd[3] ~= nil and type(tonumber(cmd[3])) == "number" then
            isValid = speechHelper.PlaySpeech(pid, cmd[2], tonumber(cmd[3]))
        end
        if not isValid then
            local validList = speechHelper.GetPrintableValidListForPid(pid)
            tes3mp.SendMessage(pid, "Это недопустимое выступление. Попробуйте одно из следующих:\n" .. validList .. "\n", false)
        end
    elseif cmd[1] == "confiscate" and moderator then
        if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
            local targetPid = tonumber(cmd[2])
            if targetPid == pid then
                tes3mp.SendMessage(pid, "Вы не можете конфисковать у себя!\n", false)
            elseif Players[targetPid].data.customVariables.isConfiscationTarget then
                tes3mp.SendMessage(pid, "Кто-то уже конфискует у этого игрока.\n", false)
            else
                Players[pid].confiscationTargetName = Players[targetPid].accountName
                Players[targetPid]:SetConfiscationState(true)
                tableHelper.cleanNils(Players[targetPid].data.inventory)
                guiHelper.ShowInventoryList(config.customMenuIds.confiscate, pid, targetPid)
            end
        end
    elseif cmd[1] == "setai" and cmd[2] ~= nil and cmd[3] ~= nil and admin then
        local actionInput = cmd[3]
        local actionNumericalId
        if type(tonumber(actionInput)) == "number" then
            actionNumericalId = tonumber(actionInput)
        else
            actionNumericalId = enumerations.ai[string.upper(actionInput)]
        end
        if actionNumericalId == nil then
            Players[pid]:Message(actionInput .. " - недопустимое действие ИИ. Допустимые варианты: " .. tableHelper.concatenateTableIndexes(enumerations.ai, ", ") .. "\n")
        else
            local uniqueIndex = cmd[2]
            local cell = logicHandler.GetCellContainingActor(uniqueIndex)
            if cell == nil then
                Players[pid]:Message("Не удалось найти актёра " .. uniqueIndex .. " в загруженных ячейках\n")
            else
                local actionName = tableHelper.getIndexByValue(enumerations.ai, actionNumericalId)
                local messageAction = enumerations.aiPrintableAction[actionName]
                local message = uniqueIndex .. " теперь " .. messageAction
                if actionNumericalId == enumerations.ai.CANCEL then
                    logicHandler.SetAIForActor(cell, uniqueIndex, actionNumericalId)
                    Players[pid]:Message(message .. "\n")
                elseif actionNumericalId == enumerations.ai.TRAVEL then
                    local posX, posY, posZ = tonumber(cmd[4]), tonumber(cmd[5]), tonumber(cmd[6])
                    if type(posX) == "number" and type(posY) == "number" and type(posZ) == "number" then
                        logicHandler.SetAIForActor(cell, uniqueIndex, actionNumericalId, nil, nil, posX, posY, posZ)
                        Players[pid]:Message(message .. " " .. posX .. " " .. posY .. " " .. posZ .. "\n")
                    else
                        Players[pid]:Message("Недопустимые координаты перемещения! " .. "Используйте /setai <uniqueIndex> travel <x> <y> <z>\n")
                    end
                elseif actionNumericalId == enumerations.ai.WANDER then
                    local distance, duration = tonumber(cmd[4]), tonumber(cmd[5])
                    if type(distance) == "number" and type(duration) == "number" then
                        local shouldRepeat = false
                        if cmd[6] == "true" then
                            shouldRepeat = true
                        end
                        logicHandler.SetAIForActor(cell, uniqueIndex, actionNumericalId, nil, nil, nil, nil, nil, distance, duration, shouldRepeat)
                        Players[pid]:Message(message .. " с расстоянием " .. distance .. " на протяжении " .. duration .. "\n")
                    else
                        Players[pid]:Message("Недопустимые параметры брожения! " .. "Используйте /setai <uniqueIndex> wander <distance> <duration> true/false\n")
                    end
                elseif cmd[4] ~= nil then
                    local target = cmd[4]
                    local hasPlayerTarget = false
                    if type(tonumber(target)) == "number" and logicHandler.CheckPlayerValidity(pid, target) then
                        target = tonumber(target)
                        hasPlayerTarget = true
                    end
                    if hasPlayerTarget then
                        logicHandler.SetAIForActor(cell, uniqueIndex, actionNumericalId, target)
                        message = message .. " игрок " .. Players[target].name
                    else
                        logicHandler.SetAIForActor(cell, uniqueIndex, actionNumericalId, nil, target)
                        message = message .. " объект " .. target
                    end
                    Players[pid]:Message(message .. "\n")
                else
                    Players[pid]:Message("Недопустимое действие ИИ!\n")
                end
            end
        end
    elseif cmd[1] == "storerecord" and cmd[2] ~= nil and cmd[3] ~= nil and admin then
        commandHandler.StoreRecord(pid, cmd)
    elseif cmd[1] == "createrecord" and cmd[2] ~= nil and admin then
        commandHandler.CreateRecord(pid, cmd)
    elseif cmd[1] == "help" then
        Players[pid].currentCustomMenu = "help player"
        menuHelper.DisplayMenu(pid, Players[pid].currentCustomMenu)
    elseif cmd[1] == "craft" then
        Players[pid].currentCustomMenu = "default crafting origin"
        menuHelper.DisplayMenu(pid, Players[pid].currentCustomMenu)
    elseif (cmd[1] == "advancedexample" or cmd[1] == "advex") and moderator then
        Players[pid].currentCustomMenu = "advanced example origin"
        menuHelper.DisplayMenu(pid, Players[pid].currentCustomMenu)
    else
        local message = "Неверная команда. Введите /help для получения дополнительной информации.\n"
        tes3mp.SendMessage(pid, color.Error .. message .. color.Default, false)
    end
end
function commandHandler.StoreRecord(pid, cmd)
    if Players[pid].data.customVariables == nil then
        Players[pid].data.customVariables = {}
    end
    if Players[pid].data.customVariables.storedRecords == nil then
        Players[pid].data.customVariables.storedRecords = {}
    end
    local inputType = string.lower(cmd[2])
    if config.validRecordSettings[inputType] == nil then
        Players[pid]:Message("Тип записи " .. inputType .. " недопустим. Пожалуйста, используйте один из следующих " .. "допустимых типов: " .. tableHelper.concatenateTableIndexes(config.validRecordSettings, ", ") .. "\n")
        return
    else
        if Players[pid].data.customVariables.storedRecords[inputType] == nil then
            Players[pid].data.customVariables.storedRecords[inputType] = {}
        end
    end
    local storedTable = Players[pid].data.customVariables.storedRecords[inputType]
    local inputSetting = cmd[3]
    if inputSetting == "clear" then
        Players[pid].data.customVariables.storedRecords[inputType] = {}
        Players[pid]:Message("Очистка сохраненных данных типа " .. inputType .. "\n")
    elseif inputSetting == "print" then
        local text = "для записи типа " .. inputType
        if tableHelper.isEmpty(storedTable) then
            text = "У вас нет сохраненных значений " .. text .. "."
        else
            text = "У вас есть следующие сохраненные значения " .. text .. ":\n\n"
            for index, value in pairs(storedTable) do
                text = text .. index .. ": "
                if type(value) == "table" then
                    text = text .. tableHelper.getSimplePrintableTable(value)
                else
                    text = text .. value
                end
                text = text .. "\n"
            end
        end
        tes3mp.CustomMessageBox(pid, config.customMenuIds.recordPrint, text, "Ok")
    elseif inputSetting ~= nil then
        if inputSetting == "add" then
            local inputAdditionType = cmd[4]
            local inputConcatenation
            local inputValues
            if inputAdditionType == nil or cmd[5] == nil then
                Players[pid]:Message("Пожалуйста, укажите минимальное количество аргументов.\n")
                return
            else
                inputConcatenation = tableHelper.concatenateFromIndex(cmd, 5)
                inputValues = tableHelper.getTableFromCommaSplit(inputConcatenation)
            end
            if inputAdditionType == "effect" and (inputType == "spell" or inputType == "potion"
                or inputType == "enchantment" or inputType == "ingredient") then
                if inputType == "ingredient" and type(storedTable.effects) == "table"
                    and tableHelper.getCount(storedTable.effects) == 4 then
                    Players[pid]:Message("Вы уже достигли максимального количества в 4 эффекта на записи ингредиента.\n")
                else
                    if storedTable.effects == nil then
                        storedTable.effects = {}
                    end
                    local inputEffectId = inputValues[1]
                    if type(tonumber(inputEffectId)) == "number" then
                        local effect = { id = tonumber(inputEffectId), rangeType = tonumber(inputValues[2]),
                            duration = tonumber(inputValues[3]), area = tonumber(inputValues[4]),
                            magnitudeMin = tonumber(inputValues[5]), magnitudeMax = tonumber(inputValues[6]),
                            attribute = tonumber(inputValues[7]), skill = tonumber(inputValues[8]) }
                        table.insert(storedTable.effects, effect)
                        Players[pid]:Message("Добавлен эффект " .. inputConcatenation .. "\n")
                    else
                        Players[pid]:Message("Пожалуйста, используйте числовое значение для ID эффекта.\n")
                    end
                end
            elseif inputAdditionType == "part" and (inputType == "armor" or inputType == "clothing") then
                if storedTable.parts == nil then
                    storedTable.parts = {}
                end
                local inputPartType = inputValues[1]
                if type(tonumber(inputPartType)) == "number" then
                    local part = { partType = tonumber(inputPartType), malePart = inputValues[2],
                        femalePart = inputValues[3] }
                    table.insert(storedTable.parts, part)
                    Players[pid]:Message("Добавлено часть " .. inputConcatenation .. "\n")
                else
                    Players[pid]:Message("Пожалуйста, используйте числовое значение для типа части.\n")
                end
            elseif inputAdditionType == "item" and tableHelper.containsValue({"creature", "npc", "container"}, inputType) then
                if storedTable.items == nil then
                    storedTable.items = {}
                end
                local inputItemId = inputValues[1]
                local inputItemCount = tonumber(inputValues[2])
                if type(inputItemCount) ~= "number" then
                    inputItemCount = 1
                end
                local item = { id = inputItemId, count = inputItemCount }
                table.insert(storedTable.items, item)
                Players[pid]:Message("Добавлен предмет " .. inputItemId .. " в количестве " .. inputItemCount .. "\n")
            else
                Players[pid]:Message(tostring(inputAdditionType) .. " не является допустимым типом для добавления в записи " .. inputType .. ".\n")
            end
        elseif tableHelper.containsValue(config.validRecordSettings[inputType], inputSetting) then
            local inputValue = tableHelper.concatenateFromIndex(cmd, 4)
            if inputSetting == "gender" and type(tonumber(inputValue)) ~= "number" then
                local gender
                if inputValue == "male" then
                    gender = 1
                elseif inputValue == "female" then
                    gender = 0
                end
                if type(gender) == "number" then
                    storedTable.gender = gender
                else
                    Players[pid]:Message("Пожалуйста, используйте 0/1 или female/male в качестве ввода пола.\n")
                    return
                end
            elseif tableHelper.containsValue(config.numericalRecordSettings, inputSetting) then
                inputValue = tonumber(inputValue)
                if type(inputValue) == "number" then
                    storedTable[inputSetting] = inputValue
                else
                    Players[pid]:Message("Пожалуйста, используйте допустимое числовое значение в качестве ввода для " ..
                        inputSetting .. "\n")
                    return
                end
            elseif tableHelper.containsValue(config.minMaxRecordSettings, inputSetting) then
                local minValue = tonumber(cmd[4])
                local maxValue = tonumber(cmd[5])
                if type(minValue) == "number" and type(maxValue) == "number"  then
                    storedTable[inputSetting] = { min = minValue, max = maxValue }
                else
                    Players[pid]:Message("Пожалуйста, используйте два допустимых числовых значения в качестве ввода для " .. inputSetting .. "\n")
                    return
                end
            elseif tableHelper.containsValue(config.rgbRecordSettings, inputSetting) then
                local redValue = tonumber(cmd[4])
                local greenValue = tonumber(cmd[5])
                local blueValue = tonumber(cmd[6])
                if type(redValue) == "number" and type(greenValue) == "number" and type(blueValue) == "number" and
                    redValue > -1 and redValue < 256 and greenValue > -1 and greenValue < 256 and
                    blueValue > -1 and blueValue < 256 then
                    storedTable[inputSetting] = { red = redValue, green = greenValue, blue = blueValue }
                else
                    Players[pid]:Message("Пожалуйста, используйте три допустимых числовых значения от 0 до 255 в качестве ввода для " .. inputSetting .. "\n")
                    return
                end
            elseif tableHelper.containsValue(config.booleanRecordSettings, inputSetting) then
                if inputValue == "true" or inputValue == "on" or tonumber(inputValue) == 1 then
                    storedTable[inputSetting] = true
                elseif inputValue == "false" or inputValue == "off" or tonumber(inputValue) == 0 then
                    storedTable[inputSetting] = false
                else
                    Players[pid]:Message("Пожалуйста, используйте допустимое булево значение в качестве ввода для " .. inputSetting .. "\n")
                    return
                end
            else
                storedTable[inputSetting] = inputValue
            end
            if config.mutuallyExclusiveRecordSettings[inputType] ~= nil and
                tableHelper.containsValue(config.mutuallyExclusiveRecordSettings[inputType], inputSetting) then
                for _, excludedSetting in pairs(config.mutuallyExclusiveRecordSettings[inputType]) do
                    if excludedSetting ~= inputSetting then
                        storedTable[excludedSetting] = nil
                    end
                end
            end
            local message = "Сохраняем " .. inputType .. " " .. inputSetting .. " со значением " .. inputValue .. "\n"
            Players[pid]:Message(message)
        else
            local validSettingsArray = config.validRecordSettings[inputType]
            Players[pid]:Message(inputSetting .. " не является допустимой настройкой для записей типа " .. inputType .. ". " ..
                "Попробуйте одну из следующих:\n" .. tableHelper.concatenateArrayValues(validSettingsArray, 1, ", ") .. "\n")
        end
    end
end
function commandHandler.CreateRecord(pid, cmd)
    if Players[pid].data.customVariables == nil then
        Players[pid].data.customVariables = {}
    end
    if Players[pid].data.customVariables.storedRecords == nil then
        Players[pid].data.customVariables.storedRecords = {}
    end
    if tableHelper.getCount(cmd) > 2 then
        Players[pid]:Message("Эта команда не принимает более 1 аргумента. Вы имели в виду использовать " .. "/storerecord?\n")
        return
    end
    local inputType = string.lower(cmd[2])
    if config.validRecordSettings[inputType] == nil then
        Players[pid]:Message("Тип записи " .. inputType .. " недопустим. Пожалуйста, используйте один из следующих " .. "допустимых типов: " .. tableHelper.concatenateTableIndexes(config.validRecordSettings, ", ") .. "\n")
        return
    else
        if Players[pid].data.customVariables.storedRecords[inputType] == nil then
            Players[pid].data.customVariables.storedRecords[inputType] = {}
        end
    end
    local storedTable = Players[pid].data.customVariables.storedRecords[inputType]
    if storedTable.baseId == nil then
        if inputType == "creature" then
            Players[pid]:Message("На данный момент вы не можете создавать существ с нуля из-за того, сколько " .. "различных настроек нужно реализовать для них. Пожалуйста, используйте baseId для вашего существа " .. "вместо этого.\n")
            return
        end
        local missingSettings = {}
        for _, requiredSetting in pairs(config.requiredRecordSettings[inputType]) do
            if storedTable[requiredSetting] == nil then
                table.insert(missingSettings, requiredSetting)
            end
        end
        if not tableHelper.isEmpty(missingSettings) then
            Players[pid]:Message("Вы не можете создать запись типа " .. inputType .. ", потому что отсутствуют следующие обязательные настройки: " ..
                tableHelper.concatenateArrayValues(missingSettings, 1, ", ") .. "\n")
            return
        end
    end
    if inputType == "enchantment" and (storedTable.effects == nil or tableHelper.isEmpty(storedTable.effects)) then
        Players[pid]:Message("Записи типа " .. inputType .. " требуют как минимум 1 эффекта.\n")
        return
    end
    local id = storedTable.id
    local isGenerated = id == nil or logicHandler.IsGeneratedRecord(id)
    local enchantmentStore
    local hasGeneratedEnchantment = tableHelper.containsValue(config.enchantableRecordTypes, inputType) and
        storedTable.enchantmentId ~= nil and logicHandler.IsGeneratedRecord(storedTable.enchantmentId)
    if hasGeneratedEnchantment then
        if isGenerated then
            enchantmentStore = RecordStores["enchantment"]
            if enchantmentStore.data.generatedRecords[storedTable.enchantmentId] == nil then
                Players[pid]:Message("Созданная запись волшебства (" .. storedTable.enchantmentId .. "), которую вы пытаетесь использовать для этой записи типа " .. inputType .. ", не существует.\n")
                return
            end
        else
            Players[pid]:Message("Вы не можете использовать созданное волшебство (" .. storedTable.enchantmentId .. ") с постоянной записью (" .. id .. ").\n")
            return
        end
    end
    local recordStore = RecordStores[inputType]
    if id == nil then
        id = recordStore:GenerateRecordId()
        isGenerated = true
    end
    local savedTable = tableHelper.deepCopy(storedTable)
    savedTable.id = nil
    if inputType == "npc" and savedTable.baseId == nil and savedTable.autoCalc == nil then
        savedTable.autoCalc = 1
        Players[pid]:Message("autoCalc по умолчанию равен 1 для этой записи.\n")
    end
    if inputType == "book" and savedTable.skillId == nil then
        savedTable.skillId = -1
        Players[pid]:Message("skillId по умолчанию равен -1 для этой записи.\n")
    end
    local message = "Ваша запись теперь сохранена как "
    if isGenerated then
        message = message .. "сгенерированная запись, которая будет удалена, когда перестанет быть нужной.\n"
        recordStore.data.generatedRecords[id] = savedTable
        for _, player in pairs(Players) do
            if not tableHelper.containsValue(Players[pid].generatedRecordsReceived, id) then
                table.insert(player.generatedRecordsReceived, id)
            end
        end
        if hasGeneratedEnchantment then
            enchantmentStore:AddLinkToRecord(savedTable.enchantmentId, id, inputType)
            enchantmentStore:QuicksaveToDrive()
        end
    else
        message = message .. "постоянная запись, которую вам придется удалить вручную, когда она перестанет быть нужной.\n"
        recordStore.data.permanentRecords[id] = savedTable
    end
    recordStore:QuicksaveToDrive()
    tes3mp.ClearRecords()
    tes3mp.SetRecordType(enumerations.recordType[string.upper(inputType)])
    if inputType == "activator" then packetBuilder.AddActivatorRecord(id, savedTable)
    elseif inputType == "apparatus" then packetBuilder.AddApparatusRecord(id, savedTable)
    elseif inputType == "armor" then packetBuilder.AddArmorRecord(id, savedTable)
    elseif inputType == "book" then packetBuilder.AddBookRecord(id, savedTable)
    elseif inputType == "bodypart" then packetBuilder.AddBodyPartRecord(id, savedTable)
    elseif inputType == "cell" then packetBuilder.AddCellRecord(id, savedTable)
    elseif inputType == "clothing" then packetBuilder.AddClothingRecord(id, savedTable)
    elseif inputType == "container" then packetBuilder.AddContainerRecord(id, savedTable)
    elseif inputType == "creature" then packetBuilder.AddCreatureRecord(id, savedTable)
    elseif inputType == "door" then packetBuilder.AddDoorRecord(id, savedTable)
    elseif inputType == "enchantment" then packetBuilder.AddEnchantmentRecord(id, savedTable)
    elseif inputType == "gamesetting" then packetBuilder.AddGameSettingRecord(id, savedTable)
    elseif inputType == "ingredient" then packetBuilder.AddIngredientRecord(id, savedTable)
    elseif inputType == "light" then packetBuilder.AddLightRecord(id, savedTable)
    elseif inputType == "lockpick" then packetBuilder.AddLockpickRecord(id, savedTable)
    elseif inputType == "miscellaneous" then packetBuilder.AddMiscellaneousRecord(id, savedTable)
    elseif inputType == "npc" then packetBuilder.AddNpcRecord(id, savedTable)
    elseif inputType == "potion" then packetBuilder.AddPotionRecord(id, savedTable)
    elseif inputType == "probe" then packetBuilder.AddProbeRecord(id, savedTable)
    elseif inputType == "repair" then packetBuilder.AddRepairRecord(id, savedTable)
    elseif inputType == "script" then packetBuilder.AddScriptRecord(id, savedTable)
    elseif inputType == "spell" then packetBuilder.AddSpellRecord(id, savedTable)
    elseif inputType == "static" then packetBuilder.AddStaticRecord(id, savedTable)
    elseif inputType == "weapon" then packetBuilder.AddWeaponRecord(id, savedTable) end
    tes3mp.SendRecordDynamic(pid, true, false)
    if not tableHelper.containsValue(config.unplaceableRecordTypes, inputType) then
        if inputType ~= "enchantment" then
            if inputType == "creature" or inputType == "npc" then
                message = message .. "Вы можете создать экземпляр с помощью команды /spawnat "
            else
                message = message .. "Вы можете разместить экземпляр с помощью команды /placeat "
            end
            message = message .. "<pid> " .. id .. "\n"
        else
            message = message .. "Чтобы использовать это, создайте запись брони, книги, одежды или оружия с " ..
                "enchantmentId равным " .. id .. "\n"
        end
    end
    Players[pid]:Message(message)
end
return commandHandler
