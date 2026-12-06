-- Single server-owned event boss. Manual controls use the moderator dispatcher.
local C=require('custom.btwWorldBossConfig97')
local Clock=require('custom.btwEventClock98')
-- Older installed configurations are deliberately retained by the installer.
-- Normalize every field used below; missing RC98 fields must not stop the
-- shared clock with nil arithmetic/comparisons on a live server.
if type(C)~='table'then C={}end
local configWarnings={}
local function setting(name,default,minimum,maximum)
 local v=C[name]
 if type(v)~='number'or v~=v or v<minimum or v>maximum or v~=math.floor(v)then
  if v~=nil then configWarnings[#configWarnings+1]=name end
  C[name]=default
 end
end
for name,default in pairs({firstPvPSeconds=7200,bossAfterPvPSeconds=1800,bossLifetimeSeconds=3600,
 afterBossBeforePvESeconds=18000,respawnAfterPvESeconds=3600})do setting(name,default,1,31536000)end
setting('rewardRadius',2000,1,8000000);setting('rewardMultiplier',10,1,100)
setting('publishHeartbeatSeconds',10,1,20)
if type(C.spawnPoints)~='table'then C.spawnPoints={}end
if type(C.variants)~='table'or #C.variants==0 then C.variants={'tier_3_1','tier_3_2','tier_3_3','tier_3_4','tier_3_5'}end
local M={Config=C};local reward,broadcast,announce
local state={version=1,serial=0,phase='idle'}
local published={};local timers={};local seq=0;local revision=0;local poll=nil;local installed=false;local blocked=false
local pendingVictory,commitVictory,missingSince,cleanupSent
local pendingEvents={}
local invalidLedger=false
local PATH='custom/world_boss97.json'
local function finite(n)n=tonumber(n);return n and n==n and math.abs(n)<=8000000 and n end
local function refKey(id)
 if type(id)~='string'or #id>191 or id:find('%c')then return nil end
 local key=id:match('^%s*(.-)%s*$')
 if key~=''then return key:lower()end
end
local function sameRef(a,b)
 return a==b or type(a)=='string'and type(b)=='string'and a:lower()==b:lower()
end
local function configuredVariant(requested)
 local candidates,seen={},{}
 local wanted=refKey(requested)
 for _,id in ipairs(C.variants)do
  local key=refKey(id)
  if key and not seen[key]then seen[key]=true;candidates[#candidates+1]=key end
 end
 if requested~=nil then
  if wanted and seen[wanted]then return wanted end
  return nil,'unknown-boss-variant'
 end
 if #candidates==0 then return nil,'invalid-boss-refId'end
 return candidates[math.random(#candidates)]
end
local function spawnPoints()
 local points={};local enabled=0
 for _,p in ipairs(C.spawnPoints)do
  if type(p)=='table'and p.enabled==true then
   enabled=enabled+1
   if type(p.cell)=='string'and p.cell~=''and finite(p.posX)and finite(p.posY)and finite(p.posZ)then points[#points+1]=p end
  end
 end
 return points,enabled
end
local function player(pid)local p=Players and Players[pid];return p and p.IsLoggedIn and p:IsLoggedIn()and p end
function M.RecipientKey(p)
 if not p then return end
 if type(p.accountFile)=='string' and p.accountFile~='' then return 'account:'..p.accountFile end
 if type(p.accountName)=='string' and p.accountName~='' then return p.accountName end
end
local function save()
 local f=jsonInterface.quicksave or jsonInterface.save;local ok,v=pcall(f,PATH,state)
 if not ok or v==false then blocked=true;return false end;return true
end
local function cancel(name)
 timers[name]=nil;Clock.Cancel('worldboss97:'..name)
end
local function schedule(name,seconds)
 cancel(name);seq=seq%8388607+1;local token=seq
 timers[name]={token=token};Clock.After('worldboss97:'..name,seconds,function()M.Timer(token)end)
end
local function cellObject(l,load)
 if not l then return end
 if load and not LoadedCells[l.cell]and logicHandler.LoadCell then logicHandler.LoadCell(l.cell)end
 local c=LoadedCells[l.cell];local o=c and c.data and c.data.objectData and c.data.objectData[l.uid]
 for _=1,8 do
  if not(o and o.cellChangeTo)then break end
  l.cell=o.cellChangeTo
  if load and not LoadedCells[l.cell]and logicHandler.LoadCell then logicHandler.LoadCell(l.cell)end
  c=LoadedCells[l.cell];o=c and c.data and c.data.objectData and c.data.objectData[l.uid]
 end
 if o and sameRef(o.refId,l.refId) and not o.cellChangeTo then return c,o end
 for name,cell in pairs(LoadedCells or{})do
  local obj=cell.data and cell.data.objectData and cell.data.objectData[l.uid]
  if obj and sameRef(obj.refId,l.refId) and not obj.cellChangeTo then l.cell=name;return cell,obj end
 end
end
local function pos(o,l)
 local p=o and o.location
 if p then
  local x,y,z=finite(p.posX),finite(p.posY),finite(p.posZ)
  if x and y and z then return x,y,z end
 end
 return finite(l.posX),finite(l.posY),finite(l.posZ)
end
local function exterior(cell)return type(cell)=='string' and cell:match('^%-?%d+,%s*%-?%d+$')~=nil end
local function deathState(value)
 -- CoreScripts writes this field only for an ActorDeath. Zero is a valid
 -- death animation state in TES3MP, including an instant death.
 return type(value)=='number' and value>=0 and value<=4294967295 and value%1==0
end
local function zeroHealth(current,base,modified)
 local hp=finite(current);base=finite(base);modified=finite(modified)
 return hp~=nil and hp<=0 and ((base and base>0) or (modified and modified>0)) or false
end
local function deadInCellData(object)
 if not object then return false end
 local stats=object.stats
 return deathState(object.deathState) or (stats and zeroHealth(stats.healthCurrent,stats.healthBase,stats.healthModified))
end
-- The engine updates this cache only from the cell authority. Read the tracked
-- actor once, without writing positions for every actor in the cell.
local function sampleActor(l)
 if not tes3mp.ReadCellActorList or not tes3mp.ReadReceivedActorList then return end
 local ref,mp=l.uid:match('^(%d+)%-(%d+)$')
 ref,mp=tonumber(ref),tonumber(mp)
 if not ref or not mp then return end
 local function sample()
  tes3mp.ReadCellActorList(l.cell)
  local count=tonumber(tes3mp.GetActorListSize()) or 0
  local index=poll and poll.cell==l.cell and poll.index or -1
  if index<0 or index>=count or tes3mp.GetActorRefNum(index)~=ref or tes3mp.GetActorMpNum(index)~=mp then
   index=-1
   for i=0,count-1 do
    if tes3mp.GetActorRefNum(i)==ref and tes3mp.GetActorMpNum(i)==mp then index=i;break end
   end
  end
  if index<0 then return end
  local refId=tes3mp.GetActorRefId and tes3mp.GetActorRefId(index)
  if refId and not sameRef(refId,l.refId) then return end
  poll={cell=l.cell,index=index}
  local x,y,z
  if tes3mp.DoesActorHavePosition(index)==true then
   x,y,z=finite(tes3mp.GetActorPosX(index)),finite(tes3mp.GetActorPosY(index)),finite(tes3mp.GetActorPosZ(index))
  end
  local dead=false
  if refId and tes3mp.DoesActorHaveStatsDynamic(index)==true then
   local modified=tes3mp.GetActorHealthModified and tes3mp.GetActorHealthModified(index)
   dead=zeroHealth(tes3mp.GetActorHealthCurrent(index),tes3mp.GetActorHealthBase(index),modified)
  end
  return x,y,z,dead
 end
 local ok,x,y,z,dead=pcall(sample)
 local restored=pcall(tes3mp.ReadReceivedActorList)
 if ok and restored then return x,y,z,dead end
end
local function hash(s)local h=0;for i=1,#s do local b=s:byte(i);if b>=65 and b<=90 then b=b+32 end;h=(h*31+b)%8388607 end;return h+1 end
local function snapshot()
 local l=state.phase=='waiting' and not pendingVictory and state.live;if not l then return end
 local x,y,z=pos(nil,l);if not x or not y or not z then return end
 local r,m=l.uid:match('^(%d+)%-(%d+)$');r,m=tonumber(r),tonumber(m);if not r or not m or r>4294967295 or m>4294967295 then return end
 local inside=not exterior(l.cell)
 local gx,gy=x,y;local anchor=not inside
 if inside and finite(l.mapX)and finite(l.mapY)then gx,gy=l.mapX,l.mapY;anchor=true end
 return {token=l.token,r=r,m=m,x=x,y=y,z=z,gx=gx,gy=gy,inside=inside and 1 or 0,anchor=anchor and 1 or 0,cell=hash(l.cell)}
end
local function publish(pid,force)
 local s=snapshot();local values={n=s and 1 or 0}
 if s then values.t=s.token;values.rl=s.r%65536;values.rh=math.floor(s.r/65536);values.ml=s.m%65536;values.mh=math.floor(s.m/65536)
  for _,k in ipairs({'x','y','z','gx','gy'})do values[k]=math.floor(s[k]+.5)end
  values.i=s.inside;values.a=s.anchor;values.c=s.cell
 end
 local names={};for k in pairs(values)do names[#names+1]=k end;table.sort(names);local signature='';for _,k in ipairs(names)do signature=signature..k..':'..values[k]..';'end
 local now=os.time()
 local recipients={}
 local function add(other)
  local p=player(other);if not p then return end
  local old=published[other]
  if not force and old and old.owner==p and old.sig==signature and (now-old.at<C.publishHeartbeatSeconds or not s) then return end
  recipients[#recipients+1]=other
 end
 if pid~=nil then add(pid) else for other in pairs(Players or {}) do add(other) end end
 if #recipients==0 then return end
 tes3mp.ClearClientGlobals();for _,k in ipairs(names)do tes3mp.AddClientGlobalInteger('btw_wb97_'..k,values[k],1)end
 revision=revision%8388607+1;tes3mp.AddClientGlobalInteger('btw_wb97_rev',revision,1)
 for _,other in ipairs(recipients) do
  tes3mp.SendClientScriptGlobal(other,false,false)
  published[other]={owner=Players[other],sig=signature,at=now}
 end
end
function M.Publish(pid,force)if pid~=nil then publish(pid,force) end end
local function publishAll()publish()end
function M.Remove(reason)
 if pendingVictory then return false end
 local l=state.live;state.live=nil
 if reason~='retry'then state.reason=reason end
 cancel('poll');poll=nil;missingSince=nil
 if l then state.pendingDelete=l;if not save()then state.live=l;state.pendingDelete=nil;return false end end
 publishAll();l=state.pendingDelete;if not l then return true end
 local loaded,c,o=pcall(cellObject,l,true)
 if not loaded then schedule('cleanup',5);return false end
 c=c or LoadedCells[l.cell]
 if not c then schedule('cleanup',5);return false end
 -- The confirmed actor can still be in clients' scenes after its Lua row
 -- disappears. The persisted lease carries its unique server mpNum.
 if o or (l.token~=nil and state.resolved==l.token and not c.data.objectData[l.uid])then
  if cleanupSent~=l and next(Players or {})then
   local ok,v=pcall(logicHandler.DeleteObjectForEveryone,l.cell,l.uid)
   if not ok or v==false then schedule('cleanup',5);return false end
   cleanupSent=l
  end
  if c.data.objectData[l.uid]and c.DeleteObjectData then c:DeleteObjectData(l.uid)end
 end
 if c.QuicksaveToDrive then
  local ok,result=pcall(c.QuicksaveToDrive,c)
  if not ok or result==false then schedule('cleanup',5);return false end
 end
 state.pendingDelete=nil
 if not save()then state.pendingDelete=l;schedule('cleanup',5);return false end
 cleanupSent=nil;blocked=false;return true
end
local function pollLater()if state.live and not timers.poll then schedule('poll',1)end end
local function flushRewards()
 local awards=state.awards;if not awards then return end
 local changed,retry=false,false
 for pid in pairs(Players or {}) do
  local p=player(pid)
  if p then
   local key=M.RecipientKey(p)
   local keys={key}
   if type(p.accountName)=='string' and p.accountName~=key then table.insert(keys,1,p.accountName)end
   for _,owner in ipairs(keys)do
    local rows=awards[owner]
    while rows and rows[1] do
     local item=rows[1]
     local ok,items=pcall(reward,pid,item.multiplier,false,item.serial)
     if not ok or type(items)~='table' then retry=true;break end
     table.remove(rows,1);changed=true
     if #items>0 then
      pcall(tes3mp.MessageBox,pid,-1,(color.Gold or '')..'Вы получаете награду:\n'..table.concat(items,'\n'))
     end
    end
    if rows then
     if #rows==0 then awards[owner]=nil else break end
    end
   end
  end
 end
 if not next(awards) then state.awards=nil end
 if changed and not save() then retry=true end
 if retry and not timers.rewards then schedule('rewards',5) end
end
local function appendAwards(awards,recipients,serial,multiplier)
 local queued={}
 for name,rows in pairs(awards or {}) do queued[name]=rows end
 for name in pairs(recipients) do
  local rows={}
  for i,item in ipairs(queued[name] or {}) do rows[i]=item end
  rows[#rows+1]={serial=serial,multiplier=multiplier};queued[name]=rows
 end
 return queued
end
local function abovePlayerReceipts(serial,recipients)
 for pid in pairs(Players or {})do
  local p=player(pid);local key=M.RecipientKey(p)
  local data=key and recipients[key] and p.data
  local receipt=data and math.max(tonumber(data.btwWorldBossAwardSerial97)or 0,
      tonumber(data.customVariables and data.customVariables.btwEventRewardSerial)or 0)
  if receipt and receipt>=serial and receipt<9007199254740990 and receipt%1==0 then serial=receipt+1 end
 end
 return serial
end
local function storeEventRewards()
 if invalidLedger or #pendingEvents==0 then return end
 if not pendingVictory then
  local oldAwards,oldSerial=state.awards,state.serial
  for _,recipients in ipairs(pendingEvents)do
   state.serial=abovePlayerReceipts(state.serial+1,recipients)
   state.awards=appendAwards(state.awards,recipients,state.serial,1)
  end
  if save()then
   pendingEvents={};blocked=false;flushRewards();return
  end
  state.awards,state.serial=oldAwards,oldSerial
 end
 schedule('event-awards',5)
end
function M.QueueEventRewards(recipients)
 if not next(recipients) then return end
 pendingEvents[#pendingEvents+1]=recipients
 if not timers['event-awards'] then storeEventRewards()end
end
commitVictory=function()
 local v=pendingVictory;if not v then return end
 local previous,resolved,reason,serial=state.pendingDelete,state.resolved,state.reason,state.serial
 local awards=state.awards
 local queued=appendAwards(awards,v.recipients,v.serial,C.rewardMultiplier)
 state.live=nil;state.resolved=v.lease.token;state.reason='defeated';state.pendingDelete=v.lease;state.awards=queued;state.serial=v.serial
 if not save() then
  state.live=v.lease;state.pendingDelete=previous;state.resolved=resolved;state.reason=reason;state.awards=awards;state.serial=serial
  schedule('victory',5);return
 end
 blocked=false;pendingVictory=nil
 publishAll()
 pcall(broadcast,(color.Gold or '')..'Герои одержали победу!')
 flushRewards()
 M.Remove('defeated')
end
local function defeat(l,c,x,y,z,source)
 if pendingVictory then return end
 local recipients={}
 local recipientCount=0
 local outside=c and c.isExterior or exterior(l.cell)
 for pid in pairs(Players or {}) do
  local p=player(pid)
  local cell=p and tes3mp.GetCell(pid)
  local key=M.RecipientKey(p)
  if key and (cell==l.cell or (outside and exterior(cell))) then
   local px,py,pz=finite(tes3mp.GetPosX(pid)),finite(tes3mp.GetPosY(pid)),finite(tes3mp.GetPosZ(pid))
   if px and py and pz and (px-x)^2+(py-y)^2+(pz-z)^2<=C.rewardRadius^2 then
    if not recipients[key] then recipientCount=recipientCount+1 end
    recipients[key]=true
   end
  end
 end
 pendingVictory={lease=l,recipients=recipients,serial=abovePlayerReceipts(state.serial,recipients)}
 if tes3mp.LogAppend and enumerations.log and enumerations.log.INFO then
  pcall(tes3mp.LogAppend,enumerations.log.INFO,'[BTWWorldBoss] Defeat confirmed for '..l.refId..' '..l.uid..' in '..l.cell..' via '..source..'; recipients='..recipientCount)
 end
 cancel('poll');poll=nil;missingSince=nil
 publishAll()
 commitVictory()
end
local function selectSpawn(requested)
 local points=spawnPoints()
 if #points==0 then return nil,nil,'no-enabled-spawn-points'end
 local ref,why=configuredVariant(requested)
 if not ref then return nil,nil,why end
 return points[math.random(#points)],ref
end
local function spawnAt(p,ref)
 local loaded=pcall(logicHandler.LoadCell,p.cell);local c=LoadedCells[p.cell]
 if not loaded or not c then state.spawnError='cell-not-loaded';return false end
 local ok,uid=pcall(logicHandler.CreateObjectAtLocation,p.cell,p,{refId=ref,count=1,charge=-1,enchantmentCharge=-1,soul=''},'spawn')
 if not ok or not uid then state.spawnError='spawn-failed';return false end
 state.spawnError=nil
 state.windowSpawned=true;state.serial=state.serial+1;state.live={uid=tostring(uid),refId=ref,cell=p.cell,token=state.serial%8388607+1,posX=p.posX,posY=p.posY,posZ=p.posZ,mapX=p.mapX,mapY=p.mapY}
 if c.data and c.data.objectData and c.data.objectData[tostring(uid)]then c.data.objectData[tostring(uid)].btwWorldBoss97=true end
 if not save()then M.Remove('save-failed');return false end
 if c.QuicksaveToDrive then pcall(c.QuicksaveToDrive,c)end
 publishAll();pollLater();broadcast((color.Red or '')..'[Мировой босс] Появился могучий противник! Найдите его по значку на карте.');return true
end
function M.Spawn(requested)
 if blocked or state.phase~='waiting'or state.live or state.pendingDelete or state.windowSpawned then return false end
 local point,ref,why=selectSpawn(requested)
 if not point then state.spawnError=why;return false end
 return spawnAt(point,ref)
end
function M.Status103()
 local points,enabled=spawnPoints();local jobs,timer,started=Clock.Stats()
 return {phase=state.phase,due=state.due,live=state.live and {uid=state.live.uid,refId=state.live.refId,cell=state.live.cell}or nil,
  blocked=blocked,validPoints=#points,enabledPoints=enabled,spawnError=state.spawnError,
  configWarnings=configWarnings,clockStarted=started==true,clockJobs=jobs,clockTimer=timer,
  mapPublished=snapshot()~=nil}
end
local function cancelCycle()
 for _,name in ipairs({'pve','respawn','boss','expires'})do cancel(name)end
end
function M.Wait()
 -- Opens one fixed one-hour window. Defeating the boss never accelerates PvE.
 if blocked then return false end;cancelCycle();state.phase='waiting';state.event=nil;state.windowSpawned=false
 state.due=os.time()+(C.bossLifetimeSeconds or 3600)
 if not save()then return false end;M.Spawn();schedule('expires',C.bossLifetimeSeconds or 3600);return true
end
function M.AfterPvP()
 if blocked then return false end;cancelCycle();state.phase='after-pvp';state.event=nil
 M.Remove('pvp-ended');state.due=os.time()+(C.bossAfterPvPSeconds or 1800);save();schedule('boss',C.bossAfterPvPSeconds or 1800);return true
end
function M.PvPStart()cancelCycle();state.phase='pvp';state.event=nil;M.Remove('pvp-start')end
function M.EventStart(kind)
 cancelCycle();state.phase='pve';state.event=kind;M.Remove('event-start')
end
function M.EventEnd(kind)
 if state.phase~='pve'or state.event~=kind then return false end
 cancelCycle();state.phase='cooldown';state.event=nil;state.due=os.time()+C.respawnAfterPvESeconds
 save();schedule('respawn',C.respawnAfterPvESeconds);return true
end
function M.StopAll()cancelCycle();state.phase='idle';state.event=nil;M.Remove('admin-stop')end
function M.Timer(token)
 local name
 for k,t in pairs(timers)do if t.token==token then name=k;timers[k]=nil;break end end
 if not name then return end
 if name=='pve'and state.phase=='after-boss'then announce()
 elseif name=='boss'and state.phase=='after-pvp'then M.Wait()
 elseif name=='expires'and state.phase=='waiting'then
  if pendingVictory then schedule('expires',5);return end
  state.phase='after-boss';M.Remove('hour-expired');state.due=os.time()+(C.afterBossBeforePvESeconds or 18000)
  save();schedule('pve',C.afterBossBeforePvESeconds or 18000)
 elseif name=='respawn'and state.phase=='cooldown'then M.Wait()
 elseif name=='victory'then commitVictory()
 elseif name=='event-awards'then storeEventRewards()
 elseif name=='rewards'then
  if blocked and not pendingVictory then
   if not save() then schedule('rewards',5);return end
   blocked=false
  end
  flushRewards()
 elseif name=='cleanup'then if M.Remove('retry')and state.phase=='waiting'then M.Spawn()end
 elseif name=='poll'and state.live and not pendingVictory then
  local l=state.live;local c,o=cellObject(l,false)
  local x,y,z,dead=sampleActor(l)
  if o or x or dead or not LoadedCells[l.cell] then missingSince=nil
  elseif not missingSince then missingSince=os.time()
  elseif os.time()-missingSince>=5 then M.Remove('missing');return end
  if not (x and y and z) then x,y,z=pos(o,l) end
  if x and y and z then
   l.posX,l.posY,l.posZ=x,y,z
   if o and deadInCellData(o) then defeat(l,c,x,y,z,'saved cell data');return end
   if dead then defeat(l,c,x,y,z,'actor health cache');return end
  end
  -- A temporarily unloaded actor may reappear in the neighbouring cell.
  -- Keep the last confirmed location until expiry or the authoritative move.
  publishAll();pollLater()
 end
end
function M.IsActive()
 return state.phase=='waiting'and state.live~=nil and not pendingVictory
end

function M.ForceSpawn(requested)
 if blocked then return false,'storage-blocked'end
 if state.live then return false,'boss-already-alive'end
 if state.pendingDelete then return false,'boss-cleanup-pending'end
 local point,ref,why=selectSpawn(requested)
 if not point then state.spawnError=why;return false,why end
 local phase,event,spawned,due=state.phase,state.event,state.windowSpawned,state.due
 state.phase='waiting';state.event=nil;state.windowSpawned=false;state.due=os.time()+C.bossLifetimeSeconds
 if not save() or not spawnAt(point,ref)then
  local why=(blocked and 'storage-blocked') or state.spawnError or 'spawn-failed'
  if not state.live then
   state.phase,state.event,state.windowSpawned,state.due=phase,event,spawned,due
   if not blocked then save()end
  end
  return false,why
 end
 cancelCycle();schedule('expires',C.bossLifetimeSeconds)
 return true
end

function M.ForceDespawn()
 if not state.live then return false,'no-boss-alive'end
 if not M.Remove('admin-despawn')then return false,blocked and 'storage-blocked'or 'boss-cleanup-pending'end
 return true
end

local function death(status,pid,cell,actors)
 local l=state.live;if state.phase~='waiting'or not l or pendingVictory or(status and(status.validDefaultHandler==false or status.validCustomHandlers==false))then return end
 local a=actors and actors[l.uid];if type(a)~='table' then return end
 local c=LoadedCells[cell]
 local o=c and c.data and c.data.objectData and c.data.objectData[l.uid]
 if not c or (o and (o.cellChangeTo or not sameRef(o.refId,l.refId))) or (not o and cell~=l.cell) then return end
 local reported=refKey(a.refId)
 if reported and not sameRef(reported,l.refId) then return end
 if not reported and not deathState(a.deathState) then return end
 local authority=c.GetAuthority and c:GetAuthority() or c.authority
 -- The native server already checked the sender; CoreScripts may have
 -- recorded the death before its Lua authority field catches up.
 if authority~=pid and not (o and deathState(a.deathState) and o.deathState==a.deathState) then return end
 l.cell=cell
 local x,y,z=sampleActor(l);if not (x and y and z) then x,y,z=pos(o,l) end
 if x and y and z then defeat(l,c,x,y,z,'ActorDeath') end
end
local function trackMoves()
 local ok,base=pcall(require,'cell.base')
 if not ok or type(base.MoveObjectData)~='function' or base.btwWorldBossMove97 then return end
 local move=base.MoveObjectData
 base.btwWorldBossMove97=true
 base.MoveObjectData=function(c,uid,destination)
  local result=move(c,uid,destination)
  local l=state.live
  if l and l.uid==uid then
   local o=destination.data.objectData[uid]
   if o and sameRef(o.refId,l.refId) then l.cell=destination.description;poll=nil;missingSince=nil end
  end
  return result
 end
end
function M.Install(grant,chat,nextEvent)
 if installed then return M end;installed=true;reward,broadcast,announce=grant,chat,nextEvent
 _G.BTWWorldBoss97Timer=M.Timer
 customEventHooks.registerHandler('OnActorDeath',death)
 local function login(_,pid)M.Publish(pid);flushRewards()end
 customEventHooks.registerHandler('OnPlayerAuthentified',login)
 customEventHooks.registerHandler('OnPlayerFinishLogin',login)
 customEventHooks.registerHandler('OnPlayerEndCharGen',login)
 customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)published[pid]=nil end)
 customEventHooks.registerHandler('OnServerPostInit',function()
  trackMoves()
  local ok,old=pcall(jsonInterface.load,PATH)
  if not ok then blocked=true;invalidLedger=true;return end
  if old~=nil then
   if type(old)~='table' or old.version~=1 or type(old.serial)~='number'
    or not (old.serial>=0 and old.serial<9007199254740991 and old.serial%1==0) then blocked=true;invalidLedger=true;return end
   if old.awards~=nil then
    if type(old.awards)~='table' then blocked=true;invalidLedger=true;return end
    for name,rows in pairs(old.awards) do
     if type(name)~='string' or type(rows)~='table' then blocked=true;invalidLedger=true;return end
     for _,item in ipairs(rows) do
      if type(item)~='table' or type(item.serial)~='number'
       or not (item.serial>=1 and item.serial<=old.serial and item.serial%1==0)
       or type(item.multiplier)~='number' or not (item.multiplier>=1 and item.multiplier<=100) then blocked=true;invalidLedger=true;return end
     end
    end
   end
   for _,l in ipairs({old.live or false,old.pendingDelete or false}) do
    if l and (type(l)~='table' or type(l.uid)~='string' or not l.uid:match('^%d+%-%d+$') or not refKey(l.refId) or type(l.cell)~='string') then
     blocked=true;invalidLedger=true;return
    end
   end
   state=old
  end
  if state.live then state.pendingDelete=state.live;state.live=nil end
  state.phase='idle';state.event=nil;M.Remove('server-start');flushRewards()
 end)
 return M
end
M._test={state=function()return state end,timers=timers,death=death}
return M
