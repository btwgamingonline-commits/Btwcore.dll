local scriptConfig = {}

scriptConfig.useBleedout = true
scriptConfig.bleedoutTime = 20

-- "cell" - Sends the message to anyone who has the cell loaded | "server" - Sends the message to everyone on the server | "none" - Sends the message to nobody else
scriptConfig.playerDownedAnnounceRadius = "cell"
scriptConfig.reviveAnnounceRadius = "cell"
scriptConfig.playerDiedAnnounceRadius = "cell"

-- "set" - Set the stat to a fixed number () | "preserve" - keeps the value as it is | "percent" - Set the stat to be a % of its maximum
-- Note for preserve: 
scriptConfig.revivedHealthMode = "percent"
scriptConfig.revivedMagickaMode = "preserve"
scriptConfig.revivedFatigueMode = "set"
-- The following are the numbers used if the revive mode is set to "set"
scriptConfig.setModeHealth = 10 -- Obviously, don't use 0 here or they'll be dead...
scriptConfig.setModeMagicka = 0
scriptConfig.setModeFatigue = 0
-- The following are the modifiers used if the revive mode is set to "percent"
-- 0.1 represents 10%. 1 represents 100%
scriptConfig.percentModeHealth = 0.1      -- Базовый процент (если у воскрешающего нет заклинания HEAL) – НО теперь без HEAL воскрешать нельзя
scriptConfig.percentModeMagicka = 0.1
scriptConfig.percentModeFatigue = 0.1

-- The following are for the custom player markers
-- Currently, if a player is downed in a separate cell, players entering the cell won't see the corpse
-- Using this option, a marker will be created that players can activate instead.
scriptConfig.useMarkers = true
scriptConfig.markerModel = "o/contain_corpse20.nif"
scriptConfig.baseObjectType = "miscellaneous"
scriptConfig.recordRefId = "kanarevivemarker"

-- Set the following to true when running a permadeath server to allow players to be downed instead of dying.
scriptConfig.allowReviveWithPermadeath = true

-- ========== НОВЫЙ БЛОК: НАСТРОЙКИ ЗАКЛИНАНИЙ HEAL ==========
-- Таблица бонусов от заклинаний HEAL (чем выше tier, тем больше % здоровья при воскрешении)
-- ID заклинаний нужно заменить на реальные ID из вашего сервера
local healTierBonuses = {
    ["o_healpower_i"] = 0.1,   -- 10% от максимального здоровья
    ["o_healpower_ii"] = 0.2,   -- 20%
    ["o_healpower_iii"] = 0.3,   -- 30%
    ["o_healpower_iv"] = 0.4,   -- 40%
    ["o_healpower_v"] = 0.5    -- 50%
}
-- ============================================================

local lang = {
	["awaitingReviveMessage"] = "Вы истекаете кровью.",
	["awaitingReviveOtherMessage"] = "%name повержен! Нужен целитель для воскрешения.",
	["bleedingOutMessage"] = "У вас осталось %seconds секунд, прежде чем вы истечёте кровью.",
	["giveInPrompt"] = "Введите /die, чтобы сдаться.",
	["revivedReceiveMessage"] = "Вас воскресил %name.",
	["revivedGiveMessage"] = "Вы воскресили %name.",
	["revivedOtherMessage"] = "%receive был воскрешён %give.",
	["bleedoutPlayerMessage"] = "Вы погибли от потери крови.",
	["bleedoutOtherMessage"] = "%name истёк кровью.",
	["defaultSuicide"] = "%name совершил самоубийство.",
	["defaultKilledByPlayer"] = "%name был убит игроком %killer.",
	["defaultKilledByOther"] = "%name был убит %killer.",
	["defaultPermanentDeath"] = "Вы погибли окончательно.",
	["reviveMarkerName"] = "Тело игрока - активируйте для воскрешения!",
	["noHealSpell"] = "Воскрашать может только Целитель!",
}

---------------------------------------------------------------------------------------
local HealMethod = {}
local bleedoutTimers, bleedoutOwners = {}, {}
local function stopBleedout(pid)
    if bleedoutTimers[pid] ~= nil then
        local runtime=rawget(_G,"BTWTimerCompat230")
        if runtime then runtime.Retire(bleedoutTimers[pid]) elseif tes3mp.StopTimer then tes3mp.StopTimer(bleedoutTimers[pid]) end
        bleedoutTimers[pid]=nil
    end
    bleedoutOwners[pid] = nil
end

HealMethod.GetLangText = function(key, data)
    data = data or {}
	local function replacer(wildcard)
		if data[wildcard] then
			return data[wildcard]
		else
			return ""
		end
	end
	
	local text = lang[key] or ""
	text = text:gsub("%%(%w+)", replacer)
	
	return text
end

---------------------------------------------------------------------------------------
local reviveMarkers = {}
local pidMarkerLookup = {}

HealMethod.CreateReviveMarker = function(pid)
	local playerName = Players[pid].name
	local cellDescription = Players[pid].data.location.cell
	local location = {
		posX = tes3mp.GetPosX(pid),
		posY = tes3mp.GetPosY(pid),
		posZ = tes3mp.GetPosZ(pid) + 10,
		rotX = 0,
		rotY = 0,
		rotZ = tes3mp.GetRotZ(pid)
	}
	
	-- Create the marker
	local useTemporaryLoad = false
	if LoadedCells[cellDescription] == nil then
		logicHandler.LoadCell(cellDescription)
		useTemporaryLoad = true
	end
	
	local objData = { refId = scriptConfig.recordRefId, count = 1, charge = -1, enchantmentCharge = -1, soul = -1}
	local uniqueIndex = logicHandler.CreateObjectAtLocation(cellDescription, location, objData, "place")
	
	if useTemporaryLoad then
		logicHandler.UnloadCell(cellDescription)
	end
	
	reviveMarkers[uniqueIndex] = {playerName = Players[pid].name, cellDescription = cellDescription, pid = pid}
	pidMarkerLookup[pid] = uniqueIndex
	
	-- Delete the marker for the downed player, and anyone who was in the cell
	for pid, player in pairs(Players) do
		if tes3mp.GetCell(pid) == cellDescription then
			logicHandler.DeleteObjectForPlayer(pid, cellDescription, uniqueIndex)
		end
	end
	
	-- A little bit extra to maybe ensure that the player whose marker it is doesn't see it
	logicHandler.DeleteObjectForPlayer(pid, cellDescription, uniqueIndex)
end

HealMethod.RemoveReviveMarker = function(uniqueIndex, cellDescriptionGiven)
	if uniqueIndex then
		local useTemporaryLoad = false
		
		local cellDescription
		-- The OnObjectActivate call for this function provides a cell description in case the revive marker is from an old session
		-- Use that if provided, otherwise it's safe to get it from looking up its information
		if not cellDescriptionGiven then
			local marker = reviveMarkers[uniqueIndex]
            if not marker then return end
            cellDescription = marker.cellDescription
		else
			cellDescription = cellDescriptionGiven
		end
		
		if LoadedCells[cellDescription] == nil then
			logicHandler.LoadCell(cellDescription)
			useTemporaryLoad = true
		end
		
		logicHandler.DeleteObjectForEveryone(cellDescription, uniqueIndex)
		LoadedCells[cellDescription]:DeleteObjectData(uniqueIndex)
		
		if useTemporaryLoad then
			logicHandler.UnloadCell(cellDescription)
		end
		
		if reviveMarkers[uniqueIndex] then
			pidMarkerLookup[reviveMarkers[uniqueIndex].pid] = nil
		end
		
		reviveMarkers[uniqueIndex] = nil
	end
end

HealMethod.SendMessageToAllWithCellLoaded = function(cellDescription, message, exceptionPids)
	for pid, player in pairs(Players) do
		if tableHelper.containsValue(player.cellsLoaded, cellDescription) and not tableHelper.containsValue(exceptionPids or {}, pid) then
			tes3mp.SendMessage(pid, color.SkyBlue .. message .. color.Default .. "\n")
		end
	end
end

HealMethod.SendMessageToAllOnServer = function(message, exceptionPids)
	for pid, player in pairs(Players) do
		if not tableHelper.containsValue(exceptionPids or {}, pid) then
			tes3mp.SendMessage(pid, color.SkyBlue .. message .. color.Default .. "\n")
		end
	end
end

HealMethod.IsPlayerDowned = function(pid)
	if Players[pid] ~= nil then
			return Players[pid].data.customVariables.isDowned or false
	else
			return false
	end
end

HealMethod.CanRevivePlayer = function(pid)
	if Players[pid] ~= nil then
		return not Players[pid].data.customVariables.cannotRevive
	else
		return false
	end
end

-- ========== ФУНКЦИЯ ПРОВЕРКИ НАЛИЧИЯ ЗАКЛИНАНИЯ HEAL ==========
-- Возвращает процент восстановления здоровья, если у игрока есть хотя бы одно заклинание HEAL.
-- Если заклинаний нет – возвращает nil.
HealMethod.GetHealRevivePercent = function(reviverPid)
    local player = Players[reviverPid]
    if not player or not player.data or not player.data.spellbook then
        return nil
    end
    
    local spellbook = player.data.spellbook
    local bestPercent = nil
    
    for spellId, percent in pairs(healTierBonuses) do
        if tableHelper.containsValue(spellbook, spellId) then
            if bestPercent == nil or percent > bestPercent then
                bestPercent = percent
            end
        end
    end
    
    return bestPercent
end
-- =========================================================================

HealMethod.OnPlayerRevive = function(downedPid, reviverPid)
	-- Проверяем, есть ли у воскрешающего заклинание HEAL
	local healPercent = HealMethod.GetHealRevivePercent(reviverPid)
	if healPercent == nil then
		-- Нет права на воскрешение
		tes3mp.SendMessage(reviverPid, color.SkyBlue .. HealMethod.GetLangText("noHealSpell") .. color.Default .. "\n")
		return
	end
	
	-- Time to do all the configured stat stuff...
	local healthCurrent = tes3mp.GetHealthCurrent(downedPid)
	local healthBase = Players[downedPid].data.stats.healthBase --We'll use this value instead so we avoid that setting-to-1 bug
	local fatigueCurrent = tes3mp.GetFatigueCurrent(downedPid)
	local fatigueBase = tes3mp.GetFatigueBase(downedPid)
	local magickaCurrent = tes3mp.GetMagickaCurrent(downedPid)
	local magickaBase = tes3mp.GetMagickaBase(downedPid)
	
	local newHealth, newMagicka, newFatigue
	
	-- Health (с учётом заклинания HEAL у воскрешающего)
	if scriptConfig.revivedHealthMode == "set" then
		newHealth = scriptConfig.setModeHealth
	elseif scriptConfig.revivedHealthMode == "preserve" then
		-- Health can't be preserved, so set it to 1 instead
		newHealth = 1
	else -- percent
		newHealth = math.floor((healthBase * healPercent) + 0.5)
	end
	
	-- Magicka
	if scriptConfig.revivedMagickaMode == "set" then
		newMagicka = scriptConfig.setModeMagicka
	elseif scriptConfig.revivedMagickaMode == "preserve" then
		newMagicka = magickaCurrent
	else -- percent
		newMagicka = math.floor((magickaBase * scriptConfig.percentModeMagicka) + 0.5)
	end
	
	-- Fatigue
	if scriptConfig.revivedFatigueMode == "set" then
		newFatigue = scriptConfig.setModeFatigue
	elseif scriptConfig.revivedFatigueMode == "preserve" then
		newFatigue = fatigueCurrent
	else -- Percent
		newFatigue = math.floor((fatigueBase * scriptConfig.percentModeFatigue) + 0.5)
	end
	
	-- Now we'll clamp these values before we move on
	newHealth = math.max(math.min(newHealth, healthBase), 1)
	newMagicka = math.max(math.min(newMagicka, magickaBase), 0)
	newFatigue = math.max(math.min(newFatigue, fatigueBase), 0)
	
	-- Inform players about the revival
	local exemptPids = {downedPid, reviverPid}
	local downedPlayerName = Players[downedPid].name
	local reviverPlayerName = Players[reviverPid].name
	local cell = Players[downedPid].data.location.cell
	local broadcastMessage = HealMethod.GetLangText("revivedOtherMessage", {receive = downedPlayerName, give = reviverPlayerName})
	
	-- ...Inform the player being revived
	tes3mp.SendMessage(downedPid, color.SkyBlue .. HealMethod.GetLangText("revivedReceiveMessage", {name = reviverPlayerName}) .. color.Default .. "\n")
	
	-- ...Inform the reviver
	tes3mp.SendMessage(reviverPid, color.SkyBlue .. HealMethod.GetLangText("revivedGiveMessage", {name = downedPlayerName}) .. color.Default .. "\n")
	
	-- ...Inform others (if configured)
	if scriptConfig.reviveAnnounceRadius == "cell" then
		HealMethod.SendMessageToAllWithCellLoaded(cell, broadcastMessage, exemptPids)
	elseif scriptConfig.reviveAnnounceRadius == "server" then
		HealMethod.SendMessageToAllOnServer(broadcastMessage, exemptPids)
	end
	
	-- Now finally actually revive the player
	Players[downedPid].data.customVariables.isDowned = false
	contentFixer.UnequipDeadlyItems(downedPid)
	tes3mp.Resurrect(downedPid, 0)
	
	-- Set the players stats...
	tes3mp.SetHealthCurrent(downedPid, newHealth)
	tes3mp.SetMagickaCurrent(downedPid, newMagicka)
	tes3mp.SetFatigueCurrent(downedPid, newFatigue)
	
	tes3mp.SendStatsDynamic(downedPid)
	
	stopBleedout(downedPid)
	-- Cleanup the player's revive marker, if created
	if scriptConfig.useMarkers then
		HealMethod.RemoveReviveMarker(pidMarkerLookup[downedPid])
	end
end

HealMethod.OnBleedoutExpire = function(pid)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then stopBleedout(pid); return end
    stopBleedout(pid)
	Players[pid].data.customVariables.isDowned = false
	
	-- Inform the player
	if config.playersRespawn then
		tes3mp.SendMessage(pid, color.SkyBlue .. HealMethod.GetLangText("bleedoutPlayerMessage") .. color.Default .. "\n")
	else
		tes3mp.SendMessage(pid, color.SkyBlue .. HealMethod.GetLangText("defaultPermanentDeath") .. color.Default .. "\n")
	end
	
	-- Inform others if configured
	local exemptPids = {pid}
	local pname = Players[pid].name
	local message = HealMethod.GetLangText("bleedoutOtherMessage", {name = pname})
	local cell = Players[pid].data.location.cell
	
	if scriptConfig.playerDiedAnnounceRadius == "cell" then
		HealMethod.SendMessageToAllWithCellLoaded(cell, message, exemptPids)
	elseif scriptConfig.playerDiedAnnounceRadius == "server" then
		HealMethod.SendMessageToAllOnServer(message, exemptPids)
	end
	
	-- Resurrect the player, if permadeath is disabled
	if config.playersRespawn then
		-- While we could just jump straight to using Resurrect, we'll faff through the proper channels...
		-- Note: Might have to instead start the regular dying timer, just to be safe
		OnDeathTimeExpiration(pid, Players[pid].accountName)
	else
		-- Set a flag permanently preventing the player from being able to be revived
		Players[pid].data.customVariables.cannotRevive = true
		
	end
	
	-- Cleanup the player's revive marker, if created
	if scriptConfig.useMarkers then
		HealMethod.RemoveReviveMarker(pidMarkerLookup[pid])
	end
end

HealMethod.SetPlayerDowned = function(pid, timeRemaining)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
	-- Set the variables
	Players[pid].data.customVariables.isDowned = true
	-- If the player logged out while bleeding out, they will have a non-standard number of seconds left
	local secondsLeft
	if not timeRemaining then
		secondsLeft = scriptConfig.bleedoutTime
		Players[pid].data.customVariables.bleedoutTicks = 0
	else
		secondsLeft = timeRemaining
		Players[pid].data.customVariables.bleedoutTicks = scriptConfig.bleedoutTime - secondsLeft
	end
	
	-- Send the first basic messages
	-- ... To the player
	tes3mp.SendMessage(pid, color.SkyBlue .. HealMethod.GetLangText("awaitingReviveMessage") .. color.Default .. "\n")
	
	-- ... And the others (if configured)
	local downedPlayerName = Players[pid].name
	local exemptPids = {pid}
	local cell = Players[pid].data.location.cell
	
	local downBroadcastMessage = HealMethod.GetLangText("awaitingReviveOtherMessage", {name = downedPlayerName})
	
	if scriptConfig.playerDownedAnnounceRadius == "cell" then
		HealMethod.SendMessageToAllWithCellLoaded(cell, downBroadcastMessage, exemptPids)
	elseif scriptConfig.playerDownedAnnounceRadius == "server" then
		HealMethod.SendMessageToAllOnServer(downBroadcastMessage, exemptPids)
	end
	
	-- Do all the bleedout-related things, provided we're configured to do that
	if scriptConfig.useBleedout then
		-- Tell the player that they're bleeding out, and how many seconds they have left
		tes3mp.SendMessage(pid, color.SkyBlue .. HealMethod.GetLangText("bleedingOutMessage", {seconds = secondsLeft}) .. color.Default .. "\n")
		
		-- Start their bleedout timer
		local timerId = bleedoutTimers[pid]
        bleedoutOwners[pid] = Players[pid]
        if timerId == nil then
            timerId = tes3mp.CreateTimerEx("BleedoutTick", time.seconds(1), "i", pid)
            if type(timerId)=="number" and timerId>=0 then
                bleedoutTimers[pid] = timerId
                tes3mp.StartTimer(timerId)
            end
        else
            tes3mp.RestartTimer(timerId, time.seconds(1))
        end
        -- Native timer handles are process-local and must never be saved to JSON.
        Players[pid].data.customVariables.bleedoutTimerId = nil
	end
	
	-- Create a marker, if configured
	if scriptConfig.useMarkers then
		HealMethod.CreateReviveMarker(pid)
	end
	
	-- Tell the player the command prompt to die
	tes3mp.SendMessage(pid, color.SkyBlue .. HealMethod.GetLangText("giveInPrompt") .. color.Default .. "\n")
end

-- We use this to set a player to the downed state when they die, with a special case for if the player has logged back in after being downed (using a flag set during in HealMethod.OnPlayerLogin to know)
-- And also obviously we only want to set the player downed if they aren't already
HealMethod.TrySetPlayerDowned = function(pid)
	if Players[pid].data.customVariables.cannotRevive == true then
		-- Do nothing
	elseif Players[pid].data.customVariables.loggedOutDowned == true then
		local remaining = scriptConfig.bleedoutTime - Players[pid].data.customVariables.bleedoutTicks
		-- Clear the logout flag
		Players[pid].data.customVariables.loggedOutDowned = nil
		
		HealMethod.SetPlayerDowned(pid, remaining)
	elseif not HealMethod.IsPlayerDowned(pid) then
		HealMethod.SetPlayerDowned(pid)
	end
end

customEventHooks.registerValidator("OnPlayerDeath", function(eventStatus, pid)
    if eventStatus and (eventStatus.validDefaultHandler == false or eventStatus.btwSecurityBlocked) then return eventStatus end
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return eventStatus end
	-- Here we replicate some of the tesmp default logic that we're blocking
	local message
	if tes3mp.DoesPlayerHavePlayerKiller(pid) and tes3mp.GetPlayerKillerPid(pid) ~= pid then
		local killerPid = tes3mp.GetPlayerKillerPid(pid)
		message = HealMethod.GetLangText("defaultKilledByPlayer", {name = logicHandler.GetChatName(pid), killer = logicHandler.GetChatName(killerPid)})
	elseif tes3mp.GetPlayerKillerName(pid) ~= "" then
		message = HealMethod.GetLangText("defaultKilledByOther", {name = logicHandler.GetChatName(pid), killer = tes3mp.GetPlayerKillerName(pid)})
	else
		message = HealMethod.GetLangText("defaultSuicide", {name = logicHandler.GetChatName(pid)})
	end
	
	tes3mp.SendMessage(pid, color.SkyBlue .. message .. color.Default .. "\n", true)
	
	if config.playersRespawn or scriptConfig.allowReviveWithPermadeath then
		HealMethod.TrySetPlayerDowned(pid)
	else
		tes3mp.SendMessage(pid, color.SkyBlue .. HealMethod.GetLangText("defaultPermanentDeath") .. color.Default .. "\n", false)
		return customEventHooks.makeEventStatus(false, true)
	end

	return customEventHooks.makeEventStatus(false, true)
end)

-------------
HealMethod.OnDieCommand = function(pid)
	-- Only do anything if the player is actually downed
	if HealMethod.IsPlayerDowned(pid) then
		return HealMethod.OnBleedoutExpire(pid)
	end
end

customCommandHooks.registerCommand("die", HealMethod.OnDieCommand)

HealMethod.OnPlayerLogin = function(pid)
    Players[pid].data.customVariables.bleedoutTimerId = nil
	-- Check if a player logged out while downed
	-- If they did, set the flags up for them to resume bleeding out when their death event triggers
	if Players[pid].data.customVariables.isDowned then
		Players[pid]:SetHealthCurrent(0) -- Just to ensure they're always dead
		Players[pid].data.customVariables.loggedOutDowned = true
		-- The rest of setting up / resuming is left to the death event
	end
end

customEventHooks.registerHandler("OnPlayerFinishLogin", function (eventStatus, pid)
	HealMethod.OnPlayerLogin(pid)
end)

HealMethod.OnObjectActivate = function(pid, cellDescription)
	-- A lot of this code is copied from eventHandler.OnObjectActivate
	if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
		if LoadedCells[cellDescription] ~= nil then
			tes3mp.ReadReceivedObjectList()
			
			for index = 0, tes3mp.GetObjectListSize() - 1 do
				local objectPid
				local activatorPid
				local objectUniqueIndex
				local objectRefId
				
				-- Detect if the object being activated is a player
				if tes3mp.IsObjectPlayer(index) then
					objectPid = tes3mp.GetObjectPid(index)
				else
					objectUniqueIndex = tes3mp.GetObjectRefNum(index) .. "-" .. tes3mp.GetObjectMpNum(index)
					objectRefId = tes3mp.GetObjectRefId(index)
				end
				
				-- Detect if the object was activated by a player
				if tes3mp.DoesObjectHavePlayerActivating(index) then
					activatorPid = tes3mp.GetObjectActivatingPid(index)
				end
				
				-- If a player was activating a player...
				if objectPid and activatorPid then
					-- Check if the target player is currently downed
					if HealMethod.IsPlayerDowned(objectPid) then
						-- Revive them! (проверка на наличие HEAL будет внутри OnPlayerRevive)
						HealMethod.OnPlayerRevive(objectPid, activatorPid)
					end
				elseif objectRefId == scriptConfig.recordRefId then
					-- The player activated a revive marker!
					if reviveMarkers[objectUniqueIndex] and HealMethod.IsPlayerDowned(reviveMarkers[objectUniqueIndex].pid) then
						HealMethod.OnPlayerRevive(reviveMarkers[objectUniqueIndex].pid, activatorPid)
					end
					
					-- It's possible that markers might be left over from previous sessions, so we'll always make sure to delete one that's activated
                    local marker = reviveMarkers[objectUniqueIndex]
                    if not marker or not HealMethod.IsPlayerDowned(marker.pid) then
                        HealMethod.RemoveReviveMarker(objectUniqueIndex, cellDescription)
                    end
				end
			end
		end
	end
end

customEventHooks.registerHandler("OnObjectActivate", function(eventStatus, pid, cellDescription, objects, players)
    if eventStatus and (eventStatus.validDefaultHandler == false or eventStatus.btwSecurityBlocked) then return end
	HealMethod.OnObjectActivate(pid, cellDescription)
end)	

HealMethod.OnServerPostInit = function()
	-- Detect if this script's permanent record has been created on this server yet
	-- If it hasn't, create it
	if RecordStores[scriptConfig.baseObjectType].data.permanentRecords[scriptConfig.recordRefId] == nil then
		local data = {model = scriptConfig.markerModel, name = HealMethod.GetLangText("reviveMarkerName"), script = "nopickup"}
		
		RecordStores[scriptConfig.baseObjectType].data.permanentRecords[scriptConfig.recordRefId] = data
		
		RecordStores[scriptConfig.baseObjectType]:Save()
	end
end

customEventHooks.registerHandler("OnServerPostInit", function(eventStatus)
	HealMethod.OnServerPostInit()
end)

HealMethod.OnPlayerDisconnect = function(pid)
    stopBleedout(pid)
    if Players[pid] and Players[pid].data and Players[pid].data.customVariables then
        Players[pid].data.customVariables.bleedoutTimerId = nil
    end
	-- Remove the revive markers of players who disconnect
	if HealMethod.IsPlayerDowned(pid) and scriptConfig.useMarkers then
		HealMethod.RemoveReviveMarker(pidMarkerLookup[pid])
	end
end

customEventHooks.registerValidator("OnPlayerDisconnect", function(eventStatus, pid)
	HealMethod.OnPlayerDisconnect(pid)
end)

-------------
function BleedoutTick(pid)
    if bleedoutOwners[pid] ~= Players[pid] then return end
	if Players[pid] ~= nil and Players[pid]:IsLoggedIn() then
		local cvars = Players[pid].data.customVariables
		
		-- Check if the player is still supposed to be bleeding out
		if cvars.isDowned ~= nil and cvars.isDowned == true then
			-- Increment timer
			cvars.bleedoutTicks = (cvars.bleedoutTicks or 0) + 1
			
			if scriptConfig.useBleedout and cvars.bleedoutTicks >= scriptConfig.bleedoutTime then
				-- Player has exceeded bleedout time!
				return HealMethod.OnBleedoutExpire(pid)
			else
				-- Queue up another tick countdown
				local timerId = bleedoutTimers[pid]
				return tes3mp.RestartTimer(timerId, time.seconds(1))
			end
		else
			-- The player is no longer bleeding out, so we don't need to do anything
			return
		end
	end
end
-------------
return HealMethod
