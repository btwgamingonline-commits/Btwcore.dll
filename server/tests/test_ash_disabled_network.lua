-- Exercises the actual server Lua modules without a running game.
local root=arg[1] or "."
local baseline=arg[2]
local hooks, timers, running={}, {}, {}
local now=10000
os.time=function()return now end
customEventHooks={
 registerHandler=function(event,fn)hooks[event]=hooks[event] or {};table.insert(hooks[event],fn)end,
 registerValidator=function(event,fn)hooks[event]=hooks[event] or {};table.insert(hooks[event],fn)end,
}
customCommandHooks={registerCommand=function()end}
local function hooksCount()
 local n=0;for _,list in pairs(hooks)do n=n+#list end;return n
end
local function fire(event,...)
 for _,fn in ipairs(hooks[event] or {})do fn(...)end
end
local nativeTimers=0
tes3mp={
 CreateTimer=function(name,ms)
  assert(name=="BTWEventClock98Tick" and ms==1000)
  nativeTimers=nativeTimers+1;timers[10000]=true;return 10000
 end,
 StartTimer=function(id)assert(timers[id])end,
 StopTimer=function(id)assert(timers[id]);running[id]=false end,
 FreeTimer=function(id)assert(timers[id] and not running[id]);timers[id]=nil end,
}
assert(dofile(root.."/server/BTWAshRemains.lua")==nil)
assert(hooksCount()==0 and BTWAshRemainsTick==nil and nativeTimers==0)
package.preload["custom.BTWAshRemains"]=function()error("Disabled script was loaded")end
package.preload["custom.btwEventClock98"]=function()return dofile(root.."/server/btwEventClock98.lua")end
package.preload.dkjson=function()return dofile(root.."/source/quest/source/tests/vendor/dkjson.lua")end
local clock=require("custom.btwEventClock98")
assert(clock.Start() and nativeTimers==1)

local files, failed={}
local function file(name)
 return {
  write=function(_,data)files[name]=data;return true end,
  flush=function()return true end,close=function()return true end,
 }
end
local realIO=io
io=setmetatable({open=file},{__index=io})
os.rename=function(src,dst)
 if failed then return nil,"fixture rejects write" end
 files[dst]=files[src];files[src]=nil;return true
end
os.remove=function(path)files[path]=nil;return true end
config={dataPath="/fixture"}
local position={posX=0,posY=1,posZ=2,rotX=0,rotY=0,rotZ=0}
local deaths,births=0,0
local cell={entryFile="test.json",description="test",visitors={1},
 data={objectData={},packets={actorList={},death={},spawn={},delete={}}}}
function cell:LoadObjectsDeleted(pid,objects,ids)
 assert(pid==1 and #ids==1 and objects[ids[1]].refId=="guard")
 assert(self.data.objectData[ids[1]]==nil or self.data.objectData[ids[1]].btwRespawn98.phase=="complete")
 deaths=deaths+1
end
Players={[1]={IsLoggedIn=function()return true end}}
LoadedCells={test=cell}
local function put(uid,object)
 cell.data.objectData[uid]=object
 table.insert(cell.data.packets.actorList,uid)
 return object
end
logicHandler={
 GetConnectedPlayerCount=function()return 1 end,
 CreateObjectAtLocation=function(name,location,item,kind)
  assert(name=="test" and location.posY==1 and item.refId=="guard" and kind=="spawn")
  births=births+1;local uid="0-"..(2000+births)
  put(uid,{refId="guard",location=position,stats={healthCurrent=100},inventory={},equipment={}})
  return uid
 end,
}
local respawn=dofile(root.."/server/btwActorRespawn98.lua")
respawn.refIdGroupPairs.guard="A"
respawn.refIdGroupPairs.player="A" -- player must still be excluded, even with a matching group
respawn.resurrectTimes.A=2
local deadPlayer=put("19-0",{refId="player",location=position,deathState=2,inventory={{count=12}}})
assert(not respawn.CreateInitalActorEntry("test","19-0"))
respawn.OnActorDeathHandler({},1,"test",{["19-0"]=deadPlayer})
assert(not deadPlayer.btwAsh and not deadPlayer.btwRespawn98 and deadPlayer.inventory[1].count==12)

local uid="50-0"
put(uid,{refId="guard",location=position,inventory={{refId="gold_001",count=25}},equipment={}})
failed=true
assert(not respawn.CreateInitalActorEntry("test",uid))
assert(not cell.data.objectData[uid].btwActorOrigin98)
failed=false
local function npcDied(which)
 local body=assert(cell.data.objectData[which]);body.deathState=2
 respawn.OnActorDeathHandler({},1,"test",{[which]=body})
 assert(cell.data.objectData[which].btwRespawn98.phase=="scheduled")
 return cell.data.objectData[which]
end
local body=npcDied(uid)
assert(not body.btwAsh and body.inventory[1].count==25 and births==0)
now=now+2;clock.Tick()
assert(births==1 and deaths==1 and cell.data.objectData[uid].btwRespawn98.phase=="complete")
assert(files["/fixture/cell/test.json"])
for _=1,1000 do
 local source="0-"..(2000+births)
 assert(not npcDied(source).btwAsh)
 now=now+2;clock.Tick()
 assert(not cell.data.objectData[source])
end
local after=respawn.actorsToResurrect
assert(next(after)==("0-"..(2000+births)) and next(after,next(after))==nil)
assert(clock.Stats()==0 and nativeTimers==1 and not clock.errors)

local legacy="51-0"
local ash="0-99"
put(legacy,{refId="guard",location=position,deathState=2,btwAsh={phase="converted",ashIndex=ash}})
local oldLoot=put(ash,{refId="btw_ash_remains_rc20",btwAsh={isAsh=true},inventory={{refId="gold_001",count=33}}})
assert(not respawn.CreateInitalActorEntry("test",ash))
npcDied(legacy);now=now+2;clock.Tick()
assert(cell.data.objectData[ash].inventory[1].count==oldLoot.inventory[1].count)
print("PASS disabled ash load, native player death/loot, checked respawn, existing ash, 1000 corpse lifecycles")
io=realIO

local function skillScenario(directory)
 hooks={}
 local audience=12
 Players={};for i=1,audience do Players[i]={IsLoggedIn=function()return true end,cellsLoaded={}} end
 local outside=3
 for i=1,outside do Players[audience+i]={IsLoggedIn=function()return true end,cellsLoaded={}}end
 local spells={["btw_cast_1_16_i"]={{startTime=now,effects={{duration=20}}}}}
 local objects, touched={},{}
 for i=1,32 do
  local uid=(3000+i).."-0"
  objects[uid]={stats={healthCurrent=100},spellsActive=spells}
  touched[uid]=true
 end
 LoadedCells={test={data={objectData=objects}},outside={data={objectData={}}}}
 local globals,seen,last={},0,{}
 tes3mp.GetCell=function(pid)return pid<=audience and "test" or "outside" end
 tes3mp.GetName=function(pid)return tostring(pid)end
 tes3mp.ClearClientGlobals=function()globals={}end
 tes3mp.AddClientGlobalInteger=function(key,value)globals[key]=value end
 tes3mp.SendClientScriptGlobal=function(pid)seen=seen+1;last[pid]=globals end
 local effects=dofile(directory.."/server/btwSkillFx101.lua")
 effects.Publish()
 seen=0
 fire("OnActorSpellsActive",{validDefaultHandler=true},1,"test",touched)
 local count=seen
 local result={}
 for pid=1,audience+outside do
  local values=last[pid]
  assert(values.btw_fx101_count==(pid<=audience and 32 or 0))
  values.btw_fx101_epoch=nil;values.btw_fx101_rev=nil
  for k,v in pairs(values)do result[#result+1]=pid..":"..k..":"..v end
 end
 table.sort(result)
 clock.Cancel("skillfx101")
 return count,table.concat(result,"\n")
end
local count,final=skillScenario(root)
assert(count==12)
if baseline then
 local old,last=skillScenario(baseline)
 assert(old==384 and last==final)
 print("PASS SkillFX 32 actors, 12 observers: 384 to 12 logical sends, identical final state")
else
 print("PASS SkillFX one publication for a 32-actor batch, only to affected observers")
end

hooks={}
tes3mp.GetCell=function()return "test"end
local sync=dofile(root.."/server/BTWEntitySync.lua")
local entities
for i=1,20 do
 local name,value=debug.getupvalue(BTWEntitySyncFinishRaise,i)
 if name=="entities" then entities=value;break end
end
assert(entities and sync.GetEntityByUniqueIndex and nativeTimers==1)
LoadedCells={test={data={objectData={}}}}
for i=0,999 do
 local raise,expire,uid=i*2,i*2+1,"0-"..(i+1)
 timers[raise]=true;timers[expire]=true
 running[raise]=true;running[expire]=true
 entities[i]={id=i,cell="test",uniqueIndex=uid,ownerPid=1,raiseTimer=raise,expireTimer=expire}
 BTWEntitySyncExpire(1,i)
 assert(timers[raise] and timers[expire] and not running[raise] and not running[expire])
 now=now+1;clock.Tick()
 assert(not timers[raise] and not timers[expire] and clock.Stats()==0)
end
assert(not clock.errors and next(timers)==10000 and next(timers,10000)==nil)
print("PASS 2000 retained native timer handles released after callback, one shared cleanup timer")
