-- BTW Sync Manager v1
-- Periodically verifies cell actor authority and moves it to a substantially
-- lower-latency visitor when useful. A cooldown prevents authority thrashing.

local BTWSyncManager = {
    timerId = nil,
    initialized = false,
    lastSwitchAt = {},
    switchCount = 0
}

local function cfg(name, fallback)
    if config ~= nil and config.btwSync ~= nil and config.btwSync[name] ~= nil then
        return config.btwSync[name]
    end
    return fallback
end

local function isValidPlayer(pid)
    return pid ~= nil and Players ~= nil and Players[pid] ~= nil and Players[pid]:IsLoggedIn()
end

local function stickyAuthority()
    return type(logicHandler)=="table" and type(logicHandler.IsCellAuthorityValid)=="function" and
        type(logicHandler.ReassignCellAuthority)=="function"
end

local function getVisitorPing(cache, pid)
    if cache[pid] == nil then
        if not isValidPlayer(pid) then
            cache[pid] = false
        else
            local ok, ping = pcall(tes3mp.GetAvgPing, pid)
            cache[pid] = ok and type(ping) == "number" and ping >= 0 and ping or -1
        end
    end
    return cache[pid]
end

local function getBestAuthority(cell, currentPid, pings)
    local bestPid, bestPing, firstVisitor, currentPing
    for _, pid in pairs(cell.visitors or {}) do
        local ping = getVisitorPing(pings, pid)
        if ping ~= false then
            firstVisitor = firstVisitor or pid
            if pid == currentPid then currentPing = ping end
            if ping >= 0 and (bestPing == nil or ping < bestPing) then
                bestPing = ping
                bestPid = pid
            end
        end
    end

    return bestPid, bestPing, firstVisitor, currentPing
end

function BTWSyncManager.Rebalance()
    if cfg("enabled", true) ~= true or LoadedCells == nil then
        return 0
    end

    -- The current BTW logicHandler already owns authority on load, unload,
    -- disconnect and resurrection. Never take a healthy actor owner away
    -- from it for latency reasons. Explicit repair remains available.
    if stickyAuthority() then
        local switches=0
        for description,cell in pairs(LoadedCells) do
            if cell and cell.isResetting~=true then
                local current=cell:GetAuthority()
                if not logicHandler.IsCellAuthorityValid(description,current) then
                    local replacement=logicHandler.ReassignCellAuthority(description,nil,"explicit BTW authority repair")
                    if replacement~=current then switches=switches+1 end
                end
            end
        end
        return switches
    end

    for name in pairs(BTWSyncManager.lastSwitchAt) do
        if not LoadedCells[name] then BTWSyncManager.lastSwitchAt[name] = nil end
    end

    local now = os.time()
    local threshold = (config and config.pingDifferenceRequiredForAuthority) or 80
    local cooldown = cfg("authorityCooldownSeconds", 15)
    local switches = 0
    local pings = {}

    for cellDescription, cell in pairs(LoadedCells) do
        if cell ~= nil and cell.isResetting ~= true then
            local authorityPid = cell:GetAuthority()
            local bestPid, bestPing, firstVisitor, authorityPing = getBestAuthority(cell, authorityPid, pings)
            local nextPid
            if authorityPing == nil then
                -- A connected player who unloaded this cell cannot drive its actors.
                nextPid = bestPid or firstVisitor
            elseif bestPid ~= nil and bestPid ~= authorityPid then
                local lastSwitch = BTWSyncManager.lastSwitchAt[cellDescription] or 0
                if authorityPing < 0 or (bestPing < authorityPing - threshold and now - lastSwitch >= cooldown) then
                    nextPid = bestPid
                end
            end

            if nextPid ~= nil then
                cell:SetAuthority(nextPid)
                BTWSyncManager.lastSwitchAt[cellDescription] = now
                BTWSyncManager.switchCount = BTWSyncManager.switchCount + 1
                switches = switches + 1
            end
        end
    end

    return switches
end

function BTWSyncManager.Initialize()
    if BTWSyncManager.initialized or cfg("enabled", true) ~= true then
        return
    end

    if stickyAuthority() then
        BTWSyncManager.initialized=true
        BTWSyncManager.mode="event"
        return
    end

    local timerId = tes3mp.CreateTimer(
        "BTWSyncRebalanceTimer",
        time.seconds(cfg("authorityRecheckSeconds", 5)))
    if type(timerId) ~= "number" or timerId < 0 then return end
    BTWSyncManager.timerId = timerId
    tes3mp.StartTimer(timerId)
    BTWSyncManager.initialized = true
    BTWSyncManager.mode = "legacy"
end

function BTWSyncManager.Shutdown()
    local timerId = BTWSyncManager.timerId
    BTWSyncManager.timerId = nil
    if timerId ~= nil then
        tes3mp.StopTimer(timerId)
        tes3mp.FreeTimer(timerId)
    end
    BTWSyncManager.initialized = false
    BTWSyncManager.mode = nil
end

function BTWSyncRebalanceTimer()
    local timerId = BTWSyncManager.timerId
    if timerId == nil then return end
    BTWSyncManager.Rebalance()
    if BTWSyncManager.timerId == timerId then
        tes3mp.RestartTimer(
            timerId,
            time.seconds(cfg("authorityRecheckSeconds", 5)))
    end
end

return BTWSyncManager
