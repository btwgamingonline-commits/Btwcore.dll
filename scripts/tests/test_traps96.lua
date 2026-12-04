local R=assert(arg[1]);package.path=R..'/server/?.lua;'..package.path
local function eq(a,b)assert(a==b,tostring(a)..' ~= '..tostring(b))end
package.preload['custom.btwCasefold']=function()return dofile(R..'/server/btwCasefold.lua')end
local clock=1000;local globals,sends,damage={},0,{}
Players={};LoadedCells={room={authority=1,isExterior=false,data={objectData={},packets={actorList={}}}},other={authority=3,isExterior=false,data={objectData={},packets={actorList={}}}}}
RecordStores={weapon={data={permanentRecords={blade={chopMax=20,slashMax=10,thrustMax=5,health=100,subtype=0}},generatedRecords={}}}}
enumerations={ai={COMBAT=5}}
local handlers={};customEventHooks={registerHandler=function(n,f)handlers[n]=handlers[n]or{};table.insert(handlers[n],f)end}
customCommandHooks={registerCommand=function()end}
tes3mp={GetMillisecondsSinceServerStart=function()return clock end,ClearClientGlobals=function()globals={}end,AddClientGlobalInteger=function(n,v)globals[n]=v end,SendClientScriptGlobal=function(pid,a,b)eq(a,false);eq(b,false);sends=sends+1 end,CreateTimerEx=function()return 1 end,StartTimer=function()end}
local groups={}
_G.BTWTeamGroupMethods={getGroupData=function(pid)return groups[pid]or{}end}
local policyFile=assert(io.open(R..'/server/btwSkills.lua','rb'))
local skillSource=policyFile:read('*a');policyFile:close()
local allowPair=assert(loadstring(skillSource:match('(local handedness.-\nend)'):gsub('function M%.CanUseOffhandWeapon','return function')))()
for i=1,4 do Players[i]={accountName='p'..i,data={stats={healthCurrent=100},equipment={[16]={refId='blade',count=1,charge=100},[17]={refId='blade',count=1,charge=100}},attributes={Strength={base=50}}},IsLoggedIn=function()return true end,cell=i==3 and'other'or'room',pos={0,0,0},class=8,level=1,dual=true}end
local host={class=function(pid)return Players[pid].class end,level=function(pid,c,n)return Players[pid].level end,alive=function(pid)return Players[pid].data.stats.healthCurrent>0 end,cell=function(pid)return Players[pid].cell end,pos=function(pid)return unpack(Players[pid].pos)end,objPos=function(o)return o.location.posX,o.location.posY,o.location.posZ end,unlock=function(pid)return{meleeMode=Players[pid].dual and 1 or 0}end,allowOffhand=allowPair,strength=function(p)return p.data.attributes.Strength.base end,damage=function(c,u,d,p,k,t)damage[#damage+1]={u=u,d=d,k=k};local s=LoadedCells[c].data.objectData[u].stats;s.healthCurrent=s.healthCurrent-d;return true end}
local M=dofile(R..'/server/btwTraps96.lua').Install(host)
local t=M.Tuning(1);eq(t.feet,20);eq(t.radius,440);eq(t.damage,1);eq(t.cooldown,10000);eq(t.life,30000);eq(t.interval,4000);eq(t.scale,2)
t=M.Tuning(10);eq(t.radius,1320);eq(t.damage,6);eq(t.cooldown,2000);eq(t.life,45000);eq(t.interval,2000);eq(t.scale,3.2)
for l=2,10 do local a,b=M.Tuning(l-1),M.Tuning(l);assert(b.radius>a.radius and b.damage>a.damage and b.interval<a.interval and b.cooldown<a.cooldown and b.life>a.life)end
local function args(pid)
 local q=M._test.pending[pid];local h=M._test.hash('blade');local a={'btwtrap96','weapons',tostring(M._test.epoch()),tostring(q.token),'0'}
 for hand=1,2 do for _,v in ipairs({h,0,100,1,20,1,10,1,5,1})do a[#a+1]=tostring(v)end end;return a
end
assert(M.Cast(1,1,1));local a=args(1);eq(#a,25)
local wrong={unpack(a)};wrong[4]='0';assert(not M.Command(1,wrong));assert(M._test.pending[1])
assert(M.Command(1,a));eq(next(M._test.pending),nil);local _,trap=next(M._test.live);eq(trap.damage,40);eq(trap.radius,440);eq(trap.expires,31000)
assert(not M.Command(1,a));assert(not M.Cast(1,1,1));eq(next(LoadedCells.room.data.objectData),nil) -- no public object created
local function actor(uid,x,k,owner)
 local o={refId=k==1 and'rat'or'guard',isCreature=k==1,location={posX=x,posY=0,posZ=0},stats={healthCurrent=1000}}
 if k==2 then o.ai={action=5,targetPlayer='p1'}end
 if owner then o.summon={summoner={playerName=owner}}end
 LoadedCells.room.data.objectData[uid]=o;table.insert(LoadedCells.room.data.packets.actorList,uid);return o
end
local hostile=actor('1-0',100,2);local creature=actor('2-0',150,1);local friendly=actor('3-0',20,3);local allied=actor('4-0',30,1,'p2');local far=actor('5-0',441,1)
groups[1]={p2=true};eq(M.Allies(1,2),true);eq(M.Allies(1,4),false)
M.Publish(4,true);eq(globals.btw_t96_count,0);eq(globals.btw_t96_watch,1)
M.Publish(2,true);eq(globals.btw_t96_count,1);eq(globals.btw_t96_1t,trap.token)
M.Poll();eq(#damage,2);eq(damage[1].u,'1-0');eq(damage[2].u,'2-0');eq(hostile.stats.healthCurrent,960);eq(friendly.stats.healthCurrent,1000);eq(allied.stats.healthCurrent,1000);eq(far.stats.healthCurrent,1000)
clock=4999;M.Poll();eq(#damage,2);clock=5000;M.Poll();eq(#damage,4)
-- Party leave revokes views and protection on next tick; no stale cached mask.
groups[1]={};M.Publish(2);eq(globals.btw_t96_count,0);clock=9000;M.Poll();eq(allied.stats.healthCurrent,960)
-- Server record wins even if client metadata says255 damage.
clock=11000;Players[1].level=10;assert(M.Cast(1,2,10));a=args(1);a[10]='255';assert(M.Command(1,a));local newest
for _,q in pairs(M._test.live)do if q.kind==2 then newest=q end end;eq(newest.damage,240);eq(newest.interval,2000);eq(newest.expires,56000)
-- Reject authority impersonation; friendly NPC can be classified only by current authority.
local report={'btwtrap96','actors',tostring(M._test.epoch()),'3','0','2'}
assert(not M.Command(2,report));assert(M.Command(1,report));clock=11001;M.Poll();assert(friendly.stats.healthCurrent<1000)
-- Equipment changed during pending placement => no arm, no cooldown consumed.
clock=13000;assert(M.Cast(1,3,10));a=args(1);Players[1].data.equipment[16].refId='changed';assert(not M.Command(1,a));eq(M._test.pending[1],nil);Players[1].data.equipment[16].refId='blade'
-- Reset/class/death and PID reuse do not keep leases.
M.Clear(1);eq(next(M._test.live),nil);assert(M.Cast(1,3,10));a=args(1);Players[1].class=4;assert(not M.Command(1,a));eq(next(M._test.live),nil);Players[1].class=8
assert(M.Cast(1,3,10));a=args(1);assert(M.Command(1,a));clock=60000;M.Poll();eq(next(M._test.live),nil)
-- Idle publication has no recurring network writes after snapshot is unchanged.
local before=sends;for i=1,1000 do M.Poll()end;eq(sends,before)
-- Loaded exterior cells are shared by unrelated parties. A trap straddling
-- the negative/zero grid border must only snapshot the cells in its radius.
local snapshots,nearActor=0
for gx=-20,19 do for gy=-4,3 do
 local name=gx..', '..gy
 local c={authority=1,isExterior=true,gridX=gx,gridY=gy,data={objectData={},packets={actorList={}}}}
 c.SaveActorPositions=function()snapshots=snapshots+1 end
 c.SaveActorStatsDynamic=function()snapshots=snapshots+1 end
 LoadedCells[name]=c
 if gx==0 and gy==0 then
  nearActor={refId='rat',isCreature=true,location={posX=15,posY=500,posZ=0},stats={healthCurrent=1000}}
  c.data.objectData['123-0']=nearActor;c.data.packets.actorList[1]='123-0'
 end
end end
M.Clear(1);clock=70000;Players[1].level=1;Players[1].cell='-1, 0';Players[1].pos={-20,500,0}
assert(M.Cast(1,1,1) and M.Command(1,args(1)))
M.Poll();eq(snapshots,4);eq(nearActor.stats.healthCurrent,960);eq(damage[#damage].u,'123-0')
Players[3].cell='19, 3';Players[3].cellsLoaded={'19, 3'}
M.Publish(3,true);eq(globals.btw_t96_watch,0)
Players[3].cell='1, 0';Players[3].cellsLoaded={'1, 0','0, 0'}
LoadedCells['0, 0'].authority=3
M.Publish(3,true);eq(globals.btw_t96_watch,1)
local nearReport={'btwtrap96','actors',tostring(M._test.epoch()),'123','0','1'}
assert(M.Command(3,nearReport)and M._test.classes['0, 0|123-0'].authority==3)
local beforeIdle=snapshots;clock=70250;M.Poll();eq(snapshots,beforeIdle)
M.Clear(1);clock=80000
RecordStores.weapon.data.permanentRecords.claymore={chopMax=60,slashMax=30,thrustMax=8,health=100,subtype=2}
Players[1].data.equipment[17]={refId='claymore',count=1,charge=100}
assert(M.Cast(1,1,1));a=args(1);a[16]=tostring(M._test.hash('claymore'));a[17]='2'
assert(M.Command(1,a));local _,lightTrap=next(M._test.live);eq(lightTrap.damage,20)
print('PASS 320 exterior cells, 4 actor-list reads instead of 640; cross-border hit preserved')
print('PASS traps96: tuning I..X, exact damage/dual/Strength, nonce/replay/equipment, owner/party immunity, private views, hostile/friendly classification, intervals/expiry, no public objects, idle network writes=0')

M.Clear(1)
package.preload['custom.btwEventClock98']=function()return{}end
host.tierLevel=dofile(R..'/server/btwSmithSlam102.lua').TierLevel
host.authority=function(cell)return LoadedCells[cell].authority end
local triggered={}
host.damagePlayer101=function(pid,value,owner,kind,id)
 assert(not owner and id>0);triggered[#triggered+1]={pid=pid,value=value,kind=kind}
 return true
end
Players[1].cell='room';Players[1].pos={0,0,0}
Players[2].cell='room';Players[2].pos={60,0,0}
Players[4].cell='room';Players[4].pos={60,0,0}
local encounter={refId='W_tier_3_2',location={posX=0,posY=0,posZ=0},stats={healthCurrent=100}}
LoadedCells.room.data.objectData['19-0']=encounter
local nativeHit={hittingUniqueIndex='19-0',hittingRefId='w_tier_3_2',hit={success=true,damage=5}}
local function emit(pid,hit,status)handlers.OnObjectHit[1](status,pid,'room',nil,{[2]=hit})end
emit(4,nativeHit);emit(1,nativeHit,{validDefaultHandler=false});eq(next(M._test.live),nil)
nativeHit.hittingRefId='tier_3_other';emit(1,nativeHit);eq(next(M._test.live),nil)
nativeHit.hittingRefId='w_tier_3_2';nativeHit.hit.damage=0;emit(1,nativeHit);eq(next(M._test.live),nil)
nativeHit.hit.damage=5;nativeHit.hittingPid=1;emit(1,nativeHit);eq(next(M._test.live),nil)
nativeHit.hittingPid=nil;Players[4].summons={['19-0']=true};emit(1,nativeHit);eq(next(M._test.live),nil)
Players[4].summons=nil;emit(1,nativeHit);emit(1,nativeHit)
local id,npcTrap=next(M._test.live);eq(npcTrap.kind,2);eq(npcTrap.level,6);eq(npcTrap.damage,26)
eq(next(M._test.live,id),nil)
M.Publish(2,true);eq(globals.btw_t96_count,1);eq(globals.btw_t96_watch,0)
M.Publish(3,true);eq(globals.btw_t96_count,0)
clock=80999;M.Poll();eq(#triggered,0)
Players[2].pos={250,0,0};clock=81000;M.Poll();eq(#triggered,0)
Players[2].pos={55,0,0};clock=81250;M.Poll();eq(#triggered,1)
eq(triggered[1].pid,2);eq(triggered[1].value,26);eq(triggered[1].kind,2)
clock=82800;M.Poll();eq(#triggered,1)
clock=83000;M.Poll();emit(1,nativeHit);eq(next(M._test.live),nil)
clock=100000
local tiers={'tier_1_foo','RB_tier_2_bar','W_tier_3_baz','tier_4_foo','tier_5_quux'}
local kinds={1,1,2,2,3}
for n,ref in ipairs(tiers)do
 encounter.refId=ref;nativeHit.hittingRefId=ref
 clock=clock+18000;emit(1,nativeHit)
 local _,trap=next(M._test.live);eq(trap.kind,kinds[n]);eq(trap.level,n*2)
 if n==5 then encounter.stats.healthCurrent=0 else Players[2].cell='other' end
 M.Poll();eq(next(M._test.live),nil)
 Players[2].cell='room'
end
assert(not host.tierLevel('w_tier_0')and not host.tierLevel('rb_w_tier_3')and not host.tierLevel('tier_3_'))
print('PASS NPC traps: exact tier families, authority/identity/summon checks, visible arming, dodge, only the struck player, one pulse, cooldown, source death and cell leave')
