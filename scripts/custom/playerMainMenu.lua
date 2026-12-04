local BTWChat = nil
pcall(function() BTWChat = require("defaultCommands") end)
local menuConfig = menuConfig or {}
local checkFractionMembers = 1 -- Кому доступен кик из фракций в основном меню (ЭТО АДМИН МЕНЮ)
-- 0 - любой игрок, 1 - модератор, 2 - админ, 3 - создатель сервера.
local menuConfig = {}
local Methods = {}

menuConfig.MainMenu = 3301 -- Окно главного меню
menuConfig.ChatSettingsMenu = 3306 -- Окно настроек чата
menuConfig.ChatSettingsGlobal = 3307 -- Окно настройки глобального чата
menuConfig.FriendsMenu = 33020     -- уникальный id окна
menuConfig.FriendsInviteList = 33021 -- позвать в друзья
menuConfig.FriendsRemoveList = 33022 -- убрать из друзей
menuConfig.AnimationMenu = 3308 -- Окно с анимациями
menuConfig.ColorMenu = 33011 -- Окно выбора цвета
menuConfig.Option1 = 33012 -- Пригласить в команду
menuConfig.Option2 = 33013 -- Подтвердить приглашение
menuConfig.Option3 = 33014 -- Разорвать команду
menuConfig.Option4 = 33015 -- Назад
menuConfig.LeaveFractionConfirm = 33016 -- Окно подтверждения выхода из фракции
menuConfig.KickMemberConfirm = 33017 -- Окно подтверждения изгнания
menuConfig.ViewAllFractionsList = 33018 -- Список всех фракций для админов

local logicHandler = require("logicHandler") -- Системная хуета
local teamGroup = require("custom.teamGroup") -- Система пати
local kanaHousing = require("custom.kanaHousing") -- Дома игроков

local function getName(pid)
	return string.lower(Players[pid].accountName)
end

local function showMainMenu(pid)
    local blockTeamParty = Players[pid].blockTeamParty
    local message = "Основное меню\n\n"
    local accountName = Players[pid].accountName
    local rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
    local playerName = getName(pid)
    local fraction, rank
    for fracName, fracData in pairs(rpgData.fractions or {}) do
        if fracData.master == playerName then
            fraction = fracName
            rank = "Глава Фракции"
            break
        end
    end
    if not fraction then
        for fracName, fracData in pairs(rpgData.fractions or {}) do
            for _, memberName in ipairs(fracData.members or {}) do
                if memberName == playerName then
                    fraction = fracName
                    rank = "Участник"
                    break
                end
            end
            if fraction then break end
        end
    end
    message = message .. color.Vanilla .. "Имя: " .. accountName .. " (Пид: " .. pid .. ")\n"
    if fraction and fraction ~= "" then
        message = message .. "Фракция: " .. fraction .. "\n"
        message = message .. "Ранг: " .. (rank or "Участник") .. "\n"
    else
        message = message .. "Фракция: Нет\n"
        message = message .. "Ранг: Нет\n"
    end
    message = message .. "Задержка: " .. tes3mp.GetAvgPing(Players[pid].pid) .. " мс\n\n"
    local buttons
    if blockTeamParty then
        buttons = "Меню дома;Меню команды;Друзья;Разблокировать приглашения;Анимации;Настройки чата и фракции;Счетчик убийств;Помощь;Закрыть"
    else
        buttons = "Меню дома;Меню команды;Друзья;Заблокировать приглашения;Анимации;Настройки чата и фракции;Счетчик убийств;Помощь;Закрыть"
    end
    tes3mp.CustomMessageBox(pid, menuConfig.MainMenu, message, buttons)
end

local function resetPlayerModel(pid)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    tes3mp.SetModel(pid, "base_anim.nif")
    tes3mp.SendBaseInfo(pid)
end

local function showAnimationMenu(pid)
    local message = "Меню > Анимации\n\n" ..
        color.Red .. "Анимации временно недоступны.\n" ..
        color.Vanilla .. "Причина: изменён базовый скелет персонажа, " ..
        "модели анимаций с ним несовместимы.\n"
    tes3mp.CustomMessageBox(pid, menuConfig.AnimationMenu, message, "Назад;Закрыть")
end

local function onAnimationMenuSelect(pid, data)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end

    local choice = tonumber(data)
    if choice == nil then return end

    -- 0 — Назад, 1 — Закрыть
    resetPlayerModel(pid)
    if choice == 0 then
        showMainMenu(pid)
    end

    -- ===== ВСЕ АНИМАЦИИ ОТКЛЮЧЕНЫ =====
    -- Модели am_bard2 / am_smith / am_sweeping / GrapeStomp / Spectator /
    -- Guard / std несовместимы с изменённым базовым скелетом.
    --[[
    if choice == 0 then
        tes3mp.PlaySpeech(pid, "ds22\\lute.wav")
        tes3mp.SetModel(pid, "am_bard2.nif")
        tes3mp.SendBaseInfo(pid)
        tes3mp.PlayAnimation(pid, "idle2", 0, 25, true)
    elseif choice == 1 then
        tes3mp.SetModel(pid, "am_smith.nif")
        tes3mp.SendBaseInfo(pid)
        tes3mp.PlayAnimation(pid, "idle2", 0, 4, true)
    elseif choice == 2 then
        tes3mp.SetModel(pid, "am_sweeping.nif")
        tes3mp.SendBaseInfo(pid)
        tes3mp.PlayAnimation(pid, "idle2", 0, 1, true)
    elseif choice == 3 then
        tes3mp.SetModel(pid, "am/GrapeStomp.nif")
        tes3mp.SendBaseInfo(pid)
        tes3mp.PlayAnimation(pid, "idle", 0, 1, true)
    elseif choice == 4 then
        tes3mp.SetModel(pid, "Guard.nif")
        tes3mp.SendBaseInfo(pid)
        tes3mp.PlayAnimation(pid, "idle2", 0, 1, true)
    elseif choice == 5 then
        tes3mp.SetModel(pid, "std.nif")
        tes3mp.SendBaseInfo(pid)
        tes3mp.PlayAnimation(pid, "idle", 0, 1, true)
    elseif choice == 6 then
        tes3mp.PlaySpeech(pid, "cheering.wav")
        tes3mp.SetModel(pid, "Spectator.nif")
        tes3mp.SendBaseInfo(pid)
        tes3mp.PlayAnimation(pid, "idle2", 0, 1, true)
    end
    ]]
end


local function showFractionMembers(pid, fractionOverride)
	local playerName = getName(pid)
	local rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
	local membersList = { "* Назад *" }
	local kickList = {}
	local fractionName = nil
	local fractionName = fractionOverride
	if not fractionName then
		for fracName, fracData in pairs(rpgData.fractions) do
			if fracData.master == playerName then
				fractionName = fracName
				break
			end
		end
	end
	if not fractionName or not rpgData.fractions[fractionName] then
		tes3mp.MessageBox(pid, -1, "Фракция не найдена.")
		return showChatSettingsMenu(pid)
	end
	for fracName, fracData in pairs(rpgData.fractions) do
		if fracData.master == playerName then
			fractionName = fracName
			local masterStatus = color.Red .. "Не в игре"--111
			for testPid, player in pairs(Players) do
				if getName(testPid) == playerName and player:IsLoggedIn() then
					masterStatus = color.Green .. "В игре"
					break
				end
			end
			table.insert(membersList, "Глава Фракции: \"" .. playerName .. "\" - " .. masterStatus)
			if Players[pid].data.settings.staffRank >= checkFractionMembers then
				table.insert(kickList, fracData.master)
			end
			for _, member in ipairs(fracData.members or {}) do
				local status = color.Red .. "Не в игре"--111
				for testPid, player in pairs(Players) do
					if getName(testPid) == member and player:IsLoggedIn() then
						status = color.Green .. "В игре"
						break
					end
				end
				table.insert(membersList, "Участник: \"" .. member .. "\" - " .. status)
				table.insert(kickList, member)
			end
			break
		end
	end
	if #membersList > 0 then
		Players[pid].factionKickList = kickList
		Players[pid].factionKickFraction = fractionName
		local list = table.concat(membersList, "\n")
		tes3mp.ListBox(pid, 9876, "Участники вашей фракции (выберите, чтобы изгнать его из фракции):", list)
	end
end

local function showChatSettingsMenu(pid)
	local playerName = getName(pid)
	local rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
	local isLeader = false
	local fractionName = nil
	for fracName, fracData in pairs(rpgData.fractions) do
		if fracData.master == playerName then
			isLeader = true
			fractionName = fracName
			break
		end
	end
	local message = "Меню > Настройки чата и фракции\n\n"
	-- local buttons = "Выбрать цвет ника;Глобальный чат;Покинуть фракцию;"
	local buttons = "Глобальный чат;Покинуть фракцию;"
	if Players[pid].data.settings.staffRank >= checkFractionMembers then
		buttons = buttons .. "[Админка] Просмотр всех Фракций;"
	elseif isLeader and fractionName then
		buttons = buttons .. "Фракция \"" .. fractionName .. "\" - список участников;"
	end
	buttons = buttons .. "Назад;Закрыть"
	Players[pid].hasFactionMembersButton = isLeader
	tes3mp.CustomMessageBox(pid, menuConfig.ChatSettingsMenu, message, buttons)
end

local function confirmLeaveFraction(pid)
    local rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
    local playerName = getName(pid)
    local fraction
    for fracName, fracData in pairs(rpgData.fractions) do
        if fracData.master == playerName or tableHelper.containsValue(fracData.members or {}, playerName) then
            fraction = fracName
            break
        end
    end
    if not fraction or fraction == "" then
        tes3mp.MessageBox(pid, -1, "Вы не состоите во фракции")
        return showChatSettingsMenu(pid)
    end
    local message = "Вы действительно хотите покинуть фракцию " .. fraction .. "?"
    tes3mp.CustomMessageBox(pid, menuConfig.LeaveFractionConfirm, message, "Да;Нет")
end

local function leaveFraction(pid)
    local playerName = getName(pid)
    local rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
    local fraction
    for fracName, fracData in pairs(rpgData.fractions) do
        if fracData.master == playerName then
            fraction = fracName
            rpgData.fractions[fracName].master = nil
            for _, memberName in ipairs(fracData.members or {}) do
                local member = logicHandler.GetPlayerByName(memberName)
                if member then
                    tes3mp.SendMessage(member.pid, color.Red .. "[Система]: " .. color.Warning .. "Мастер фракции " .. fraction .. " покинул организацию!\n", false)
                end
            end
            break
        elseif tableHelper.containsValue(fracData.members or {}, playerName) then
            fraction = fracName
			tableHelper.removeValue(fracData.members, playerName)
			tableHelper.cleanNils(fracData.members)
            break
        end
    end
    jsonInterface.save("custom/RPGLeaders.json", rpgData)
    if fraction then
        tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Вы покинули фракцию " .. fraction .. ".\n", false)
    else
        tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Вы не состоите ни в одной фракции.\n", false)
    end
    showChatSettingsMenu(pid)
end

local function blockTeamParty(pid)
	local blockTeamParty = Players[pid].blockTeamParty
	if blockTeamParty then
		Players[pid].blockTeamParty = false
		tes3mp.MessageBox(pid, -1, "Приглашения в пати" .. color.Green .. " разблокированы!")
	else
		Players[pid].blockTeamParty = true
		tes3mp.MessageBox(pid, -1, "Приглашения в пати" .. color.Red .. " заблокированы!")
	end
	showMainMenu(pid)
end

local function enableGlobalChat(pid)
    Players[pid].globalChatEnabled = true
    Players[pid]:Save()
    tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Глобальный чат включен.\n", false)
end

local function disableGlobalChat(pid)
    Players[pid].globalChatEnabled = false
    Players[pid]:Save()
    tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Глобальный чат выключен.\n", false)
end

local function onGlobalChatMenuSelect(pid, data)
    local actions = {
        [0] = enableGlobalChat,
        [1] = disableGlobalChat,
        [2] = showChatSettingsMenu
    }
    if actions[tonumber(data)] then actions[tonumber(data)](pid) end
end

local function selectGlobalChat(pid)
    local message = "Меню > Настройки чата и фракции > Глобальный чат\n\n"
    tes3mp.CustomMessageBox(pid, menuConfig.ChatSettingsGlobal, message, "Включить;Выключить;Назад;Закрыть")
end

local function onChatSettingsMenuSelect(pid, data)
	local actions = {
		[0] = selectGlobalChat,
		[1] = confirmLeaveFraction
	}
	if Players[pid].data.settings and Players[pid].data.settings.staffRank and
	   Players[pid].data.settings.staffRank >= checkFractionMembers then
		actions[2] = function(pid)
			local rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
			local list = {}
			for fracName, _ in pairs(rpgData.fractions) do
				table.insert(list, fracName)
			end
			table.sort(list)
			Players[pid].adminViewFractionsList = list
			tes3mp.ListBox(pid, menuConfig.ViewAllFractionsList, "Выберите фракцию:", table.concat(list, "\n"))
		end
		actions[3] = showMainMenu
	else
		if Players[pid].hasFactionMembersButton then
			actions[2] = showFractionMembers
			actions[3] = showMainMenu
			Players[pid].hasFactionMembersButton = nil
		else
			actions[2] = showMainMenu
		end
	end
	if actions[tonumber(data)] then
		actions[tonumber(data)](pid)
	end
end

local function showFriendsMenu(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end

    local friends = player.data.alliedPlayers or {}
    local message = "Меню > Друзья\n\n"

    if #friends == 0 then
        message = message .. "У вас пока нет друзей.\n"
    else
        message = message .. "Ваши друзья:\n"
        for i, name in ipairs(friends) do
            local status = color.Red .. "офлайн"
            for targetPid, targetPlayer in pairs(Players) do
                if targetPlayer:IsLoggedIn()
                   and string.lower(targetPlayer.accountName) == string.lower(name) then
                    status = color.Green .. "онлайн (PID " .. targetPid .. ")"
                    break
                end
            end
            message = message .. "• " .. name .. " — " .. status .. "\n"
        end
    end

    message = message .. "\nВыберите действие:"
    tes3mp.CustomMessageBox(pid, menuConfig.FriendsMenu, message,
        "Пригласить рядом;Убрать из друзей;Назад;Закрыть")
end

local function onMainMenuSelect(pid, data)
    local actions = {
        [0] = kanaHousing.OnUserCommand,
        [1] = teamGroup.OnTeamCommand,
        [2] = showFriendsMenu,                    -- НОВЫЙ пункт
        [3] = blockTeamParty,
        [4] = showAnimationMenu,
        [5] = showChatSettingsMenu,
        [6] = function(pid)                        -- Счетчик убийств
            local killModule = require("custom.playerKillCount.main")
            if killModule and killModule.OnShowKillsCommand then
                killModule.OnShowKillsCommand(pid)
            end
        end,
        [7] = function(pid)                        -- Помощь
            Players[pid].currentCustomMenu = "help player"
            menuHelper.DisplayMenu(pid, Players[pid].currentCustomMenu)
        end
    }
    if actions[tonumber(data)] then
        actions[tonumber(data)](pid)
    end
end

Methods.showMainMenu = function(pid)
    return showMainMenu(pid)
end

customEventHooks.registerHandler("OnGUIAction", function(eventStatus, pid, idGui, data)
    local handlers = {
        [menuConfig.MainMenu] = onMainMenuSelect,
        [menuConfig.ChatSettingsMenu] = onChatSettingsMenuSelect,
        [menuConfig.ColorMenu] = onColorMenuSelect,
        [menuConfig.ChatSettingsGlobal] = onGlobalChatMenuSelect,
        [menuConfig.AnimationMenu] = onAnimationMenuSelect,
        [menuConfig.LeaveFractionConfirm] = function(pid, data)
            if tonumber(data) == 0 then
                leaveFraction(pid)
            else
                showChatSettingsMenu(pid)
            end
        end,
        [9876] = function(pid, data)
            local index = tonumber(data)
            if index == 0 then
                Players[pid].pendingKickName = nil
                Players[pid].factionKickList = nil
                Players[pid].factionKickFraction = nil
                return showChatSettingsMenu(pid)
            end
            local targetName
            if Players[pid].data.settings.staffRank >= checkFractionMembers then
                targetName = Players[pid].factionKickList and Players[pid].factionKickList[index]
            else
                targetName = Players[pid].factionKickList and Players[pid].factionKickList[index - 1]
            end
            if not targetName then
                return showFractionMembers(pid)
            end
            Players[pid].pendingKickName = targetName
            local msg = "Вы действительно хотите изгнать игрока \"" .. targetName .. "\" из фракции?"
            tes3mp.CustomMessageBox(pid, menuConfig.KickMemberConfirm, msg, "Да;Нет")
        end,
        [menuConfig.KickMemberConfirm] = function(pid, data)
            if tonumber(data) == 0 and Players[pid].pendingKickName and Players[pid].factionKickFraction then
                local rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
                local fraction = rpgData.fractions[Players[pid].factionKickFraction]
                if fraction then
                    tableHelper.removeValue(fraction.members, Players[pid].pendingKickName)
                    tableHelper.cleanNils(fraction.members)

                    if fraction.master == Players[pid].pendingKickName then
                        fraction.master = nil
                    end

                    jsonInterface.save("custom/RPGLeaders.json", rpgData)
                    tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Игрок \"" .. Players[pid].pendingKickName .. "\" изгнан из фракции.\n", false)
                end
            end

            local returnToFraction = Players[pid].factionKickFraction
            Players[pid].pendingKickName = nil
            Players[pid].factionKickList = nil
            Players[pid].factionKickFraction = nil
            Players[pid].adminViewFractionsList = nil
            showFractionMembers(pid, returnToFraction)
        end,
        [menuConfig.ViewAllFractionsList] = function(pid, data)
            local index = tonumber(data) + 1
            local list = Players[pid].adminViewFractionsList
            if not list or not list[index] then
                return showChatSettingsMenu(pid)
            end
            local selectedFraction = list[index]
            Players[pid].factionKickFraction = selectedFraction
            Players[pid].factionKickList = {}
            local rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
            local fracData = rpgData.fractions[selectedFraction]
            if not fracData then
                tes3mp.MessageBox(pid, -1, "Фракция не найдена.")
                return showChatSettingsMenu(pid)
            end
            local membersList = { "* Назад *" }
            local master = fracData.master
            if master then
                local status = color.Red .. "Не в игре"
                for testPid, player in pairs(Players) do
                    if getName(testPid) == master and player:IsLoggedIn() then
                        status = color.Green .. "В игре"
                        break
                    end
                end
                table.insert(membersList, "Глава Фракции: \"" .. master .. "\" - " .. status)
                table.insert(Players[pid].factionKickList, master)
            end
            for _, member in ipairs(fracData.members or {}) do
                local status = color.Red .. "Не в игре"
                for testPid, player in pairs(Players) do
                    if getName(testPid) == member and player:IsLoggedIn() then
                        status = color.Green .. "В игре"
                        break
                    end
                end
                table.insert(membersList, "Участник: \"" .. member .. "\" - " .. status)
                table.insert(Players[pid].factionKickList, member)
            end

            local listText = table.concat(membersList, "\n")
            tes3mp.ListBox(pid, 9876, "Участники фракции \"" .. selectedFraction .. "\" (нажмите, чтобы изгнать):", listText)
        end,

        -- ===== МЕНЮ ДРУЗЕЙ =====
        [menuConfig.FriendsMenu] = function(pid, data)
            local choice = tonumber(data)
            if choice == 0 then
                -- Пригласить рядом стоящего
                local nearby = {}
                local list = {}
                local px, py, pz = tes3mp.GetPosX(pid), tes3mp.GetPosY(pid), tes3mp.GetPosZ(pid)
                for targetPid, targetPlayer in pairs(Players) do
                    if targetPid ~= pid and targetPlayer:IsLoggedIn() then
                        local dist = math.sqrt(
                            (px - tes3mp.GetPosX(targetPid))^2 +
                            (py - tes3mp.GetPosY(targetPid))^2 +
                            (pz - tes3mp.GetPosZ(targetPid))^2)
                        if dist <= 500 then
                            table.insert(nearby, targetPid)
                            local nm = logicHandler.GetChatName(targetPid) or tostring(targetPid)
                            table.insert(list, nm .. " [" .. targetPid .. "]")
                        end
                    end
                end
                if #nearby == 0 then
                    tes3mp.MessageBox(pid, -1, "Рядом нет игроков.")
                    return showFriendsMenu(pid)
                end
                Players[pid].friendsNearby = nearby
                tes3mp.ListBox(pid, menuConfig.FriendsInviteList, "Выберите игрока для приглашения:",
                    "* Отмена *\n" .. table.concat(list, "\n"))
            elseif choice == 1 then
                -- Убрать из друзей
                local friends = Players[pid].data.alliedPlayers or {}
                if #friends == 0 then
                    tes3mp.MessageBox(pid, -1, "У вас нет друзей.")
                    return showFriendsMenu(pid)
                end
                tes3mp.ListBox(pid, menuConfig.FriendsRemoveList, "Выберите друга для удаления:",
                    "* Отмена *\n" .. table.concat(friends, "\n"))
            elseif choice == 2 then
                showMainMenu(pid)
            end
        end,

        [menuConfig.FriendsInviteList] = function(pid, data)
            local idx = tonumber(data)
            if idx == 0 then
                Players[pid].friendsNearby = nil
                return showFriendsMenu(pid)
            end
            local targetPid = Players[pid].friendsNearby and Players[pid].friendsNearby[idx]
            if not targetPid then
                Players[pid].friendsNearby = nil
                return showFriendsMenu(pid)
            end
            local BTWChat = nil
            pcall(function() BTWChat = require("custom.chat") end)
            if BTWChat and BTWChat.inviteAlly then
                BTWChat.inviteAlly(pid, { nil, tostring(targetPid) })
            else
                tes3mp.MessageBox(pid, -1, "Модуль друзей недоступен.")
            end
            Players[pid].friendsNearby = nil
            showFriendsMenu(pid)
        end,

        [menuConfig.FriendsRemoveList] = function(pid, data)
            local idx = tonumber(data)
            if idx == 0 then
                return showFriendsMenu(pid)
            end
            local friends = Players[pid].data.alliedPlayers or {}
            local targetName = friends[idx]
            if not targetName then
                return showFriendsMenu(pid)
            end
            local targetPlayer = logicHandler.GetPlayerByName(targetName)
            if not targetPlayer or not targetPlayer.pid then
                tes3mp.MessageBox(pid, -1, "Игрок сейчас не в сети, удалите его командой /leave.")
                return showFriendsMenu(pid)
            end
            local BTWChat = nil
            pcall(function() BTWChat = require("custom.chat") end)
            if BTWChat and BTWChat.leaveTeam then
                BTWChat.leaveTeam(pid, { nil, tostring(targetPlayer.pid) })
            else
                tes3mp.MessageBox(pid, -1, "Модуль друзей недоступен.")
            end
            showFriendsMenu(pid)
        end
    }

    if handlers[idGui] then
        handlers[idGui](pid, data)
        return customEventHooks.makeEventStatus(false, false)
    end
end)

customEventHooks.registerHandler("OnPlayerAuthentified", function(eventStatus, pid)
    Players[pid].globalChatEnabled = true
    Players[pid].blockTeamParty = false
    tes3mp.SendBaseInfo(pid)
end)

customCommandHooks.registerCommand("menu", showMainMenu)

return {menuConfig = menuConfig, Methods = Methods}
