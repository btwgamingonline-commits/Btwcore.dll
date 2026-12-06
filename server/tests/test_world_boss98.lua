local root=assert(arg[1]);local handlers,commands={},{}
table.insert(package.loaders,1,function(n)if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end end)
local clock,ids,creates,deletes,writes,saves,rewards=100000,0,0,0,0,0,0
local nativeTimers={};local packets={};local packet={};local messages={};local ledger
local failLedger,failPlayer,failCell=false,false,false
local reads,globalBuilds=0,0
local nativeActors={}
local function copy(t)if type(t)~='table'then return t end;local o={};for k,v in pairs(t)do o[k]=copy(v)end;return o end
os.time=function()return clock end
time={seconds=function(s)return s*1000 end}
color=setmetatable({Gold='<gold>'},{__index=function(_,k)return '<'..k..'>'end})
enumerations={inventory={ADD=1},log={INFO=1,WARN=2,ERROR=3}}
customEventHooks={registerHandler=function(n,f)handlers[n]=handlers[n]or{};table.insert(handlers[n],f)end,makeEventStatus=function()return{}end}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
tableHelper={containsValue=function(t,v)for _,x in pairs(t)do if x==v then return true end end;return false end,
 insertValueIfMissing=function(t,v)if not tableHelper.containsValue(t,v)then t[#t+1]=v end end,removeValue=function()end,deepCopy=copy}
inventoryHelper={addItem=function(t,id,n)t[id]=(t[id]or 0)+n end}
jsonInterface={quicksave=function(path,s)assert(path=='custom/world_boss97.json');if failLedger then return false end;ledger=copy(s);saves=saves+1;return true end,load=function()return copy(ledger)end}
Players={}
for i=1,4 do Players[i]={data={inventory={},spellbook={}},accountName='test'..i,cell='0, 0',x=0,y=0,z=0,
 IsLoggedIn=function(self)return self.online~=false end,IsServerOwner=function()return true end,
 IsAdmin=function()return true end,IsModerator=function()return true end,
 LoadItemChanges=function(self,t,mode)assert(mode==1 and t[1].count>0);rewards=rewards+#t end,
 QuicksaveToDrive=function(self)return not (failPlayer and self==Players[1]) end}end
Players[3].x=2001;Players[4].cell='Interior'
local sampled
tes3mp=setmetatable({
 CreateTimer=function(name,delay)ids=ids+1;nativeTimers[ids]={name=name,due=clock+delay/1000};return ids end,
 RestartTimer=function(id,delay)nativeTimers[id].due=clock+delay/1000;nativeTimers[id].active=true end,
 CreateTimerEx=function(name,delay,fmt,token)ids=ids+1;nativeTimers[ids]={name=name,due=clock+delay/1000,token=token};return ids end,
 StartTimer=function(id)nativeTimers[id].active=true end,StopTimer=function(id)if nativeTimers[id]then nativeTimers[id].active=false end end,
 ClearClientGlobals=function()packet={};globalBuilds=globalBuilds+1 end,AddClientGlobalInteger=function(k,v)packet[k]=v end,
 SendClientScriptGlobal=function(pid)packets[pid]=copy(packet);writes=writes+1 end,
 GetCell=function(pid)return Players[pid].cell end,GetPosX=function(pid)return Players[pid].x end,
 GetPosY=function(pid)return Players[pid].y end,GetPosZ=function(pid)return Players[pid].z end,
 ReadCellActorList=function(cell)reads=reads+1;sampled=nativeActors[cell] end,
 ReadReceivedActorList=function()sampled=nil end,
 GetActorListSize=function()return sampled and #sampled or 0 end,
 GetActorRefNum=function(i)return sampled[i+1].ref end,GetActorMpNum=function(i)return sampled[i+1].mp end,
 GetActorRefId=function(i)return sampled[i+1].id end,
 DoesActorHavePosition=function(i)return sampled[i+1].x~=nil end,
 GetActorPosX=function(i)return sampled[i+1].x end,GetActorPosY=function(i)return sampled[i+1].y end,
 GetActorPosZ=function(i)return sampled[i+1].z end,
 DoesActorHaveStatsDynamic=function(i)return sampled[i+1].hp~=nil end,
 GetActorHealthBase=function(i)return sampled[i+1].base end,GetActorHealthCurrent=function(i)return sampled[i+1].hp end,
 SendMessage=function(pid,text)messages[#messages+1]=text end,
 SetCell=function(pid,c)Players[pid].cell=c end,
 MessageBox=function()end,PlaySpeech=function()end,
},{__index=function()return function()end end})
LoadedCells={}
local Cell={MoveObjectData=function(from,uid,to)
 to.data.objectData[uid]=from.data.objectData[uid];from.data.objectData[uid]=nil
end}
package.loaded['cell.base']=Cell
logicHandler={LoadCell=function(name)if not LoadedCells[name]then LoadedCells[name]=setmetatable({
 description=name,authority=1,visitors={1,2},data={objectData={}},SaveActorPositions=function()error("full-cell write")end,
 DeleteObjectData=function(self,uid)self.data.objectData[uid]=nil end,QuicksaveToDrive=function()return not failCell end},{__index=Cell})end end,
 CreateObjectAtLocation=function(cell,loc,obj,kind)assert(kind=='spawn'or kind=='place');creates=creates+1;local uid='0-'..(100000+creates);LoadedCells[cell].data.objectData[uid]={refId=obj.refId,location=copy(loc)};return uid end,
 DeleteObjectForEveryone=function(cell,uid)assert(LoadedCells[cell].data.objectData[uid]);LoadedCells[cell].data.objectData[uid]=nil;deletes=deletes+1 end}
local function fireEvent(name,...)for _,f in ipairs(handlers[name]or{})do f({validDefaultHandler=true,validCustomHandlers=true},...)end end
local function timer(id)local t=assert(nativeTimers[id]);t.active=false;_G[t.name](t.token)end
local function advance(s)
 local endAt=clock+s;local budget=100000
 while true do
  local at,id=endAt+1,nil;for k,t in pairs(nativeTimers)do if t.active and t.due<=endAt and t.due<at then at,id=t.due,k end end
  if not id then break end;clock=at;timer(id);budget=budget-1;assert(budget>0,'timer loop')
 end;clock=endAt
end
local M=require('custom.CombinedEvents');local W=M.WorldBoss97;local C=W.Config
assert(C.firstPvPSeconds==7200 and C.bossAfterPvPSeconds==1800 and C.bossLifetimeSeconds==3600 and C.afterBossBeforePvESeconds==18000 and C.respawnAfterPvESeconds==3600)
for _,p in ipairs(C.spawnPoints)do p.enabled=false end
W.Wait();assert(creates==0 and not W._test.state().live);W.StopAll()
C.spawnPoints[1].enabled=true
fireEvent('OnServerPostInit');advance(7199);assert(W._test.state().phase=='idle'and creates==0);advance(1);assert(W._test.state().phase=='pvp');advance(1199);assert(W._test.state().phase=='pvp');advance(1)
assert(W._test.state().phase=='after-pvp'and not W._test.state().live);advance(1799);assert(creates==0);advance(1)
assert(W._test.state().phase=='waiting'and W._test.state().live and creates==1)
local l=copy(W._test.state().live);assert(l.refId==C.variants[1]:lower() or l.refId==C.variants[2]:lower());assert(packets[1].btw_wb97_n==1)
local before,builds,read=writes,globalBuilds,reads;advance(9);assert(writes==before);advance(1)
assert(writes==before+4 and globalBuilds==builds+1 and reads==read+10 and sampled==nil)
assert(rewards==0);W._test.death({},2,l.cell,{[l.uid]={refId=l.refId}});assert(rewards==0 and W._test.state().live)
W._test.death({validDefaultHandler=false},1,l.cell,{[l.uid]={refId=l.refId}});assert(rewards==0)
W._test.death({},1,l.cell,{['0-999']={refId=l.refId}});assert(rewards==0)
W._test.death({},1,l.cell,{[l.uid]={refId='tier_3_9'}});assert(rewards==0)
-- Deterministic reward comparison with the actual supplied Meridia function.
local oldRandom=math.random;math.random=function(a,b)return b and a or 1 end
W._test.death({},1,l.cell,{[l.uid]={refId=l.refId}});math.random=oldRandom
assert(not W._test.state().live and packets[1].btw_wb97_n==0 and deletes==1 and rewards==10)
assert(Players[1].data.inventory.gold_001==50000 and Players[1].data.inventory.clas_pieces==10 and Players[1].data.inventory.arm_orb==10)
assert(next(Players[3].data.inventory)==nil and next(Players[4].data.inventory)==nil)
local gold=0;for _,s in ipairs(messages)do if s=='<gold>Герои одержали победу!\n' then gold=gold+1 end end;assert(gold==4)
W._test.death({},1,l.cell,{[l.uid]={refId=l.refId}});assert(rewards==10 and deletes==1)
-- Each event removes without reward and has its own matching 1h cooldown.
for _,kind in ipairs({'rat','nebula','crystal'})do
 W.StopAll();W.Wait();assert(W._test.state().live)
 W.EventStart(kind);assert(not W._test.state().live and packets[2].btw_wb97_n==0 and rewards==10)
 assert(not W.EventEnd('other'));assert(W.EventEnd(kind));assert(not W.EventEnd(kind))
 advance(3599);assert(not W._test.state().live);advance(1);assert(W._test.state().live)
end
-- Cancelled timer tokens cannot start an event or revive a removed boss.
local cancelled=W._test.timers.expires.token;W.StopAll();W.Timer(cancelled);assert(W._test.state().phase=='idle'and not W._test.state().live)
-- Moved actor + unloaded destination is followed by exact UID for cleanup.
W.Wait();l=copy(W._test.state().live);logicHandler.LoadCell('2, 2');local o=LoadedCells[l.cell].data.objectData[l.uid]
LoadedCells['2, 2'].data.objectData[l.uid]=copy(o);o.cellChangeTo='2, 2'
W.Remove('moved');assert(not LoadedCells['2, 2'].data.objectData[l.uid]);W.StopAll()
-- One-hour window closes, then five full hours elapse before PvE announcement.
W.Wait();local windowCreates=creates;advance(3599);assert(W._test.state().live);advance(1)
assert(not W._test.state().live and W._test.state().phase=='after-boss'and creates==windowCreates)
local dailyRandom=math.random
math.random=function(a,b)
 if a==1 and b==3 then return 1 end
 if b then return dailyRandom(a,b) end
 if a then return dailyRandom(a) end
 return dailyRandom()
end
advance(17999);assert(W._test.state().phase=='after-boss');advance(1);assert(W._test.state().phase=='after-boss');advance(10)
assert(W._test.state().phase=='after-boss');advance(60);math.random=dailyRandom
assert(W._test.state().phase=='pve');commands.event(1,{'event','stop','all'})
-- Actual public hooks for all three normal endings / admin stop.
W.Wait();RatAttackStart();assert(W._test.state().phase=='pve'and not W._test.state().live)
fireEvent('OnActorDeath',1,'Обливион, Цветные Комнаты',{['0-1']={refId='Tier_5_bs_meridia_bs1'}})
assert(W._test.state().phase=='pve') -- a different actor is not the event boss
RatAttackWave10()
local meridiaCell='Обливион, Цветные Комнаты';local meridia
for uid,obj in pairs(LoadedCells[meridiaCell].data.objectData)do
 if obj.refId:lower()=='tier_5_bs_meridia_bs1' then meridia=uid;break end
end
assert(meridia)
fireEvent('OnActorDeath',1,meridiaCell,{[meridia]={refId='Tier_5_bs_meridia_bs1'}})
assert(W._test.state().phase=='cooldown');W.StopAll()
W.Wait();NebulaEventAnnounce1();NebulaEventEnd();assert(W._test.state().phase=='cooldown');W.StopAll()
W.Wait();commands.event(1,{'event','crystal'});assert(W._test.state().phase=='pve');commands.event(1,{'event','stop','crystal'});assert(W._test.state().phase=='cooldown');W.StopAll()
-- Existing event callbacks are invalidated as well, not only boss timers.
commands.event(1,{'event','nebula'});local queued
for id,t in pairs(nativeTimers)do if t.active and t.name=='BTWEventClock98Tick'then queued=id;break end end
commands.event(1,{'event','stop','all'});if queued then timer(queued)end
assert(W._test.state().phase=='idle'and not W._test.state().live)
-- 1000 spawn/remove windows leave a bounded native timer/lease set.
for i=1,1000 do W.Wait();assert(W._test.state().live);W.StopAll()end
assert(next(W._test.timers)==nil and not W._test.state().pendingDelete)
local a,b=M.TimerState97();assert(next(a)==nil and next(b)==nil)
local idle=writes;for _=1,1000 do W.Publish(1)end;assert(writes==idle)
fireEvent('OnPlayerDisconnect',1);assert(ledger and ledger.version==1)
-- Players across a neighbouring exterior-cell edge are still nearby.
C.spawnPoints[1].posX=8190;Players[1].x=8190;Players[2].x=8190;Players[3].x=12000
Players[4].cell='1, 0';Players[4].x=8193
LoadedCells['0, 0'].isExterior=true
local boxGold=0;tes3mp.MessageBox=function(pid,gui,text)assert(text:sub(1,6)=='<gold>');boxGold=boxGold+1 end
W.Wait();local nearBoss=copy(W._test.state().live);local beforeRewards=rewards
math.random=function(a,b)return b and a or 1 end
W._test.death({},1,nearBoss.cell,{[nearBoss.uid]={deathState=0}});math.random=oldRandom
assert(rewards==beforeRewards+15 and boxGold==3 and Players[4].data.inventory.gold_001==50000)
local noRepeat=creates;W.Timer(1234567);advance(5);assert(creates==noRepeat);W.StopAll()
logicHandler.LoadCell('1, 0');LoadedCells['1, 0'].isExterior=true

-- Manual command, same actor moved and killed before the next map poll.
commands.event(1,{'event','boss',C.variants[1]:upper()})
l=copy(assert(W._test.state().live))
local src,dst=LoadedCells[l.cell],LoadedCells['1, 0']
src:MoveObjectData(l.uid,dst)
assert(W._test.state().live.cell=='1, 0')
local moved=dst.data.objectData[l.uid]
moved.location={posX=8193};moved.deathState=38
beforeRewards=rewards
math.random=function(a,b)return b and a or 1 end
failLedger=true
fireEvent('OnActorDeath',1,'1, 0',{[l.uid]={refId=l.refId:upper(),deathState=38}})
assert(packets[1].btw_wb97_n==0 and rewards==beforeRewards and W.Status103().blocked)
failLedger=false;failPlayer=true
advance(5)
assert(not W.IsActive() and rewards==beforeRewards+10 and not dst.data.objectData[l.uid])
assert(W._test.state().awards[Players[1].accountName] and Players[1].data.btwWorldBossAwardSerial97 < W._test.state().serial)
local replayClaim=copy(W._test.state().awards[Players[1].accountName])
failPlayer=false
advance(5)
assert(rewards==beforeRewards+15 and not W._test.state().awards)
W._test.state().awards={[Players[1].accountName]=replayClaim} -- server ledger reloaded after a lost acknowledgement
fireEvent('OnPlayerFinishLogin',1)
assert(rewards==beforeRewards+15 and not W._test.state().awards)
fireEvent('OnActorDeath',1,'1, 0',{[l.uid]={refId=l.refId,deathState=38}})
assert(rewards==beforeRewards+15)
W.StopAll()

-- The authority's cached ActorStatsDynamic is sufficient without ActorDeath.
assert(W.ForceSpawn(C.variants[2]))
l=copy(assert(W._test.state().live))
local mp=tonumber(l.uid:match('%-(%d+)$'))
nativeActors[l.cell]={{ref=0,mp=mp,id=l.refId,x=8190,y=0,z=0,hp=1,base=1000}}
beforeRewards=rewards;advance(1);assert(W.IsActive() and rewards==beforeRewards)
nativeActors[l.cell][1].hp=0
advance(1)
assert(not W.IsActive() and not nativeActors[l.cell][1].dead and packets[2].btw_wb97_n==0 and rewards==beforeRewards+15)
math.random=oldRandom
W.StopAll()

local function wins()
 local n=0
 for _,line in ipairs(messages)do if line=='<gold>Герои одержали победу!\n' then n=n+1 end end
 return n
end
-- Lethal Spellforge damage changes the Lua cell ledger. The native health
-- cache can still show the previous positive health and no ActorDeath arrives.
assert(W.ForceSpawn(C.variants[2]))
l=copy(assert(W._test.state().live))
local currentCell=LoadedCells[l.cell]
local liveObject=currentCell.data.objectData[l.uid]
local staleCache={ref=0,mp=tonumber(l.uid:match('%-(%d+)$')),id=l.refId,x=8190,y=0,z=0,hp=250,base=1000}
nativeActors[l.cell]={staleCache}
liveObject.stats={healthCurrent=0,healthBase=0,healthModified=0}
advance(1);assert(W.IsActive(),'placeholder stats must not kill a live boss')
liveObject.stats={healthCurrent=0,healthBase=1000}
local beforeWins,beforeDeletes=wins(),deletes
beforeRewards=rewards;math.random=function(a,b)return b and a or 1 end
advance(1)
assert(not W.IsActive() and packets[1].btw_wb97_n==0 and not currentCell.data.objectData[l.uid], 'Lua-only lethal damage was ignored')
assert(rewards==beforeRewards+15 and deletes==beforeDeletes+1 and wins()==beforeWins+4)
fireEvent('OnActorDeath',1,l.cell,{[l.uid]={refId=l.refId,deathState=0}})
assert(rewards==beforeRewards+15 and wins()==beforeWins+4 and deletes==beforeDeletes+1)
W.StopAll()

-- A native authority change can leave CoreScripts' Lua authority one event
-- behind. CoreScripts has already persisted the exact actor's death state.
assert(W.ForceSpawn(C.variants[1]))
l=copy(assert(W._test.state().live))
currentCell=LoadedCells[l.cell];currentCell.data.objectData[l.uid].deathState=0
beforeWins,beforeDeletes,beforeRewards=wins(),deletes,rewards
fireEvent('OnActorDeath',2,l.cell,{[l.uid]={refId=l.refId,deathState=0}})
assert(not W.IsActive() and not currentCell.data.objectData[l.uid] and packets[1].btw_wb97_n==0, 'deathState 0 was ignored')
assert(wins()==beforeWins+4 and deletes==beforeDeletes+1 and rewards==beforeRewards+15)
W.StopAll()

-- The boss's exact native identity can outlive its Lua object row. Cleanup
-- must still reach visitors even if the cell save needs a retry.
assert(W.ForceSpawn(C.variants[2]))
l=copy(assert(W._test.state().live));currentCell=LoadedCells[l.cell]
local native={ref=0,mp=tonumber(l.uid:match('%-(%d+)$')),id='other_actor',x=8190,y=0,z=0,hp=0,base=1000}
nativeActors[l.cell]={native};currentCell.data.objectData[l.uid]=nil
advance(1);assert(W.IsActive(),'foreign actor in native cache')
native.id=l.refId:upper()
local remove=logicHandler.DeleteObjectForEveryone
logicHandler.DeleteObjectForEveryone=function(cell,uid)
 assert(cell==l.cell and uid==l.uid);deletes=deletes+1
end
beforeWins,beforeRewards,beforeDeletes=wins(),rewards,deletes
failCell=true;advance(1)
assert(not W.IsActive() and W._test.state().pendingDelete and packets[1].btw_wb97_n==0)
failCell=false;advance(5)
assert(not W._test.state().pendingDelete and rewards==beforeRewards+15 and wins()==beforeWins+4 and deletes==beforeDeletes+1)
logicHandler.DeleteObjectForEveryone=remove;math.random=oldRandom
W.StopAll()
local red=0;for _,msg in ipairs(messages)do if msg:find('<Red>[Мировой босс]',1,true)then red=red+1 end end;assert(red>0)
messages={}
collectgarbage("collect")
local memoryBefore=collectgarbage("count")
for _=1,1000 do
 W.Wait();W.StopAll();messages={}
end
collectgarbage("collect")
assert(collectgarbage("count")-memoryBefore<64)
assert(not next(W._test.timers))
local Clock=require('custom.btwEventClock98');local queuedJobs=Clock.Stats();assert(queuedJobs==0 and ids==1 and not Clock.errors)
print('PASS WorldBoss98: schedule, actual events and manual variants, 1000 cycles, one timer, one marker payload per broadcast')
print('PASS moved boss, missing coordinates, adjacent players, failed writes retry, 0 HP without ActorDeath, no duplicate reward')
print('PASS Lua-only lethal damage, deathState 0, native identity without Lua row, cleanup retry, one gold announcement')
print(string.format('PASS after 1000 additional spawn/remove cycles Lua heap delta %.2f KiB',collectgarbage("count")-memoryBefore))

for pid,p in pairs(Players) do
 p.accountFile='arena'..pid..'.json';p.data.inventory={};p.cell=pid<=2 and 'Vivec, Arena Pit' or '0, 0'
end
tes3mp.GetPlayerKillerPid=function()return 1 end
PvPEventStart()
fireEvent('OnPlayerDeath',2)
Players[2].online=false
failLedger=true;PvPEventEnd();PvPEventEnd()
assert(next(Players[1].data.inventory)==nil)
failLedger=false;advance(5)
assert(Players[1].data.inventory.gold_001==50000 and next(Players[3].data.inventory)==nil)
Players[2].accountName='returned name';Players[2].online=true
fireEvent('OnPlayerFinishLogin',2);fireEvent('OnPlayerFinishLogin',2)
for id,amount in pairs(Players[1].data.inventory) do assert(Players[2].data.inventory[id]==amount) end
local named=0
for _,line in ipairs(messages)do if line:find('Лучший игрок: test1',1,true)then named=named+1 end end
assert(named==3 and Players[2].data.inventory.w_wave_orb==10)
print('PASS arena equal rewards, temporary ledger failure, zero-kill offline participant and one winner announcement')
