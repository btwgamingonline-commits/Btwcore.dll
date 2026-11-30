local root=assert(arg[1])
local handlers,validators={},{}
local function reg(t,n,f)t[n]=t[n] or {};table.insert(t[n],f)end
customEventHooks={registerHandler=function(n,f)reg(handlers,n,f)end,registerValidator=function(n,f)reg(validators,n,f)end}
customCommandHooks={registerCommand=function()end}
local globals,packets={},{}
local now=1000;os.time=function()return now end
local names={[1]="alpha",[2]="beta",[3]="gamma",[4]="outsider"}
Players={}
local cells={[1]="1, 2",[2]="1, 2",[3]="1, 2",[4]="1, 2"}
local hp={100,100,100,47}
for i=1,4 do
 Players[i]={pid=i,accountName=names[i],data={},IsLoggedIn=function()return true end}
end
logicHandler={GetPlayerByName=function(n)for i,name in pairs(names)do if name==n then return Players[i]end end end}
tes3mp={
 GetCell=function(pid)return cells[pid]end,GetPosX=function(pid)return pid*16000+2 end,GetPosY=function(pid)return -pid*15000 end,
 GetHealthCurrent=function(pid)return hp[pid]end,GetHealthBase=function()return 100 end,
 GetMagickaCurrent=function()return 50 end,GetMagickaBase=function()return 100 end,
 GetFatigueCurrent=function()return 90 end,GetFatigueBase=function()return 100 end,
 GetName=function(pid)return names[pid]end,ClearClientGlobals=function()globals={}end,
 AddClientGlobalInteger=function(k,v)globals[k]=v end,
 SendClientScriptGlobal=function(pid,a,b)assert(not a and not b);packets[#packets+1]={pid=pid,g=globals}end,
}
enumerations={spellbook={ADD=1}}
LoadedCells={["1, 2"]={data={objectData={
 ["4-0"]={refId="troll",stats={healthBase=100,healthModified=100,healthCurrent=74}},
 ["5-0"]={refId="rat",stats={healthBase=40,healthCurrent=22}},
}}}}
local m=dofile(root.."/server/teamGroup.lua")
local function uv(f,k)
 for i=1,200 do local n,v=debug.getupvalue(f,i);if n==k then return v end;if not n then break end end
 error(k)
end
local sync=uv(m.SyncPartyHud,"syncPartyHud")
local groups=uv(uv(sync,"collectOnlineCompanions"),"getGroupData")
local pgroup=uv(groups,"playerGroup")
pgroup.alpha={alpha=true,beta=true,gamma=true}
local function event(n,...)
 for _,f in ipairs(handlers[n] or {}) do f(nil,...) end
end
sync(1,true);local g=packets[#packets].g
assert(g.btw_p_count==2 and g.btw_p_wm1==1 and g.btw_p_wx1==32000 and g.btw_p_tcount==0)
local before=#packets;sync(1,false);assert(#packets==before)
local function hit(pid,id)
 event("OnObjectHit",pid,"1, 2",{[id]={hit={success=true},hittingPid=pid}},nil)
end
hit(2,"4-0");hit(3,"4-0")
event("OnActorSpellsActive",3,"1, 2",{["5-0"]={spellActiveChangesAction=1,spellsActive={
  fire={{caster={pid=3},effects={{id=14,magnitude=12}}}}
}}})
event("OnObjectHit",2,"1, 2",nil,{[4]={hittingPid=2,hit={success=true}},[3]={hittingPid=2,hit={success=true}}})
sync(1,false);g=packets[#packets].g
assert(g.btw_p_tcount==3 and g.btw_p_th1==74 and g.btw_p_tm1==100 and g.btw_p_th2==22 and g.btw_p_th3==47)
assert(g.btw_p_tn1l==5 and g.btw_p_tn1_1~=nil)
LoadedCells["1, 2"].data.objectData["4-0"].stats.healthCurrent=61
sync(1,false);g=packets[#packets].g;assert(g.btw_p_th1==61 and g.btw_p_tn1l==nil and g.btw_p_maprev==nil)
-- Only same-party snapshots see the rows; no global broadcast.
sync(4,true);assert(packets[#packets].g.btw_p_tcount==0)
cells[2]="Cave"
sync(1,false);g=packets[#packets].g
assert(g.btw_p_wm1==2 and g.btw_p_wx1==32000 and g.btw_p_tcount==2)
now=1009;sync(1,false);g=packets[#packets].g;assert(g.btw_p_tcount==0)
pgroup.alpha={alpha=true};sync(1,false);g=packets[#packets].g
assert(g.btw_p_wm1==0 and g.btw_p_wm2==0 and g.btw_p_tcount==0)
print("PASS party126: private exterior/last positions, physical and hostile magic targets, shared target dedupe, live HP, no repeated names, expiration and group removal")

-- Both CoreScripts login aliases (and fresh characters) can signal one exact
-- session. Polling must never load accounts from disk, even with offline names.
local created,restarted=0,0
tes3mp.CreateTimerEx=function(n,ms,kind,pid)
 assert(n=="BTWPartyHUDDisplay" and ms==500 and kind=="i" and pid==1)
 created=created+1;return 0
end
tes3mp.StartTimer=function(id) assert(id==0) end
tes3mp.RestartTimer=function(id,ms) assert(id==0 and ms==500);restarted=restarted+1 end
tes3mp.StopTimer=function(id)assert(id==0)end
time={seconds=function(v)return v*1000 end}
logicHandler.GetPlayerByName=function()error("unexpected offline account disk lookup")end
pgroup.alpha={alpha=true,beta=true,gamma=true,offline=true}
cells[2]="Cave";cells[3]="1, 2"
tes3mp.GetPreviousCellPosX=function(pid)assert(pid==2);return 22222 end
tes3mp.GetPreviousCellPosY=function(pid)assert(pid==2);return -28012 end
event("OnPlayerCellChange",2,{location={cell="Cave"}},"1, 2")
event("OnPlayerEndCharGen",1);event("OnPlayerFinishLogin",1);event("OnPlayerAuthentified",1)
g=packets[#packets].g;local session=g.btw_p_session
assert(created==1 and session and g.btw_p_count==2 and g.btw_p_wm1==2 and g.btw_p_wx1==22208)
before=#packets;now=1010;BTWPartyHUDDisplay(1);assert(#packets==before and restarted==1)
hp[2]=68;now=1011;BTWPartyHUDDisplay(1);g=packets[#packets].g
assert(g.btw_p_hpc1==68 and g.btw_p_session==session and g.btw_p_count==2 and g.btw_p_meta==nil)
now=1017;BTWPartyHUDDisplay(1);g=packets[#packets].g
assert(g.btw_p_hpc1==68 and g.btw_p_meta and g.btw_p_n1l==4 and g.btw_p_maprev and g.btw_p_wm1==2)
pgroup.alpha={alpha=true}
now=1018;BTWPartyHUDDisplay(1);g=packets[#packets].g
assert(g.btw_p_count==0 and g.btw_p_wm1==0)
before=#packets;now=1027;BTWPartyHUDDisplay(1);assert(#packets==before)
print("PASS party129 server: offline names never read disk, login aliases idempotent, previous exterior anchor, sparse deltas plus private recovery, no ungrouped heartbeat")

-- Fortify Health is consumed before ordinary HP, then clears on expiry.
-- The same snapshot carries private NPC targets and the owner's summons.
local data=LoadedCells["1, 2"].data.objectData
local troll=data["4-0"]
pgroup.alpha={alpha=true,beta=true,gamma=true}
cells[2]="1, 2"
Players[1].summons={["5-0"]="rat"}
Players[1].cellsLoaded={"1, 2"}
local rat=data["5-0"]
local function effect(amount,id)
 return {buff={{startTime=now,effects={{id=id or 80,magnitude=amount,timeLeft=4}}}}}
end
Players[2].data.spellsActive=effect(30)
hp[2]=130
troll.spellsActive=effect(25)
troll.stats.healthModified=125;troll.stats.healthCurrent=125
rat.spellsActive=effect(15)
rat.stats.healthModified=55;rat.stats.healthCurrent=55
hit(2,"4-0");sync(1,false);g=packets[#packets].g
assert(g.btw_p_hpfx==1 and g.btw_p_hpb1==30 and g.btw_p_hpx1==30)
assert(g.btw_p_tm1==100 and g.btw_p_tb1==25 and g.btw_p_tx1==25)
assert(g.btw_s_hpm1==40 and g.btw_s_hpb1==15 and g.btw_s_hpx1==15)
hp[2]=108;troll.stats.healthCurrent=108;rat.stats.healthCurrent=48
now=1028;sync(1,false);g=packets[#packets].g
assert(g.btw_p_hpb1==8 and g.btw_p_hpx1==30)
assert(g.btw_p_tb1==8 and g.btw_s_hpb1==8)
hp[2]=91;now=1029;sync(1,false);g=packets[#packets].g
assert(g.btw_p_hpb1==0 and g.btw_p_hpx1==30)
hp[2]=61;troll.stats.healthModified=100;troll.stats.healthCurrent=83
rat.stats.healthModified=40;rat.stats.healthCurrent=33
now=1032;sync(1,false);g=packets[#packets].g
assert(g.btw_p_hpb1==0 and g.btw_p_hpx1==0 and g.btw_s_hpb1==0 and g.btw_s_hpx1==0)
assert(g.btw_p_tb1==0 and g.btw_p_tx1==0)
Players[2].data.spellsActive=effect(100,79);hp[2]=160
sync(1,false);g=packets[#packets].g
assert(g.btw_p_hpc1==160 and g.btw_p_hpx1==0)
print("PASS party183: private player, actor and summon reserves, damage, exhaustion, timed expiry and real effect IDs")
