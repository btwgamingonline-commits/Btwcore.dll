-- Appended to the actual Ash77 fixture: its production Ash + Reanimate modules
-- and durable packet/storage fixtures remain in lexical scope.
os.time=function()return now end
os.rename=function(src,dst)if fail=='rename'then return nil,'disk full'end;files[dst]=files[src];files[src]=nil;return true end
os.remove=function(path)files[path]=nil;return true end
table.insert(package.loaders,1,function(n)if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end end)
local nativeClockTimers,births=0,0
tes3mp.CreateTimer=function(name,ms)assert(name=='BTWEventClock98Tick'and ms==1000);nativeClockTimers=nativeClockTimers+1;return 100 end
tes3mp.StartTimer=function(id)assert(id==100)end
tes3mp.RestartTimer=function(id,ms)assert((id==100 or id==0)and(ms==1000 or ms==500))end
logicHandler.GetConnectedPlayerCount=function()return 2 end
cell.data.packets.actorList=cell.data.packets.actorList or{};cell.data.packets.spawn={}
logicHandler.CreateObjectAtLocation=function(name,loc,obj,kind)
 assert(name=='Balmora'and kind=='spawn'and obj.refId=='guard_npc');births=births+1
 local uid='0-'..(5000+births)
 cell.data.objectData[uid]={refId=obj.refId,location=clone(loc),inventory={},equipment={},stats={healthCurrent=100},deathState=0}
 cell.data.packets.spawn[#cell.data.packets.spawn+1]=uid;cell.data.packets.actorList[#cell.data.packets.actorList+1]=uid
 return uid
end
local Clock=require('custom.btwEventClock98');assert(Clock.Start())
local Respawn=require('custom.btwActorRespawn98');assert(dofile(root..'/server/main.lua')==Respawn)
assert(Respawn.GetActorResurrectTime(nil)==nil and Respawn.GetActorResurrectTime('unknown')==nil)
assert(Respawn.GetActorResurrectTime('RB_tier_1_8')==7200 and Respawn.GetActorResurrectTime('rb_tier_1_8')==7200)
assert(not Respawn.MarkActorDeathCell('Balmora','missing')and not Respawn.RemoveDeadBody('missing'))
assert(not Respawn.SaveInitialActorPositions('unavailable'))
Respawn.OnActorDeathHandler({},1,'unavailable',nil);Respawn.OnObjectSpawnHandler({},1,'unavailable',nil)
Respawn.OnActorListHandler({},1,nil);Respawn.OnPlayerAuthentifiedHandler()
Respawn.refIdGroupPairs.guard_npc='A'
-- The previous scenarios have finished; isolate the new lifecycle from their
-- deliberately abandoned/corrupt corpses before testing bounded cache sizes.
cell.data.objectData={};for name in pairs(cell.data.packets)do cell.data.packets[name]={}end
local source='100-0';corpse(source)
assert(Respawn.CreateInitalActorEntry('Balmora',source))
Respawn.OnActorDeathHandler({validDefaultHandler=true},2,'Balmora',{[source]={refId='guard_npc'}})
assert(Ash.processActorDeath(2,'Balmora',source))
receive={source};rawItems=clone(items);Ash.validateContainer({validDefaultHandler=true},2,'Balmora',{})
local au=object(source).btwAsh.ashIndex;now=now+6;Ash.tick()
assert(object(au).originalRefId=='guard_npc'and object(source).originalRefId=='guard_npc')
assert(object(source).refId=='guard_npc'and object(au).refId==Ash.recordId)
assert(object(source).btwRespawn98.phase=='scheduled'and object(source).btwActorOrigin98.refId=='guard_npc')
assert(Ash.OriginalActor98(cell,au).refId=='guard_npc'and Ash.ReanimateSource77(cell,au).refId=='guard_npc')
-- Old ash resolves the durable tombstone when both newer ID fields are absent.
object(au).originalRefId=nil;object(au).btwAsh.sourceRefId=nil
assert(Ash.ReanimateSource77(cell,au).refId=='guard_npc')
local raised,ep,tok=probe(au);assert(raised)
local raisedUid='0-'..WorldInstance.coreVariables.currentMpNum
assert(object(raisedUid).originalRefId=='guard_npc')
assert(not Respawn.ResurrectActor(source)and births==0)
assert(born(raisedUid,ep,tok));now=now+110;M.Poll()
assert(object(raisedUid).btwReanimate73.phase=='expired')
local sentTo={};local originalDelete=cell.LoadObjectsDeleted
cell.LoadObjectsDeleted=function(self,pid,data,uids)sentTo[pid]=true;return originalDelete(self,pid,data,uids)end
now=object(source).btwRespawn98.due;Clock.Tick()
assert(births==1 and object('0-5001').refId=='guard_npc')
assert(object(source).btwRespawn98.phase=='complete'and object(source).originalRefId=='guard_npc')
assert(object(au)==nil and sentTo[1]and sentTo[2])
assert(not Respawn.ResurrectActor(source));Respawn.RecoverCell('Balmora');Clock.Tick();assert(births==1)
-- Repeated dynamic respawns compact dead runtime references; one living entry
-- and one native clock remain after1000 deaths. No per-NPC native timer.
local uid='0-5001'
for i=1,1000 do
 local o=object(uid);o.deathState=40;o.stats.healthCurrent=0;o.betterCombatLooseGearProcessed=true
 Respawn.OnActorDeathHandler({},2,'Balmora',{[uid]={refId=o.refId}})
 assert(Ash.processActorDeath(2,'Balmora',uid));now=now+6;Ash.tick()
 local ashUid=object(uid).btwAsh.ashIndex
 assert(Ash.ReanimateSource77(cell,ashUid).refId=='guard_npc')
 now=object(uid).btwRespawn98.due;Clock.Tick();assert(object(uid)==nil and object(ashUid)==nil)
 uid='0-'..(5000+births);assert(object(uid).originalRefId=='guard_npc')
 for k in pairs(encoded)do encoded[k]=nil end
end
local count=0;for _ in pairs(Respawn.actorsToResurrect)do count=count+1 end
assert(count==1 and nativeClockTimers==1 and not Clock.errors,'count='..count..'; native='..nativeClockTimers..'; errors='..tostring(Clock.errors)..'; '..tostring(Clock.lastError))
local dueJobs=Clock.Stats();assert(dueJobs==0)
os.rename,os.remove,os.time=realRename,realRemove,oldtime
print('PASS Respawn98: real Ash/Reanimate/main, original NPC IDs, nil/case guards, all observers,1000 dynamic cleanup cycles, one native clock')
