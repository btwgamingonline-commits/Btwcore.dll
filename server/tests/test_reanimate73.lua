package.preload["custom.BTWAshRemains"]=function() return {ReanimateSource77=function()return nil end} end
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
local handlers,validators,commands={}, {},{}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
customEventHooks={registerHandler=function(n,f)handlers[n]=f end,registerValidator=function(n,f)validators[n]=f end,
 makeEventStatus=function(a,b)return {validDefaultHandler=a,validCustomHandlers=b}end}
enumerations={ai={CANCEL=0,FOLLOW=4},spellbook={SET=0,ADD=1,REMOVE=2}}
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
 LoadGeneratedRecords=function(s,pid,store,list)records=records+1;for _,id in pairs(list)do packetBuilder.AddRecordByType(id,store[id],'npc')end end}
RecordStores={npc=npc}
-- Use the real packet builder for the dynamically generated NPC record.
packetBuilder=dofile(root..'/source/vendor/reanimate73/scripts__packetBuilder.lua')
packetBuilder.AddObjectSpawn=function(uid,o)assert(o.summon==nil);return uid end
local lastGlobal,lastMessage,flags
local recordItem,recordItemCount
local timerCreated,timerRestart=0,0
local api={
 ClearClientGlobals=function()lastGlobal={}end,
 AddClientGlobalInteger=function(n,v)assert(v>=0 and v<=8388607);lastGlobal[n]=v end,
 SendClientScriptGlobal=function(pid)globals[pid]=lastGlobal end,
 GetCell=function()return 'Balmora'end,GetPosX=function()return 0 end,GetPosY=function()return 0 end,GetPosZ=function()return 0 end,
 SendMessage=function(pid,msg)lastMessage=msg end,SetCurrentMpNum=function(n)assert(n==WorldInstance.coreVariables.currentMpNum)end,
 SetRecordFlags=function(v)flags=v end,
 SetRecordId=function(v)assert(type(v)=='string');recordItem,recordItemCount=nil,nil end,
 SetRecordBaseId=function(v)assert(v=='guard_npc')end,
 SetRecordAIFight=function(v)assert(v==0)end,SetRecordAIFlee=function(v)assert(v==0)end,
 SetRecordAIAlarm=function(v)assert(v==0)end,SetRecordAIServices=function(v)assert(v==0)end,
 SetRecordScript=function(v)assert(v=='')end,SetRecordFaction=function(v)assert(v=='')end,
 SetRecordInventoryItemId=function(v)assert(v=='gold_001','invalid ID sent to native NPC inventory builder');recordItem=v end,
 SetRecordInventoryItemCount=function(v)assert(v==0);recordItemCount=v end,
 AddRecordInventoryItem=function()assert(recordItem=='gold_001' and recordItemCount==0)end,
 AddRecord=function()assert(flags==1 and recordItem=='gold_001' and recordItemCount==0)end,
 CreateTimerEx=function()timerCreated=timerCreated+1;return 0 end,StartTimer=function(v)assert(v==0)end,
 RestartTimer=function(v,ms)assert(v==0 and ms==500);timerRestart=timerRestart+1 end}
tes3mp=api
logicHandler={SetAIForActor=function(c,uid,action,target)
 local o=c.data.objectData[uid];if action==4 then assert(o.btwReanimate73.phase=='active' and target==1)end
 o.ai={action=action,targetPlayer=target and Players[target].accountName};save('cell/'..c.entryFile,c.data)
 packets[#packets+1]={'ai',uid,action}
end,LoadCell=function()LoadedCells.Balmora=cell end}
local M=dofile(root..'/server/btwReanimate73.lua').Install(function()return current end,function(pid,c,n)return levels[n]or 0 end,
 function(pid)buffs[#buffs+1]=pid end,function(pid)crits[#crits+1]=pid end)
assert(timerCreated==1)
for l=1,10 do assert(M.Duration(l)==20+10*(l-1))end
local function corpse(uid,inv)
 cell.data.objectData[uid]={refId='guard_npc',state=true,location={posX=10,posY=0,posZ=0,rotX=0,rotY=0,rotZ=0},deathState=40,
 stats={healthCurrent=0},inventory=inv,equipment={[16]={refId='iron_shield',count=1,charge=43,enchantmentCharge=-1}}}
 save('cell/Balmora.json',cell.data)
end
local items={{refId='iron_shield',count=1,charge=43,enchantmentCharge=-1,soul=''},
 {refId='iron_arrow',count=7,charge=-1,enchantmentCharge=-1,soul=''}}
local function castProbe(uid)
 local ok=M.Cast(1);assert(ok);local g=globals[1];local e,t=g.btw_r73_epoch,g.btw_r73_probe
 local r,m=uid:match('(%d+)%-(%d+)');return M.Report(1,{'btwreanimate73',tostring(e),tostring(t),'probe',r,m,'7'}),e,t
end
local function born(uid,e,t,pid)
 local r,m=uid:match('(%d+)%-(%d+)');return M.Report(pid or 2,{'btwreanimate73',tostring(e),tostring(t),'born',r,m})
end
-- Auth/class/learning are server-owned, not supplied in the DLL command.
current=4;assert(not M.Cast(1));current=3;levels[26]=0;assert(not M.Cast(1));levels[26]=10
corpse('35-0',clone(items));local ok,e,t=castProbe('35-0');assert(ok and records==2 and flags==1,M.GetDiagnostics().lastError)
local uid='0-1';local a=object(uid);assert(a and a.btwReanimate73.phase=='raising' and a.inventory and #a.inventory==0)
local prototype=npc.data.generatedRecords[a.refId]
assert(prototype.items[1].id=='gold_001')
assert(object('35-0').inventory[2].count==7 and not Players[1].summons[uid])
assert(not object('35-0').state and object('35-0').btwReanimateSource73.uid==uid)
assert(not born(uid,e,t,1),'only current cell authority can acknowledge birth')
assert(not born(uid,e,t+1),'stale/wrong nonce')
local denied=validators.OnContainer({validDefaultHandler=true},2,'Balmora',{['35-0']={}});assert(denied.validDefaultHandler==false)
assert(born(uid,e,t));a=object(uid)
assert(a.btwReanimate73.phase=='active' and a.btwReanimate73.expires==now+110)
assert(a.inventory[2].count==7 and #object('35-0').inventory==0 and a.equipment[16].charge==43)
assert(Players[1].summons[uid]==a.refId and #buffs==1 and #crits==1)
assert(not born(uid,e,t),'duplicate ACK cannot transfer loot twice')
assert(not castProbe('35-0'),'original corpse cannot be raised twice')
assert(packetBuilder.AddObjectSpawn(uid,a)==uid and a.summon,'native timer omitted without deleting ownership metadata')
now=now+109;M.Poll();assert(object(uid).btwReanimate73.phase=='active')
now=now+1;M.Poll();assert(object(uid).btwReanimate73.phase=='expired' and object(uid).summon==nil)
assert(Players[1].summons[uid]==nil and object(uid).stats.healthCurrent==0 and object(uid).inventory[2].count==7)
assert(validators.OnContainer({validDefaultHandler=true},2,'Balmora',{[uid]={}})==nil,'expired corpse can be looted')
-- Cached prototype, unavailable inventory deferred until server request completes.
prototype.items[1]={refId='gold_001',count=0}
corpse('36-0',nil);local ok,e2,t2=castProbe('36-0');assert(ok and requests>=2 and ids==1)
assert(object('36-0').state);object('36-0').inventory=clone(items);M.Poll();assert(ids==1)
local uid2='0-2';assert(object(uid2).btwReanimate73.phase=='raising')
assert(prototype.items[1].id=='gold_001' and prototype.items[1].refId==nil)
-- Failed durable inventory transfer leaves source gear intact and no ownership.
fail='cell/Balmora.json';assert(not born(uid2,e2,t2));assert(#object('36-0').inventory==2 and #object(uid2).inventory==0 and not Players[1].summons[uid2])
fail=nil;assert(born(uid2,e2,t2));assert(#object('36-0').inventory==0)
-- Cell change updates the lease; disconnect ends it in the destination cell.
local destination=clone(cell);destination.description='Seyda Neen';destination.entryFile='Seyda.json'
-- copy() copies functions, so methods use their receiver, never a closed-over cell.
destination.data={objectData={[uid2]=clone(object(uid2))},packets={}}
object(uid2).cellChangeTo='Seyda Neen';LoadedCells['Seyda Neen']=destination
M.Poll();handlers.OnPlayerDisconnect({},1);assert(destination.data.objectData[uid2].btwReanimate73.phase=='expired')
assert(#destination.data.objectData[uid2].inventory==2)
handlers.OnPlayerAuthentified({},1) -- explicit new login after disconnect117
-- Animation failure/timeouts restore the original unchanged corpse.
corpse('37-0',clone(items));local ok=castProbe('37-0');assert(ok);local uid3='0-3'
now=now+13;M.Poll();assert(object('37-0').state and object('37-0').btwReanimateSource73==nil)
assert(object('37-0').inventory[2].count==7 and object(uid3)==nil)
-- No corpse, out of range, living actor, forged syntax, failed reservation.
assert(M.Cast(1));local g=globals[1]
for _=1,3 do assert(M.Report(1,{'btwreanimate73',tostring(g.btw_r73_epoch),tostring(g.btw_r73_probe),'probe','0','0','0'})) end
corpse('38-0',clone(items));object('38-0').stats.healthCurrent=10;object('38-0').deathState=nil;assert(not castProbe('38-0'))
now=now+13;M.Poll();assert(object('38-0').state)
corpse('39-0',clone(items));object('39-0').location.posX=661;assert(not castProbe('39-0'))
corpse('40-0',clone(items));fail='world/coreVariables.json';assert(not castProbe('40-0'));fail=nil
assert(object('40-0').state and #object('40-0').inventory==2)
now=now+13;M.Poll()
-- JSON recovery of stale raising transaction, with one retained copy of gear.
corpse('41-0',clone(items));local ok=castProbe('41-0');assert(ok);local uid4='0-4'
local disk=clone(db['cell/Balmora.json']);cell.data=disk
-- New server module instance has no in-memory pending state.
local N=dofile(root..'/server/btwReanimate73.lua').Install(function()return current end,function()return 10 end,function()end,function()end)
N.Recover(cell);assert(object('41-0').state and #object('41-0').inventory==2 and object(uid4)==nil)
BTWReanimate73Timer();assert(timerCreated==2 and timerRestart==1)
M=N
corpse('42-0',clone(items));object('42-0').equipment=nil
assert(castProbe('42-0'));M.Poll();assert(object('42-0').state and not object('0-5'))
object('42-0').equipment={[16]={refId='iron_shield',count=1,charge=43,enchantmentCharge=-1}};M.Poll()
assert(object('0-5') and object('0-5').btwReanimate73.phase=='raising')
-- If physics moves the raising actor across a cell edge, abort and restore
-- the original cell's corpse. No cross-cell inventory debit is attempted.
destination.data.objectData['0-5']=clone(object('0-5'));cell.data.objectData['0-5']={cellChangeTo='Seyda Neen'}
M.Poll();assert(object('42-0').state and #object('42-0').inventory==2)
assert(destination.data.objectData['0-5']==nil)
-- Vanilla ActorList replies do not include slots. Missing equipment does
-- not prevent raising a verified corpse with a full inventory snapshot.
corpse('49-0',clone(items));object('49-0').equipment=nil
object('49-0').stats.healthCurrent=20
object('49-0').deathState=nil
local delayed,lateEpoch,lateToken=castProbe('49-0');assert(not delayed)
M.Poll();assert(not object('0-6'))
object('49-0').stats.healthCurrent=0
M.Poll();assert(not object('0-6'))
now=now+2;M.Poll()
assert(object('0-6') and object('0-6').btwReanimate73.phase=='raising')
assert(born('0-6',lateEpoch,lateToken))
assert(#object('0-6').inventory==2 and #object('49-0').inventory==0 and not next(object('0-6').equipment))
print('PASS delayed death packet and inventory-only NPC resume without waiting for ActorList equipment')
local oldpoll=M.Poll;M.Poll=function()error('transient host failure')end
BTWReanimate73Timer();assert(timerRestart==2);M.Poll=oldpoll

-- Expired/offline recovery must precede CoreScripts spawn gating.
corpse('43-0',clone(items));object('43-0').btwReanimate73={phase='active',owner='offline',source='35-0',token=900,duration=20,expires=now-1}
object('43-0').summon={summoner={playerName='offline'},duration=315360000,startTime=now-100}
local class={LoadInitialCellData=function(c,pid)
 assert(object('43-0').summon==nil and object('43-0').btwReanimate73.phase=='expired' and object('43-0').stats.healthCurrent==0)
 return 'spawned-dead'
end}
M.WrapCellClass(class);local wrapped=class.LoadInitialCellData;M.WrapCellClass(class);assert(wrapped==class.LoadInitialCellData)
assert(class.LoadInitialCellData(cell,1)=='spawned-dead')
os.time=oldtime
print('PASS reanimate73: I-X durations, class/learning, authority/nonces, deferred inventory, one-copy loot/equipment, buffs, prototype cache, save failures, expiry, cell change, disconnect, rollback and JSON recovery')
-- Execute actual progression and spell generation, not just the catalogue.
do
 package.loaded['custom.btwSkillCatalog']=dofile(root..'/server/btwSkillCatalog.lua')
 local E=dofile(root..'/server/btwSkillEffects.lua');package.loaded['custom.btwSkillEffects']=E
 package.loaded['custom.btwSecondaryAttackWhitelist']={}
 -- Full Skills now prepares dynamic records before the first learn request.
 -- Model that existing production API before executing any request (rather
 -- than supplying a late catch-all record stub after purchases have run).
 local records,id,cur,recordPackets,bookAdds={},nil,{},0,{}
 local recordApi={
  ClearRecords=function()id=nil;cur={}end,
  SetRecordType=function(v)assert(v==22)end,
  SetRecordId=function(v)assert(type(v)=='string');id=v;cur={}end,
  SetRecordName=function(v)assert(type(v)=='string');cur.name=v end,
  SetRecordSubtype=function(v)cur.subtype=v end,SetRecordCost=function(v)cur.cost=v end,
  SetRecordFlags=function(v)cur.flags=v end,
  SetRecordEffectId=function(v)cur.effect=v end,
  SetRecordEffectAttribute=function(v)cur.attribute=v end,SetRecordEffectSkill=function(v)cur.skill=v end,
  SetRecordEffectRangeType=function(v)cur.range=v end,SetRecordEffectArea=function(v)cur.area=v end,
  SetRecordEffectDuration=function(v)cur.duration=v end,
  SetRecordEffectMagnitudeMin=function(v)cur.magnitude=v end,SetRecordEffectMagnitudeMax=function(v)cur.maximum=v end,
  AddRecordEffect=function()assert(cur.effect~=nil)end,
  AddRecord=function()assert(id);records[id]=clone(cur)end,
  SendRecordDynamic=function(pid,others,skip)assert(Players[pid] and others==false and skip==false);recordPackets=recordPackets+1 end,
 }
 for name,fn in pairs(recordApi)do api[name]=fn end
 local bookAction
 api.ClearSpellbookChanges=function(pid)assert(pid==1);bookAction=nil end
 api.SetSpellbookChangesAction=function(pid,action)assert(pid==1 and action~=0);bookAction=action end
 api.AddSpell=function(pid,spellId)
  assert(pid==1 and bookAction and type(spellId)=='string')
  if bookAction==enumerations.spellbook.ADD then bookAdds[spellId]=records[spellId] or true end
 end
 api.SendSpellbookChanges=function(pid)assert(pid==1 and bookAction)end
 local S=dofile(root..'/server/btwSkills.lua')
 local p=Players[1];p.data.spellbook={'O_s_blood_SPEED','btw_skill_3_23_V'};p.data.inventory={}
 p.data.btwSkills={version=2,points=10,purchases=0,revision=1}
 p.QuicksaveToDrive=function()return true end
 p.LoadSpellbook=function(self)
  for _,spellId in ipairs(self.data.spellbook)do
   if type(spellId)=='string' then bookAdds[spellId]=records[spellId] or true end
  end
 end
 local status;S.Sync=function(pid,nonce,value)status=value;return true end
 assert(S.GetSkillCount(3)==31 and S.GetSkillMaxLevel(3,26)==10)
 for level=1,10 do
  assert(S.Request(1,'learn',level,3,26) and status==13 and S.GetSkillLevel(1,3,26)==level)
  assert(S.GetSkillLevel(1,3,23)==5 and p.data.btwSkills.points==10-level)
  local own,cast=0,0
  for _,id in pairs(p.data.spellbook)do
   if id:match('^btw_skill_3_26_')then own=own+1 end
   if id:match('^btw_cast_3_26_')then cast=cast+1 end
  end
  assert(own==1 and cast==1,'only highest learned/cast level is retained')
 end
 assert(not S.Request(1,'learn',11,3,26) and status==10 and S.GetSkillLevel(1,3,26)==10)
 assert(not E.Activate(1,3,26,S),'raising an NPC is a spellbook-only action')
 assert(S.GetSkillCastId(3,26,10)=='btw_cast_3_26_X')
 assert(type(bookAdds.btw_cast_3_26_I)=='table','the rank definition precedes the book grant')
 local beforeRefresh=recordPackets
 E.SendRecords(1);assert(recordPackets>beforeRefresh)
 for _,roman in ipairs({'I','II','III','IV','V','VI','VII','VIII','IX','X'})do
  assert(records['btw_skill_3_26_'..roman])
  local c=assert(records['btw_cast_3_26_'..roman]);assert(c.effect==41 and c.magnitude==1 and c.duration==1)
 end
 -- RC75 exercises real purchases/normalization for all four new summon paths.
 local previousTime=os.time;local step=0;os.time=function()step=step+1;return 20000+step end
 p.data.btwSkills.points=40
 local nonce=100
 for _,n in ipairs({1,2,3,27})do
  for level=1,10 do
   nonce=nonce+1;assert(S.Request(1,'learn',nonce,3,n)and status==13 and S.GetSkillLevel(1,3,n)==level)
   local alias=S.GetSkillCastId(3,n,level);local copies=0
   for _,id in pairs(p.data.spellbook)do if id==alias then copies=copies+1 end end
   assert(copies==1,'exactly one actual summon spell retained across upgrades')
  end
 end
 assert(p.data.btwSkills.points==0)
 p.data.spellbook[#p.data.spellbook+1]='O_S_SUMMON_SANCTUARY_10'
 p.data.spellbook[#p.data.spellbook+1]='btw_cast_3_1_I'
 nonce=nonce+1;assert(S.Request(1,'sync',nonce))
 assert(S.GetSkillLevel(1,3,28)==10 and S.GetSkillLevel(1,3,1)==10)
 for _,id in pairs(p.data.spellbook)do assert(id~='btw_cast_3_1_I')end
 p.data.btwSkills.points=10
 for l=1,10 do nonce=nonce+1;assert(S.Request(1,'common',nonce,5) and S.GetEvasionLevel77(1)==l) end
 assert(p.data.btwSkills.points==0)
 nonce=nonce+1;assert(not S.Request(1,'common',nonce,5))
 local count=0;for _,id in pairs(p.data.spellbook)do if id:match('^btw_evasion77_')then count=count+1;assert(id=='btw_evasion77_X')end end
 assert(count==1)
 for _,roman in ipairs({'I','II','III','IV','V','VI','VII','VIII','IX','X'})do assert(records['btw_evasion77_'..roman])end
 os.time=previousTime
 print('PASS actual btwSkills/btwSkillEffects: summons I-X, point debit, legacy aliases, cast IDs and spellbook-only reanimation')
end
