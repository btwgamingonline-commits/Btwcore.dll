-- Production broadcaster with deterministic network/record fixtures.
local root=assert(arg[1]);local path=root.."/server/btwCombatPerks68.lua"
local catalog={}
for c=1,9 do catalog[c]={{criticalChance=true},{criticalPower=true}} end
catalog[3]={{criticalPower=true},{summonAttackSpeed=true},{name="old"},{criticalChance=true}}
catalog[4]={{name="old"},{criticalPower=true},{criticalChance=true}}
package.preload["custom.btwSkillCatalog"]=function()return catalog end
local function newPlayer(name)
    return {accountName=name,cellsLoaded={"A"},summons={},logged=true,data={attributes={}},
        IsLoggedIn=function(self)return self.logged end}
end
local names={[0]="Арранус",[1]="Necro",[2]="Late"}
Players={[0]=newPlayer(names[0]),[1]=newPlayer(names[1])}
LoadedCells={A={authority=0,data={objectData={}}},B={authority=1,data={objectData={}}}}
local hooks,packets,buffer={},{},{}
customEventHooks={registerHandler=function(name,fn)
    hooks[name]=hooks[name] or {};table.insert(hooks[name],fn)
end}
tes3mp={GetMillisecondsSinceServerStart=function()return 1234 end,
    GetName=function(pid)return names[pid] end,
    ClearClientGlobals=function()buffer={}end,
    AddClientGlobalInteger=function(k,v,t)
        assert(type(k)=="string" and type(v)=="number" and v%1==0 and t==1)
        buffer[k]=v
    end,
    SendClientScriptGlobal=function(pid,a,b)
        assert(a==false and b==false)
        local copy={};for k,v in pairs(buffer)do copy[k]=v end
        packets[#packets+1]={pid=pid,values=copy}
    end}
local function trigger(name,...)
    for _,fn in ipairs(hooks[name] or {})do fn({validDefaultHandler=true,validCustomHandlers=true},...)end
end
local classes={[0]=4,[1]=3,[2]=2}
local levels={[0]={[2]=3,[3]=2},[1]={[1]=8,[2]=7,[4]=10},[2]={[1]=1,[2]=1}}
local M=dofile(path)
M.Install(function(pid)return classes[pid]end,function(pid,c,n)
    assert(c==classes[pid]);return (levels[pid] or {})[n] or 0
end)
local epoch=M.GetEpoch();assert(epoch>0 and epoch<=8388607 and epoch%1==0)
local pk="btw_cp68_p12936764_266228186"
local function latest(pid,key)
    for i=#packets,1,-1 do if packets[i].pid==pid and packets[i].values[key]~=nil then return packets[i].values[key],packets[i].values end end
end
local function assertVersion(pid,key,value,version)
    local found,values=latest(pid,key);assert(found==value,key.." expected "..tostring(value)..", got "..tostring(found))
    assert(values["btw_cv68_"..key:sub(10)]==version and values.btw_ce68==epoch)
end
assert(M.Refresh(0));assert(#packets==3);assert(packets[#packets].values.btw_crit101==50 and packets[#packets].pid==0)
assertVersion(0,pk,2+16*3,epoch);assertVersion(1,pk,2+16*3,epoch)
local before=#packets
for i=1,100 do assert(M.Refresh(0)) end
assert(#packets==before,"unchanged refresh emitted network traffic")

local uid="0-42";local ak="btw_cp68_a0_42"
Players[1].summons[uid]="skeleton"
LoadedCells.A.data.objectData[uid]={refId="skeleton",stats={healthCurrent=100},summon={summoner={pid=1}}}
M.Refresh(1)
local packed=8192+10+16*8+256*7
assertVersion(0,ak,packed,epoch);assertVersion(1,ak,packed,epoch)
-- Necromancer's own body has no critical or attack-speed bonus.
local blood="btw_ci216_a0_42"
levels[1][6]=10
Players[1].data.attributes.Intelligence={base=220,modifier=95,damage=10}
trigger("OnPlayerAttribute",1)
assertVersion(0,blood,30,epoch)
before=#packets
Players[1].data.attributes.Intelligence.base=230
trigger("OnPlayerAttribute",1)
assert(#packets==before)
Players[1].data.attributes.Intelligence.modifier=170
trigger("OnPlayerAttribute",1)
assertVersion(0,blood,30,epoch) -- 390 remains the 300 band
Players[1].data.attributes.Intelligence.damage=0
trigger("OnPlayerAttribute",1)
assertVersion(0,blood,40,epoch)
assert(M.OwnedActor216(uid,LoadedCells.A.data.objectData[uid])==1)
local ownZero=0
for _,packet in ipairs(packets)do for k,v in pairs(packet.values)do
    if k:match("^btw_cp68_p")and k~=pk and v==0 then ownZero=ownZero+1 end
end end
assert(ownZero>=2)
-- RC81 uses one exact 13-bit profile, without extra per-actor global names.
levels[1][22]=5;before=#packets;M.Refresh(1)
assertVersion(0,ak,packed+4096,epoch)
for i=before+1,#packets do for key in pairs(packets[i].values)do
 assert(not key:match('^btw_cd81_')and not key:match('^btw_cw81_')and not key:match('^btw_cz81_'))
end end
levels[1][22]=4;M.Refresh(1);assertVersion(0,ak,packed,epoch)
-- Authority migration does not change an actor's perks or emit a new profile.
before=#packets;LoadedCells.A.authority=1;M.Refresh(1);assert(#packets==before)
levels[1][4]=1;levels[1][1]=10;levels[1][2]=2;M.Refresh(1)
packed=8192+1+16*10+256*2;assertVersion(0,ak,packed,epoch)

-- The late client receives current profiles plus currentboot, including zeros.
Players[2]=newPlayer(names[2]);before=#packets;M.FullSync(2)
assert(#packets==before+1 and packets[#packets].pid==2)
assertVersion(2,ak,packed,epoch);assertVersion(2,pk,50,epoch)

-- Dead/missing/mismatched records revoke perks, rather than trusting p.summons.
LoadedCells.A.data.objectData[uid].stats.healthCurrent=0;trigger("OnActorDeath")
assertVersion(0,ak,0,0)
LoadedCells.A.data.objectData[uid].stats.healthCurrent=100;M.Refresh(1)
assertVersion(0,ak,packed,epoch)
LoadedCells.A.data.objectData[uid].refId="unrelated";M.Refresh(1);assertVersion(0,ak,0,0)
LoadedCells.A.data.objectData[uid].refId="skeleton";M.Refresh(1)
LoadedCells.A.data.objectData[uid].summon.summoner={pid=0};M.Refresh(1);assertVersion(0,ak,0,0)
LoadedCells.A.data.objectData[uid].summon.summoner={pid=1};M.Refresh(1)
Players[0].summons[uid]="skeleton";M.Refresh(0);M.Refresh(1);assertVersion(0,ak,0,0)
Players[0].summons[uid]=nil;M.Refresh(1);assertVersion(0,ak,packed,epoch)
local obj=LoadedCells.A.data.objectData[uid];LoadedCells.A.data.objectData[uid]=nil
trigger("OnObjectDelete");assertVersion(0,ak,0,0)
-- A loaded remote cell is valid even when no longer loaded by the summoner.
LoadedCells.B.data.objectData[uid]=obj;Players[1].cellsLoaded={};M.Refresh(1)
assertVersion(0,ak,packed,epoch)

-- Class change removes the summon bonus and gives only the new body profile.
classes[1]=4;levels[1]={[2]=1,[3]=3};M.Refresh(1)
assertVersion(0,ak,0,epoch)
classes[1]=3;levels[1]={[1]=8,[2]=7,[4]=10};M.Refresh(1)
assertVersion(0,ak,8192+10+16*8+256*7,epoch)

-- Transfer: an old owner's later refresh/forget cannot erase a new owner's entry.
Players[1].summons[uid]=nil;Players[0].summons[uid]="skeleton"
obj.summon.summoner={pid=0};classes[0]=3;levels[0]={[1]=3,[2]=4,[4]=5}
M.Refresh(0);local transferred=8192+5+16*3+256*4;assertVersion(2,ak,transferred,epoch)
before=#packets;M.Forget(1)
for i=before+1,#packets do assert(packets[i].values[ak]==nil,"former owner erased transferred actor")end
assert(M.Refresh(1)==false,"logout session republished profiles")
M.FullSync(2);assertVersion(2,ak,transferred,epoch)

-- Disconnection revokes body/actors; reconnect cannot inherit that session.
before=#packets;trigger("OnPlayerDisconnect",0)
assertVersion(2,ak,0,0)
for i=before+1,#packets do assert(packets[i].pid~=0)end
before=#packets;assert(M.Refresh(0)==false and #packets==before)
Players[0]=newPlayer(names[0]);classes[0]=4;levels[0]={[2]=1,[3]=1}
trigger("OnPlayerAuthentified",0);assertVersion(2,pk,17,epoch)
-- Old actor globals are not kept as server tombstones in snapshots.
M.FullSync(2);assert(packets[#packets].values[ak]==nil)

-- Empty boot still sends its epoch, invalidating cached profiles from old boots.
trigger("OnPlayerDisconnect",0);trigger("OnPlayerDisconnect",2)
Players={};packets={};package.loaded["custom.btwSkillCatalog"]=catalog
local E=dofile(path);Players[2]=newPlayer(names[2]);E.FullSync(2)
assert(#packets==1 and packets[1].values.btw_ce68==E.GetEpoch())
local keys=0;for _ in pairs(packets[1].values)do keys=keys+1 end;assert(keys==1)
print("PASS combat perks68: dynamic nodes, exact UTF8 keys, class3 exclusion, real summon ownership, epochs, authority transfer, late join, revocation and zero unchanged traffic")
