-- RC92: this module emits no runtime diagnostics.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
local FRIEND_INVITE_GUI = 63210 -- ID диалога приглашения в друзья 
local BTW_CHAT_PM_GUI_ID = 63220
local btwPrivateTargets = {}
local declinedFriendInvites = {}-- Отклонённые приглашения на текущую сессию: declined[fromName][toName] = true
-- Хранится в памяти сервера, обнуляется при рестарте.
local pendingFriendInvites = {} -- Ожидающие приглашения: pendingFriendInvites[toPid] = fromPid
local getRanks = function(pid)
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
    return moderator, admin, serverOwner
end
local invalidCommand = function(pid)
    local message = color.Red .. "[Сервер]: " .. color.Warning .. "Неверная команда! Введите " .. color.GreenYellow.. "/help" .. color.Warning .. " для получения дополнительной информации.\n"
    tes3mp.SendMessage(pid, message, false)
end
defaultCommands = {}
defaultCommands.globalChat = function(pid, cmd) -- Команда для смены чата на глобальный
    Players[pid].chatType = "global"
	Players[pid].globalChatEnabled = true
	Players[pid].localChatEnabled = true
    tes3mp.SendMessage(pid, color.Green .. "Вы переключились на мировой чат.\n", false)
end
customCommandHooks.registerCommand("g", defaultCommands.globalChat)
defaultCommands.localChat = function(pid, cmd) -- Команда для смены чата на локальный
    Players[pid].chatType = "local"
	Players[pid].localChatEnabled = true
    tes3mp.SendMessage(pid, color.Green .. "Вы переключились на локальный чат.\n", false)
end
customCommandHooks.registerCommand("l", defaultCommands.localChat)
defaultCommands.roleChat = function(pid, cmd) -- Команда для смены чата на РП
    Players[pid].chatType = "roleplay"
    tes3mp.SendMessage(pid, color.Green .. "Вы переключились на РП-чат, используйте \"_\" в сообщениях.\n", false)
	Players[pid].globalChatEnabled = false
	Players[pid].localChatEnabled = false
	tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Глобальный и локальный чаты выключены.\n", false)
end
customCommandHooks.registerCommand("rp", defaultCommands.roleChat)
defaultCommands.privateChat = function(pid, cmd) -- Команда для отправки личных сообщений (используется команда /m [pid])
    if cmd[2] ~= nil and logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        if targetPid ~= pid then
            Players[pid].chatType = "msg"
            Players[pid].msgTarget = targetPid
            tes3mp.SendMessage(pid, color.Green .. "Вы переключились на личный чат с игроком " .. logicHandler.GetChatName(targetPid) .. ".\n", false)
        else
            tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Нельзя отправлять личные сообщения самому себе.\n", false)
        end
    else
        tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Укажите корректный pid игрока для личного чата.\n", false)
    end
end
customCommandHooks.registerCommand("m", defaultCommands.privateChat)
customEventHooks.registerHandler("OnPlayerAuthentified", function(eventStatus, pid)
    Players[pid].chatType = "global"
    Players[pid].globalChatEnabled = true
	Players[pid].localChatEnabled = true
end)
-- /invite <pid> — отправляет приглашение в друзья (через GUI)
defaultCommands.inviteAlly = function(pid, cmd)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    if pid == tonumber(cmd[2]) then
        tes3mp.MessageBox(pid, -1, "Вы не можете пригласить самого себя.")
        return
    end
    if not logicHandler.CheckPlayerValidity(pid, cmd[2]) then return end
    local targetPid = tonumber(cmd[2])
    local senderName = Players[pid].accountName
    local targetName = Players[targetPid].accountName
    -- Уже друзья?
    if tableHelper.containsValue(Players[pid].data.alliedPlayers, targetName) then
        tes3mp.MessageBox(pid, -1, "Игрок " .. logicHandler.GetChatName(targetPid) .. " уже у вас в друзьях.")
        return
    end
    -- Отклонял ранее в этой сессии?
    declinedFriendInvites[senderName] = declinedFriendInvites[senderName] or {}
    if declinedFriendInvites[senderName][targetName] then
        tes3mp.MessageBox(pid, -1, "Игрок " .. logicHandler.GetChatName(targetPid) .. " отклонил ваше приглашение ранее. В этой сессии повторно пригласить нельзя.")
        return
    end
    -- Уже висит приглашение?
    if pendingFriendInvites[targetPid] == pid then
        tes3mp.MessageBox(pid, -1, "Приглашение уже отправлено, ожидайте ответа.")
        return
    end
    pendingFriendInvites[targetPid] = pid
    -- GUI-подтверждение получателю
    tes3mp.CustomMessageBox(targetPid, FRIEND_INVITE_GUI,
        senderName .. " хочет добавить вас в друзья.",
        "Да;Нет")
end
customCommandHooks.registerCommand("invite", defaultCommands.inviteAlly)
-- /join <pid> — принять приглашение в друзья (альтернатива кнопке "Да")
defaultCommands.joinTeam = function(pid, cmd)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    if not cmd[2] then
        tes3mp.MessageBox(pid, -1, "Укажите pid игрока, пригласившего вас: /join <pid>.")
        return
    end

    local fromPid = pendingFriendInvites[pid]
    if not fromPid then
        -- Приглашения с указанным pid нет
        tes3mp.MessageBox(pid, -1, "У вас нет активного приглашения в друзья.")
        return
    end

    -- Если указанный pid не совпадает с тем, кто приглашал — сообщаем
    if tonumber(cmd[2]) ~= fromPid then
        tes3mp.MessageBox(pid, -1, "Активное приглашение не от этого игрока.")
        return
    end

    if not Players[fromPid] or not Players[fromPid]:IsLoggedIn() then
        pendingFriendInvites[pid] = nil
        tes3mp.MessageBox(pid, -1, "Игрок, пригласивший вас, уже вышел.")
        return
    end

    pendingFriendInvites[pid] = nil

    local fromName = Players[fromPid].accountName
    local toName   = Players[pid].accountName

    -- Добавляем друг друга в alliedPlayers
    if not tableHelper.containsValue(Players[fromPid].data.alliedPlayers, toName) then
        table.insert(Players[fromPid].data.alliedPlayers, toName)
    end
    if not tableHelper.containsValue(Players[pid].data.alliedPlayers, fromName) then
        table.insert(Players[pid].data.alliedPlayers, fromName)
    end

    Players[fromPid]:Save()
    Players[fromPid]:LoadAllies()
    Players[pid]:Save()
    Players[pid]:LoadAllies()

    -- Уведомление обоим
    local infoMsg = color.Green ..
        "Теперь вы друзья! Общайтесь во вкладке \"Друзья\". " ..
        "Можно писать сообщение сразу всем друзьям.\n"

    tes3mp.SendMessage(fromPid, infoMsg, false)
    tes3mp.SendMessage(pid,     infoMsg, false)
end
customCommandHooks.registerCommand("join", defaultCommands.joinTeam)
defaultCommands.leaveTeam = function(pid, cmd)
    if pid == tonumber(cmd[2]) then
    elseif logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local senderMessage
        if tableHelper.containsValue(Players[pid].data.alliedPlayers, Players[targetPid].accountName) then
            senderMessage = "Игрок " .. logicHandler.GetChatName(targetPid) .. " больше не союзник.\n"
            local receiverMessage = "Игрок " .. logicHandler.GetChatName(pid) .. " больше не союзник.\n"
            tes3mp.SendMessage(targetPid, receiverMessage, false)
            tableHelper.removeValue(Players[pid].data.alliedPlayers, Players[targetPid].accountName)
            tableHelper.cleanNils(Players[pid].data.alliedPlayers)
            tableHelper.removeValue(Players[targetPid].data.alliedPlayers, Players[pid].accountName)
            tableHelper.cleanNils(Players[targetPid].data.alliedPlayers)
            Players[pid]:Save()
            Players[pid]:LoadAllies()
            Players[targetPid]:Save()
            Players[targetPid]:LoadAllies()
        else
            senderMessage = "Вы не являетесь союзниками " .. logicHandler.GetChatName(targetPid) .. ".\n"
        end
        tes3mp.SendMessage(pid, senderMessage, false)
    end
end
customCommandHooks.registerCommand("leave", defaultCommands.leaveTeam)
defaultCommands.ban = function(pid, cmd)
    local moderator, admin, serverOwner = getRanks(pid)
    if not moderator then
        invalidCommand(pid)
        return
    end
    if cmd[2] == "ip" and cmd[3] ~= nil then
        local ipAddress = cmd[3]
        if not tableHelper.containsValue(banList.ipAddresses, ipAddress) then
            table.insert(banList.ipAddresses, ipAddress)
            SaveBanList()
            tes3mp.SendMessage(pid, ipAddress .. " заблокирован.\n", false)
            tes3mp.BanAddress(ipAddress)
        else
            tes3mp.SendMessage(pid, ipAddress .. " уже заблокирован.\n", false)
        end
    elseif (cmd[2] == "name" or cmd[2] == "player") and cmd[3] ~= nil then
        local targetName = tableHelper.concatenateFromIndex(cmd, 3)
        logicHandler.BanPlayer(pid, targetName)
    elseif type(tonumber(cmd[2])) == "number" and logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        local targetPid = tonumber(cmd[2])
        local targetName = Players[targetPid].name
        logicHandler.BanPlayer(pid, targetName)
    else
        tes3mp.SendMessage(pid, "Неверный ввод для блокироваки.\n", false)
    end
end
customCommandHooks.registerCommand("ban", defaultCommands.ban)
defaultCommands.unban = function(pid, cmd)
    local moderator, admin, serverOwner = getRanks(pid)
    if moderator == false or cmd[3] == nil then
        invalidCommand(pid)
        return
    end
    if cmd[2] == "ip" then
        local ipAddress = cmd[3]
        if tableHelper.containsValue(banList.ipAddresses, ipAddress) == true then
            tableHelper.removeValue(banList.ipAddresses, ipAddress)
            SaveBanList()
            tes3mp.SendMessage(pid, ipAddress .. " заблокирован.\n", false)
            tes3mp.UnbanAddress(ipAddress)
        else
            tes3mp.SendMessage(pid, ipAddress .. " не удалось заблокировать.\n", false)
        end
    elseif cmd[2] == "name" or cmd[2] == "player" then
        local targetName = tableHelper.concatenateFromIndex(cmd, 3)
        logicHandler.UnbanPlayer(pid, targetName)
    else
        tes3mp.SendMessage(pid, "Неверный ввод для разблокировки.\n", false)
    end
end
customCommandHooks.registerCommand("unban", defaultCommands.unban)
defaultCommands.banlist = function(pid, cmd)
    local moderator, admin, serverOwner = getRanks(pid)
    if not moderator then
        invalidCommand(pid)
        return
    end
    local message
    if cmd[2] == "names" or cmd[2] == "name" or cmd[2] == "players" then
        if #banList.playerNames == 0 then
            message = "Заблокированные игроки не найдены.\n"
        else
            message = "Список заблокированных по имени персонажей:\n"
            for index, targetName in pairs(banList.playerNames) do
                message = message .. targetName
                if index < #banList.playerNames then
                    message = message .. ", "
                end
            end
            message = message .. "\n"
        end
    elseif cmd[2] ~= nil and (string.lower(cmd[2]) == "ips" or string.lower(cmd[2]) == "ip") then
        if #banList.ipAddresses == 0 then
            message = "Заблокированные IP адреса не найдены.\n"
        else
            message = "Список заблокированных по IP адресам игроков:\n"
            for index, ipAddress in pairs(banList.ipAddresses) do
                message = message .. ipAddress

                if index < #banList.ipAddresses then
                    message = message .. ", "
                end
            end
            message = message .. "\n"
        end
    end
    if message == nil then
        message = "Пожалуйста, укажите, хотите ли вы создать список блокировки для IP-адресов или для имен.\n"
    end
    tes3mp.SendMessage(pid, message, false)
end
customCommandHooks.registerCommand("banlist", defaultCommands.banlist)
defaultCommands.ipaddresses = function(pid, cmd)
    local moderator, admin, serverOwner = getRanks(pid)
    if moderator == false or cmd[2] == nil then
        invalidCommand(pid)
        return
    end
    local targetName = tableHelper.concatenateFromIndex(cmd, 2)
    local targetPlayer = logicHandler.GetPlayerByName(targetName)
    if targetPlayer == nil then
        tes3mp.SendMessage(pid, "Игрока " .. targetName .. " не существует.\n", false)
        elseif targetPlayer.data.ipAddresses ~= nil then
        local message = "Игрок " .. targetPlayer.accountName .. " использует следующие IP адреса:\n"
        for index, ipAddress in pairs(targetPlayer.data.ipAddresses) do
            message = message .. ipAddress
            if index < #targetPlayer.data.ipAddresses then
                message = message .. ", "
            end
        end
        message = message .. "\n"
        tes3mp.SendMessage(pid, message, false)
    end
end
customCommandHooks.registerCommand("ipaddresses", defaultCommands.ipaddresses)
customCommandHooks.registerCommand("ips", defaultCommands.ipaddresses)
defaultCommands.players = function(pid, cmd)
    guiHelper.ShowPlayerList(pid)
end
customCommandHooks.registerCommand("players", defaultCommands.players)
customCommandHooks.registerCommand("list", defaultCommands.players)
defaultCommands.cells = function(pid, cmd)
    local moderator, admin, serverOwner = getRanks(pid)
    if moderator == false then
        invalidCommand(pid)
        return
    end
    guiHelper.ShowCellList(pid)
end
customCommandHooks.registerCommand("cells", defaultCommands.cells)
defaultCommands.regions = function(pid, cmd)
    local moderator, admin, serverOwner = getRanks(pid)
    if moderator == false then
        invalidCommand(pid)
        return
    end
    guiHelper.ShowRegionList(pid)
end
customCommandHooks.registerCommand("regions", defaultCommands.regions)
defaultCommands.setPlayerModel = function(pid, cmd)
    local isModerator, isAdmin, isServerOwner = getRanks(pid)
    if isAdmin == false then
        tes3mp.SendMessage(pid, "Вы должны быть администратором, чтобы запустить эту команду.\n")
        return
    end
    if logicHandler.CheckPlayerValidity(pid, cmd[2]) then
        if cmd[3] == nil then
            tes3mp.SendMessage(pid, 'Неверные данные! Используйте /setmodel <pid> "Имя модели"\n')
            return
        end
        local targetPid = tonumber(cmd[2])
        local inputConcatenation = tableHelper.concatenateFromIndex(cmd, 3)
        local modelName = string.gsub(inputConcatenation, '"', '')
        Players[targetPid].data.character.modelOverride = modelName
        Players[targetPid]:LoadCharacter()
        Players[targetPid]:Message("Ваша модель была изменена.\n")
    end    
end
customCommandHooks.registerCommand("setmodel", defaultCommands.setPlayerModel)

-- ============================================================================
-- Morrowind BTW: GUI chat modes (BTWShop.dll v5)
-- Adds /gr (/group) for allied-player group chat and /pmui for private target UI.
-- Existing /g, /rp and /m <pid> commands above remain unchanged.
-- ============================================================================

-- Group chat uses the already existing alliedPlayers list as the party/team roster.
defaultCommands.groupChat = function(pid, cmd)
    if Players[pid] == nil or not Players[pid]:IsLoggedIn() then
        return
    end
    Players[pid].chatType = "group"
    tes3mp.SendMessage(pid, color.Green .. "Вы переключились на групповой чат.\n", false)
end
customCommandHooks.registerCommand("gr", defaultCommands.groupChat)
customCommandHooks.registerCommand("group", defaultCommands.groupChat)

-- Show online players and let the user select a private-message target without knowing pid.
defaultCommands.privateChatUi = function(pid, cmd)
    if Players[pid] == nil or not Players[pid]:IsLoggedIn() then
        return
    end

    local targets = {}
    local buttons = {}

    for targetPid, targetPlayer in pairs(Players) do
        if targetPid ~= pid and targetPlayer ~= nil and targetPlayer:IsLoggedIn() then
            table.insert(targets, targetPid)
            local displayName = logicHandler.GetChatName(targetPid) or ("PID " .. tostring(targetPid))
            displayName = string.gsub(displayName, ";", ",")
            table.insert(buttons, displayName .. " [" .. tostring(targetPid) .. "]")
        end
    end

    if #targets == 0 then
        tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Нет других игроков онлайн для личного чата.\n", false)
        return
    end

    btwPrivateTargets[pid] = targets
    table.insert(buttons, "Отмена")
    tes3mp.CustomMessageBox(pid, BTW_CHAT_PM_GUI_ID,
        "Выберите игрока для личного чата:", table.concat(buttons, ";"))
end
customCommandHooks.registerCommand("pmui", defaultCommands.privateChatUi)

customEventHooks.registerHandler("OnGUIAction", function(eventStatus, pid, idGui, data)
    -- ============================================================
    -- 1. Выбор цели для личных сообщений (/pmui)
    -- ============================================================
    if idGui == BTW_CHAT_PM_GUI_ID then
        local targets = btwPrivateTargets[pid]
        btwPrivateTargets[pid] = nil
        if targets == nil then return end
        local buttonIndex = tonumber(data)
        if buttonIndex == nil or buttonIndex < 0 then return end
        local targetPid = targets[buttonIndex + 1]
        if targetPid == nil then
            -- Кнопка «Отмена» или индекс вне диапазона
            return
        end

        if targetPid == pid or Players[targetPid] == nil or not Players[targetPid]:IsLoggedIn() then
            tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Игрок уже недоступен. Выберите другого.\n", false)
            return
        end

        Players[pid].chatType = "msg"
        Players[pid].msgTarget = targetPid
        tes3mp.SendMessage(pid, color.Green .. "Вы переключились на личный чат с игроком " ..
            logicHandler.GetChatName(targetPid) .. ".\n", false)
        return customEventHooks.makeEventStatus(false, false)
    end

    -- ============================================================
    -- 2. Приглашение в друзья (Да / Нет)
    -- ============================================================
    if idGui == FRIEND_INVITE_GUI then
        local fromPid = pendingFriendInvites[pid]
        pendingFriendInvites[pid] = nil

        if not fromPid or Players[fromPid] == nil or not Players[fromPid]:IsLoggedIn() then
            return customEventHooks.makeEventStatus(false, false)
        end

        local fromName = Players[fromPid].accountName
        local toName   = Players[pid].accountName
        local choice   = tonumber(data)

        if choice == 0 then
            -- Принято
            if not tableHelper.containsValue(Players[fromPid].data.alliedPlayers, toName) then
                table.insert(Players[fromPid].data.alliedPlayers, toName)
            end
            if not tableHelper.containsValue(Players[pid].data.alliedPlayers, fromName) then
                table.insert(Players[pid].data.alliedPlayers, fromName)
            end

            Players[fromPid]:Save()
            Players[fromPid]:LoadAllies()
            Players[pid]:Save()
            Players[pid]:LoadAllies()

            local infoMsg = color.Green ..
                "Теперь вы друзья! Общайтесь во вкладке \"Друзья\". " ..
                "Можно писать сообщение сразу всем друзьям.\n"

            tes3mp.SendMessage(fromPid, infoMsg, false)
            tes3mp.SendMessage(pid,     infoMsg, false)

        elseif choice == 1 then
            -- Отклонено
            declinedFriendInvites[fromName] = declinedFriendInvites[fromName] or {}
            declinedFriendInvites[fromName][toName] = true

            tes3mp.MessageBox(fromPid, -1, toName .. " отклонил ваше приглашение в друзья.")
        end

        return customEventHooks.makeEventStatus(false, false)
    end
end)

-- Intercept normal messages while group mode is active. They are delivered only
-- to the sender and currently-online alliedPlayers and are blocked from the normal
-- global/local/default chat handler.
customEventHooks.registerValidator("OnPlayerSendMessage", function(eventStatus, pid, message)
    if Players[pid] == nil or not Players[pid]:IsLoggedIn() then
        return
    end
    if Players[pid].chatType ~= "group" then
        return
    end
    if message == nil or message == "" then
        return customEventHooks.makeEventStatus(false, false)
    end
    -- Commands must continue through customCommandHooks so the four buttons and
    -- all existing slash commands keep working while group mode is selected.
    if string.sub(message, 1, 1) == "/" then
        return
    end

    local senderName = logicHandler.GetChatName(pid)
    local formatted = color.Green .. "[Группа] " .. color.White .. senderName .. ": " .. message .. "\n"

    -- Sender always sees their own group message.
    tes3mp.SendMessage(pid, formatted, false)

    local allies = Players[pid].data.alliedPlayers or {}
    for _, alliedName in ipairs(allies) do
        local alliedPlayer = logicHandler.GetPlayerByName(alliedName)
        if alliedPlayer ~= nil and alliedPlayer.pid ~= nil then
            local alliedPid = alliedPlayer.pid
            if alliedPid ~= pid and Players[alliedPid] ~= nil and Players[alliedPid]:IsLoggedIn() then
                tes3mp.SendMessage(alliedPid, formatted, false)
            end
        end
    end

    tes3mp.LogMessage(enumerations.log.INFO,
        string.format("[BTWChat][GROUP] %s: %s", senderName, message))

    return customEventHooks.makeEventStatus(false, false)
end)

-- ==========================================================================
-- Morrowind BTW: synchronized image emoji markers (BTWShop.dll v10)
-- Client sends /emoji NNN. Server validates the id and broadcasts only a
-- transport marker. Each updated client renders the marker locally through
-- the MyGUI EditBox::addText hook.
-- ==========================================================================
local BTW_EMOJI_IDS = {
    ["203"] = true, -- animated
    ["204"] = true, -- animated
    ["205"] = true, -- animated
    ["206"] = true, -- animated
    ["209"] = true, -- animated
    ["210"] = true, -- animated
    ["101"] = true, -- animated
    ["102"] = true, -- animated
    ["103"] = true, -- animated
    ["104"] = true, -- animated
    ["105"] = true, -- animated
    ["106"] = true, -- animated
    ["107"] = true, -- animated
    ["108"] = true, -- animated
    ["109"] = true, -- animated
    ["110"] = true, -- animated
    ["201"] = true, -- animated
    ["202"] = true, -- animated
    ["207"] = true, -- animated
    ["208"] = true, -- animated
    ["211"] = true, -- animated
    ["212"] = true, -- animated
    ["213"] = true, -- animated
    ["214"] = true, -- animated
    ["215"] = true, -- animated
    ["216"] = true, -- animated
    ["217"] = true, -- animated
    ["218"] = true, -- animated
    ["219"] = true, -- animated
}

defaultCommands.btwEmoji = function(pid, cmd)
    if Players[pid] == nil or not Players[pid]:IsLoggedIn() then
        return
    end

    local emojiId = cmd[2]
    if emojiId == nil or BTW_EMOJI_IDS[emojiId] ~= true then
        tes3mp.SendMessage(pid,
            color.Red .. "[Система]: " .. color.Warning .. "Неизвестный смайлик.\n", false)
        return
    end

    local senderName = logicHandler.GetChatName(pid)
    local marker = "[[BTWEMOJI:" .. emojiId .. "]]"
    local message = senderName .. ": " .. marker .. "\n"

    -- The server is authoritative: every currently logged-in player receives
    -- exactly the same marker. Rendering is local in BTWShop.dll.
    for targetPid, targetPlayer in pairs(Players) do
        if targetPlayer ~= nil and targetPlayer:IsLoggedIn() then
            tes3mp.SendMessage(targetPid, message, false)
        end
    end

    tes3mp.LogMessage(enumerations.log.INFO,
        string.format("[BTWChat][EMOJI] %s -> %s", senderName, emojiId))
end
customCommandHooks.registerCommand("emoji", defaultCommands.btwEmoji)
return {
    inviteAlly = defaultCommands.inviteAlly,
    joinTeam   = defaultCommands.joinTeam,
    leaveTeam  = defaultCommands.leaveTeam,
}