local root=assert(arg[1]);local handlers,commands={},{}
table.insert(package.loaders,1,function(n)if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end end)
local clock,ids,creates,deletes,writes,saves,rewards=100000,0,0,0,0,0,0
local nativeTimers={};local packets={};local packet={};local messages={};local ledger
local function copy(t)if type(t)~='table'then return t end;local o={};for k,v in pairs(t)do o[k]=copy(v)end;return o end
os.time=function()return clock end
time={seconds=function(s)return s*1000 end}
color=setmetatable({Gold='<gold>'},{__index=function(_,k)return '<'..k..'>'end})
enumerations={inventory={ADD=1},log={INFO=1,WARN=2,ERROR=3}}
customEventHooks={registerHandler=function(n,f)handlers[n]=handlers[n]or{};table.insert(handlers[n],f)end,makeEventStatus=function()return{}end}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
tableHelper={containsValue=function(t,v)for _,x in pairs(t)do if x==v then return true end end;return false end,
 insertValueIfMissing=function(t,v)if not tableHelper.containsValue(t,v)then t[#t+1]=v end end,removeValue=function()end}
inventoryHelper={addItem=function(t,id,n)t[id]=(t[id]or 0)+n end}
jsonInterface={quicksave=function(path,s)assert(path=='custom/world_boss97.json');ledger=copy(s);saves=saves+1;return true end,load=function()return copy(ledger)end}
Players={}
for i=1,4 do Players[i]={data={inventory={},spellbook={}},accountName='test'..i,cell='0, 0',x=0,y=0,z=0,
 IsLoggedIn=function(self)return self.online~=false end,IsServerOwner=function()return true end,
 IsAdmin=function()return true end,IsModerator=function()return true end,
 LoadItemChanges=function(self,t,mode)assert(mode==1 and t[1].count>0);rewards=rewards+1 end,QuicksaveToDrive=function()end}end
Players[3].x=2001;Players[4].cell='1, 1'
tes3mp=setmetatable({
 CreateTimerEx=function(name,delay,fmt,token)ids=ids+1;nativeTimers[ids]={name=name,due=clock+delay/1000,token=token};return ids end,
 StartTimer=function(id)nativeTimers[id].active=true end,StopTimer=function(id)if nativeTimers[id]then nativeTimers[id].active=false end end,
 ClearClientGlobals=function()packet={}end,AddClientGlobalInteger=function(k,v)packet[k]=v end,
 SendClientScriptGlobal=function(pid)packets[pid]=copy(packet);writes=writes+1 end,
 GetCell=function(pid)return Players[pid].cell end,GetPosX=function(pid)return Players[pid].x end,
 GetPosY=function(pid)return Players[pid].y end,GetPosZ=function(pid)return Players[pid].z end,
 SendMessage=function(pid,text)messages[#messages+1]=text end,
 SetCell=function(pid,c)Players[pid].cell=c end,
 MessageBox=function()end,PlaySpeech=function()end,
},{__index=function()return function()end end})
LoadedCells={}
logicHandler={LoadCell=function(name)if not LoadedCells[name]then LoadedCells[name]={authority=1,visitors={1,2},data={objectData={}},SaveActorPositions=function()end,
 DeleteObjectData=function(self,uid)self.data.objectData[uid]=nil end,QuicksaveToDrive=function()end}end end,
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
assert(#C.variants==5 and C.waitBeforePvESeconds==3600 and C.respawnAfterPvESeconds==3600)
for _,p in ipairs(C.spawnPoints)do assert(not p.enabled and p.posX==0 and p.posY==0 and p.posZ==0)end
W.Wait();assert(creates==0 and not W._test.state().live);W.StopAll()
C.spawnPoints[1].enabled=true
fireEvent('OnServerPostInit');advance(50);assert(W._test.state().phase=='pvp');advance(60)
assert(W._test.state().phase=='waiting'and W._test.state().live and creates==1)
local l=copy(W._test.state().live);assert(l.refId:match('^tier_3_[1-5]$'));assert(packets[1].btw_wb97_n==1)
local before=writes;advance(9);assert(writes==before);advance(1);assert(writes==before+4)
assert(rewards==0);W._test.death({},2,l.cell,{[l.uid]={refId=l.refId}});assert(rewards==0 and W._test.state().live)
W._test.death({validDefaultHandler=false},1,l.cell,{[l.uid]={refId=l.refId}});assert(rewards==0)
W._test.death({},1,l.cell,{['0-999']={refId=l.refId}});assert(rewards==0)
W._test.death({},1,l.cell,{[l.uid]={refId='tier_3_9'}});assert(rewards==0)
-- Deterministic reward comparison with the actual supplied Meridia function.
local oldRandom=math.random;math.random=function(a,b)return b and a or 1 end
W._test.death({},1,l.cell,{[l.uid]={refId=l.refId}});math.random=oldRandom
assert(not W._test.state().live and packets[1].btw_wb97_n==0 and deletes==1 and rewards==10)
assert(Players[1].data.inventory.gold_001==100 and Players[1].data.inventory.clas_pieces==10 and Players[1].data.inventory.arm_orb==10)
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
local cancelled=W._test.timers.pve.token;W.StopAll();W.Timer(cancelled);assert(W._test.state().phase=='idle'and not W._test.state().live)
-- Moved actor + unloaded destination is followed by exact UID for cleanup.
W.Wait();l=copy(W._test.state().live);logicHandler.LoadCell('2, 2');local o=LoadedCells[l.cell].data.objectData[l.uid]
LoadedCells['2, 2'].data.objectData[l.uid]=copy(o);o.cellChangeTo='2, 2'
W.Remove('moved');assert(not LoadedCells['2, 2'].data.objectData[l.uid]);W.StopAll()
-- Actual public hooks for all three normal endings / admin stop.
W.Wait();RatAttackStart();assert(W._test.state().phase=='pve'and not W._test.state().live)
fireEvent('OnActorDeath',1,'Обливион, Цветные Комнаты',{['0-1']={refId='bs_meridia_bs1'}})
assert(W._test.state().phase=='cooldown');W.StopAll()
W.Wait();NebulaEventAnnounce1();NebulaEventEnd();assert(W._test.state().phase=='cooldown');W.StopAll()
W.Wait();commands.event(1,{'event','crystal'});assert(W._test.state().phase=='pve');commands.event(1,{'event','stop','crystal'});assert(W._test.state().phase=='cooldown');W.StopAll()
-- Existing event callbacks are invalidated as well, not only boss timers.
commands.event(1,{'event','nebula'});local queued
for id,t in pairs(nativeTimers)do if t.active and t.name=='BTWCombinedTimer97'then queued=id;break end end
commands.event(1,{'event','stop','all'});if queued then timer(queued)end
assert(W._test.state().phase=='idle'and not W._test.state().live)
-- 1000 spawn/remove windows leave a bounded native timer/lease set.
for i=1,1000 do W.Wait();assert(W._test.state().live);W.StopAll()end
assert(next(W._test.timers)==nil and not W._test.state().pendingDelete)
local a,b=M.TimerState97();assert(next(a)==nil and next(b)==nil)
local idle=writes;for _=1,1000 do W.Publish(1)end;assert(writes==idle)
fireEvent('OnPlayerDisconnect',1);assert(ledger and ledger.version==1)
print('PASS WorldBoss97 Lua: actual event hooks, Meridia rewards, one hour, authority/replay, UID cleanup, bounded1000 cycles, idle network0')
