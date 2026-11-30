-- Execute production control + the actual CoreScripts AI builders/helper.
local modulePath,vendor,mode=assert(arg[1]),assert(arg[2]),arg[3] or "regression"
local callbacks,commands={},{ }
customEventHooks={registerHandler=function(n,f)callbacks[n]=f end}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
enumerations={ai={CANCEL=0,COMBAT=2,FOLLOW=4,TRAVEL=5,WANDER=6},log={ERROR=1}}
function string:split(sep)local t={};for v in self:gmatch("[^"..sep.."]+") do t[#t+1]=v end;return t end
tableHelper={insertValueIfMissing=function(t,v)for _,x in pairs(t)do if x==v then return end end;t[#t+1]=v end}
local clock,seq=10000,0
local counters={packets=0,entries=0,saves=0,globals=0,snapshots=0}
local buffers,temp,currentCell,attached={},{},nil,nil
local sent,live,timers={}, {}, {}
local failCell
local function copy(t)local n={};for k,v in pairs(t)do n[k]=v end;return n end
local function actor(ref,x,y,owner)
 return {refId=ref,location={posX=x,posY=y,posZ=0},stats={healthCurrent=100},deathState=0,
  summon=owner~=nil and {summoner={pid=owner}} or nil}
end
local function cell(name,gx)
 local c={description=name,authority=0,isExterior=gx~=nil,gridX=gx,gridY=gx and 0,
  visitors={0,1,2},data={objectData={},packets={actorList={},ai={}}}}
 function c:QuicksaveToDrive()counters.saves=counters.saves+1 end
 function c:SaveActorPositions()counters.snapshots=counters.snapshots+1 end
 function c:SaveActorStatsDynamic()counters.snapshots=counters.snapshots+1 end
 return c
end
local function player(name,c,x)
 local p={accountName=name,name=name,cell=c,position={x,0,0},summons={},data={stats={healthCurrent=100},alliedPlayers={}}}
 function p:IsLoggedIn()return self.logged~=false end
 return p
end
local interior=mode=="benchmark"
local ca,cb=interior and "Interior" or "0, 0",interior and "Interior" or "1, 0"
LoadedCells={[ca]=cell(ca,not interior and 0 or nil)}
if ca~=cb then LoadedCells[cb]=cell(cb,1) end
Players={[0]=player("Owner",ca,interior and 0 or 8190),[1]=player("Friend",ca,interior and 0 or 8190),[2]=player("Enemy",cb,interior and 120 or 8230)}
Players[0].data.alliedPlayers={"Friend"};Players[1].data.alliedPlayers={"Owner"}
package.loaded["custom.btwSkills"]={GetMasteryLevel=function(pid,c)return c==(pid==0 and 3 or 4) and 2 or 0 end}
tes3mp={GetCell=function(p)return Players[p].cell end,GetPosX=function(p)return Players[p].position[1]end,
 GetPosY=function(p)return Players[p].position[2]end,GetPosZ=function(p)return Players[p].position[3]end,
 ClearActorList=function()buffers={};temp={} end,
 SetActorListPid=function(p)assert(p~=nil and Players[p]:IsLoggedIn());attached=p end,
 SetActorListCell=function(c)assert(LoadedCells[c]);currentCell=c end,
 SetActorRefNum=function(x)temp.refNum=x end,SetActorMpNum=function(x)temp.mpNum=x end,
 SetActorAIAction=function(a)temp.action=a end,
 SetActorAITargetToPlayer=function(p)temp.pid=p end,
 SetActorAITargetToObject=function(r,m)temp.target=tostring(r).."-"..tostring(m) end,
 SetActorAICoordinates=function(x,y,z)temp.x=x;temp.y=y;temp.z=z end,
 SetActorAIDistance=function()end,SetActorAIDuration=function()end,SetActorAIRepetition=function(r)assert(r==false)end,
 AddActor=function()buffers[#buffers+1]=copy(temp);temp={} end,
 SendActorAI=function(other,skip)
  assert(other and not skip and attached==LoadedCells[currentCell].authority)
  if failCell==currentCell then error("simulated transport failure") end
  counters.packets=counters.packets+1
  for _,a in ipairs(buffers)do
   local uid=tostring(a.refNum).."-"..tostring(a.mpNum);assert(LoadedCells[currentCell].data.objectData[uid])
   counters.entries=counters.entries+1;sent[#sent+1]={cell=currentCell,uid=uid,action=a.action,pid=a.pid,target=a.target}
   if a.action==0 then live[uid]={}
   elseif a.action==5 or a.action==4 then live[uid]={copy(a)}
   elseif a.action==2 then live[uid]=live[uid] or {};live[uid][#live[uid]+1]=copy(a) end
  end
 end,
 ClearClientGlobals=function()end,AddClientGlobalInteger=function()end,
 SendClientScriptGlobal=function()counters.globals=counters.globals+1 end,
 CreateTimerEx=function(n,d,s,p,t)assert(n=="BTWNecromancerLease44" and d==500 and s=="ii");timers[#timers+1]={pid=p,token=t};return #timers end,
 StartTimer=function()end,StopTimer=function()end,LogAppend=function()end}
dataTableBuilder=assert(dofile(vendor.."/CoreScripts__scripts__dataTableBuilder.lua"))
packetBuilder=assert(dofile(vendor.."/CoreScripts__scripts__packetBuilder.lua"))
-- Load the unmodified canonical SetAIForActor implementation, not a
-- signature-only mock. Full logicHandler.lua needs unrelated server modules.
local f=assert(io.open(vendor.."/CoreScripts__scripts__logicHandler.lua"));local text=f:read("*a");f:close()
local a=assert(text:find("logicHandler.SetAIForActor =",1,true))
local b=assert(text:find("logicHandler.IsCellLoaded =",a,true))
logicHandler=assert(load("local logicHandler={}\n"..text:sub(a,b-1).."\nreturn logicHandler"))()
local M=assert(dofile(modulePath));M._test.setClock(function()return clock end)
local function add(c,uid,obj)
 local cell=LoadedCells[c];cell.data.objectData[uid]=obj;cell.data.packets.actorList[#cell.data.packets.actorList+1]=uid
end
local function order(op,x)
 seq=seq+1;local t={"btwnec",op,tostring(seq)}
 if x then t[4]=tostring(x);t[5]="0";t[6]="0" end
 return commands.btwnec(0,t)
end
local function tick(dt)
 clock=clock+dt;local s=M._test.state(0);assert(s and s.leaseToken and s.leaseToken~=0)
 BTWNecromancerLease44(0,s.leaseToken)
end
if mode=="benchmark" then
 for i=1,16 do local uid="0-"..i;Players[0].summons[uid]="summon";add(ca,uid,actor("summon",0,0,0)) end
 -- Enemy player + 31 creatures gives the configured 32 target limit.
 for i=1,31 do add(ca,"1-"..i,actor("enemy",100+i,0)) end
 local begin=os.clock()
 assert(order("marker",100));local movePackets,moveSaves=counters.packets,counters.saves
 assert(order("attack",100));local initialPackets,initialSaves=counters.packets,counters.saves
 local beforeGlobals=counters.globals
 for i=1,100 do clock=clock+1000;assert(order("attack",100)) end
 local elapsed=os.clock()-begin
 print(string.format('BENCH {"version":%d,"summons":16,"targets":32,"keepalives":100,"move_packets":%d,"move_saves":%d,"initial_packets":%d,"initial_saves":%d,"total_packets":%d,"total_saves":%d,"keepalive_global_sends":%d,"snapshot_reads":%d,"cpu_seconds":%.6f}',M.VERSION,movePackets,moveSaves,initialPackets,initialSaves,counters.packets,counters.saves,counters.globals-beforeGlobals,counters.snapshots,elapsed))
 if M.VERSION>=47 then
  assert(movePackets==1 and moveSaves==1 and initialPackets==2 and initialSaves==2)
  assert(counters.packets==initialPackets and counters.saves==initialSaves and counters.globals==beforeGlobals)
 end
 return
end
add(ca,"0-1",actor("skeleton",8180,0,0));add(cb,"0-2",actor("ghost",8210,0,0))
Players[0].summons={["0-1"]="skeleton",["0-2"]="ghost"}
add(cb,"1-10",actor("enemy",8220,0));add(cb,"1-11",actor("friend_summon",8230,0,1));Players[1].summons["1-11"]="friend_summon"
assert(order("marker",8220));local s=M._test.state(0)
assert(s.marker.cell==cb and s.pending==0 and s.applied["0-1"] and s.applied["0-2"])
assert(counters.packets==2 and counters.saves==2 and counters.entries==2)
assert(live["0-1"][1].action==5 and live["0-2"][1].action==5)
assert(live["0-1"][1].x==8220 and live["0-2"][1].x==8220) -- no unvalidated formation XY offsets at unchanged Z
-- Crossing an exterior grid must not erase the continuous-world order.
Players[0].cell=cb;callbacks.OnPlayerCellChange({},0);assert(s.mode=="move")
-- A changed authority has no old local stack. Reconcile just that cell.
local before=counters.packets;LoadedCells[ca].authority=1;live["0-1"]={}
tick(500);assert(counters.packets==before+1 and live["0-1"][1].action==5)
assert(M.GetDiagnostics(0).authorityRepairs==1)
-- UID moves to another exterior: cached cell hint is invalidated, not stale.
local moved=LoadedCells[ca].data.objectData["0-1"];LoadedCells[ca].data.objectData["0-1"]=nil
add(cb,"0-1",moved);before=counters.packets;tick(500)
assert(counters.packets==before+1 and s.applied["0-1"].cell==cb)
-- Attack includes the neighbouring world cell but protects the party summons.
clock=clock+1000;assert(order("attack",8220));assert(s.mode=="attack" and s.pending==0)
for _,stack in pairs(live)do for _,p in ipairs(stack)do if p.action==2 then assert(p.pid~=0 and p.pid~=1 and p.target~="0-1" and p.target~="0-2" and p.target~="1-11") end end end
before=counters.packets;local globals=counters.globals
for i=1,10 do clock=clock+1000;assert(order("attack",8220));tick(100) end
assert(counters.packets==before and counters.globals==globals) -- unchanged lease is zero AI/global packets
-- Another authority receives ALL combat targets, not just persisted nearest.
LoadedCells[cb].authority=1;live["0-1"]={};live["0-2"]={};before=counters.packets;tick(500)
assert(counters.packets==before+1 and #live["0-1"]==2 and #live["0-2"]==2)
-- A failed batch is pending; the server cannot claim all actors were issued.
clock=clock+1000;failCell=cb;assert(order("marker",8220));assert(s.pending==2)
assert(next(s.applied)==nil);failCell=nil;before=counters.packets;tick(500)
assert(s.pending==0 and counters.packets==before+1)
-- Missing authority: retain bounded pending intent, never send with nil pid.
clock=clock+1000;LoadedCells[cb].authority=nil;assert(order("marker",8220));assert(s.pending==2)
LoadedCells[cb].authority=1;tick(500);assert(s.pending==0)
-- A logged-in authority that no longer visits this cell cannot run its AI.
LoadedCells[cb].visitors={0,2};tick(500);assert(s.pending==2)
LoadedCells[cb].visitors={0,1,2};tick(500);assert(s.pending==0)
-- A summon reassigned to an ally must not be cancelled by a stale owner.
Players[0].summons["0-1"]=nil;Players[1].summons["0-1"]="skeleton";moved.summon.summoner.pid=1
local sentBefore=#sent;M.ResetAggression(0,"reassigned")
for i=sentBefore+1,#sent do assert(sent[i].uid~="0-1") end
-- Actual interior transitions retain lifecycle cancellation.
clock=clock+1000;assert(order("marker",8220));Players[0].cell="Interior";LoadedCells.Interior=cell("Interior")
callbacks.OnPlayerCellChange({},0);assert(s.mode==nil)
print("PASS RC47 actual server + canonical builders: cross-exterior commands, native ordered batch, authority migration, moved UID, failed/missing delivery, unchanged leases, party/reassignment/interior guards")
