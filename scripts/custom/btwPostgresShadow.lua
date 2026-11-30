-- AUDIT108: original helper API; non-auction diagnostics stay disabled.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
-- BTW PostgreSQL Shadow Queue v1.2
-- IMPORTANT: this module does NOT connect to PostgreSQL from the TES3MP process.
-- It coalesces lightweight "durable state changed" events and appends them to JSONL.
-- A separate worker reads the current JSON snapshots and mirrors them into PostgreSQL.
-- Therefore a slow/unavailable DB cannot stall gameplay or packet handling.

local BTWPostgresShadow = {
    buffer = {},
    order = {},
    timerId = nil,
    initialized = false,
    stats = {
        queued = 0,
        coalesced = 0,
        flushedEvents = 0,
        failedFlushes = 0,
        maxBuffered = 0
    }
}

local function cfg(name, fallback)
    if config ~= nil and config.btwPostgresShadow ~= nil and config.btwPostgresShadow[name] ~= nil then
        return config.btwPostgresShadow[name]
    end
    return fallback
end

local function deriveFiles(key, kind)
    if kind == "player" then
        return { "player/" .. key:sub(#"player:" + 1) }
    elseif kind == "cell" then
        return { "cell/" .. key:sub(#"cell:" + 1) }
    elseif kind == "recordstore" then
        return { "recordstore/" .. key:sub(#"recordstore:" + 1) }
    elseif kind == "world" then
        if key == "world:core" then
            return { "world/coreVariables.json" }
        else
            return { "world/world.json", "world/coreVariables.json" }
        end
    end
    return {}
end

local function ensureOrder(key)
    for _, existing in ipairs(BTWPostgresShadow.order) do
        if existing == key then return end
    end
    table.insert(BTWPostgresShadow.order, key)
end

function BTWPostgresShadow.IsEnabled()
    return cfg("enabled", false) == true
end

function BTWPostgresShadow.OnPersisted(key, kind, revision)
    if not BTWPostgresShadow.IsEnabled() then
        return true
    end

    local event = {
        key = key,
        kind = kind or "generic",
        revision = revision,
        timestamp = os.time(),
        files = deriveFiles(key, kind)
    }

    if BTWPostgresShadow.buffer[key] == nil then
        BTWPostgresShadow.buffer[key] = event
        table.insert(BTWPostgresShadow.order, key)
        BTWPostgresShadow.stats.queued = BTWPostgresShadow.stats.queued + 1
    else
        BTWPostgresShadow.buffer[key] = event
        BTWPostgresShadow.stats.coalesced = BTWPostgresShadow.stats.coalesced + 1
    end

    if #BTWPostgresShadow.order > BTWPostgresShadow.stats.maxBuffered then
        BTWPostgresShadow.stats.maxBuffered = #BTWPostgresShadow.order
    end

    if #BTWPostgresShadow.order >= cfg("maxBufferedEvents", 100) then
        BTWPostgresShadow.Flush()
    end

    return true
end

function BTWPostgresShadow.Flush()
    if not BTWPostgresShadow.IsEnabled() or #BTWPostgresShadow.order == 0 then
        return 0
    end

    local rows = {}
    for _, key in ipairs(BTWPostgresShadow.order) do
        local event = BTWPostgresShadow.buffer[key]
        if event ~= nil then
            table.insert(rows, event)
        end
    end

    local queueFile = cfg("queueFile", "btw_pg_shadow_queue.jsonl")
    local ok = jsonInterface.appendJsonLines(queueFile, rows)
    if ok == false then
        BTWPostgresShadow.stats.failedFlushes = BTWPostgresShadow.stats.failedFlushes + 1
        tes3mp.LogMessage(enumerations.log.ERROR,
            "[BTW PG Shadow] Failed to append " .. tostring(#rows) .. " events to " .. tostring(queueFile))
        -- Keep the buffer: the next timer will retry without losing replication intent.
        return 0
    end

    BTWPostgresShadow.stats.flushedEvents = BTWPostgresShadow.stats.flushedEvents + #rows
    BTWPostgresShadow.buffer = {}
    BTWPostgresShadow.order = {}
    return #rows
end

function BTWPostgresShadow.GetStats()
    return BTWPostgresShadow.stats
end

function BTWPostgresShadow.Initialize()
    if BTWPostgresShadow.initialized or not BTWPostgresShadow.IsEnabled() then
        return
    end

    BTWPostgresShadow.timerId = tes3mp.CreateTimer(
        "BTWPostgresShadowFlushTimer",
        time.seconds(cfg("flushIntervalSeconds", 5)))
    tes3mp.StartTimer(BTWPostgresShadow.timerId)
    BTWPostgresShadow.initialized = true

    tes3mp.LogMessage(enumerations.log.INFO,
        "[BTW PG Shadow] enabled: PostgreSQL replication is isolated from the gameplay thread; queue=" ..
        tostring(cfg("queueFile", "btw_pg_shadow_queue.jsonl")))
end

function BTWPostgresShadow.Shutdown()
    if BTWPostgresShadow.timerId ~= nil then
        tes3mp.StopTimer(BTWPostgresShadow.timerId)
        BTWPostgresShadow.timerId = nil
    end

    local flushed = BTWPostgresShadow.Flush()
    BTWPostgresShadow.initialized = false
    tes3mp.LogMessage(enumerations.log.INFO,
        "[BTW PG Shadow] shutdown; final events flushed=" .. tostring(flushed))
end

function BTWPostgresShadowFlushTimer()
    if BTWPostgresShadow ~= nil then
        BTWPostgresShadow.Flush()
        if BTWPostgresShadow.timerId ~= nil then
            tes3mp.RestartTimer(
                BTWPostgresShadow.timerId,
                time.seconds(cfg("flushIntervalSeconds", 5)))
        end
    end
end

return BTWPostgresShadow
