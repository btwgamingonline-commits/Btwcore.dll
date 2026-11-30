-- RC92: this module emits no runtime diagnostics.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
-- Second Life uses the native resurrection ACK, not stale saved health.
-- Globals (WORLDSTATE) and resurrection (PLAYER) have independent ordered
-- channels. The client must acknowledge the arm before Resurrect is emitted.
local M = {}
local pending, timerHandles = {}, {}
local installed, levelForPlayer, epochProvider = false, nil, nil
local nextToken = 0
local MAX_TOKEN, MAX_POLLS = 8388607, 200

local function finite(value)
    value=tonumber(value)
    return value and value==value and value>-math.huge and value<math.huge and value or nil
end
local function integer(value,minimum,maximum)
    value=finite(value)
    return value and value%1==0 and value>=minimum and value<=maximum and value or nil
end
local function player(pid)
    local p=Players and Players[pid]
    return p and p.IsLoggedIn and p:IsLoggedIn() and p.data and p or nil
end
local function log(text)
    if tes3mp.LogMessage then
        tes3mp.LogMessage(enumerations.log.ERROR,"[BTWSecondLife] "..tostring(text))
    end
end
local function message(pid,text)
    if tes3mp.SendMessage then tes3mp.SendMessage(pid,text.."\n",false) end
end
local function stop(timer)
    if timer~=nil and tes3mp.StopTimer then pcall(tes3mp.StopTimer,timer) end
end
local function cancelRespawn(p)
    if p and p.resurrectTimerId~=nil then
        stop(p.resurrectTimerId);p.resurrectTimerId=nil
    end
end
local function currentEpoch()
    local getter=epochProvider
    if type(getter)~="function" then
        local perks=package.loaded["custom.btwCombatPerks68"]
        getter=type(perks)=="table" and perks.GetEpoch or nil
    end
    if type(getter)~="function" then return nil end
    local ok,value=pcall(getter)
    return ok and integer(value,1,MAX_TOKEN) or nil
end
local function globals(pid,state,armed)
    -- Revoking an arm must never overwrite the public combat boot epoch.
    if not player(pid) then return true end
    local ok,err=pcall(function()
        tes3mp.ClearClientGlobals()
        tes3mp.AddClientGlobalInteger("btw_sl68_token",armed and state.token or 0,1)
        tes3mp.AddClientGlobalInteger("btw_sl68_percent",armed and state.percent or 0,1)
        tes3mp.AddClientGlobalInteger("btw_sl68_epoch",armed and state.epoch or 0,1)
        if armed then tes3mp.AddClientGlobalInteger("btw_ce68",state.epoch,1) end
        tes3mp.SendClientScriptGlobal(pid,false,false)
    end)
    if not ok then log("arm update failed: "..tostring(err)) end
    return ok
end
local function clear(pid,expected)
    local s=pending[pid]
    if not s or expected and s~=expected then return end
    pending[pid]=nil;stop(s.timer)
    if player(pid)==s.player then globals(pid,s,false) end
end
local function current(pid,token)
    local s=pending[pid];local p=player(pid)
    if not s or token and s.token~=token then return nil end
    if not p or p~=s.player or p.accountName~=s.accountName then
        clear(pid,s);return nil
    end
    return s,p
end
local function save(p)
    if p.QuicksaveToDrive then
        local ok,err=pcall(p.QuicksaveToDrive,p)
        if not ok then log("save failed: "..tostring(err)) end
    end
end
local function ordinaryDeath(p)
    if p and p.ProcessDeath then
        local ok,err=pcall(p.ProcessDeath,p)
        if not ok then log("ordinary death fallback failed: "..tostring(err)) end
    end
end
local function fail(pid,s,p,reason)
    clear(pid,s);log(reason);ordinaryDeath(p)
end
local function arm(pid,s,milliseconds)
    -- Retain one handle per PID. Timer 0 is valid. Never FreeTimer/recreate
    -- while a callback may be queued; RestartTimer also prevents per-poll leaks.
    if type(tes3mp.IsTimerElapsed)~="function" then return false end
    local timer=timerHandles[pid];local ok,result
    if timer~=nil then
        s.timer=timer;ok,result=pcall(tes3mp.RestartTimer,timer,milliseconds)
    else
        local created
        created,timer=pcall(tes3mp.CreateTimerEx,"BTWSecondLife68Timer",milliseconds,"i",pid)
        if not created or timer==nil or timer==false or type(timer)=="number" and timer<0 then return false end
        timerHandles[pid],s.timer=timer,timer
        ok,result=pcall(tes3mp.StartTimer,timer)
    end
    if not ok or result==false then stop(timer);s.timer=nil;return false end
    return true
end

function M.Poll(pid,token)
    local s,p=current(pid,token)
    if not s or s.phase=="waiting" then return end
    if s.phase=="stats" then
        local ok,value=pcall(tes3mp.GetHealthCurrent,pid)
        local health=ok and finite(value) or nil
        if health and health>0 then
            -- The native client already applied modified maximum * percent
            -- before its forced stats. Preserve that actual HP, including any
            -- intervening damage. Never compute a second percentage in Lua.
            p.data.stats=p.data.stats or {};p.data.stats.healthCurrent=health
            save(p);clear(pid,s)
            message(pid,"Вторая жизнь: восстановлено "..s.percent.."% здоровья.")
            return
        end
        if not ok then return fail(pid,s,p,"native stats unavailable; ordinary death retained") end
    end
    s.polls=(s.polls or 0)+1
    if s.polls>=MAX_POLLS or not arm(pid,s,50) then
        fail(pid,s,p,"arm/resurrection acknowledgement timed out; ordinary death retained")
    end
end

function M.Timer(pid,token)
    local s,p=current(pid,token)
    if not s then return end
    if s.phase~="waiting" then return M.Poll(pid,token) end
    cancelRespawn(p)
    s.epoch=currentEpoch()
    if not s.epoch then return fail(pid,s,p,"combat boot epoch unavailable") end
    s.phase="arming";s.polls=0
    if not globals(pid,s,true) or not arm(pid,s,50) then
        fail(pid,s,p,"cannot arm client resurrection adapter")
    end
end

function M.Acknowledge(pid,token,epoch)
    token=integer(token,1,MAX_TOKEN);epoch=integer(epoch,1,MAX_TOKEN)
    if not token or not epoch then return false end
    local s,p=current(pid,token)
    if not s or s.phase~="arming" or s.epoch~=epoch or currentEpoch()~=epoch then return false end
    local ok,value=pcall(levelForPlayer,pid);local level=ok and finite(value) or nil
    if not level or level<1 then
        fail(pid,s,p,"skill no longer available; ordinary death retained");return false
    end
    cancelRespawn(p);s.phase="request";s.polls=0
    -- Cache-only sentinel: SetHealthCurrent does not itself send a packet.
    -- No synthetic zero health is sent to the client or other players.
    local success,err=pcall(function()
        tes3mp.SetHealthCurrent(pid,0)
        tes3mp.Resurrect(pid,enumerations.resurrect.REGULAR)
    end)
    if not success then
        fail(pid,s,p,"resurrection failed: "..tostring(err));return false
    end
    if pending[pid]==s and not arm(pid,s,50) then
        fail(pid,s,p,"cannot wait for resurrection acknowledgement");return false
    end
    return true
end

function M.Install(getLevel,getEpoch)
    levelForPlayer,epochProvider=getLevel,getEpoch
    if installed then return M end
    assert(type(getLevel)=="function","Second Life requires a skill-level provider")
    installed=true
    _G.BTWSecondLife68Timer=function(pid)
        local s=pending[pid];local handle=timerHandles[pid]
        if not s or handle==nil or s.timer~=handle then return end
        local ok,elapsed=pcall(tes3mp.IsTimerElapsed,handle)
        if ok and (elapsed==true or elapsed==1) then M.Timer(pid,s.token) end
    end
    customCommandHooks.registerCommand("btwsecondlife68",function(pid,cmd)
        if type(cmd)~="table" or #cmd~=3 then return false end
        return M.Acknowledge(pid,cmd[2],cmd[3])
    end)
    customEventHooks.registerValidator("OnPlayerDeath",function(status,pid)
        if status and status.validDefaultHandler==false then return status end
        local p=player(pid);if not p then return status end
        local old=pending[pid]
        if old and old.player==p and old.accountName==p.accountName and old.phase~="stats" then
            return customEventHooks.makeEventStatus(false,not status or status.validCustomHandlers~=false)
        end
        clear(pid)
        local ok,value=pcall(levelForPlayer,pid);local level=ok and finite(value) or nil
        if not level or level<1 then return status end
        level=math.min(10,math.floor(level))
        nextToken=nextToken%MAX_TOKEN+1
        local delay=math.max(3,math.floor(18-(level-1)*15/9+0.5))
        local s={token=nextToken,player=p,accountName=p.accountName,phase="waiting",polls=0,
            percent=math.floor(5+(level-1)*95/9+0.5)}
        pending[pid]=s
        if not arm(pid,s,delay*1000) then clear(pid,s);return status end
        cancelRespawn(p)
        -- Match the ordinary ProcessDeath active-spell cleanup, retaining all
        -- custom death handlers while replacing only default respawn timing.
        p.data.spellsActive={};p.data.stats=p.data.stats or {};p.data.stats.healthCurrent=0
        message(pid,"Вторая жизнь сработает через "..delay.." с.")
        return customEventHooks.makeEventStatus(false,not status or status.validCustomHandlers~=false)
    end)
    customEventHooks.registerHandler("OnPlayerResurrect",function(_,pid)
        local s,p=current(pid)
        if not s then return end
        if s.phase~="request" then clear(pid,s);return end
        s.phase="stats";s.polls=0;stop(s.timer)
        -- ACK precedes forced StatsDynamic on the PLAYER ordered channel.
        -- Clear stale pre-resurrection cached stats again at this exact edge.
        -- The mandatory following packet, not an old in-flight positive HP,
        -- must supply the first value persisted below. This sends no packet.
        local ok=pcall(tes3mp.SetHealthCurrent,pid,0)
        if not ok or not arm(pid,s,50) then fail(pid,s,p,"cannot observe forced resurrection stats") end
    end)
    customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid) clear(pid) end)
    customEventHooks.registerHandler("OnPlayerAuthentified",function(_,pid)
        clear(pid);globals(pid,{},false)
    end)
    return M
end

-- Read-only diagnostics used by tests and the status command, no live state.
function M.State(pid)
    local s=pending[pid]
    return s and {phase=s.phase,token=s.token,percent=s.percent,epoch=s.epoch,polls=s.polls} or nil
end
return M
