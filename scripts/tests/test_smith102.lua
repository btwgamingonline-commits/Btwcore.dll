local R=assert(arg[1]);package.path=R..'/server/?.lua;'..package.path
package.preload['custom.btwCasefold']=function()return dofile(R..'/server/btwCasefold.lua')end
local tasks={};package.preload['custom.btwEventClock98']=function()return{After=function(k,s,f)tasks[k]=f end,Cancel=function(k)tasks[k]=nil end}end
local tick=10000;local globals,packets={},{};local handlers={}
customEventHooks={registerHandler=function(n,f)handlers[n]=f end};customCommandHooks={registerCommand=function()end}
tes3mp={GetMillisecondsSinceServerStart=function()return tick end,GetName=function(pid)return Players[pid].accountName end,ClearClientGlobals=function()globals={}end,AddClientGlobalInteger=function(k,v)assert(k==k:lower(),'case-only field collision');assert(v%1==0 and math.abs(v)<=8388607);globals[k]=v end,SendClientScriptGlobal=function(pid,a,b)assert(not a and not b);local copy={};for k,v in pairs(globals)do copy[k]=v end;packets[#packets+1]={pid=pid,data=copy}end}
Players={};for i=1,4 do Players[i]={accountName='p'..i,cell='A',pos={i==2 and 100 or i==4 and 2000 or 0,0,0},class=i==1 and 6 or 4,level=1,dual=true,cellsLoaded={'A'},data={stats={healthCurrent=100},equipment={[16]={refId='blade',charge=100,count=1},[17]={refId='hammer',charge=100,count=1}},attributes={Strength={base=50}}},IsLoggedIn=function()return true end}end
Players[3].summons={['0-43']='minion'}
LoadedCells={A={authority=3,data={objectData={['0-42']={refId='npc',location={posX=100,posY=0,posZ=0},stats={healthCurrent=100}},['0-43']={refId='minion',location={posX=110,posY=0,posZ=0},stats={healthCurrent=100}},['0-44']={refId='far',location={posX=661,posY=0,posZ=0},stats={healthCurrent=100}}},packets={actorList={'0-42','0-43','0-44'}}}}}
local positionReads,statsReads=0,0
LoadedCells.A.SaveActorPositions=function()positionReads=positionReads+1 end
LoadedCells.A.SaveActorStatsDynamic=function()statsReads=statsReads+1 end
RecordStores={weapon={data={permanentRecords={blade={chopMax=20,slashMax=10,thrustMax=5,health=100,subtype=1},hammer={chopMax=10,slashMax=8,thrustMax=5,health=100,subtype=3}}}}}
local rolls=0
local M=dofile(R..'/server/btwSmithSlam102.lua').Install({class=function(pid)return Players[pid].class end,level=function(pid)return Players[pid].level end,alive=function(pid)return Players[pid].data.stats.healthCurrent>0 end,cell=function(pid)return Players[pid].cell end,pos=function(pid)return unpack(Players[pid].pos)end,objPos=function(o)return o.location.posX,o.location.posY,o.location.posZ end,strength=function(p)return p.data.attributes.Strength.base end,unlock=function(pid)return{twoHand=Players[pid].dual}end,allies=function(a,b)return a==b or a==1 and b==3 or a==3 and b==1 end,authority=function(c)return LoadedCells[c].authority end,critical=function()rolls=rolls+1;return 2.25 end})
local function last(pid,key)for i=#packets,1,-1 do if packets[i].pid==pid and packets[i].data[key]~=nil then return packets[i].data[key],packets[i].data end end end
for i=1,4 do M.Refresh(i,true)end
local before=#packets;for i=1,1000 do M.Refresh(1)end;assert(#packets==before)
for l=1,10 do local t=M.Tuning(l);assert(t.feet==12+2*(l-1)and t.radius==264+44*(l-1)and t.fireFlat==30*l and t.physicalShare==.5 and t.penetration==.25)end
local swingSeq105=0
local function nativeSwing105(pid)
 swingSeq105=swingSeq105+1
 return M.Command(pid,{'btwsmith102','swing',M._test.epoch(),swingSeq105})
end
assert(not M.Cast(1),'a passive skill must not activate from the GUI API')
local function proof(pid)
 local q=M._test.pending[pid or 1];local a={'btwsmith102','proof',tostring(M._test.epoch()),tostring(q.token),'0'}
 for _,id in ipairs({'blade','hammer'})do for _,v in ipairs({M._test.weaponHash(id),id=='blade'and 1 or 3,100,1,255,1,255,1,255,1})do a[#a+1]=tostring(v)end end
 return a
end
assert(nativeSwing105(1));local command=proof();local bad={unpack(command)};bad[4]='0';assert(not M.Command(1,bad));assert(M.Command(1,command));assert(not M.Command(1,command));assert(rolls==2)
Players[4].class=6
assert(nativeSwing105(4) and M.Command(4,proof(4)))
assert(positionReads==1 and statsReads==1)
Players[4].class=4
local token2,p2=last(2,'btw_sd102_1_token');assert(token2>0 and p2.btw_sd102_1_count==1 and p2.btw_sd102_1_1p==2 and p2.btw_sd102_1_1c==225)
assert(p2.btw_sd102_1_right==2000 and p2.btw_sd102_1_left==1000 and p2.btw_sd102_1_own==0)
local token3,p3=last(3,'btw_sd102_1_token');assert(token3>0 and p3.btw_sd102_1_count==1 and p3.btw_sd102_1_1ml==42)
local q=M._test.pending[1];assert(M.Command(1,{'btwsmith102','seen',M._test.epoch(),q.token}));assert(not M.Command(1,{'btwsmith102','seen',M._test.epoch(),q.token}))
assert(M.Command(2,{'btwsmith102','done',M._test.epoch(),token2,1,0,0,0}));assert(not M.Command(2,{'btwsmith102','done',M._test.epoch(),token2,1,0,0,0}))
LoadedCells.A.authority=4;assert(M.Command(3,{'btwsmith102','done',M._test.epoch(),token3,0,0,0,0}));assert(M._test.queues[4]and M._test.queues[4][1].retry==1)
local rerouted=M._test.queues[4][1].token;assert(M.Command(4,{'btwsmith102','done',M._test.epoch(),rerouted,1,0,0,0}));assert(next(M._test.queues)==nil)
-- High UID fields survive single-precision global transports because every limb is16bit.
LoadedCells.A.authority=3;LoadedCells.A.data.objectData['4000000000-3000000000']=LoadedCells.A.data.objectData['0-42'];LoadedCells.A.data.packets.actorList={'4000000000-3000000000'}
tick=tick+1000;Players[1].dual=false;assert(nativeSwing105(1));assert(M.Command(1,proof()));local _,high=last(3,'btw_sd102_1_token');assert(high.btw_sd102_1_left==0);assert(high.btw_sd102_1_1rl+65536*high.btw_sd102_1_1rh==4000000000)
assert(positionReads==2 and statsReads==2)
-- Disconnect/PID reuse cannot keep old delivery leases alive.
Players[1]={accountName='replacement',class=6,level=1,IsLoggedIn=function()return true end,data={stats={healthCurrent=100}},cell='A'};tick=tick+4000;tasks.smith102();assert(next(M._test.queues)==nil and not tasks.smith102)
print('PASS Smith102 server: I..X, native proof/record override, dual+Strength, owner/group/summon immunity, separate authorities, replay/ACK, ownership migration, high UID limbs,1000 idle refreshes, shared cell snapshots, lease cleanup')

assert(M.TierLevel('TIER_1.500_example')==3 and M.TierLevel('RB_tier_1_12')==2 and M.TierLevel('W_tier_5_3')==10)
for _,id in ipairs({'tier_0','w_tier_6','tier_3.','tier_3_','rb_w_tier_2','w_tier_3.1111','xw_tier_1_4'})do assert(not M.TierLevel(id),id)end
local boss={refId='W_tier_3_2',location={posX=10,posY=10,posZ=0},stats={healthCurrent=100},equipment={[16]={refId='hammer',charge=100,count=1}}}
LoadedCells['0, 0']={authority=1,isExterior=true,data={objectData={},packets={actorList={}}}}
LoadedCells['1, 0']={authority=3,isExterior=true,data={objectData={['99-0']=boss},packets={actorList={'99-0'}}}}
Players[3].cell='0, 0';Players[3].cellsLoaded={'0, 0','1, 0'}
Players[2].cell='1, 0';Players[2].pos={60,10,0}
M.Refresh(2,true);M.Refresh(3,true)
local bossCmd={'btwsmith102','boss',M._test.epoch(),99,0,0}
for _,v in ipairs({M._test.weaponHash('hammer'),3,100,1,255,1,255,1,255,1,0,0,0,0,0,0,0,0,0,0})do bossCmd[#bossCmd+1]=v end
assert(not M.Command(2,bossCmd))
Players[3].cellsLoaded={'0, 0'};assert(not M.Command(3,bossCmd))
Players[3].cellsLoaded={'0, 0','1, 0'};assert(M.Command(3,bossCmd)and not M.Command(3,bossCmd))
local _,delivery=last(2,'btw_sd102_1_token')
assert(delivery.btw_sd102_1_caster==0 and delivery.btw_sd102_1_level==6 and delivery.btw_sd102_1_right==1000)
assert(delivery.btw_sd102_1_crl==99 and delivery.btw_sd102_1_1p==2)
print('PASS tier smith fire/split path: real actor identity, an adjacent exterior requires ownership and loaded-cell proof, expected damage rank and weapon data delivered once')
