local ShutdownServer = {}

ShutdownServer.scriptName = "ShutdownServer"

ShutdownServer.defaultConfig = {
    commandName = "shutdown",
	announceMessage = color.Red .. "[Сервер]: " .. color.Chocolate .. "Сервер отключится через %s",
    timeUnit = 60,
    announcePeriods = {1, 2 , 3 , 4, 5, 30, 45},
	announceSeconds = {1, 2, 3, 4, 5, 10, 30, 45},
    shutdownDelay = 5,
    requiredRank = 2,
    scheduledShutdownEnabled = true, -- Автоматический перезапуск сервера вкл/выкл.
    scheduledShutdownTime = 13 * 60  -- Автоматический перезапуск сервера каждые 13 минут, умноженное на 60, то есть 13 часов.
}

ShutdownServer.config = DataManager.loadConfiguration(ShutdownServer.scriptName, ShutdownServer.defaultConfig)

function ShutdownServerStopServer(stage)
    tes3mp.StopServer(0)
end

function plural(n, one, few, many)
    if n % 10 == 1 and n % 100 ~= 11 then
        return one
    elseif n % 10 >= 2 and n % 10 <= 4 and (n % 100 < 10 or n % 100 >= 20) then
        return few
    else
        return many
    end
end

function ShutdownServerAnnounce(secondsRemaining)
    local timeString = ""
    if secondsRemaining >= 60 then
        local minutes = math.floor(secondsRemaining / 60)
        local seconds = secondsRemaining % 60
        timeString = minutes .. " " .. plural(minutes, "минуту.\n", "минуты.\n", "минут.\n") .. (seconds > 0 and (" и " .. seconds .. " " .. plural(seconds, "секунду.\n", "секунды.\n", "секунд.\n")) or "")
    else
        timeString = secondsRemaining .. " " .. plural(secondsRemaining, "секунду.\n", "секунды.\n", "секунд.\n")
    end
    for pid, player in pairs(Players) do
        local message = string.format(ShutdownServer.config.announceMessage, timeString)
        tes3mp.SendMessage(pid, message)
    end
end

function ShutdownServer.setupTimers(shutdownDelay)
    for i, time in pairs(ShutdownServer.config.announcePeriods) do
        local timeInSeconds = time * ShutdownServer.config.timeUnit
        if timeInSeconds < shutdownDelay then
            tes3mp.StartTimer(tes3mp.CreateTimerEx("ShutdownServerAnnounce", 1000 * (shutdownDelay - timeInSeconds), "i", timeInSeconds))
        end
    end
    for i, seconds in pairs(ShutdownServer.config.announceSeconds) do
        if seconds < shutdownDelay then
            tes3mp.StartTimer(tes3mp.CreateTimerEx("ShutdownServerAnnounce", 1000 * (shutdownDelay - seconds), "i", seconds))
        end
    end
    tes3mp.StartTimer(tes3mp.CreateTimer("ShutdownServerStopServer", 1000 * shutdownDelay))
    ShutdownServerAnnounce(shutdownDelay)
end

function ShutdownServer.savePlayers()
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() then
            player:SaveStatsDynamic(); player:SaveCell(); player:SaveToDrive()
        end
    end
end

function ShutdownServer.saveCells()
    for cellDescription, cell in pairs(LoadedCells) do
        cell:SaveToDrive()
    end
end

function ShutdownServer.saveRecordStores()
    for storeType, recordStore in pairs(RecordStores) do
        recordStore:Save()
    end
end


function ShutdownServer.OnServerPostInit()
    if ShutdownServer.config.scheduledShutdownEnabled then
        ShutdownServer.setupTimers(ShutdownServer.config.scheduledShutdownTime * ShutdownServer.config.timeUnit)
    end
end

function ShutdownServer.SaveEverything()
    pcall(function()
        ShutdownServer.savePlayers()
    end)
    pcall(function()
        ShutdownServer.saveCells()
    end)
    pcall(function()
        ShutdownServer.saveRecordStores()
    end)
    pcall(function()
        if WorldInstance then WorldInstance:Save() end
    end)
end

function ShutdownServer.CleanUp()
    for pid, player in pairs(Players) do
        player:SaveStatsDynamic()
        player:DeleteSummons()
        tes3mp.Kick(pid)
    end
end

customEventHooks.registerHandler("OnServerPostInit", ShutdownServer.OnServerPostInit)
customEventHooks.registerHandler("OnServerExit", function()
    pcall(function()
        ShutdownServer.CleanUp()
    end)
    ShutdownServer.SaveEverything()
end)

function ShutdownServer.processCommand(pid, cmd)
    if Players[pid].data.settings.staffRank >= ShutdownServer.config.requiredRank then
        local shutdownDelay = ShutdownServer.config.shutdownDelay
        if cmd[2] ~= nil then
            shutdownDelay = tonumber(cmd[2])
        end
        if not shutdownDelay or shutdownDelay ~= shutdownDelay or shutdownDelay <= 0 or shutdownDelay > 10080 then return end
        shutdownDelay = shutdownDelay * ShutdownServer.config.timeUnit

        ShutdownServer.setupTimers(shutdownDelay)
    else
        tes3mp.SendMessage(pid, "Вам не разрешено использовать эту команду!\n")
    end
end

customCommandHooks.registerCommand(ShutdownServer.config.commandName, ShutdownServer.processCommand)

return ShutdownServer