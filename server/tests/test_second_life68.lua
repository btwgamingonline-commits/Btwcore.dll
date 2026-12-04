-- Execute the production helper against real CoreScripts callback semantics.
local root=arg[1] or "."
local checks=0
local function check(value,message)
    checks=checks+1;assert(value,message or ("check "..checks))
end
local function fixture(level)
    local f={level=level or 1,epoch=123,cache=100,created=0,restarts=0,requests=0,saves=0,healthSets=0,
        sentStats=0,ordinary=0,packets={},timers={},handlers={},validators={},commands={},buffer={}}
    enumerations={log={ERROR=3},resurrect={REGULAR=0}}
    local function person(name)
        local p={accountName=name or "Арранус",data={stats={healthBase=100,healthCurrent=100},spellsActive={old={}}},logged=true}
        function p:IsLoggedIn()return self.logged end
        function p:QuicksaveToDrive()f.saves=f.saves+1 end
        function p:ProcessDeath()f.ordinary=f.ordinary+1 end
        return p
    end
    f.newPlayer=person;f.player=person();Players={[1]=f.player}
    customEventHooks={
        registerHandler=function(name,fn)f.handlers[name]=fn end,
        registerValidator=function(name,fn)f.validators[name]=fn end,
        makeEventStatus=function(default,custom)return {validDefaultHandler=default,validCustomHandlers=custom}end}
    customCommandHooks={registerCommand=function(name,fn)f.commands[name]=fn end}
    tes3mp={
        LogMessage=function(_,_)end,SendMessage=function(_,_,_)end,
        ClearClientGlobals=function()f.buffer={}end,
        AddClientGlobalInteger=function(key,value,t)check(t==1);f.buffer[key]=value end,
        SendClientScriptGlobal=function(pid,others,skip)
            check(pid==1 and others==false and skip==false)
            local copy={};for k,v in pairs(f.buffer)do copy[k]=v end;f.packets[#f.packets+1]=copy
        end,
        CreateTimerEx=function(name,ms,fmt,pid)
            check(name=="BTWSecondLife68Timer" and fmt=="i" and pid==1)
            local id=f.created;f.created=id+1;f.timers[id]={delay=ms,elapsed=false};return id
        end,
        StartTimer=function(id)check(f.timers[id]~=nil);f.timers[id].elapsed=false;f.timers[id].running=true end,
        RestartTimer=function(id,ms)
            check(f.timers[id]~=nil);f.restarts=f.restarts+1
            f.timers[id].delay=ms;f.timers[id].elapsed=false;f.timers[id].running=true
        end,
        StopTimer=function(id)if f.timers[id]then f.timers[id].running=false end end,
        IsTimerElapsed=function(id)return f.timers[id] and f.timers[id].elapsed or false end,
        SetHealthCurrent=function(pid,value)check(pid==1);f.healthSets=f.healthSets+1;f.cache=value end,
        GetHealthCurrent=function(pid)check(pid==1);return f.cache end,
        SendStatsDynamic=function()f.sentStats=f.sentStats+1;error("Lua must never send a corrected/zero health packet")end,
        Resurrect=function(pid,kind)check(pid==1 and kind==0);f.requests=f.requests+1 end}
    local m=dofile(root.."/server/btwSecondLife68.lua")
    m.Install(function(pid)check(pid==1);return f.level end,function()return f.epoch end)
    f.module=m
    function f:death(status)return self.validators.OnPlayerDeath(status or {validDefaultHandler=true,validCustomHandlers=true},1)end
    function f:tick()
        local timer=self.timers[0];check(timer~=nil);timer.elapsed=true;timer.running=false
        _G.BTWSecondLife68Timer(1)
    end
    function f:ack()
        local s=m.State(1);check(s and s.phase=="arming")
        return self.commands.btwsecondlife68(1,{"btwsecondlife68",tostring(s.token),tostring(s.epoch)})
    end
    function f:resurrectAck()self.handlers.OnPlayerResurrect({},1)end
    function f:finish(health)
        self:resurrectAck();check(self.cache==0,"ACK must clear stale positive cache without a packet")
        self.cache=health;self:tick()
    end
    return f
end

do
    local f=fixture(1);local status=f:death()
    check(not status.validDefaultHandler and status.validCustomHandlers)
    check(f.player.data.stats.healthCurrent==0 and not next(f.player.data.spellsActive))
    check(f.created==1 and f.timers[0].delay==18000,"native timer zero is valid")
    local token=f.module.State(1).token
    f:death();check(f.module.State(1).token==token and f.created==1)
    f:tick();check(f.module.State(1).phase=="arming" and f.requests==0)
    local packet=f.packets[#f.packets]
    check(packet.btw_sl68_token==token and packet.btw_sl68_epoch==123 and packet.btw_ce68==123)
    check(packet.btw_sl68_percent==5)
    local polls=f.module.State(1).polls
    _G.BTWSecondLife68Timer(1)
    check(f.module.State(1).polls==polls,"queued early callback cannot advance restarted timer")
    check(not f.module.Acknowledge(1,token+1,123))
    check(not f.module.Acknowledge(1,token,124))
    check(not f.commands.btwsecondlife68(1,{"btwsecondlife68",token,123,"extra"}))
    check(f.requests==0,"cross-channel resurrection cannot occur before validated arm ACK")
    check(f:ack());check(f.requests==1 and f.module.State(1).phase=="request" and f.cache==0)
    check(not f.module.Acknowledge(1,token,123) and f.requests==1,"one arm triggers one request")
    f.cache=125 -- old packet in flight, received before resurrection ACK
    f:finish(7.5) -- actual native maximum 150 * 5%, not saved base 100
    check(f.module.State(1)==nil and f.player.data.stats.healthCurrent==7.5)
    check(f.saves==1 and f.sentStats==0 and f.healthSets==2)
    packet=f.packets[#f.packets]
    check(packet.btw_sl68_token==0 and packet.btw_sl68_epoch==0 and packet.btw_ce68==nil)
    f.cache=2.5;_G.BTWSecondLife68Timer(1)
    check(f.cache==2.5 and f.healthSets==2,"ordinary later damage is never overwritten")
end

do
    local f=fixture(1);f:death();f:tick();check(f:ack());f:finish(2.5)
    check(f.player.data.stats.healthCurrent==2.5,"damage between native revival and server snapshot is preserved")
end
do
    local f=fixture(10);f:death();check(f.timers[0].delay==3000 and f.module.State(1).percent==100)
    f:tick();check(f:ack());f:finish(150);check(f.player.data.stats.healthCurrent==150)
end
do
    local f=fixture(0);local status=f:death();check(status.validDefaultHandler and f.created==0)
    f.level=1;status=f:death({validDefaultHandler=false,validCustomHandlers=true})
    check(status.validDefaultHandler==false and f.module.State(1)==nil)
    status=f:death({validDefaultHandler=true,validCustomHandlers=false})
    check(not status.validDefaultHandler and not status.validCustomHandlers)
end
do
    local f=fixture(1);f:death();f:tick()
    for _=1,200 do f:tick()end
    check(f.module.State(1)==nil and f.ordinary==1 and f.requests==0 and f.created==1)
    check(f.packets[#f.packets].btw_sl68_token==0,"missing/disabled native capability times out to ordinary respawn")
end
do
    local f=fixture(1);f:death();local old=f.module.State(1).token
    f.handlers.OnPlayerResurrect({},1)
    check(f.module.State(1)==nil and f.requests==0,"ordinary resurrection cancels pending skill")
    f:death();check(f.module.State(1).token~=old)
    f.module.Timer(1,old);check(f.module.State(1).phase=="waiting")
    f:tick();f.handlers.OnPlayerResurrect({},1)
    check(f.module.State(1)==nil and not f.module.Acknowledge(1,old,123))
end
do
    local f=fixture(1);f:death();f:tick();local old=f.module.State(1)
    Players[1]=f.newPlayer("Арранус") -- same account string, different session object
    check(not f.module.Acknowledge(1,old.token,old.epoch))
    check(f.module.State(1)==nil and f.requests==0 and f.ordinary==0)
    f:death();check(f.created==1 and f.module.State(1).phase=="waiting")
    _G.BTWSecondLife68Timer(1)
    check(f.module.State(1).phase=="waiting","stale callback cannot trigger a new PID session before deadline")
    f.handlers.OnPlayerDisconnect({},1);check(f.module.State(1)==nil and not f.timers[0].running)
    f.handlers.OnPlayerAuthentified({},1);check(f.packets[#f.packets].btw_sl68_token==0)
end
do
    local f=fixture(1);f:death();f:tick();local s=f.module.State(1)
    for _,bad in ipairs({0,-1,1.5,math.huge,"bad"})do
        check(not f.module.Acknowledge(1,bad,s.epoch))
        check(not f.module.Acknowledge(1,s.token,bad))
    end
    f.epoch=124;check(not f.module.Acknowledge(1,s.token,s.epoch))
    f.epoch=123;f.level=0;check(not f.module.Acknowledge(1,s.token,s.epoch))
    check(f.module.State(1)==nil and f.ordinary==1 and f.requests==0)
end
do
    local f=fixture(1);f:death();f:tick()
    tes3mp.Resurrect=function()error("RPC unavailable")end
    check(not f:ack());check(f.ordinary==1 and f.module.State(1)==nil and f.sentStats==0)
end
do
    local f=fixture(1);tes3mp.IsTimerElapsed=nil
    check(f:death().validDefaultHandler and f.module.State(1)==nil)
end
do
    local f=fixture(1)
    for _=1,100 do f:death();f:tick();check(f:ack());f:finish(5)end
    check(f.created==1 and f.saves==100 and f.requests==100,"timer handles are reused rather than allocated every death/poll")
end

local src=assert(io.open(root.."/server/btwSecondLife68.lua","r")):read("*a")
check(not src:find('registerHandler%("OnPlayerStatsDynamic"'))
check(not src:find('registerValidator%("OnPlayerStatsDynamic"'))
check(not src:find('SendStatsDynamic%('))
check(not src:find('FreeTimer%('))
local function source(path)
    local file=assert(io.open(root.."/"..path,"r"));local text=file:read("*a");file:close();return text
end
local vendor="source/vendor/tes3mp_0_8_1/rc68_second_life/"
check(source(vendor.."PacketClientScriptGlobal.cpp"):find("orderChannel = CHANNEL_WORLDSTATE",1,true)~=nil)
check(source(vendor.."PlayerPacket.cpp"):find("orderChannel = CHANNEL_PLAYER",1,true)~=nil)
check(source(vendor.."PacketPlayerResurrect.cpp"):find(": PlayerPacket(peer)",1,true)~=nil)
check(source(vendor.."PacketPlayerStatsDynamic.cpp"):find(": PlayerPacket(peer)",1,true)~=nil)
check(source(vendor.."ProcessorPlayerResurrect.hpp"):find('CallbackIdentity("OnPlayerResurrect")',1,true)~=nil)
check(not source(vendor.."ProcessorPlayerStatsDynamic.hpp"):find("Script::Call",1,true))
local localPlayer=source("source/vendor/tes3mp_0_8_1/rc33_engine/apps__openmw__mwmp__LocalPlayer.cpp")
local begin=assert(localPlayer:find("void LocalPlayer::resurrect()",1,true))
local ack=assert(localPlayer:find("getPlayerPacket(ID_PLAYER_RESURRECT)",begin,true))
local forced=assert(localPlayer:find("updateStatsDynamic(true)",ack,true))
check(ack<forced,"native resurrection ACK must precede mandatory forced dynamic stats")
local nativeTimer=source(vendor.."TimerAPI.cpp")
local tick=assert(nativeTimer:find("void Timer::Tick()",1,true))
local ended=assert(nativeTimer:find("isEnded = true;",tick,true))
local callback=assert(nativeTimer:find("Call(args);",tick,true))
check(ended<callback,"native timer must become elapsed before invoking Lua")
local start=assert(nativeTimer:find("void Timer::Start()",1,true))
check(nativeTimer:find("isEnded = false;",start,true)~=nil,"restart clears native elapsed guard")
print("PASS SecondLife68: "..checks.." checks; arm ACK, real resurrection ACK/forced stats, modified max, damage, timer 0/reuse, sessions and fallback")
