-- Server-authored combat profiles. Clients roll only at the native damage
-- authority; these globals carry learned levels, never client-chosen damage.
local M = { MAX_SUMMONS = 64 }
local catalog = require("custom.btwSkillCatalog")
local entries, states = {}, {}
local spirits = {}
local disconnected = setmetatable({}, {__mode="v"})
local classProvider, levelProvider, installed
local clock = tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart() or 0
local epoch = ((os.time() % 8388607) * 131 + (tonumber(clock) or 0) + math.random(0,8388606)) % 8388607 + 1

local function player(pid)
    local p=Players and Players[pid]
    if p and p~=disconnected[pid] and p.IsLoggedIn and p:IsLoggedIn() then return p end
end
local function call(fn,...)
    if type(fn)~="function" then return nil end
    local ok,result=pcall(fn,...)
    if ok then return result end
end
local function level(value)
    value=tonumber(value)
    if not value or value~=value or value==math.huge or value==-math.huge then return 0 end
    return math.max(0,math.min(10,math.floor(value)))
end
local function nodes(class)
    local chance,power,speed
    for n,d in ipairs(catalog[class] or {}) do
        if d.criticalChance then chance=n end
        if d.criticalPower then power=n end
        if d.summonAttackSpeed then speed=n end
    end
    return chance,power,speed
end
local function profile(pid,class)
    local c,p,s=nodes(class)
    return (c and level(call(levelProvider,pid,class,c)) or 0)
        +16*(p and level(call(levelProvider,pid,class,p)) or 0)
        +256*(s and class==3 and level(call(levelProvider,pid,class,s)) or 0)
        +4096*(class==3 and level(call(levelProvider,pid,3,22))>=5 and 1 or 0)
end
local function playerKey(name)
    if type(name)~="string" or name=="" or #name>192 or name:find("%z") then return nil end
    local h1,h2=1,7
    for i=1,#name do
        local b=name:byte(i)
        h1=(h1*131+b)%2147483647
        h2=(h2*137+b)%2147483647
    end
    return string.format("btw_cp68_p%.0f_%.0f",h1,h2)
end
local function actorKey(uid)
    if type(uid)~="string" then return nil end
    local ref,mp=uid:match("^(%d+)%-(%d+)$")
    ref,mp=tonumber(ref),tonumber(mp)
    if not ref or not mp or ref>4294967295 or mp>4294967295 or ref+mp==0 then return nil end
    return string.format("btw_cp68_a%.0f_%.0f",ref,mp)
end
local function dead(obj)
    local hp=tonumber(obj.stats and obj.stats.healthCurrent)
    local death=tonumber(obj.deathState)
    return hp and hp<=0 or obj.deathState==true or death and death>0
end
local function ownerMatches(pid,p,uid,obj)
    if type(obj)~="table" or obj.cellChangeTo or dead(obj) then return false end
    local ref=p.summons and p.summons[uid]
    if ref==nil then return false end
    if type(ref)=="string" and (type(obj.refId)~="string" or ref:lower()~=obj.refId:lower()) then return false end
    local summoner=type(obj.summon)=="table" and obj.summon.summoner
    if type(summoner)=="table" then
        if summoner.pid~=nil then
            if tonumber(summoner.pid)~=pid then return false end
        else
            local name=summoner.playerName or summoner.accountName or summoner.name
            if type(name)~="string" or (name~=p.accountName and name~=call(tes3mp.GetName,pid)) then return false end
        end
    elseif summoner~=nil then
        return false
    end
    -- A stale or duplicated server summon index cannot transfer ownership.
    for other,q in pairs(Players or {}) do
        if other~=pid and q.summons and q.summons[uid]~=nil then return false end
    end
    return true
end
function M.OwnedActor216(uid,obj)
    if type(obj)~="table" or not obj.summon then return nil end
    for pid in pairs(Players or {}) do
        local p=player(pid)
        if p and p.summons and p.summons[uid] and ownerMatches(pid,p,uid,obj) then return pid end
    end
end
local function bloodBond216(pid,p,class)
    local rank=class==3 and level(call(levelProvider,pid,3,6)) or 0
    local attr=rank>0 and p.data.attributes and p.data.attributes.Intelligence
    if type(attr)~="table" then return 0 end
    local value=(tonumber(attr.base) or 0)+(tonumber(attr.modifier) or 0)-(tonumber(attr.damage) or 0)
    if value~=value or value<=0 or value==math.huge then return 0 end
    return math.min(8388607,rank*math.floor(value/100))
end
local function findOwned(pid,p,uid,hint)
    local function check(name)
        local cell=LoadedCells and LoadedCells[name]
        local obj=cell and cell.data and cell.data.objectData and cell.data.objectData[uid]
        return ownerMatches(pid,p,uid,obj)
    end
    if hint and check(hint) then return hint end
    for _,name in pairs(p.cellsLoaded or {}) do if check(name) then return name end end
    for name in pairs(LoadedCells or {}) do if check(name) then return name end end
end
local function send(delta,only,exclude,force)
    if not force and not next(delta) then return end
    tes3mp.ClearClientGlobals()
    tes3mp.AddClientGlobalInteger("btw_ce68",epoch,1)
    for key,value in pairs(delta) do
        tes3mp.AddClientGlobalInteger(key,value,1)
        tes3mp.AddClientGlobalInteger("btw_cv68_"..key:sub(10),entries[key] and epoch or 0,1)
    end
    if only~=nil then
        if player(only) then tes3mp.SendClientScriptGlobal(only,false,false) end
    else
        for pid in pairs(Players or {}) do
            if pid~=exclude and player(pid) then tes3mp.SendClientScriptGlobal(pid,false,false) end
        end
    end
end
local function removeState(state,delta)
    if not state then return end
    for key in pairs(state.keys) do
        local entry=entries[key]
        if entry and entry.owner==state then entries[key]=nil;delta[key]=0 end
    end
end
function M.GetEpoch() return epoch end
function M.SpiritBonus(pid)
    local buff=spirits[pid]
    if buff and buff.player==player(pid) and buff.expires>os.time() then return buff.power end
    return 0
end
function M.GrantSpirit(pid,power,seconds)
    local p=player(pid)
    if not p then return false end
    if M.SpiritBonus(pid)>power then return false end
    spirits[pid]={player=p,power=power,expires=os.time()+seconds}
    return M.Refresh(pid)
end
function M.Forget(pid)
    local delta={}
    removeState(states[pid],delta)
    states[pid]=nil
    spirits[pid]=nil
    disconnected[pid]=Players and Players[pid] or nil
    send(delta,nil,pid)
end
function M.Refresh(pid)
    local p=player(pid)
    if not p then
        if states[pid] then M.Forget(pid) end
        return false
    end
    local state=states[pid]
    local delta={}
    if not state or state.player~=p then
        removeState(state,delta)
        state={player=p,keys={},locations={}};states[pid]=state
    end
    local desired,locations={},{}
    local class=tonumber(call(classProvider,pid)) or 0
    if class%1~=0 or class<1 or class>9 then class=0 end
    local packed=profile(pid,class)
    local blood=bloodBond216(pid,p,class)
    local spirit=M.SpiritBonus(pid)
    local key=playerKey(call(tes3mp.GetName,pid))
    local fire,frost,shock=0,0,0
    if class==2 then
        fire=level(call(levelProvider,pid,2,15))
        frost=level(call(levelProvider,pid,2,16))
        shock=level(call(levelProvider,pid,2,17))
    end
    local mage=(fire>0 and 1 or 0)+(frost>0 and 2 or 0)+(shock>0 and 4 or 0)
    local mageRanks=fire+16*frost+256*shock
    if key then
        local mk="btw_cm68_"..key:sub(10)
        local rk="btw_mr68_"..key:sub(10)
        if mage>0 or state.keys[mk] then desired[mk]=mage end
        if mageRanks>0 or state.keys[rk] then desired[rk]=mageRanks end
        desired[key]=class~=3 and packed or 0
        desired["btw_ca87_"..key:sub(10)]=class==7 and (
            level(call(levelProvider,pid,7,11))+16*level(call(levelProvider,pid,7,12))+256*level(call(levelProvider,pid,7,13))) or 0
        local sk,wk="btw_cs95_"..key:sub(10),"btw_cw95_"..key:sub(10)
        local offense=class==6 and (level(call(levelProvider,pid,6,1))+16*level(call(levelProvider,pid,6,17)))
            or class==9 and 256*level(call(levelProvider,pid,9,4))
            or class==8 and 4096*level(call(levelProvider,pid,8,18)) or 0
        if spirit>0 or state.keys[sk] then desired[sk]=spirit end
        if offense>0 or state.keys[wk] then desired[wk]=offense end
    end
    local ids={}
    for uid in pairs(p.summons or {}) do if actorKey(uid) then ids[#ids+1]=uid end end
    table.sort(ids)
    for i=1,math.min(#ids,M.MAX_SUMMONS) do
        local uid=ids[i]
        local cell=findOwned(pid,p,uid,state.locations[uid])
        if cell then
            locations[uid]=cell;local k=actorKey(uid);desired[k]=class==3 and packed+8192 or 0
            local sk,bk="btw_cs95_"..k:sub(10),"btw_ci216_"..k:sub(10)
            if blood>0 or state.keys[bk] then desired[bk]=blood end
            local power=class==3 and spirit or 0
            if power>0 or state.keys[sk] then desired[sk]=power end
        end
    end
    for old in pairs(state.keys) do
        if desired[old]==nil then
            local entry=entries[old]
            if entry and entry.owner==state then entries[old]=nil;delta[old]=0 end
        end
    end
    for current,value in pairs(desired) do
        local entry=entries[current]
        if not entry or entry.value~=value or entry.owner~=state then
            entries[current]={owner=state,value=value};delta[current]=value
        end
    end
    state.keys=desired;state.locations=locations;state.blood=blood
    send(delta)
    -- Own profile is independent of display-name/canonical-name storage.
    local own=class~=3 and packed or 0
    if state.own101~=own or state.ownMage224~=mageRanks or state.ownSpirit205~=spirit then
        tes3mp.ClearClientGlobals();tes3mp.AddClientGlobalInteger('btw_crit101',own,1)
        tes3mp.AddClientGlobalInteger('btw_critver101',epoch,1);tes3mp.AddClientGlobalInteger('btw_ce68',epoch,1)
        tes3mp.AddClientGlobalInteger('btw_mage134',mage,1)
        tes3mp.AddClientGlobalInteger('btw_mage_ranks224',mageRanks,1)
        tes3mp.AddClientGlobalInteger('btw_spirit205',spirit,1)
        tes3mp.SendClientScriptGlobal(pid,false,false);state.own101=own;state.ownMage224=mageRanks;state.ownSpirit205=spirit
    end
    return true
end
function M.Roll101(pid)
    local p=player(pid);local class=p and tonumber(call(classProvider,pid))or 0
    if not p or class==3 then return 1 end
    local bits=profile(pid,class);local c=bits%16;local power=math.floor(bits/16)%16
    local threshold=c>0 and 200+math.floor(((c-1)*2300+4)/9)or 0
    if threshold>0 and math.random(0,9999)<threshold then return 2+.25*power end
    return 1
end
function M.FullSync(pid)
    if not player(pid) then return false end
    local snapshot={};for key,entry in pairs(entries) do snapshot[key]=entry.value end
    send(snapshot,pid,nil,true)
    return true
end
local function refreshAll()
    local ids={};for pid in pairs(states) do ids[#ids+1]=pid end
    for _,pid in ipairs(ids) do M.Refresh(pid) end
end
function M.Install(getCurrentClass,getNodeLevel)
    classProvider,levelProvider=getCurrentClass,getNodeLevel
    if installed then return M end
    installed=true
    customEventHooks.registerHandler("OnPlayerAuthentified",function(_,pid)
        disconnected[pid]=nil;M.Refresh(pid);M.FullSync(pid)
    end)
    customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid) M.Forget(pid) end)
    customEventHooks.registerHandler("OnPlayerCellChange",function(_,pid) M.Refresh(pid) end)
    customEventHooks.registerHandler("OnPlayerAttribute",function(status,pid)
        if status and (status.validDefaultHandler==false or status.validCustomHandlers==false) then return end
        local state,p=states[pid],player(pid)
        if state and p and state.player==p and state.blood~=bloodBond216(pid,p,tonumber(call(classProvider,pid))) then
            M.Refresh(pid)
        end
    end)
    customEventHooks.registerHandler("OnActorDeath",refreshAll)
    customEventHooks.registerHandler("OnObjectDelete",refreshAll)
    return M
end
return M
