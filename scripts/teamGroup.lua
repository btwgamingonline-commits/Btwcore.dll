
local BTWChat = nil
pcall(function() BTWChat = require("defaultCommands") end) -- путь к вашему чат-скрипту
local maxdescription = 15000 -- Настройка (максимальное количество символов для описания персонажа)
local jrpStatus = {}

local Methods = {}
local rpgData = {}
local lastHitTime = {}
local playerGroup = {}
local playerListInvite = {}
local playerExitInvite = {}
local playerListOptions = {}
local lastCombatTargets = {}
local lastSurvivalValues = {}  -- [pid] = {hunger=?, thirsty=?, tired=?}
local survivalTimers = {}      -- runtime-only timer ids; never persist these in player JSON
local trad = {}
trad.MainGui = "Меню команды\n\n"
trad.MainGuiBox1 = "Покинуть команду;Пригласить;Выгнать;Назад;Закрыть"
trad.MainGuiBox2 = "Покинуть команду;Назад;Закрыть"
trad.CreateGroupCreate = "Вы создали команду!"
trad.Return = "* Назад *\n"
trad.SelectExit = "Выберите игрока, которого хотите исключить из группы:"
trad.ExpulseMembers = "Вы только что исключили участника из группы!"
trad.ExpulseYou = "Вы исключены из группы!"
trad.DeleteGroup = "Вы только что удалили свою команду!"
trad.exitGroup = "Вы покинули группу!"
trad.InvitePlayer = "Выберите игрока, которому хотите отправить приглашение:"
trad.JoinGroup = " присоединился к команде "
trad.JoinGroupYou = "Вы присоединились к "
trad.Invitation1 = "Вы действительно хотите пригласить "
trad.Invitation2 = " в команду?"
trad.Choice = "Да;Нет"
trad.Reponse = " пригласил вас в команду. Желаете присоединиться?"
trad.Destroy = "Команда была распущена!"
trad.blockTeamParty = "Этот игрок запретил приглашения в пати."
trad.RankMaster = "Глава Фракции"
trad.RankMember = "Участник"
trad.RankSet = "Ранг успешно изменен на: "
trad.FractionInvitation1 = "Вы действительно хотите пригласить "
trad.FractionInvitation2 = " во фракцию "

local cfg = {}
cfg.MainGUI = 20001989
cfg.listGUI = 20001990
cfg.listPlayerGUI = 20001991
cfg.listPlayerExitGUI = 20001992
cfg.MessageInvitation = 2000193
cfg.MessageInput = 20001994
cfg.MessageReponse = 20001995
cfg.inviteFraction = 20001996
cfg.FractionInvitationConfirm = 20001997

local guiID = {}
guiID.playeractivate = 31340
guiID.editFraction = 31342
guiID.inviteTeam = 31343
guiID.editRank = 31344

local function getName(pid)
	return string.lower(Players[pid].accountName)
end

local function getPidByName(playerName)
    local player = logicHandler.GetPlayerByName(playerName)
    if player ~= nil then
        return player.pid
    end
    return nil
end

Methods.OnServerPostInit = function()
	rpgData = jsonInterface.load("custom/RPGLeaders.json") or {fractions = {}}
    _G.rpgData = rpgData
end

local function Load()
	rpgData = jsonInterface.load("custom/RPGLeaders.json", rpgData) or {fractions = {}}
    _G.rpgData = rpgData
end

local function Save()
	jsonInterface.save("custom/RPGLeaders.json", rpgData)
end

local function getGroupData(pid)
	local group = {}
	local playerName = getName(pid)
	if playerGroup[playerName] then
		group = playerGroup[playerName]
	else
		for groupName, members in pairs(playerGroup) do		
			if members[playerName] then
				group = playerGroup[groupName]
				break
			end
		end
	end
	return group
end

local function getListMemberGroup(pid)
    local options = {}
    local ownName = getName(pid)
    local group = getGroupData(pid)
    -- A group has no leader marker in this table. Never treat arbitrary pairs() order as leader.
    for memberName, present in pairs(group) do
        if present and memberName and memberName ~= ownName then
            table.insert(options, memberName)
        end
    end
    table.sort(options, function(a, b) return string.lower(a) < string.lower(b) end)
    return options
end

local function getListPlayer(pid) 
    local options = {} 
    local playerName = getName(pid)
	local group = getGroupData(pid)
    for targetPid, player in pairs(Players) do	
        if Players[targetPid] and Players[targetPid]:IsLoggedIn() then		
            local targetName = getName(targetPid)
			if targetName ~= playerName and (not group or not group[targetName]) then
                table.insert(options, targetName) 			
            end
        end		
    end	
    return options	
end

-- Party rows must be removed from both ends. Stock isTeamMember checks the
-- victim's allied list; one stale row otherwise leaves one-way PvP immunity.
local function partyNames(pid)
    local names = {}
    for name, present in pairs(getGroupData(pid) or {}) do
        if present then names[string.lower(name)] = true end
    end
    return names
end
local function partyRemoveRows(pid, names)
    local p = Players[pid]
    if not p or not p.data then return false end
    local kept, changed = {}, false
    for _, name in pairs(p.data.alliedPlayers or {}) do
        if type(name) == "string" and names[string.lower(name)] then changed = true
        else kept[#kept + 1] = name end
    end
    p.data.alliedPlayers = kept
    local owned, ledgerChanged = p.data.btwPartyAllies or {}, false
    for name in pairs(names) do
        if owned[name] ~= nil then ledgerChanged = true; owned[name] = nil end
    end
    p.data.btwPartyAllies = owned
    if changed or ledgerChanged then
        p:QuicksaveToDrive()
        if changed and p:IsLoggedIn() then p:LoadAllies() end
    end
    return changed
end
local function addAlliedInGroup(pid)
    local names = partyNames(pid)
    for memberName in pairs(names) do
        local memberPid = getPidByName(memberName)
        local p = memberPid and Players[memberPid]
        if p and p.data then
            p.data.alliedPlayers = p.data.alliedPlayers or {}
            p.data.btwPartyAllies = p.data.btwPartyAllies or {}
            local existing = {}
            local changed = false
            for _, name in pairs(p.data.alliedPlayers) do
                if type(name) == "string" then existing[string.lower(name)] = true end
            end
            for otherName in pairs(names) do
                if otherName ~= memberName and not existing[otherName] then
                    p.data.alliedPlayers[#p.data.alliedPlayers + 1] = otherName
                    p.data.btwPartyAllies[otherName] = true
                    changed = true
                end
            end
            if changed then
                p:QuicksaveToDrive()
                if p:IsLoggedIn() then p:LoadAllies() end
            end
        end
    end
end
local function removeAlliedInGroup(pid)
    local leavingName = getName(pid)
    local names = partyNames(pid)
    names[leavingName] = nil
    partyRemoveRows(pid, names) -- the leaver also receives a cleared snapshot
    for name in pairs(names) do
        local memberPid = getPidByName(name)
        if memberPid then partyRemoveRows(memberPid, {[leavingName] = true}) end
    end
end
local function removeAlliedGroupDeleted(pid)
    local names = partyNames(pid)
    for name in pairs(names) do
        local memberPid = getPidByName(name)
        if memberPid then partyRemoveRows(memberPid, names) end
    end
end

local function showMainGUI(pid)
    local playerName = getName(pid)
    local group = getGroupData(pid)
    local menuBox = trad.MainGuiBox1
    if not group or next(group) == nil then
        trad.MainGui = "Основное меню > Меню пати\n\nВы не состоите в группе."
    else
        local leader = nil
        local members = {}
        for memberName, _ in pairs(group) do
            if not leader then
                leader = memberName
            else
                table.insert(members, memberName)
            end
        end
		if leader == playerName then
            menuBox = trad.MainGuiBox1
        else
            menuBox = trad.MainGuiBox2
        end
        trad.MainGui = string.format("Меню пати\n\nЛидер: %s\nВ команде: %s", leader, #members > 0 and table.concat(members, ", ") or "Участников нет.")
    end
	trad.MainGui = trad.MainGui .. "\n"
    tes3mp.CustomMessageBox(pid, cfg.MainGUI, trad.MainGui, menuBox)
end

local function createGroup(pid)
	local playerName = getName(pid)
	playerGroup[playerName] = {}
	playerGroup[playerName][playerName] = true
	tes3mp.MessageBox(pid, -1, trad.CreateGroupCreate)
end

local function checkPlayerExit(pid)
	local playerName = getName(pid)
	local options = getListMemberGroup(pid)
	local listItem = trad.Return
	for _, name in pairs(options) do
		listItem = listItem .. name .. "\n"
	end
	playerExitInvite[playerName] = {opt = options}
	tes3mp.ListBox(pid, cfg.listPlayerExitGUI, trad.SelectExit, listItem)
end

local function showChoiceExit(pid, loc)
    local playerName = getName(pid)
    local choice = playerExitInvite[playerName].opt[loc]
    local targetPid
    if choice ~= nil and choice ~= "" then
        targetPid = getPidByName(choice)
    end
    if targetPid and Players[targetPid] ~= nil and Players[targetPid]:IsLoggedIn() then
        if getName(targetPid) == playerName then
            return false
        end
        playerExitInvite[playerName].choice = choice
        Players[pid].data.targetPid = targetPid
        Players[targetPid].data.targetPid = pid
        if playerGroup[playerName] then
            local targetName = getName(targetPid)
            if playerGroup[playerName][targetName] then
                removeAlliedInGroup(targetPid)
                playerGroup[playerName][targetName] = nil
                tes3mp.MessageBox(pid, -1, trad.ExpulseMembers)
                tes3mp.MessageBox(targetPid, -1, trad.ExpulseYou)
            end
            local memberCount = 0
            for _, _ in pairs(playerGroup[playerName]) do
                memberCount = memberCount + 1
            end
            if memberCount == 1 then
                removeAlliedGroupDeleted(pid)
                for leftoverName, _ in pairs(playerGroup[playerName]) do
                    local leftoverPid = getPidByName(leftoverName)
                    if leftoverPid and Players[leftoverPid] and Players[leftoverPid]:IsLoggedIn() then
                        tes3mp.MessageBox(leftoverPid, -1, trad.Destroy)
                    end
                end
                playerGroup[playerName] = nil
            end
        end
    end
end

local function exitGroup(pid)
    local playerName = getName(pid)
    if playerGroup[playerName] then
        removeAlliedGroupDeleted(pid)
        for memberName, _ in pairs(playerGroup[playerName]) do
            local targetPid = getPidByName(memberName)
            if targetPid and Players[targetPid] and Players[targetPid]:IsLoggedIn() then
				tes3mp.MessageBox(targetPid, -1, trad.Destroy)
            end
        end
        playerGroup[playerName] = nil
        tes3mp.MessageBox(pid, -1, trad.DeleteGroup)
    else
        for groupName, name in pairs(playerGroup) do
            if playerGroup[groupName][playerName] then
                removeAlliedInGroup(pid)
                playerGroup[groupName][playerName] = nil
                tes3mp.MessageBox(pid, -1, trad.exitGroup)
				for memberName, _ in pairs(playerGroup[groupName]) do
                    if memberName ~= playerName then
                        local targetPid = getPidByName(memberName)
                        if targetPid and Players[targetPid] and Players[targetPid]:IsLoggedIn() then
                            tes3mp.MessageBox(targetPid, -1, playerName .. " покинул команду.")
                        end
                    end
                end
                local leaderName = groupName
                local groupMembers = playerGroup[groupName]
                local memberCount = 0
                for memberName, _ in pairs(groupMembers) do
                    memberCount = memberCount + 1
                end
                if memberCount == 1 and leaderName == groupName then
                    local leaderPid = getPidByName(leaderName)
                    if leaderPid and Players[leaderPid] and Players[leaderPid]:IsLoggedIn() then
						tes3mp.MessageBox(leaderPid, -1, trad.Destroy)
						playerGroup[groupName] = nil
                    end
                end
                break
            end
        end
    end
end

local function checkPlayer(pid)	
	local playerName = getName(pid)
	local options = getListPlayer(pid)
	local listItem = trad.Return	
	for _, name in pairs(options) do
		listItem = listItem..name.."\n"
	end
	playerListInvite[playerName] = {opt = options}
	tes3mp.ListBox(pid, cfg.listPlayerGUI, trad.InvitePlayer, listItem)
end

local function inviteMessage(pid, targetPid)
    if Players[pid] and Players[pid]:IsLoggedIn()
    and Players[targetPid] and Players[targetPid]:IsLoggedIn() then
        if Players[targetPid].blockTeamParty then
            tes3mp.MessageBox(pid, -1, trad.blockTeamParty)
            return
        end
        Players[pid].data.targetPid = targetPid        
        Players[targetPid].data.targetPid = pid        
        local targetName = getName(targetPid)        
        local message = trad.Invitation1 .. targetName .. trad.Invitation2
        tes3mp.CustomMessageBox(pid, cfg.MessageInvitation, message, trad.Choice)        
    end    
end

local function showChoiceInvite(pid, loc)
    local playerName = getName(pid)
    local choice = playerListInvite[playerName].opt[loc]
    local targetPid
    if choice ~= nil and choice ~= "" then
        targetPid = getPidByName(choice)    
    end
    if targetPid then
        if Players[targetPid].blockTeamParty then
            tes3mp.MessageBox(pid, -1, trad.blockTeamParty)
        else
            inviteMessage(pid, targetPid)
        end
    end
end

local function reponseMessage(pid, targetPid)
	if Players[pid] and Players[pid]:IsLoggedIn()
	and Players[targetPid] ~= nil and Players[targetPid]:IsLoggedIn() then		
		local targetName = getName(targetPid)		
		local message = targetName .. trad.Reponse
		tes3mp.CustomMessageBox(pid, cfg.MessageReponse, message, trad.Choice)	
	end	
end

local function showChoiceList(pid, loc)
	local choice = playerListOptions[getName(pid)].opt[loc]
	local targetPid
	if choice and choice ~= "" then
		targetPid = getPidByName(choice)
	end
	if targetPid and Players[targetPid] ~= nil and Players[targetPid]:IsLoggedIn() then
		playerListOptions[getName(pid)].choice = choice
		local targetCell = tes3mp.GetCell(targetPid)
		if targetCell then
			logicHandler.TeleportToPlayer(pid, pid, targetPid)
		end
	end
end

local function registerGroup(pid, invitePid)
	if Players[pid] and Players[pid]:IsLoggedIn()
	and Players[invitePid] ~= nil and Players[invitePid]:IsLoggedIn() then	
		local playerName = getName(pid)		
		local targetName = getName(invitePid)		
		exitGroup(invitePid)
		if not playerGroup[playerName] then		
			createGroup(pid)		
		end
		playerGroup[playerName][targetName] = true		
		tes3mp.MessageBox(pid, -1, targetName .. trad.JoinGroup .. playerName)		
		tes3mp.MessageBox(invitePid, -1, trad.JoinGroupYou .. playerName)
		addAlliedInGroup(pid)		
		addAlliedInGroup(invitePid)	
	end	
end

local function activeMenu(pid)	
	Players[pid].currentCustomMenu = "reponse player"--Invite Menu
	menuHelper.DisplayMenu(pid, Players[pid].currentCustomMenu)	
end

function jrpStatus.showPlayerActivateGUI(eventStatus, pid, targetName, targetPid)
    Load()
    local playerName = getName(pid)
    local targetPlayerName = getName(targetPid)

    local targetGroup = getGroupData(targetPid)
    local playerGroupData = getGroupData(pid)   -- группа, в которой состоит активирующий

    local isInGroup = (playerGroupData and next(playerGroupData) ~= nil)
    local isSameGroup = false
    if isInGroup and targetGroup and playerGroupData == targetGroup then
        isSameGroup = true
    end

    local isLeader = false
    if isInGroup then
        local leaderName
        for memberName, _ in pairs(playerGroupData) do
            leaderName = memberName
            break
        end
        if leaderName == playerName then
            isLeader = true
        end
    end

    -- определение фракции и ранга цели и активатора (без изменений)
    local targetFraction, targetRank
    local playerFraction, playerRank
    for fracName, fracData in pairs(rpgData.fractions or {}) do
        if fracData.master == targetPlayerName then
            targetFraction = fracName
            targetRank = "Глава Фракции"
            break
        elseif tableHelper.containsValue(fracData.members or {}, targetPlayerName) then
            targetFraction = fracName
            targetRank = "Участник"
            break
        end
    end
    for fracName, fracData in pairs(rpgData.fractions or {}) do
        if fracData.master == playerName then
            playerFraction = fracName
            playerRank = "Глава Фракции"
            break
        elseif tableHelper.containsValue(fracData.members or {}, playerName) then
            playerFraction = fracName
            playerRank = "Участник"
            break
        end
    end

    local buttons = {}
    local onParty = false
    if not targetGroup or next(targetGroup) == nil then
        table.insert(buttons, "Пригласить в группу")
    else
        onParty = true
    end

    -- Кнопка «Покинуть группу», если активирующий и цель в одной группе
    if isSameGroup then
        table.insert(buttons, "Покинуть группу")
    end

    if Players[pid].data.settings.staffRank > 0 then
        table.insert(buttons, "Изменить ранг")
        table.insert(buttons, "Настроить плашку")
    end
    -- Друзья (alliedPlayers)
    local alreadyFriend = Players[pid].data.alliedPlayers
        and tableHelper.containsValue(Players[pid].data.alliedPlayers, Players[targetPid].accountName)
    if alreadyFriend then
        table.insert(buttons, "Убрать из друзей")
    else
        table.insert(buttons, "Пригласить в друзья")
    end
    -- Кнопка «Анимации» (всегда доступна)
    table.insert(buttons, "Анимации")

    table.insert(buttons, "Закрыть")

    -- Сборка сообщения
    local message = color.Yellow .. ".:[ " .. color.Vanilla .. targetName .. color.Yellow .. " ]:.\n\n"
    if targetFraction and targetFraction ~= "" then
        message = message .. color.Orange .. "Фракция: " .. color.Vanilla .. targetFraction .. "\n"
        message = message .. color.Orange .. "Ранг: " .. color.Vanilla .. (targetRank or "Участник") .. "\n"
    end
    if Players[targetPid].data.biography == nil or Players[targetPid].data.biography == "" then
        message = message .. color.Orange .. "Описание: " .. color.Vanilla .. "Не заполнено\n"
    else
        message = message .. color.Orange .. "Описание: " .. color.Vanilla .. Players[targetPid].data.biography .. "\n"
    end
    if onParty == true then
        message = message .. "\nИгрок уже в группе\n"
    end

    tes3mp.CustomMessageBox(pid, guiID.playeractivate, message, table.concat(buttons, ";"))
end

customEventHooks.registerValidator("OnPlayerDisconnect", function(eventStatus, pid)
	exitGroup(pid)
end)

local function inviteFractionMessage(pid, targetPid)
    if Players[pid] and Players[pid]:IsLoggedIn() and 
		Players[targetPid] and Players[targetPid]:IsLoggedIn() then
        local targetName = getName(targetPid)
        local inviterName = getName(pid)
        local targetInFraction = false
        for _, fracData in pairs(rpgData.fractions) do
            if fracData.master == targetName or tableHelper.containsValue(fracData.members or {}, targetName) then
                targetInFraction = true
                break
            end
        end
        if targetInFraction then
            tes3mp.MessageBox(pid, -1, "Этот игрок уже состоит во фракции")
            return false
        end
        local fractionName
        for name, fracData in pairs(rpgData.fractions) do
            if fracData.master == inviterName or tableHelper.containsValue(fracData.members or {}, inviterName) then
                fractionName = name
                break
            end
        end
        if not fractionName or fractionName == "" then
            tes3mp.MessageBox(pid, -1, "Вы не состоите во фракции")
            return false
        end
        Players[pid].data.targetPid = targetPid
        local message = trad.FractionInvitation1 .. targetName .. trad.FractionInvitation2 .. fractionName .. "?"
        tes3mp.CustomMessageBox(pid, cfg.FractionInvitationConfirm, message, trad.Choice)
        return true
    end
    return false
end

customEventHooks.registerHandler("OnGUIAction", function(eventStatus, pid, idGui, data, targetPid)
	local targetPid = Players[pid].targetPid
	if idGui == cfg.MainGUI then
		if tonumber(data) == 0 then
			exitGroup(pid)
			showMainGUI(pid)
		elseif tonumber(data) == 1 then
			local playerName = getName(pid)
			local group = getGroupData(pid)
			if next(group) == nil or playerGroup[playerName] then
				checkPlayer(pid)
			else
				local mainMenu = require("custom.playerMainMenu")
				mainMenu.Methods.showMainMenu(pid)
			end
		elseif tonumber(data) == 2 then
			local playerName = getName(pid)
			local group = getGroupData(pid)
			if next(group) == nil or playerGroup[playerName] then
				checkPlayerExit(pid)
			end
		elseif tonumber(data) == 3 then
			local mainMenu = require("custom.playerMainMenu")
			mainMenu.Methods.showMainMenu(pid)
		end
	elseif idGui == cfg.listGUI then -- Liste
		if tonumber(data) == 0 or tonumber(data) == 18446744073709551615 then
			showMainGUI(pid)
		else
			showChoiceList(pid, tonumber(data))
			showMainGUI(pid)
		end
	elseif idGui == cfg.listPlayerGUI then -- Liste
		if tonumber(data) == 0 or tonumber(data) == 18446744073709551615 then
			showMainGUI(pid)
		else
			showChoiceInvite(pid, tonumber(data))
		end
	elseif idGui == cfg.listPlayerExitGUI then -- Liste
		if tonumber(data) == 0 or tonumber(data) == 18446744073709551615 then
			showMainGUI(pid)
		else
			showChoiceExit(pid, tonumber(data))
		end
	elseif idGui == cfg.MessageInvitation then
		if tonumber(data) == 0 then
			local targetPid = Players[pid].data.targetPid
			reponseMessage(targetPid, pid)
		elseif tonumber(data) == 1 then
			--Do nothing
		end
	elseif idGui == cfg.inviteFraction then
		if Players[pid].fractionInvite then
			if tonumber(data) == 0 then -- Принятие приглашения
				local inviterPid = Players[pid].fractionInvite.inviterPid
				local fraction = Players[pid].fractionInvite.fraction
				local targetName = getName(pid)
				for fracName, fracData in pairs(rpgData.fractions) do
					if fracData.master == targetName then
						rpgData.fractions[fracName].master = nil
     			    end
    			    if fracData.members then
						rpgData.fractions[fracName].members = tableHelper.removeValue(fracData.members, targetName) or {}
    			    end
				end
				if not rpgData.fractions[fraction] then
					rpgData.fractions[fraction] = {master = nil, members = {}}
				end
				rpgData.fractions[fraction].members = rpgData.fractions[fraction].members or {}
				table.insert(rpgData.fractions[fraction].members, targetName)
				Save()
				tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Вы вступили во фракцию " .. fraction .. "!\n", false)
				if inviterPid and Players[inviterPid] and Players[inviterPid]:IsLoggedIn() then
					tes3mp.SendMessage(inviterPid, color.Red .. "[Система]: " .. color.Warning .. Players[pid].accountName .. " принял ваше приглашение во фракцию " .. fraction .. ".\n", false)
				end
			elseif tonumber(data) == 1 then -- Отклонение приглашения
				local inviterPid = Players[pid].fractionInvite.inviterPid
				if inviterPid and Players[inviterPid] and Players[inviterPid]:IsLoggedIn() then
					tes3mp.MessageBox(inviterPid, -1, Players[pid].accountName .. " отклонил ваше приглашение во фракцию")
				end
			end
			Players[pid].fractionInvite = nil	
		end
	elseif idGui == cfg.FractionInvitationConfirm then
		if tonumber(data) == 0 then
			local targetPid = Players[pid].data.targetPid
			if targetPid and Players[targetPid] and Players[targetPid]:IsLoggedIn() then
				local inviterName = getName(pid)
				local fraction
				for fracName, fracData in pairs(rpgData.fractions) do
					if fracData.master == inviterName or tableHelper.containsValue(fracData.members or {}, inviterName) then
						fraction = fracName
						break
					end
				end
				if fraction and fraction ~= "" then
					Players[targetPid].fractionInvite = {inviterPid = pid, fraction = fraction, inviterName = inviterName}
					tes3mp.CustomMessageBox(targetPid, cfg.inviteFraction, "Желаете ли вы вступить во фракцию " .. fraction .. "?", trad.Choice)
				else
					tes3mp.MessageBox(pid, -1, "Вы не состоите во фракции")
				end
			end
		end
	elseif idGui == cfg.MessageReponse then 		
		if tonumber(data) == 0 then 
			local targetPid = Players[pid].data.targetPid				
			registerGroup(targetPid, pid)					
		elseif tonumber(data) == 1 then
			--Do nothing				
		end
elseif idGui == guiID.playeractivate then
    local index = tonumber(data)
    if index == nil or index < 0 then return end
    local targetPid = Players[pid].targetPid

    -- Проверка существования цели (оригинальная)
    if targetPid == nil or not Players[targetPid] or not Players[targetPid]:IsLoggedIn() then
        tes3mp.MessageBox(pid, -1, "Ошибка: цель не найдена.")
        return
    end

    local targetGroup = getGroupData(targetPid)
    local targetInGroup = (targetGroup and next(targetGroup) ~= nil)
    local playerGroupData = getGroupData(pid)
    local isInGroup = (playerGroupData and next(playerGroupData) ~= nil)
    local isSameGroup = (isInGroup and targetGroup and playerGroupData == targetGroup)

    -- Воссоздаём список кнопок в том же порядке, что в showPlayerActivateGUI
    local buttonList = {}
    if not targetInGroup then
        table.insert(buttonList, "Пригласить в пати")
    end
    if isSameGroup then
        table.insert(buttonList, "Покинуть группу")
    end
    if Players[pid].data.settings.staffRank > 0 then
        table.insert(buttonList, "Изменить ранг")
        table.insert(buttonList, "Настроить плашку")
    end
	local alreadyFriend = Players[pid].data.alliedPlayers
	and tableHelper.containsValue(Players[pid].data.alliedPlayers, Players[targetPid].accountName)
	if alreadyFriend then
    	table.insert(buttonList, "Убрать из друзей")
	else
    	table.insert(buttonList, "Пригласить в друзья")
	end
		table.insert(buttonList, "Анимации")
    	table.insert(buttonList, "Закрыть")

    local choice = buttonList[index + 1]
    if choice == nil then return end

    if choice == "Пригласить в пати" then
        if not targetInGroup then
            inviteMessage(pid, targetPid)
        else
            tes3mp.MessageBox(pid, -1, "Этот игрок уже в команде.")
        end
    elseif choice == "Покинуть группу" then
        exitGroup(pid)   -- активатор покидает свою группу
    elseif choice == "Пригласить в друзья" then
        if BTWChat and BTWChat.inviteAlly then
            BTWChat.inviteAlly(pid, { nil, tostring(targetPid) })
        else
            tes3mp.MessageBox(pid, -1, "Модуль друзей недоступен.")
        end
    elseif choice == "Убрать из друзей" then
        if BTWChat and BTWChat.leaveTeam then
            BTWChat.leaveTeam(pid, { nil, tostring(targetPid) })
        else
        tes3mp.MessageBox(pid, -1, "Модуль друзей недоступен.")
        end
		
    elseif choice == "Анимации" then
        tes3mp.CustomMessageBox(pid, 3308, "Меню > Анимации\n\n", 
		"1-Cыграть на лютне;2-Кузнец;3-Подметать;4-Топот;5-Всмотреться;6-Сидеть на стуле;7-Болельщик;Назад;Закрыть")
    elseif choice == "Настроить плашку" then
        tes3mp.ListBox(pid, guiID.editFraction, "Выберите фракцию игроку:",
            "* Закрыть *\n* Снять плашку *\nТелванни\nРедоран\nИндорил\nХлаалу\nДрес\nШестой дом\nИмперский легион\nГильдия воров\nТрибунал\nМораг Тонг\nГильдия магов\nТемное братство\nГильдия бойцов\nКамонна тонг")
    elseif choice == "Изменить ранг" then
        local targetName = getName(targetPid)
        local isInFraction = false
        for _, fracData in pairs(rpgData.fractions or {}) do
            if fracData.master == targetName or tableHelper.containsValue(fracData.members or {}, targetName) then
                isInFraction = true
                break
            end
        end
        if isInFraction then
            tes3mp.CustomMessageBox(pid, guiID.editRank, "Выберите ранг для игрока:", "Участник;Глава фракции;Назад;Закрыть")
        else
            tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Игрок не состоит во фракции.\n", false)
        end
    end
    return customEventHooks.makeEventStatus(false, false)
	elseif idGui == guiID.editFraction then
		local targetName = getName(targetPid)
		if tonumber(data) == 1 then -- Снять плашку
			for fracName, fracData in pairs(rpgData.fractions) do
				local isMaster = (fracData.master == targetName)
				local isMember = fracData.members and tableHelper.containsValue(fracData.members, targetName)
        
				if isMaster or isMember then
					if isMaster then
						rpgData.fractions[fracName].master = nil
					end
					if isMember then
						rpgData.fractions[fracName].members = tableHelper.removeValue(fracData.members, targetName) or {}
					end
				end
			end
			Save()
			tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Роль c игрока " .. Players[targetPid].accountName .. " успешно снята.\n", false)
			tes3mp.SendMessage(targetPid, color.Red .. "[Система]:" .. color.Warning .. " С вас сняли РП-роль.\n", false)
		elseif tonumber(data) > 1 then
			local fractionMap = {
				[2] = "Телванни",
				[3] = "Редоран",
				[4] = "Индорил", 
				[5] = "Хлаалу",
				[6] = "Дрес",
				[7] = "Шестой дом",
				[8] = "Имперский легион",
				[9] = "Гильдия воров", 
				[10] = "Трибунал",
				[11] = "Мораг Тонг",
				[12] = "Гильдия магов",
				[13] = "Темное братство",
				[14] = "Гильдия бойцов",
				[15] = "Камонна тонг"
			}
			local selectedFraction = fractionMap[tonumber(data)]
			if selectedFraction then
				for fracName, fracData in pairs(rpgData.fractions) do
					if fracData.master == targetName then
						rpgData.fractions[fracName].master = nil
					end
					if fracData.members and tableHelper.containsValue(fracData.members, targetName) then
						if fracData.members then
							tableHelper.removeValue(fracData.members, targetName)
							tableHelper.cleanNils(fracData.members)
						end
					end
				end
				if not rpgData.fractions[selectedFraction] then
					rpgData.fractions[selectedFraction] = { master = nil, members = {} }
				end
				rpgData.fractions[selectedFraction].members = rpgData.fractions[selectedFraction].members or {}
				table.insert(rpgData.fractions[selectedFraction].members, targetName)
				Save()
				tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Warning .. " Фракция игрока " .. Players[targetPid].accountName .. " изменена на " .. selectedFraction .. ".\n", false)
				tes3mp.SendMessage(targetPid, color.Red .. "[Система]:" .. color.Warning .. " Поздравляем с вступлением в РП-сообщество! Ваша фракция: " .. selectedFraction .. "!\n", false)
			end	
		end
	elseif idGui == guiID.editRank then
		if Players[pid].data.settings.staffRank > 0 then
			local targetPid = Players[pid].targetPid
			if not (targetPid and Players[targetPid]) then return end
			local targetName = getName(targetPid)
			local targetFraction, isMaster
			for fracName, fracData in pairs(rpgData.fractions or {}) do
				if fracData.master == targetName then
					targetFraction = fracName
					isMaster = true
					break
				elseif tableHelper.containsValue(fracData.members or {}, targetName) then
					targetFraction = fracName
					isMaster = false
					break
				end
			end
			if tonumber(data) == 0 then -- Понизить до участника
				if isMaster and targetFraction then
					rpgData.fractions[targetFraction].master = nil
					if not rpgData.fractions[targetFraction].members then
						rpgData.fractions[targetFraction].members = {}
					end
					table.insert(rpgData.fractions[targetFraction].members, targetName)
					Save()
					tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Ранг изменен на Участник.\n", false)
					tes3mp.SendMessage(targetPid, color.Red .. "[Система]:" .. color.Warning .. " Ваш ранг изменен на Участник.\n", false)
				end
			elseif tonumber(data) == 1 then -- Повысить до мастера
				if not targetFraction or targetFraction == "" then
					return tes3mp.MessageBox(pid, -1, "Игрок не состоит во фракции!")
				end
				if rpgData.fractions[targetFraction].master and rpgData.fractions[targetFraction].master ~= targetName then
					return tes3mp.MessageBox(pid, -1, "Во фракции " .. targetFraction .. " уже есть глава: " .. rpgData.fractions[targetFraction].master)
				end
				if not rpgData.fractions[targetFraction].members then
					rpgData.fractions[targetFraction].members = {}
				end
				if not isMaster then
					tableHelper.removeValue(rpgData.fractions[targetFraction].members, targetName)
					tableHelper.cleanNils(rpgData.fractions[targetFraction].members)
				end
				rpgData.fractions[targetFraction].master = targetName
				Save()
				tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Ранг изменен на Главу Фракции.\n", false)
				tes3mp.SendMessage(targetPid, color.Red .. "[Система]:" .. color.Warning .. " Ваш ранг изменен на Главу Фракции.\n", false)
			elseif tonumber(data) == 2 then -- Назад
				jrpStatus.showPlayerActivateGUI(eventStatus, pid, targetName, targetPid)
			end
		end
    end
    return customEventHooks.makeEventStatus(false, false)
end)

function jrpStatus.OnObjectActivateValidator(eventStatus, pid, cellDescription, objects, players)
    for index = 0, tes3mp.GetObjectListSize() - 1 do
        local isObjectPlayer = tes3mp.IsObjectPlayer(index)
        if isObjectPlayer then
		    local targetPid = tes3mp.GetObjectPid(index)
            local targetName = Players[targetPid].accountName
			Players[pid].targetPid = targetPid
            jrpStatus.showPlayerActivateGUI(eventStatus, pid, targetName, targetPid)
        end
    end
end

function jrpStatus.ChatListener(pid, cmd)
    if cmd[1] == "info" then
        if cmd[2] == nil then
            local targetName = Players[pid].accountName
            local targetPid = Players[pid].pid
            jrpStatus.showPlayerActivateGUI(eventStatus, pid, targetName, targetPid)
        else
            local description = table.concat(cmd, " ", 2)
            if #description > maxdescription then
                tes3mp.SendMessage(pid, color.Red .. "[Система]:" .. color.Default .. " Описание не может превышать 1500 символов.\n", false)
            else
                Players[pid].data.biography = description
                Players[pid]:Save()
                tes3mp.SendMessage(pid, color.Green .. "[Система]:" .. color.Default .. " Описание вашего персонажа успешно обновлено.\n", false)
            end
        end
    end
end

customEventHooks.registerHandler("OnPlayerAuthentified", function(eventStatus, pid)
    local p = Players[pid]
    if p and p.data and type(p.data.btwPartyAllies) == "table" then
        local stale = {}
        for name, owned in pairs(p.data.btwPartyAllies) do
            if owned then stale[string.lower(name)] = true end
        end
        partyRemoveRows(pid, stale)
    end
	if Players[pid].allyInvitesReceived == nil then
        Players[pid].allyInvitesReceived = {}
    end
end)

Methods.OnTeamCommand = function(pid)
    return showMainGUI(pid)
end

Methods.getGroupData = function(pid)
    return getGroupData(pid)
end

customEventHooks.registerHandler("OnPlayerSendMessage", function(eventStatus, pid, message)
    if message:sub(1,1) == "/" then
        local cmdText = message:sub(2)
        local args = cmdText:split(" ")
        local cmd = args[1]
        if cmd == "p" then
            return customEventHooks.makeEventStatus(false, false)
        end
        return customEventHooks.makeEventStatus(false, false)
    end
	
    local chatType = Players[pid].chatType or "global"
    if chatType == "party" then
        local messageColor = color.LightGreen
        local customChatColor = Players[pid].data.customChatColor
        if customChatColor and customChatColor ~= "" then
            messageColor = customChatColor
        end
        local group = getGroupData(pid)
        local formattedMessage = color.Red .. "[П] " .. messageColor ..
            logicHandler.GetChatName(pid) .. ": " .. color.White .. message .. "\n"

        if group == nil or next(group) == nil then
            return tes3mp.SendMessage(pid, color.Red .. "[Система]:" ..
                   color.Warning .. " У вас нет игроков в команде!\n", false)
        else
            for memberName, _ in pairs(group) do
                local memberPid = getPidByName(memberName)
                if memberPid ~= nil and Players[memberPid]:IsLoggedIn() then
                    tes3mp.SendMessage(memberPid, formattedMessage, false)
                end
            end
        end
        return customEventHooks.makeEventStatus(false, false)
    end
end)

customCommandHooks.registerCommand("p", function(pid, cmd)
    local group = getGroupData(pid)
    if not group or tableHelper.getCount(group) < 2 then
        tes3mp.SendMessage(pid, color.Red .. "[Система]: " .. color.Warning .. "Вы не можете переключиться на командный чат, так как в вашей группе нет других игроков!\n", false)
    else
        Players[pid].chatType = "party"
        tes3mp.SendMessage(pid, color.Green .. "Вы переключились на командный чат.\n", false)
    end
end)

customEventHooks.registerValidator("OnObjectActivate", jrpStatus.OnObjectActivateValidator)
customEventHooks.registerHandler("OnObjectActivate", OnSummonActivate)
customEventHooks.registerHandler("OnPlayerDeath", OnPlayerDeath)
customCommandHooks.registerCommand("info", jrpStatus.ChatListener)

-- Party damage protection is client-side in BTWPartyRules.c at the actual
-- PlayerAttack/CastSpell receive/application points. It uses the stock PlayerAlly
-- list populated by addAlliedInGroup(); no per-hit server message is added.
-- Summon HUD data below is sent only to the summoner pid.

-- ========== BTW PARTY HUD 1.2 ================================================
-- До 3 отображаемых сопартийцев: имя + PID + HP + Magicka + Fatigue.
--
-- Protocol v3 разделяет редко меняющиеся META (состав/имя/PID) и часто
-- меняющиеся STATS. При изменении HP/MP/Fatigue имя и packed UTF-8 повторно
-- не отправляются. Это уменьшает ClientScriptGlobal payload без потери
-- отзывчивости HUD.
--
-- Собственный игрок не дублируется: его штатные HP/MP/Fatigue уже находятся
-- ниже Party HUD. Каждый клиент получает до трёх остальных членов группы.
local PARTY_HUD_PROTOCOL = 3
local PARTY_HUD_MAX = 3
local PARTY_SUMMON_MAX = 4
local PARTY_NAME_BYTES = 48
local PARTY_HUD_INTERVAL = 0.5
local PARTY_HUD_LEGACY_CHANNELS = false -- старые Hunger/Thirsty/Tired; новый DLL не требует

local partyHudTimers = {}          -- runtime-only
local partyHudLease129 = {}       -- exact player object, session and refresh deadline
local partyHudSequence129 = math.random(1, 8388607)
local function partyClock129()
    return tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart() or os.time()*1000
end
local partyHudMetaRevision = {}    -- runtime-only
local partyHudStatsRevision = {}   -- runtime-only
local partyHudLastMeta = {}        -- runtime-only
local partyHudLastStats = {}       -- runtime-only
local partySummonMetaRevision = {} -- runtime-only, sent only to the summoner
local partySummonStatsRevision = {}
local partySummonLastMeta = {}
local partySummonLastStats = {}
local partyLegacyLast = {}         -- runtime-only

local function clampPercent(current, base)
    current = tonumber(current) or 0
    base = tonumber(base) or 0
    if base <= 0 then return 0 end
    local value = math.floor((current / base) * 100 + 0.5)
    if value < 0 then value = 0 end
    if value > 100 then value = 100 end
    return value
end

local function roundStat(value)
    value = tonumber(value) or 0
    if value~=value or value<0 or value>=8000000 then return 0 end
    return math.floor(value + 0.5)
end

-- Presentation only. Use the active effects already accepted by CoreScripts.
-- One weak entry per player/actor, shared across all viewers of that actor.
local fortifyHud183=setmetatable({}, {__mode="k"})
local function effectFinite183(v)
    return type(v)=="number" and v==v and math.abs(v)<8000000
end
local function fortifyValues183(spells,now)
    local fortify,drain=0,0
    if type(spells)~="table" then return 0,0 end
    for _,instances in pairs(spells) do
        if type(instances)=="table" then
            for _,spell in pairs(instances) do
                if type(spell)=="table" and type(spell.effects)=="table" then
                    local elapsed=effectFinite183(spell.startTime) and math.max(0,now-spell.startTime) or 0
                    for _,effect in pairs(spell.effects) do
                        if type(effect)=="table" and (effect.id==80 or effect.id==18) and
                           effectFinite183(effect.magnitude) and effect.magnitude>0 and
                           effectFinite183(effect.timeLeft) and effect.timeLeft>elapsed then
                            if effect.id==80 then fortify=fortify+effect.magnitude
                            else drain=drain+effect.magnitude end
                        end
                    end
                end
            end
        end
    end
    return math.min(7999999,fortify),math.min(7999999,drain)
end
function Methods.TemporaryHealthModifier(spells,now)
    local fortify,drain=fortifyValues183(spells,now)
    return fortify-drain
end
local function fortifyFor183(owner,active,current,base,now)
    local fortify,drain=fortifyValues183(active,now)
    local modifier=fortify-drain
    local cap=math.max(0,modifier)
    local prior=fortifyHud183[owner]
    if cap<=0 or current<=0 or base<=0 then
        fortifyHud183[owner]=nil
        return 0,0
    end
    local reserve=cap
    if prior then
        reserve=math.max(0,math.min(cap,prior.reserve+cap-prior.cap))
        local delta=current-prior.current-(modifier-prior.modifier)
        reserve=reserve+math.min(0,delta)
    end
    reserve=math.min(cap,current,math.max(0,reserve,current-base))
    fortifyHud183[owner]={reserve=reserve,current=current,cap=cap,modifier=modifier}
    return roundStat(reserve),roundStat(cap)
end
local function npcPartyHealth183(object)
    local stats=object.stats or {}
    local current=roundStat(stats.healthCurrent)
    -- TES3MP serializes the current-modified cap here, including Fortify Health.
    local base=roundStat(stats.healthBase)
    local bonus,capacity=fortifyFor183(object,object.spellsActive,current,base,os.time())
    return current,base,bonus,capacity
end

local function statsForPid(pid)
    if not pid or not Players[pid] or not Players[pid]:IsLoggedIn() then return nil end
    local hpc, hpm = roundStat(tes3mp.GetHealthCurrent(pid)), roundStat(tes3mp.GetHealthBase(pid))
    local mpc, mpm = roundStat(tes3mp.GetMagickaCurrent(pid)), roundStat(tes3mp.GetMagickaBase(pid))
    local fpc, fpm = roundStat(tes3mp.GetFatigueCurrent(pid)), roundStat(tes3mp.GetFatigueBase(pid))
    local p=Players[pid]
    local bonus,capacity=fortifyFor183(p,p.data and p.data.spellsActive,hpc,hpm,os.time())
    return {
        hp = clampPercent(hpc, hpm), mp = clampPercent(mpc, mpm), fp = clampPercent(fpc, fpm),
        hpc = hpc, hpm = hpm, mpc = mpc, mpm = mpm, fpc = fpc, fpm = fpm, hpb = bonus, hpx = capacity
    }
end

local function safeDisplayName(pid)
    local ok, value = pcall(tes3mp.GetName, pid)
    if ok and value and value ~= "" then return tostring(value) end
    if Players[pid] and Players[pid].name and Players[pid].name ~= "" then return tostring(Players[pid].name) end
    if Players[pid] and Players[pid].accountName then return tostring(Players[pid].accountName) end
    return "Игрок"
end

local function addPartyGlobal(name, value)
    tes3mp.AddClientGlobalInteger("btw_p_" .. name, math.floor(tonumber(value) or 0), 1)
end

local function addSummonGlobal(name, value)
    tes3mp.AddClientGlobalInteger("btw_s_" .. name, math.floor(tonumber(value) or 0), 1)
end

local function trimUtf8Bytes(text, maxBytes)
    text = tostring(text or "")
    if #text <= maxBytes then return text end
    local cut = maxBytes + 1
    while cut > 1 do
        local b = text:byte(cut)
        if not b or b < 128 or b >= 192 then break end
        cut = cut - 1
    end
    return text:sub(1, cut - 1)
end

local function addPackedPartyName(slot, text)
    text = trimUtf8Bytes(text, PARTY_NAME_BYTES)
    addPartyGlobal("n" .. slot .. "l", #text)
    local outSlot = 1
    for i = 1, #text, 3 do
        local a, b, c = string.byte(text, i, i + 2)
        local value = (a or 0) + (b or 0) * 256 + (c or 0) * 65536
        addPartyGlobal("n" .. slot .. "_" .. outSlot, value)
        outSlot = outSlot + 1
    end
end

local function addPackedSummonName(slot, text)
    text = trimUtf8Bytes(text, PARTY_NAME_BYTES)
    addSummonGlobal("n" .. slot .. "l", #text)
    local outSlot = 1
    for i = 1, #text, 3 do
        local a, b, c = string.byte(text, i, i + 2)
        local value = (a or 0) + (b or 0) * 256 + (c or 0) * 65536
        addSummonGlobal("n" .. slot .. "_" .. outSlot, value)
        outSlot = outSlot + 1
    end
end

local function collectOnlineCompanions(pid)
    local group = getGroupData(pid)
    if not group or next(group) == nil then return {} end
    local candidates = {}
    -- GetPlayerByName loads a player file for offline names. The HUD timer
    -- must never touch disk; sort only the online members of this group.
    for targetPid, p in pairs(Players) do
        if targetPid~=pid and p.accountName and p:IsLoggedIn() then
            local key=string.lower(p.accountName)
            if group[key] then candidates[#candidates+1]={key=key,pid=targetPid} end
        end
    end
    table.sort(candidates,function(a,b)
        if a.key==b.key then return a.pid<b.pid end
        return a.key<b.key
    end)
    local out = {}
    for i = 1, math.min(#candidates, PARTY_HUD_MAX) do
        local targetPid=candidates[i].pid
        local stats=statsForPid(targetPid)
        if stats then
            stats.pid=targetPid;stats.name=safeDisplayName(targetPid)
            out[#out+1]=stats
        end
    end
    return out
end

-- Призывы остаются локальными для призывателя: источник -- уже существующий
-- Players[pid].summons + ActorStatsDynamic в LoadedCells. Данные HUD отправляются
-- только этому pid; другим членам группы summon-канал не рассылается.
local function findLoadedSummonData(pid, uniqueIndex)
    local player = Players[pid]
    if not player or not player.cellsLoaded then return nil end
    for _, cellDescription in pairs(player.cellsLoaded) do
        local cell = LoadedCells[cellDescription]
        if cell and cell.data and cell.data.objectData then
            local object = cell.data.objectData[uniqueIndex]
            if object then return object end
        end
    end
    return nil
end

local function collectOwnSummons(pid)
    local player = Players[pid]
    if not player or not player.summons then return {} end
    local ids = {}
    for uniqueIndex, _ in pairs(player.summons) do table.insert(ids, tostring(uniqueIndex)) end
    table.sort(ids)

    local out = {}
    for _, uniqueIndex in ipairs(ids) do
        if #out >= PARTY_SUMMON_MAX then break end
        local object = findLoadedSummonData(pid, uniqueIndex)
        if object then
            local hpc,hpm,bonus,capacity=npcPartyHealth183(object)
            local refId = object.refId or player.summons[uniqueIndex] or uniqueIndex
            table.insert(out, {name = tostring(refId), hpc = hpc, hpm = hpm, hpb = bonus, hpx = capacity})
        end
    end
    return out
end

local function summonMetaKey(summons)
    local t = { tostring(#summons) }
    for i = 1, PARTY_SUMMON_MAX do
        local p = summons[i]
        t[#t + 1] = p and tostring(p.name) or "-"
    end
    return table.concat(t, ";")
end

local function summonStatsKey(summons)
    local t = {}
    for i = 1, PARTY_SUMMON_MAX do
        local p = summons[i]
        t[#t + 1] = p and (table.concat({p.hpc,p.hpm,p.hpb,p.hpx},"|")) or "-"
    end
    return table.concat(t, ";")
end

local function sendSummonMeta(summons)
    addSummonGlobal("count", #summons)
    for slot = 1, PARTY_SUMMON_MAX do
        local p = summons[slot]
        if p then
            addSummonGlobal("a" .. slot, 1)
            addPackedSummonName(slot, p.name)
        else
            addSummonGlobal("a" .. slot, 0)
            addPackedSummonName(slot, "")
        end
    end
end

local function sendSummonStats(summons)
    for slot = 1, PARTY_SUMMON_MAX do
        local p = summons[slot]
        addSummonGlobal("hpc" .. slot, p and p.hpc or 0)
        addSummonGlobal("hpm" .. slot, p and p.hpm or 0)
        addSummonGlobal("hpb" .. slot, p and p.hpb or 0)
        addSummonGlobal("hpx" .. slot, p and p.hpx or 0)
    end
end

-- Совместимый визуальный канал старых трёх индикаторов EXE.
local function legacyNeedFromHp(hp)
    return math.floor((100 - (tonumber(hp) or 0)) / 2.1)
end

local function updateLegacyPartyChannels(pid, companions)
    if not PARTY_HUD_LEGACY_CHANNELS then return end
    local values = {100, 100, 100}
    for i = 1, math.min(#companions, 3) do values[i] = legacyNeedFromHp(companions[i].hp) end
    local old = partyLegacyLast[pid]
    if old and old[1] == values[1] and old[2] == values[2] and old[3] == values[3] then return end
    partyLegacyLast[pid] = values
    logicHandler.RunConsoleCommandOnPlayer(pid, "set Hunger to " .. values[1], false)
    logicHandler.RunConsoleCommandOnPlayer(pid, "set Thirsty to " .. values[2], false)
    logicHandler.RunConsoleCommandOnPlayer(pid, "set Tired to " .. values[3], false)
end

local function partyMetaKey(companions)
    local t = { tostring(#companions) }
    for i = 1, PARTY_HUD_MAX do
        local p = companions[i]
        if p then
            t[#t + 1] = tostring(p.pid) .. "|" .. tostring(p.name)
        else
            t[#t + 1] = "-"
        end
    end
    return table.concat(t, ";")
end

local function partyStatsKey(companions)
    local t = {}
    for i = 1, PARTY_HUD_MAX do
        local p = companions[i]
        if p then
            t[#t + 1] = table.concat({
                tostring(p.hpc), tostring(p.hpm), tostring(p.mpc), tostring(p.mpm),
                tostring(p.fpc), tostring(p.fpm), tostring(p.hpb), tostring(p.hpx)
            }, "|")
        else
            t[#t + 1] = "-"
        end
    end
    return table.concat(t, ";")
end

-- RC126: optional extensions of the existing private PartyHUD packet.
-- No polling of the whole actor list and no new commands/client reports.
local partyExtra126 = {positions={}, fights={}, last={}, rev={}}
do
    local X = partyExtra126
    local maxTargets, ttl = 12, 8
    local function online(pid)
        return type(pid)=="number" and Players[pid] and Players[pid]:IsLoggedIn()
    end
    local function finite(v)
        return type(v)=="number" and v==v and math.abs(v)<8000000
    end
    local function exterior(cell)
        if type(cell)~="string" then return false end
        return cell:match("^%-?%d+,%s*%-?%d+$")~=nil
    end
    local function rememberPosition(pid,x,y)
        if finite(x) and finite(y) then
            x,y=math.floor(x/32+.5)*32,math.floor(y/32+.5)*32
            X.positions[pid]={player=Players[pid],x=x,y=y}
            return x,y
        end
    end
    local function position(pid)
        if not online(pid) then return 0,0,0 end
        local cell=tes3mp.GetCell(pid)
        if exterior(cell) then
            local x,y=rememberPosition(pid,tes3mp.GetPosX(pid),tes3mp.GetPosY(pid))
            if x then return 1,x,y end
        end
        local p=X.positions[pid]
        if p and p.player==Players[pid] then return 2,p.x,p.y end
        return 0,0,0
    end
    local function actor(cell,id)
        local c=LoadedCells and LoadedCells[cell]
        local o=c and c.data and c.data.objectData and c.data.objectData[id]
        return o and type(o.refId)=="string" and o or nil
    end
    local function remember(source,cell,uid,target)
        if not online(source) or type(cell)~="string" or tes3mp.GetCell(source)~=cell then return end
        local group=getGroupData(source)
        if not group or not next(group) then return end
        if target~=nil then
            if not online(target) or target==source or group[getName(target)] or tes3mp.GetCell(target)~=cell then return end
        elseif type(uid)~="string" or not uid:match("^%d+%-%d+$") or not actor(cell,uid) then return end
        local old=X.fights[source]
        if not old or old.player~=Players[source] or old.cell~=cell then old={player=Players[source],cell=cell,rows={}};X.fights[source]=old end
        local key=target~=nil and ("p:"..target) or ("a:"..uid)
        local rows=old.rows
        for i=#rows,1,-1 do if rows[i].key==key then table.remove(rows,i);break end end
        if #rows>=maxTargets then table.remove(rows,1) end
        rows[#rows+1]={key=key,at=os.time(),uid=uid,target=target,player=target~=nil and Players[target] or nil}
    end
    local function good(status)
        return not status or (not status.btwSecurityBlocked and status.validDefaultHandler~=false and status.validCustomHandlers~=false)
    end
    customEventHooks.registerHandler("OnPlayerCellChange",function(status,pid,packet,previous)
        if not good(status) or not online(pid) or not packet or not packet.location then return end
        local current=packet.location.cell
        if exterior(current) then position(pid)
        elseif exterior(previous) and tes3mp.GetPreviousCellPosX and tes3mp.GetPreviousCellPosY then
            rememberPosition(pid,tes3mp.GetPreviousCellPosX(pid),tes3mp.GetPreviousCellPosY(pid))
        end
    end)
    customEventHooks.registerHandler("OnObjectHit",function(status,pid,cell,objects,targetPlayers)
        if not good(status) then return end
        for uid,o in pairs(objects or {}) do
            if o.hit and o.hit.success and o.hittingPid==pid then remember(pid,cell,uid,nil) end
        end
        for target,o in pairs(targetPlayers or {}) do
            if o.hit and o.hit.success and (o.hittingPid==pid or target==pid) then remember(o.hittingPid,cell,nil,target) end
        end
    end)
    local hostile={[14]=true,[15]=true,[16]=true,[17]=true,[18]=true,[19]=true,[20]=true,[21]=true,[22]=true,[23]=true,[24]=true,[25]=true,[26]=true,[27]=true,[28]=true,[29]=true,[30]=true,[31]=true,[32]=true,[33]=true,[34]=true,[35]=true,[36]=true,[45]=true,[46]=true,[47]=true,[48]=true,[49]=true,[50]=true,[51]=true,[52]=true,[53]=true,[54]=true,[58]=true}
    local function spells(cell,spellsActive,uid,target)
        for _,instances in pairs(spellsActive or {}) do for _,s in pairs(instances) do
            if s.caster and s.caster.pid~=nil then
                for _,e in pairs(s.effects or {}) do
                    if hostile[e.id] and finite(e.magnitude) and e.magnitude>=0 then remember(s.caster.pid,cell,uid,target);break end
                end
            end
        end end
    end
    customEventHooks.registerHandler("OnActorSpellsActive",function(status,_,cell,actors)
        if not good(status) then return end
        for uid,a in pairs(actors or {}) do
            if a.spellActiveChangesAction==enumerations.spellbook.ADD then spells(cell,a.spellsActive,uid,nil) end
        end
    end)
    customEventHooks.registerHandler("OnPlayerSpellsActive",function(status,pid,packet)
        if good(status) and packet and packet.action==enumerations.spellbook.ADD then spells(tes3mp.GetCell(pid),packet.spellsActive,nil,pid) end
    end)
    function X.snapshot(pid,companions)
        local maps, targets, known = {}, {}, {}
        local mapKey, targetKey = {}, {}
        local group=getGroupData(pid) or {}
        local now=os.time()
        for i=(#companions>0 and 0 or 1),#companions do
            local member=companions[i] and companions[i].pid or pid
            if i>0 then
                local mode,x,y=position(member)
                maps[i]={mode,x,y}
                mapKey[i]=mode..":"..x..":"..y
            end
            local f=X.fights[member]
            if f and f.player==Players[member] and f.cell==tes3mp.GetCell(member) then
                for j=#f.rows,1,-1 do
                    local r=f.rows[j]
                    if now-r.at>=ttl then table.remove(f.rows,j)
                    else
                        local key=f.cell.."|"..r.key
                        if not known[key] then
                            local name,cur,base,bonus,capacity
                            if r.target~=nil then
                                if online(r.target) and Players[r.target]==r.player and not group[getName(r.target)] and tes3mp.GetCell(r.target)==f.cell then
                                    local p=statsForPid(r.target)
                                    if p then name=safeDisplayName(r.target);cur,base,bonus,capacity=p.hpc,p.hpm,p.hpb,p.hpx end
                                end
                            else
                                local o=actor(f.cell,r.uid)
                                if o and o.stats then
                                    name=o.name or o.refId;cur,base,bonus,capacity=npcPartyHealth183(o)
                                end
                            end
                            if name and cur>0 and base>0 then
                                targets[#targets+1]={key=key,name=trimUtf8Bytes(name,PARTY_NAME_BYTES),cur=cur,base=base,hpb=bonus,hpx=capacity,at=r.at}
                                known[key]=true
                            end
                        end
                    end
                end
            end
        end
        table.sort(targets,function(a,b)if a.at==b.at then return a.key<b.key end return a.at>b.at end)
        while #targets>maxTargets do table.remove(targets) end
        for i,t in ipairs(targets) do targetKey[i]=t.key..":"..t.name..":"..t.cur..":"..t.base..":"..t.hpb..":"..t.hpx end
        return maps,targets,table.concat(mapKey,";"),table.concat(targetKey,";")
    end
    local function packed(slot,text)
        addPartyGlobal("tn"..slot.."l",#text)
        for i=1,#text,3 do
            local a,b,c=string.byte(text,i,i+2)
            addPartyGlobal("tn"..slot.."_"..math.floor((i+2)/3),(a or 0)+(b or 0)*256+(c or 0)*65536)
        end
    end
    function X.publish(pid,maps,targets,mapKey,targetKey,mapChanged,targetChanged,force)
        local old=X.last[pid] or {};X.last[pid]=old
        local rev=X.rev[pid] or {0,0};X.rev[pid]=rev
        if mapChanged then
            for i=1,PARTY_HUD_MAX do
                local p=maps[i] or {0,0,0}
                addPartyGlobal("wm"..i,p[1]);addPartyGlobal("wx"..i,p[2]);addPartyGlobal("wy"..i,p[3])
            end
            old.map=mapKey;rev[1]=rev[1]%8388607+1;addPartyGlobal("maprev",rev[1])
        end
        if targetChanged then
            addPartyGlobal("tcount",#targets)
            local names=old.names or {}
            for i,t in ipairs(targets) do
                addPartyGlobal("th"..i,t.cur);addPartyGlobal("tm"..i,t.base)
                addPartyGlobal("tb"..i,t.hpb);addPartyGlobal("tx"..i,t.hpx)
                if force or names[i]~=t.name then packed(i,t.name);names[i]=t.name end
            end
            for i=#targets+1,#names do names[i]=nil end
            old.names=names
            old.targets=targetKey;rev[2]=rev[2]%8388607+1;addPartyGlobal("targetsrev",rev[2])
        end
    end
end

local function syncPartyHud(pid, force)
    if not pid or not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    local companions = collectOnlineCompanions(pid)
    local summons = collectOwnSummons(pid)
    updateLegacyPartyChannels(pid, companions)

    local lease=partyHudLease129[pid]
    local stamp=partyClock129()
    -- Rare private keyframe heals cleared client globals without broadcasting.
    -- The ordinary half-second timer still sends only changes.
    local keyframe=force or (lease and #companions>0 and stamp>=lease.refresh)
    if keyframe and lease then lease.refresh=stamp+8000 end
    local metaKey = partyMetaKey(companions)
    local statsKey = partyStatsKey(companions)
    local summonMeta = summonMetaKey(summons)
    local summonStats = summonStatsKey(summons)
    local metaChanged = keyframe or partyHudLastMeta[pid] ~= metaKey
    local statsChanged = keyframe or partyHudLastStats[pid] ~= statsKey
    local summonMetaChanged = force or partySummonLastMeta[pid] ~= summonMeta
    local summonStatsChanged = force or partySummonLastStats[pid] ~= summonStats

    -- Новый/сменившийся слот всегда получает и свежие stats.
    if metaChanged then statsChanged = true end
    if summonMetaChanged then summonStatsChanged = true end
    local maps,targets,mapKey,targetKey=partyExtra126.snapshot(pid,companions)
    local extraLast=partyExtra126.last[pid] or {}
    local mapChanged=force or metaChanged or extraLast.map~=mapKey
    local targetChanged=force or metaChanged or extraLast.targets~=targetKey
    if not metaChanged and not statsChanged and not summonMetaChanged and not summonStatsChanged and not mapChanged and not targetChanged then return end

    tes3mp.ClearClientGlobals()
    addPartyGlobal("proto", PARTY_HUD_PROTOCOL)
    addPartyGlobal("hpfx", 1)
    addPartyGlobal("count", #companions)
    if lease then addPartyGlobal("session",lease.sequence) end

    if metaChanged then
        partyHudLastMeta[pid] = metaKey
        partyHudMetaRevision[pid] = (partyHudMetaRevision[pid] or 0)%8388607+1
        addPartyGlobal("meta", partyHudMetaRevision[pid])

        for slot = 1, PARTY_HUD_MAX do
            local p = companions[slot]
            if p then
                addPartyGlobal("a" .. slot, 1)
                addPartyGlobal("pid" .. slot, p.pid)
                addPackedPartyName(slot, p.name)
            else
                addPartyGlobal("a" .. slot, 0)
                addPartyGlobal("pid" .. slot, -1)
                addPackedPartyName(slot, "")
            end
        end
    end

    if statsChanged then
        partyHudLastStats[pid] = statsKey
        partyHudStatsRevision[pid] = (partyHudStatsRevision[pid] or 0)%8388607+1
        addPartyGlobal("stats", partyHudStatsRevision[pid])

        for slot = 1, PARTY_HUD_MAX do
            local p = companions[slot]
            if p then
                addPartyGlobal("hpc" .. slot, p.hpc)
                addPartyGlobal("hpm" .. slot, p.hpm)
                addPartyGlobal("hpb" .. slot, p.hpb)
                addPartyGlobal("hpx" .. slot, p.hpx)
                addPartyGlobal("mpc" .. slot, p.mpc)
                addPartyGlobal("mpm" .. slot, p.mpm)
                addPartyGlobal("fpc" .. slot, p.fpc)
                addPartyGlobal("fpm" .. slot, p.fpm)
            else
                addPartyGlobal("hpc" .. slot, 0)
                addPartyGlobal("hpm" .. slot, 0)
                addPartyGlobal("hpb" .. slot, 0)
                addPartyGlobal("hpx" .. slot, 0)
                addPartyGlobal("mpc" .. slot, 0)
                addPartyGlobal("mpm" .. slot, 0)
                addPartyGlobal("fpc" .. slot, 0)
                addPartyGlobal("fpm" .. slot, 0)
            end
        end
    end

    if summonMetaChanged then
        partySummonLastMeta[pid] = summonMeta
        partySummonMetaRevision[pid] = (partySummonMetaRevision[pid] or 0) + 1
        addSummonGlobal("meta", partySummonMetaRevision[pid])
        sendSummonMeta(summons)
    end

    if summonStatsChanged then
        partySummonLastStats[pid] = summonStats
        partySummonStatsRevision[pid] = (partySummonStatsRevision[pid] or 0) + 1
        addSummonGlobal("stats", partySummonStatsRevision[pid])
        sendSummonStats(summons)
    end

    partyExtra126.publish(pid,maps,targets,mapKey,targetKey,mapChanged,targetChanged,keyframe)
    tes3mp.SendClientScriptGlobal(pid, false, false)
end

local function retirePartyTimer230(pid)
    local id=partyHudTimers[pid]
    if id~=nil then
        local runtime=rawget(_G,"BTWTimerCompat230")
        if runtime then runtime.Retire(id) elseif tes3mp.StopTimer then pcall(tes3mp.StopTimer,id) end
    end
    partyHudTimers[pid]=nil
end
function BTWPartyHUDDisplay(pid)
    if not pid then return end
    if not Players[pid] or not Players[pid]:IsLoggedIn() then
        retirePartyTimer230(pid)
        partyHudLease129[pid] = nil
        partyHudMetaRevision[pid] = nil
        partyHudStatsRevision[pid] = nil
        partyHudLastMeta[pid] = nil
        partyHudLastStats[pid] = nil
        partySummonMetaRevision[pid] = nil
        partySummonStatsRevision[pid] = nil
        partySummonLastMeta[pid] = nil
        partySummonLastStats[pid] = nil
        partyLegacyLast[pid] = nil
        return
    end
    syncPartyHud(pid, false)
    local timerId = partyHudTimers[pid]
    if timerId then tes3mp.RestartTimer(timerId, time.seconds(PARTY_HUD_INTERVAL)) end
end

local function startPartyHud(pid)
    local p=Players[pid]
    if not p or not p:IsLoggedIn() then return end
    local active=partyHudLease129[pid]
    if active and active.player==p and partyHudTimers[pid]~=nil then return end
    partyHudSequence129=partyHudSequence129%8388607+1
    partyHudLease129[pid]={player=p,sequence=partyHudSequence129,refresh=0}
    retirePartyTimer230(pid)
    partyHudMetaRevision[pid] = 0
    partyHudStatsRevision[pid] = 0
    partyHudLastMeta[pid] = nil
    partyHudLastStats[pid] = nil
    partySummonMetaRevision[pid] = 0
    partySummonStatsRevision[pid] = 0
    partySummonLastMeta[pid] = nil
    partySummonLastStats[pid] = nil
    partyLegacyLast[pid] = nil

    syncPartyHud(pid, true)

    local timerId = tes3mp.CreateTimerEx("BTWPartyHUDDisplay", time.seconds(PARTY_HUD_INTERVAL), "i", pid)
    if type(timerId)=="number" and timerId>=0 then
        partyHudTimers[pid] = timerId
        tes3mp.StartTimer(timerId)
    end
end

local function startPartyOnLogin129(status,pid)
    if status and (status.validDefaultHandler==false or status.validCustomHandlers==false) then return end
    startPartyHud(pid)
end
customEventHooks.registerHandler("OnPlayerFinishLogin",startPartyOnLogin129)
customEventHooks.registerHandler("OnPlayerAuthentified",startPartyOnLogin129)
customEventHooks.registerHandler("OnPlayerEndCharGen",startPartyOnLogin129)

customEventHooks.registerValidator("OnPlayerDisconnect", function(eventStatus, pid)
    retirePartyTimer230(pid)
    partyHudLease129[pid] = nil
    partyHudMetaRevision[pid] = nil
    partyHudStatsRevision[pid] = nil
    partyHudLastMeta[pid] = nil
    partyHudLastStats[pid] = nil
    partySummonMetaRevision[pid] = nil
    partySummonStatsRevision[pid] = nil
    partySummonLastMeta[pid] = nil
    partySummonLastStats[pid] = nil
    partyExtra126.positions[pid]=nil;partyExtra126.fights[pid]=nil
    partyExtra126.last[pid]=nil;partyExtra126.rev[pid]=nil
    partyLegacyLast[pid] = nil
end)

Methods.SyncPartyHud = function(pid) syncPartyHud(pid, true) end
-- ========== КОНЕЦ BTW PARTY HUD ============================================

return Methods
