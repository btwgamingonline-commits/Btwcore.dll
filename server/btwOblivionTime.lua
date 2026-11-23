-- RC92: this module emits no runtime diagnostics.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
-- TES3MP 0.8.1. Extra Oblivion module; no lfs/bitops/SQL required.
-- Nonces bind each observation to a SERVER-issued interval. Hardware is NEVER
-- accepted in this command: use the authenticated Oblivion session instead.
-- Client clock observations remain forgeable. This is not remote attestation.
local M = {Config = {
    protocol = 1, autoBan = true, requireHeartbeat = true,
    graceMs = 60000, idleMs = 45000, minWindowMs = 1000, maxWindowMs = 15000,
    ratio = 1.10, allowanceMs = 100, durationMs = 10000, leadMs = 10000,
    minimumWindows = 3, pollMs = 5000,
}}
local states, started, timerId, lastPoll = {}, false, nil, nil
local MOD = 4294967296
local function elapsed(a,b) return (a-b)%MOD end
local function integer(x,minimum,maximum)
    if type(x)~="string" or #x>16 or not x:match("^%d+$") then return nil end
    local n=tonumber(x)
    return n and n==math.floor(n) and n>=minimum and n<=maximum and n or nil
end
local function clock()
    if not tes3mp or type(tes3mp.GetMillisecondsSinceServerStart)~="function" then return nil end
    local n=tes3mp.GetMillisecondsSinceServerStart()
    return type(n)=="number" and n==n and n>=0 and n<MOD and n or nil
end
local function oblivion() return _G.BTWOblivion or package.loaded["custom.oblivion"] end
local function auth(pid)
    local o=oblivion();local p=Players and Players[pid]
    if not o or type(o.GetSession)~="function" or not p or not p.IsLoggedIn or not p:IsLoggedIn() then return nil end
    local a=o.GetSession(pid)
    if not a or not a.verifiedAt or a.rejected or a.account~=p.accountName or type(a.hardware)~="string"
        or #a.hardware~=64 or not a.hardware:match("^[0-9a-f]+$") or a.hardware==string.rep("0",64) then return nil end
    return a,o
end
local function log(level,text)
    if tes3mp and tes3mp.LogMessage then tes3mp.LogMessage(level,"[OblivionTime] "..text) end
end
local function kick(pid,text)
    if tes3mp.SendMessage then tes3mp.SendMessage(pid,"[Oblivion] "..text.."\n",false) end
    local p=Players and Players[pid]
    if p and p.Kick then p:Kick() elseif tes3mp.Kick then tes3mp.Kick(pid) end
end
local function resetEvidence(s) s.streak,s.lead,s.windows=0,0,0 end
local function state(pid,a,now)
    local s=states[pid]
    if not s or s.auth~=a or s.hardware~=a.hardware or s.account~=a.account then
        s={auth=a,hardware=a.hardware,account=a.account,created=now,lastSeen=now,seq=1,tokens=6,tokenAt=now}
        resetEvidence(s);states[pid]=s
    end
    return s
end
local function nonce(s)
    local random=tes3mp.GenerateRandomString and tes3mp.GenerateRandomString(24)
    if type(random)~="string" or #random<16 or not tes3mp.GetSHA256Hash then return nil end
    local hash=tes3mp.GetSHA256Hash(random.."|"..tostring(s.auth.id).."|"..tostring(s.seq))
    local n=type(hash)=="string" and tonumber(hash:sub(1,6),16) or nil
    if n then n=n%8388607+1 end
    return n and n>0 and n~=s.nonce and n or nil
end
local function ack(pid,s)
    if not tes3mp.ClearClientGlobals or not tes3mp.AddClientGlobalInteger or not tes3mp.SendClientScriptGlobal then return false end
    tes3mp.ClearClientGlobals()
    local LONG=enumerations and enumerations.variableType and enumerations.variableType.LONG or 2
    tes3mp.AddClientGlobalInteger("btw_ot_session",s.auth.id,LONG)
    tes3mp.AddClientGlobalInteger("btw_ot_seq",s.seq,LONG)
    tes3mp.AddClientGlobalInteger("btw_ot_nonce",s.nonce,LONG)
    tes3mp.SendClientScriptGlobal(pid,false,false)
    return true
end
local function issue(pid,s,now)
    local n=nonce(s);if not n then log(3,"Nonce source unavailable; no enforcement interval opened");return false end
    s.nonce,s.sent=n,now
    return ack(pid,s)
end
local function allow(s,now)
    local d=elapsed(now,s.tokenAt)
    if d>2147483647 then s.tokens=6 else s.tokens=math.min(6,s.tokens+d/1000) end
    s.tokenAt=now
    if s.tokens<1 then return false end;s.tokens=s.tokens-1;return true
end
function M.Report(pid,cmd)
    local now=clock();local a,o=auth(pid)
    if not now or not a or type(cmd)~="table" or cmd[1]~="btwtime" or (#cmd~=4 and #cmd~=11) then return false end
    local protocol=integer(cmd[2],1,1);local marker=integer(cmd[3],1,2147483647)
    if protocol~=M.Config.protocol or marker~=a.id then return false end
    local s=state(pid,a,now);if s.closed or not allow(s,now) then return false end
    if #cmd==4 and cmd[4]=="hello" then
        -- Retransmitted hello NEVER shifts the server time origin forward.
        if not s.nonce then return issue(pid,s,now) end
        return ack(pid,s)
    end
    if #cmd~=11 then return false end
    local n=integer(cmd[4],1,8388607);local seq=integer(cmd[5],1,8388607)
    local epoch=integer(cmd[6],0,4294967295);local ref=integer(cmd[7],0,3600000)
    local fast=integer(cmd[8],0,115200000);local localStreak=integer(cmd[9],0,86400000)
    local localLead=integer(cmd[10],0,2764800000);local flags=integer(cmd[11],7,7)
    if not n or not seq or not epoch or not ref or not fast or not localStreak or not localLead or not flags then return false end
    local signature=table.concat(cmd," ")
    if seq==s.previousSeq and n==s.previousNonce and signature==s.previousSignature then return ack(pid,s) end
    if n~=s.nonce or seq~=s.seq then return false end
    local dt=elapsed(now,s.sent)
    s.previousSeq,s.previousNonce,s.previousSignature=seq,n,signature
    s.seq=s.seq+1;if s.seq>8388607 then s.seq=1 end
    s.lastSeen,s.hasHeartbeat=now,true
    local valid = dt>=M.Config.minWindowMs and dt<=M.Config.maxWindowMs and ref>=500 and ref<=dt*32
        and fast<=ref*32+32
    if s.epoch~=epoch then resetEvidence(s) end
    s.epoch=epoch
    if not valid then resetEvidence(s)
    else
        local peak=math.max(ref,fast)
        -- Server send->receive elapsed is an upper bound for the legitimate
        -- client's interval AFTER receipt of that nonce. Packet latency adds
        -- time to dt; delayed/retried responses cannot create a positive lead.
        local excess=peak-dt-M.Config.allowanceMs
        local accelerated=peak>dt*M.Config.ratio+M.Config.allowanceMs
        if accelerated and excess>0 then
            s.streak=s.streak+math.min(ref,dt);s.lead=s.lead+excess;s.windows=s.windows+1
        else resetEvidence(s) end
    end
    if s.streak>M.Config.durationMs and s.lead>M.Config.leadMs and s.windows>=M.Config.minimumWindows
        and localStreak>M.Config.durationMs and localLead>M.Config.leadMs then
        -- Re-check the current connection immediately before writing a ban.
        local current=auth(pid)
        if current~=a or current.hardware~=s.hardware then resetEvidence(s);return false end
        local reason="Устойчивое ускорение времени: "..tostring(s.windows).." окон, обгон "..tostring(math.floor(s.lead)).." мс"
        log(2,"pid="..tostring(pid).." "..reason.." hw="..s.hardware:sub(1,12))
        if M.Config.autoBan then
            local name=tes3mp.GetName and tes3mp.GetName(pid) or (Players[pid] and Players[pid].name)
            if type(name)~="string" or type(o.BanName)~="function" then
                s.closed=true;kick(pid,"Не удалось выполнить серверную проверку. Повторите подключение.");return false
            end
            local ok,result=pcall(o.BanName,name,reason,"OblivionTime",pid)
            s.closed=true
            if not ok or result~=true then log(3,"Ban persistence failed for pid="..tostring(pid));kick(pid,"Ошибка сохранения блокировки. Обратитесь к администрации.");return false end
            s.banned=true
        else s.detected=true;resetEvidence(s) end
    end
    if s.closed then return true end
    return issue(pid,s,now)
end
function M.Poll()
    local now=clock();if not now then return end
    local stalled=lastPoll and elapsed(now,lastPoll)>10000
    lastPoll=now
    for pid,p in pairs(Players or {}) do
        local a=auth(pid)
        if a then
            local s=state(pid,a,now)
            if stalled then s.created,s.lastSeen=now,now;resetEvidence(s) end
            if not s.closed and M.Config.requireHeartbeat then
                local age=elapsed(now,s.created);local silent=elapsed(now,s.lastSeen)
                if (not s.hasHeartbeat and age>M.Config.graceMs) or (s.hasHeartbeat and silent>M.Config.idleMs) then
                    -- Missing or lost traffic: temporary disconnect only, NEVER hardware ban.
                    s.closed=true;kick(pid,"Проверка времени не получена. Обновите клиент или проверьте соединение.")
                end
            end
        else states[pid]=nil end
    end
end
function M.Start()
    if started then return true end
    local o=oblivion()
    if not o or type(o.GetSession)~="function" or type(o.BanName)~="function" then log(3,"Load custom.oblivion with GetSession/BanName before OblivionTime; module inactive");return false end
    for _,key in ipairs({"GetMillisecondsSinceServerStart","GenerateRandomString","GetSHA256Hash","ClearClientGlobals","AddClientGlobalInteger","SendClientScriptGlobal","CreateTimer","StartTimer"}) do
        if type(tes3mp and tes3mp[key])~="function" then log(3,"Required API missing: "..key.."; module inactive");return false end
    end
    if not clock() then log(3,"Monotonic time unavailable; module inactive");return false end
    local delay=M.Config.pollMs -- native TimerAPI uses milliseconds
    timerId=tes3mp.CreateTimer("BTWOblivionTimePoll",delay)
    if type(timerId)~="number" or timerId<0 then timerId=nil;return false end
    local ok,result=pcall(tes3mp.StartTimer,timerId)
    if not ok or result==false then timerId=nil;return false end
    started=true;return true
end
function BTWOblivionTimePoll()
    M.Poll();if started and timerId~=nil then tes3mp.StartTimer(timerId) end
end
_G.BTWOblivionTimePoll=BTWOblivionTimePoll
customCommandHooks.registerCommand("btwtime",function(pid,cmd) return M.Report(pid,cmd) end)
customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid) states[pid]=nil end)
customEventHooks.registerHandler("OnServerInit",function() M.Start() end)
-- Read-only diagnostic copy: full digest remains inside Oblivion, not this API.
function M.Status(pid)
    local s=states[pid];if not s then return nil end
    return {seq=s.seq,streak=s.streak,lead=s.lead,windows=s.windows,banned=s.banned==true,closed=s.closed==true,detected=s.detected==true}
end
return M
