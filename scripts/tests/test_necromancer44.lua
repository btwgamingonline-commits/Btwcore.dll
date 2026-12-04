local modulePath=assert(arg[1]);local callbacks,commands={},{},{}
customEventHooks={registerHandler=function(name,fn)callbacks[name]=fn end}
customCommandHooks={registerCommand=function(name,fn)commands[name]=fn end}
enumerations={ai={CANCEL=0,COMBAT=2,FOLLOW=4,TRAVEL=5,WANDER=6}}
local ai,globals,timers,stops={},{},{},{}
local clock=10000;local cell="Balmora";local classes={[0]=3,[1]=4,[2]=4,[3]=4}
local function makePlayer(name,x)
    local p={accountName=name,name=name,position={x,0,0},cell=cell,summons={},
      data={stats={healthCurrent=100},alliedPlayers={}}}
    function p:IsLoggedIn()return self.logged~=false end
    return p
end
Players={[0]=makePlayer("Owner",0),[1]=makePlayer("Friend",100),
  [2]=makePlayer("Enemy",110),[3]=makePlayer("FarEnemy",3000)}
Players[0].data.alliedPlayers={"Friend"};Players[1].data.alliedPlayers={"Owner"}
Players[0].summons={["0-1"]="skeleton",["0-2"]="ghost"}
Players[1].summons={["0-3"]="friend_skeleton"}
local function object(ref,x,hp)return {refId=ref,location={posX=x,posY=0,posZ=0},stats={healthCurrent=hp or 100}} end
local objects={["0-1"]=object("skeleton",0),["0-2"]=object("ghost",10),
  ["0-3"]=object("friend_skeleton",100),["1-10"]=object("rat",150),
  ["1-11"]=object("guard",200),["1-12"]=object("dead",200,0),
  ["1-13"]=object("distant",2000),["1-14"]=object("crate",100)}
objects["0-1"].deathState=0;objects["1-10"].deathState=0 -- stock alive packet representation
LoadedCells={[cell]={description=cell,authority=0,data={objectData=objects,
  packets={actorList={"0-1","0-2","0-3","1-10","1-11","1-12","1-13"}}}}}
local skill={GetMasteryLevel=function(pid,c)return c==classes[pid] and 2 or 0 end}
package.loaded["custom.btwSkills"]=skill
logicHandler={SetAIForActor=function(c,uid,action,pid,target,x,y,z,duration,distance,repetition)
  assert(c==LoadedCells[cell] and c.data.objectData[uid]);assert(repetition==false)
  if action==2 then assert((pid~=nil)~=(target~=nil));assert(pid~=0 and pid~=1);assert(target~="0-1" and target~="0-2" and target~="0-3") end
  ai[#ai+1]={uid=uid,action=action,pid=pid,target=target,x=x,y=y,z=z};c.data.objectData[uid].ai=ai[#ai]
end}
tes3mp={GetCell=function(pid)return Players[pid].cell end,
 GetPosX=function(pid)return Players[pid].position[1] end,GetPosY=function(pid)return Players[pid].position[2] end,
 GetPosZ=function(pid)return Players[pid].position[3] end,
 ClearClientGlobals=function()end,AddClientGlobalInteger=function(k,v)globals[k]=v end,SendClientScriptGlobal=function(pid,a,b)assert(a==false and b==false)end,
 CreateTimerEx=function(name,delay,spec,pid,token)assert(name=="BTWNecromancerLease44" and delay==500 and spec=="ii");timers[#timers+1]={pid=pid,token=token};return #timers end,
 StartTimer=function()end,StopTimer=function(id)stops[#stops+1]=id end}
local M=assert(dofile(modulePath));M._test.setClock(function()return clock end)
assert(commands.btwnec and callbacks.OnActorDeath and callbacks.OnPlayerDeath)
local seq=0
local function order(op,x,y,z,pid)
 seq=seq+1;local t={"btwnec",op,tostring(seq)}
 if x~=nil then t[4],t[5],t[6]=tostring(x),tostring(y),tostring(z) end
 return commands.btwnec(pid or 0,t)
end
assert(not order("marker",100,0,0,1)) -- different class
assert(not order("marker",999999,0,0));assert(#ai==0) -- range
assert(not order("marker","nan",0,0));assert(#ai==0)
local initialReset=globals.btw_n_reset
assert(order("marker",100,0,0));assert(#ai==2)
assert(ai[1].action==5 and ai[2].action==5) -- TRAVEL cancels preceding combat in the engine
assert(globals.btw_n_reset==initialReset and globals.btw_n_mode==1)
assert(order("attack",100,0,0));assert(#ai==10) -- 2 summons * (cancel + 3 legal targets)
local combatTargets={}
for _,a in ipairs(ai)do if a.action==2 then combatTargets[(a.pid and "p:"..a.pid or a.target)]=true end end
assert(combatTargets["p:2"] and combatTargets["1-10"] and combatTargets["1-11"])
assert(not combatTargets["1-14"] and not combatTargets["1-12"])
local count=#ai;clock=clock+1000;assert(order("attack",100,0,0));assert(#ai==count) -- no duplicate combat packages
local lastSeq=seq
assert(not commands.btwnec(0,{"btwnec","clear",tostring(lastSeq)}));assert(#ai==count)
callbacks.OnActorDeath({validDefaultHandler=false},0,cell,{["1-10"]={}});assert(#ai==count)
objects["1-10"].stats.healthCurrent=0;objects["1-10"].deathState=1
callbacks.OnActorDeath({},0,cell,{["1-10"]={}});assert(#ai==count+2 and globals.btw_n_reset==initialReset+1)
assert(M._test.state(0).mode==nil and objects["0-1"].ai.action==0)
-- Old attack keepalive cannot resurrect a cleared marker.
assert(not order("attack",100,0,0));assert(M._test.state(0).mode==nil)
clock=clock+1000;assert(order("marker",100,0,0));count=#ai
assert(order("attack",100,0,0))
local remaining={}
for i=count+1,#ai do local a=ai[i]
 if a.action==2 then assert(a.target~="1-10");remaining[a.pid and "p:"..a.pid or a.target]=true end
end
assert(remaining["p:2"] and remaining["1-11"]) -- held retry selects every surviving enemy
objects["1-10"].stats.healthCurrent=100;objects["1-10"].deathState=0
local reset=globals.btw_n_reset;Players[2].data.stats.healthCurrent=0
callbacks.OnPlayerDeath({},2);assert(globals.btw_n_reset==reset+1)
Players[2].data.stats.healthCurrent=100;clock=clock+1000
assert(order("marker",100,0,0));assert(order("attack",100,0,0));reset=globals.btw_n_reset
clock=clock+2501;BTWNecromancerLease44(0,timers[#timers].token);assert(globals.btw_n_reset==reset+1) -- lost release/alt-tab lease
clock=clock+1000;assert(order("marker",100,0,0));assert(order("attack",100,0,0));reset=globals.btw_n_reset
Players[0].data.alliedPlayers[#Players[0].data.alliedPlayers+1]="Enemy"
BTWNecromancerLease44(0,timers[#timers].token);assert(globals.btw_n_reset==reset+1) -- party change
assert(M.LegacyOrder(0,"follow"));assert(ai[#ai].action==4 and ai[#ai].pid==0)
assert(not M.LegacyOrder(0,"attack")) -- prevents old targetless combat bug
clock=clock+1000;assert(order("marker",100,0,0));reset=globals.btw_n_reset
Players[0].cell="Other interior"
callbacks.OnPlayerCellChange({},0);assert(globals.btw_n_reset==reset+1)
Players[0].cell=cell
-- Rate/sequence/argument checks include malicious client packets.
clock=clock+1000
for i=1,M.Config.commandRate do order("marker",100,0,0) end
assert(not order("clear"));clock=clock+1000
assert(not commands.btwnec(0,{"btwnec","clear","2000000001"}))
assert(not commands.btwnec(0,{"btwnec","clear","123.5"}))
assert(not commands.btwnec(0,{"btwnec","marker","123456","100","0","0","extra"}))
-- A forged object/summon mismatch never grants ownership.
Players[0].summons["1-11"]="not_guard";assert(#M._test.owned(0)==2);Players[0].summons["1-11"]=nil
-- A contradictory explicit owner cannot be overridden by a stale summons map.
objects["0-2"].summon={summoner={pid=1}};assert(#M._test.owned(0)==1);objects["0-2"].summon=nil
-- A stale timer cannot cancel or duplicate a newer order in the same pid slot.
Players[0].data.alliedPlayers={"Friend"};clock=clock+1000
assert(order("marker",100,0,0));assert(order("attack",100,0,0))
local oldToken=timers[#timers].token;M.ResetAggression(0,"test")
clock=clock+1000;assert(order("marker",100,0,0));assert(order("attack",100,0,0))
local latestToken=timers[#timers].token;assert(latestToken~=oldToken)
count=#ai;BTWNecromancerLease44(0,oldToken);assert(#ai==count and M._test.state(0).leaseToken==latestToken)
-- A formerly hostile summon becomes protected as soon as its owner joins.
Players[3].position[1]=100;Players[3].summons["1-11"]="guard"
Players[0].data.alliedPlayers[#Players[0].data.alliedPlayers+1]="FarEnemy"
reset=globals.btw_n_reset;BTWNecromancerLease44(0,latestToken);assert(globals.btw_n_reset==reset+1)
classes[0]=4;assert(not order("marker",100,0,0));classes[0]=3
callbacks.OnPlayerDeath({},0);assert(M._test.state(0).mode==nil)
Players[0].logged=false;callbacks.OnPlayerDisconnect({},0);assert(M._test.state(0)==nil)
print("PASS RC44 actual server marker/travel, multi-target/player AI, owner/party/class/range/nonce/rate validation, death/lease reset")
