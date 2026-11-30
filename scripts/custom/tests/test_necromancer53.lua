-- Execute production controller with canonical TES3MP 0.8.1 AI builders.
local modulePath,vendor=assert(arg[1]),assert(arg[2])
local callbacks,commands={},{ }
customEventHooks={registerHandler=function(n,f)callbacks[n]=f end}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
enumerations={ai={CANCEL=0,COMBAT=2,FOLLOW=4,TRAVEL=5,WANDER=6},log={ERROR=1}}
function string:split(sep)local t={};for v in self:gmatch("[^"..sep.."]+")do t[#t+1]=v end;return t end
tableHelper={insertValueIfMissing=function(t,v)for _,x in pairs(t)do if x==v then return end end;t[#t+1]=v end}
local function player(name,class)
 local p={name=name,accountName=name,class=class,position={0,0,0},cell="Room",summons={},data={stats={healthCurrent=100},alliedPlayers={}}}
 function p:IsLoggedIn()return self.logged~=false end;return p
end
Players={[0]=player("Owner",3),[1]=player("Authority",4),[2]=player("OtherOwner",3),[3]=player("Replacement",4)}
Players[0].summons["0-42"]="summon"
local obj={refId="summon",summon={summoner={pid=0}},stats={healthCurrent=100},deathState=0,location={posX=0,posY=0,posZ=0}}
local cell={description="Room",authority=1,visitors={0,1,2,3},data={objectData={["0-42"]=obj},packets={actorList={"0-42"},ai={}}}}
function cell:QuicksaveToDrive()end;function cell:SaveActorPositions()end;function cell:SaveActorStatsDynamic()end
LoadedCells={Room=cell};package.loaded["custom.btwSkills"]={GetMasteryLevel=function(p,c)return Players[p].class==c and 2 or 0 end}
local clock,seq,timerId=10000,0,0;local globals,gbuf,buffers,temp={},{},{},{}
local attached,currentCell;local aiCount,globalCount,failAI=0,0,false
local function copy(t)local out={};for k,v in pairs(t)do out[k]=v end;return out end
tes3mp={GetCell=function(p)return Players[p].cell end,
 GetPosX=function(p)return Players[p].position[1]end,GetPosY=function(p)return Players[p].position[2]end,GetPosZ=function(p)return Players[p].position[3]end,
 ClearClientGlobals=function()gbuf={}end,AddClientGlobalInteger=function(k,v)gbuf[k]=v end,
 SendClientScriptGlobal=function(p,a,b)
  assert(not a and not b);globals[p]=globals[p]or{};for k,v in pairs(gbuf)do globals[p][k]=v end;globalCount=globalCount+1
 end,
 ClearActorList=function()buffers={};temp={}end,SetActorListPid=function(p)attached=p end,SetActorListCell=function(c)currentCell=c end,
 SetActorRefNum=function(v)temp.refNum=v end,SetActorMpNum=function(v)temp.mpNum=v end,SetActorAIAction=function(v)temp.action=v end,
 SetActorAITargetToPlayer=function(v)temp.pid=v end,SetActorAITargetToObject=function(r,m)temp.target=r.."-"..m end,
 SetActorAICoordinates=function(x,y,z)temp.x=x;temp.y=y;temp.z=z end,
 SetActorAIDistance=function()end,SetActorAIDuration=function()end,SetActorAIRepetition=function(v)assert(not v)end,
 AddActor=function()buffers[#buffers+1]=copy(temp);temp={}end,
 SendActorAI=function(other,skip)
  assert(other and not skip and attached==LoadedCells[currentCell].authority)
  for _,a in ipairs(buffers)do
   local uid=a.refNum.."-"..a.mpNum;assert(uid=="0-42")
   if a.action==5 then
    local g=assert(globals[attached]);assert(g.btw_nr53_0_42>0 and g.btw_na53_0_42==attached+1)
    assert(g.btw_ns53_0_42==g.btw_n_session53 and g.btw_n_self53==attached+1)
    assert(g.btw_nx53_0_42==math.floor(a.x*8+.5)and g.btw_ny53_0_42==math.floor(a.y*8+.5)and g.btw_nz53_0_42==math.floor(a.z*8+.5))
   end
  end
  if failAI then error("AI transport failure")end
  aiCount=aiCount+1
 end,
 CreateTimerEx=function(n,d,s,p,t)assert(n=="BTWNecromancerLease44"and d==500 and s=="ii");timerId=timerId+1;return timerId end,
 StartTimer=function()end,StopTimer=function()end,LogAppend=function()end}
dataTableBuilder=assert(dofile(vendor.."/CoreScripts__scripts__dataTableBuilder.lua"))
packetBuilder=assert(dofile(vendor.."/CoreScripts__scripts__packetBuilder.lua"))
local M=assert(dofile(modulePath));M._test.setClock(function()return clock end)
local function order(op,pid)
 seq=seq+1;local t={"btwnec",op,tostring(seq)};if op~="clear"then t[4],t[5],t[6]="500.125","-10.25","3.5"end
 return commands.btwnec(pid or 0,t)
end
local function tick(pid)
 clock=clock+500;local s=M._test.state(pid or 0);assert(s.leaseToken~=0);BTWNecromancerLease44(pid or 0,s.leaseToken)
end
local function grant()return M._test.runGrants53()["0-42"]end
callbacks.OnPlayerAuthentified({},1)
assert(globals[1].btw_n_count53==0)
assert(order("marker"));assert(grant().owner==0 and grant().authority==1)
assert(globals[1].btw_no53_0_42==1 and globals[1].btw_n_count53==1)
local token=grant().token;local ai=aiCount;tick();assert(grant().token~=token and aiCount==ai)
clock=clock+31000;tick();assert(grant()and aiCount==ai and M._test.state(0).moveUntil>clock)
-- Arrival revokes running without injecting a replacement AI/teleport.
obj.location={posX=500.125,posY=-10.25,posZ=3.5};tick();assert(not grant()and globals[1].btw_nr53_0_42==0 and aiCount==ai)
obj.location={posX=0,posY=0,posZ=0};clock=clock+1000;assert(order("marker"))
token=grant().token;cell.authority=3;tick()
assert(grant().authority==3 and grant().token~=token and globals[1].btw_nr53_0_42==0)
assert(globals[3].btw_na53_0_42==4 and globals[3].btw_n_count53==1)
-- Authentication/PID reuse resets the authority's session and reissues once.
local session=globals[3].btw_n_session53;callbacks.OnPlayerAuthentified({},3)
assert(not grant()and globals[3].btw_n_count53==0 and globals[3].btw_n_session53~=session)
tick();assert(grant()and grant().session==globals[3].btw_n_session53)
-- A non-visiting or disconnected authority receives no active run lease.
cell.visitors={0,1,2};tick();assert(not grant()and globals[3].btw_nr53_0_42==0)
cell.visitors={0,1,2,3};tick();assert(grant())
Players[3].logged=false;callbacks.OnPlayerDisconnect({},3);assert(not grant())
cell.authority=1;tick();assert(grant().authority==1)
-- Failed AI delivery revokes the preceding metadata and retries safely.
clock=clock+1000;failAI=true;assert(order("marker"));assert(not grant()and globals[1].btw_nr53_0_42==0)
assert(M._test.state(0).pending==1);failAI=false;tick();assert(grant()and M._test.state(0).pending==0)
-- Captured state of a former owner cannot revoke another owner's new lease.
Players[0].summons["0-42"]=nil;Players[2].summons["0-42"]="summon";obj.summon.summoner.pid=2
clock=clock+1000;assert(order("marker",2));assert(grant().owner==2)
token=grant().token;M.ResetAggression(0,"stale-owner");assert(grant().owner==2 and grant().token==token)
-- Actor death and owner death revoke immediately, including a moving actor.
callbacks.OnActorDeath({},1,"Room",{["0-42"]={}});assert(not grant()and globals[1].btw_nr53_0_42==0)
obj.stats.healthCurrent=100;obj.deathState=0;clock=clock+1000;assert(order("marker",2))
Players[2].data.stats.healthCurrent=0;callbacks.OnPlayerDeath({},2);assert(not grant())
Players[2].data.stats.healthCurrent=100;clock=clock+1000;assert(order("marker",2));M.ResetAggression(2,"clear");assert(not grant())
local before=globalCount;for i=1,100 do BTWNecromancerLease44(2,0)end;assert(globalCount==before)
print("PASS RC53 production server/canonical builders: addressed leases precede unchanged TRAVEL; bounded renewal without AI churn; authority/session migration, delivery failure, arrival/death/reset/disconnect, and stale-owner guards")
