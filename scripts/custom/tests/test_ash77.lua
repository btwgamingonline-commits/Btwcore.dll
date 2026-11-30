-- Execute the production module with a durable JSON/packet host fixture.
local root=assert(arg[1]);local now=1000;local oldtime=os.time;os.time=function()return now end
local function clone(t)if type(t)~='table'then return t end;local o={};for k,v in pairs(t)do o[k]=clone(v)end;return o end
local db,fail,globals,packets={},nil,{},{}
local function save(path,value)if fail==path then return false end;db[path]=clone(value);return true end
jsonInterface={quicksave=save};WorldInstance={coreVariables={currentMpNum=0},coreVariablesFile='coreVariables.json'}
local levels,current={},3;for n=1,26 do levels[n]=10 end
local function player(name)
 return {accountName=name,data={stats={healthCurrent=100}},cellsLoaded={'Balmora'},summons={},generatedRecordsReceived={},IsLoggedIn=function()return true end}
end
Players={[1]=player('Некромант'),[2]=player('Наблюдатель')}
for _,p in pairs(Players)do p.Message=function()end end
local handlers,validators,commands={}, {},{}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
customEventHooks={registerHandler=function(n,f)handlers[n]=f end,registerValidator=function(n,f)validators[n]=f end,
 makeEventStatus=function(a,b)return {validDefaultHandler=a,validCustomHandlers=b}end}
enumerations={ai={CANCEL=0,FOLLOW=4}}
local requests=0
local cell={description='Balmora',entryFile='Balmora.json',hasEntry=true,authority=2,data={objectData={},packets={}},
 GetAuthority=function(s)return s.authority end,AddLinkToRecord=function()end,
 RequestContainers=function(s,pid,uids)requests=requests+1 end,RequestActorList=function()requests=requests+1 end}
local function object(uid)return cell.data.objectData[uid]end
cell.LoadObjectStates=function(s,pid,d,uids)for _,uid in pairs(uids)do packets[#packets+1]={'state',uid,d[uid].state}end end
cell.LoadObjectsDeleted=function(s,pid,d,uids)for _,uid in pairs(uids)do assert(d[uid].refId);packets[#packets+1]={'delete',uid}end end
cell.LoadObjectsSpawned=function(s,pid,d,uids)
 for _,uid in pairs(uids)do assert(d[uid].inventory and next(d[uid].inventory)==nil);packets[#packets+1]={'spawn',uid};packetBuilder.AddObjectSpawn(uid,d[uid])end
end
cell.LoadContainers=function(s,pid,d,uids)
 for _,uid in pairs(uids)do packets[#packets+1]={'inventory',uid,clone(d[uid].inventory)}end
end
cell.LoadActorEquipment=function(s,pid,d,uids)
 for _,uid in pairs(uids)do assert(d[uid].btwReanimate73.phase=='active');packets[#packets+1]={'equipment',uid}end
end
cell.LoadActorDeath=function(s,pid,d,uids)for _,uid in pairs(uids)do assert(d[uid].stats.healthCurrent==0);packets[#packets+1]={'death',uid}end end
LoadedCells={Balmora=cell}
local buffs,crits,records,ids={}, {},0,0
local npc={data={generatedRecords={}},GenerateRecordId=function()ids=ids+1;return '$dynamic_npc_'..ids end,
 QuicksaveToDrive=function()return fail~='npc'end,
 LoadGeneratedRecords=function(s,pid,store,list)records=records+1;for _,id in pairs(list)do packetBuilder.AddNpcRecord(id,store[id])end end}
RecordStores={npc=npc}
packetBuilder={AddNpcRecord=function(id,r)assert(r.items[1].count==0 and r.script=='' and r.flags==1);return id end,
 AddObjectSpawn=function(uid,o)assert(o.summon==nil);return uid end}
local lastGlobal,lastMessage,flags
local timerCreated,timerRestart=0,0
local api={
 ClearClientGlobals=function()lastGlobal={}end,
 AddClientGlobalInteger=function(n,v)assert(v>=0 and v<=16777215);lastGlobal[n]=v end,
 SendClientScriptGlobal=function(pid)globals[pid]=lastGlobal end,
 GetCell=function()return 'Balmora'end,GetPosX=function()return 0 end,GetPosY=function()return 0 end,GetPosZ=function()return 0 end,
 SendMessage=function(pid,msg)lastMessage=msg end,SetCurrentMpNum=function(n)assert(n==WorldInstance.coreVariables.currentMpNum)end,
 SetRecordFlags=function(v)flags=v end,
 CreateTimerEx=function()timerCreated=timerCreated+1;return 0 end,StartTimer=function(v)assert(v==0)end,
 RestartTimer=function(v,ms)assert(v==0 and (ms==500 or ms==1000));timerRestart=timerRestart+1 end}
tes3mp=api
logicHandler={SetAIForActor=function(c,uid,action,target)
 local o=c.data.objectData[uid];if action==4 then assert(o.btwReanimate73.phase=='active' and target==1)end
 o.ai={action=action,targetPlayer=target and Players[target].accountName};save('cell/'..c.entryFile,c.data)
 packets[#packets+1]={'ai',uid,action}
end,LoadCell=function()LoadedCells.Balmora=cell end}

local encoded,files,serial={}, {},0
local realRename,realRemove=os.rename,os.remove
local ioMock={}
ioMock.open=function(path,mode)
 if mode=='wb' then
  return {write=function(self,data)files[path]=data end,close=function()end}
 elseif files[path] then return {read=function()return files[path]end,close=function()end} end
 return nil,'missing'
end
jsonInterface.ioLibrary=ioMock
package.preload.dkjson=function()return {encode=function(data)
 serial=serial+1;local token='JSON'..serial;encoded[token]=clone(data);return token
end}end
os.rename=function(src,dst)if fail=='rename' then return nil,'disk full' end;files[dst]=files[src];files[src]=nil;return true end
os.remove=function(path)files[path]=nil;return true end
config={dataPath='/test',recordStoreLoadOrder={{'npc'},{'container'}}}
enumerations.log={INFO=1};enumerations.container={SET=0,REMOVE=2};enumerations.containerSub={REPLY_TO_REQUEST=0,DRAG=1,TAKE_ALL=2}
cell.visitors={1,2};cell.data.packets={place={},container={},equipment={},death={},position={},delete={}}
cell.data.recordLinks={};cell.data.loadState={};cell.unusableContainerUniqueIndexes={}
WorldInstance.GetCurrentMpNum=function(self)return self.coreVariables.currentMpNum end
RecordStores.container={recordstoreFile='container.json',data={permanentRecords={},generatedRecords={},recordLinks={}},LoadRecords=function()end}
logicHandler.IsGeneratedRecord=function()return false end
cell.RequestContainers=function(self,pid,uids)requests=requests+1 end
cell.LoadObjectsPlaced=function()end
local base={RequestContainers=cell.RequestContainers}
package.preload['cell.base']=function()return base end
local receive,rawItems={},{}
tes3mp.LogMessage=function()end
tes3mp.GetOperatingSystemType=function()return 'Linux'end
tes3mp.ReadCellActorList=function()end;tes3mp.ReadReceivedActorList=function()end;tes3mp.GetActorListSize=function()return 0 end
tes3mp.GetObjectListSize=function()return #receive end
tes3mp.GetObjectListAction=function()return 0 end;tes3mp.GetObjectListContainerSubAction=function()return 0 end
tes3mp.GetObjectRefNum=function(i)return tonumber(receive[i+1]:match('^(%d+)'))end
tes3mp.GetObjectMpNum=function(i)return tonumber(receive[i+1]:match('%-(%d+)$'))end
tes3mp.GetObjectRefId=function(i)return cell.data.objectData[receive[i+1]].refId end
tes3mp.GetContainerChangesSize=function()return #rawItems end
tes3mp.GetContainerItemRefId=function(i,j)return rawItems[j+1].refId end
tes3mp.GetContainerItemCount=function(i,j)return rawItems[j+1].count end
tes3mp.GetContainerItemCharge=function(i,j)return rawItems[j+1].charge end
tes3mp.GetContainerItemEnchantmentCharge=function(i,j)return rawItems[j+1].enchantmentCharge end
tes3mp.GetContainerItemSoul=function(i,j)return rawItems[j+1].soul end
cell.LoadActorEquipment=function()end
package.preload['custom.BTWAshRemains']=function()return dofile(root..'/server/BTWAshRemains.lua')end
local Ash=require('custom.BTWAshRemains')
local M=dofile(root..'/server/btwReanimate73.lua').Install(function()return current end,function(pid,c,n)return levels[n]or 0 end,
 function(pid)buffs[#buffs+1]=pid end,function(pid)crits[#crits+1]=pid end)
local items={{refId='iron_shield',count=1,charge=43,enchantmentCharge=-1,soul=''},
 {refId='iron_arrow',count=7,charge=-1,enchantmentCharge=-1,soul=''}}
local function corpse(uid)
 cell.data.objectData[uid]={refId='guard_npc',state=true,location={posX=10,posY=0,posZ=0,rotX=0,rotY=0,rotZ=0},deathState=40,
 stats={healthCurrent=0},equipment={[16]={refId='iron_shield',count=1,charge=43,enchantmentCharge=-1}}}
 cell.data.packets.death[#cell.data.packets.death+1]=uid
end
local function ash(uid)
 corpse(uid);assert(Ash.processActorDeath(2,'Balmora',uid))
 receive={uid};rawItems=clone(items)
 assert(Ash.validateContainer({validDefaultHandler=true},2,'Balmora',{}).validDefaultHandler==false)
 local source=assert(object(uid));assert(source.btwAsh.phase=='converted')
 local au=source.btwAsh.ashIndex;assert(Ash.ReanimateSource77(cell,au).refId=='guard_npc')
 now=now+6;Ash.tick();assert(object(uid).btwAsh.phase=='deleted')
 return au
end
local function probe(uid)
 assert(M.Cast(1));local g=globals[1];assert(g.btw_r73_ac>=1)
 local r,m=uid:match('(%d+)%-(%d+)')
 return M.Report(1,{'btwreanimate73',tostring(g.btw_r73_epoch),tostring(g.btw_r73_probe),'probe',r,m,'7'}),g.btw_r73_epoch,g.btw_r73_probe
end
local function born(uid,e,t)
 local r,m=uid:match('(%d+)%-(%d+)')
 return M.Report(2,{'btwreanimate73',tostring(e),tostring(t),'born',r,m})
end
local au=ash('35-0');assert(au=='0-1')
-- Remaining loot is authoritative. An item removed from the ash is not recreated.
object(au).inventory={{refId='iron_arrow',count=2,charge=-1,enchantmentCharge=-1,soul=''}}
local ok,e,t=probe(au);assert(ok)
assert(object('0-2').btwReanimate73.phase=='raising' and #object('0-2').inventory==0)
assert(object(au).inventory[1].count==2 and object(au).state==false)
receive={au};assert(Ash.validateContainer({validDefaultHandler=true},2,'Balmora',{}).validDefaultHandler==false)
fail='cell/Balmora.json';assert(not born('0-2',e,t));assert(object(au).inventory[1].count==2 and #object('0-2').inventory==0);fail=nil
assert(born('0-2',e,t));assert(object('0-2').inventory[1].count==2 and next(object('0-2').equipment)==nil)
assert(#object(au).inventory==0 and #buffs==1 and #crits==1)
assert(not born('0-2',e,t));assert(not Ash.ReanimateSource77(cell,au))
now=now+110;M.Poll();assert(object('0-2').btwReanimate73.phase=='expired')
-- A second necromancer cannot claim the ash while the first is raising it.
local au2=ash('36-0');assert(au2=='0-3')
local ok,e2,t2=probe(au2);assert(ok and object('0-4').btwReanimate73.phase=='raising')
assert(not Ash.ReanimateSource77(cell,au2))
now=now+13;M.Poll();assert(object('0-4')==nil and object(au2).state and not object(au2).btwReanimateSource73)
assert(Ash.ReanimateSource77(cell,au2) and #object(au2).inventory==2)
-- Legacy ash without new metadata uses its durable source tombstone safely.
object(au2).btwAsh.sourceRefId=nil;object(au2).equipment=nil
local legacy=Ash.ReanimateSource77(cell,au2);assert(legacy.refId=='guard_npc' and next(legacy.equipment)==nil)
assert(probe(au2));now=now+13;M.Poll()
-- Conversion cannot race a body already claimed by reanimation.
corpse('40-0');object('40-0').btwReanimateSource73={token=999};assert(not Ash.processActorDeath(2,'Balmora','40-0'))
-- Failed ash commit leaves the original corpse and its exact inventory intact.
corpse('41-0');fail='rename';assert(not Ash.processActorDeath(2,'Balmora','41-0'));assert(not object('41-0').btwAsh);fail=nil
os.rename,os.remove,os.time=realRename,realRemove,oldtime
print('PASS actual Ash + Reanimate: checked conversion/deletion, provenance, current counts, no duplicated/looted gear, one owner, birth rollback, expiry, old ash, race exclusion, failed persistence')
