-- Personal recovery of catalogued quest objectives. Lua 5.1 / CoreScripts 0.8.1.
-- No timer, world scan, arbitrary client refId/position or shared-cell persistence.
local items=require('custom.btwQuestItems')
local catalog=require('custom.btwQuestTargetsProfile100')
local profile=require('custom.btwQuestProfile')
local policy=require('custom.btwQuestPolicyProfile')
local protected=require('custom.btwQuestDropPolicy78')
local M={maxLive=32,maxDistance=1024,sessions={},live={}}
local key=items.key
local recoveringNPCs={}
local function player(pid)
 local p=Players and Players[pid]
 return p and p.data and p.IsLoggedIn and p:IsLoggedIn()and p or nil
end
local function decline()return customEventHooks.makeEventStatus(false,false)end
local function compare(a,op,b)
 if op==0 then return a==b elseif op==1 then return a~=b elseif op==2 then return a>b
 elseif op==3 then return a>=b elseif op==4 then return a<b elseif op==5 then return a<=b end
 return false
end
function M.stages(p)
 local stages={}
 for _,entry in ipairs(p.data.journal or{})do
  local q=key(entry.quest)
  if q and type(entry.index)=='number'then
   if entry.type==enumerations.journal.INDEX then stages[q]=entry.index
   else stages[q]=math.max(stages[q]or 0,entry.index)end
  end
 end
 return stages
end
local function allowed(stages,r)
 local q=profile.quests[r[1]]
 if not q or(stages[key(q.id)]or 0)~=r[2]or r[2]<=0 then return false end
 for _,c in ipairs(r[4])do
  local cq=profile.quests[c[1]]
  if not cq or not compare(stages[key(cq.id)]or 0,c[2],c[3])then return false end
 end
 return true
end
function M.required(p,iid,stages)
 if not p then return 0 end
 stages=stages or M.stages(p);local n=0
 for _,r in ipairs(catalog.itemRules[tostring(iid)]or{})do
  if allowed(stages,r)then n=math.max(n,r[3])end
 end
 return n
end
function M.cap(pid,iid)
 local p=player(pid)
 return p and math.max(1,M.required(p,iid))or 1
end
local function count(p,id)
 local n=0
 for _,v in pairs(p.data.inventory or{})do
  if key(v.refId)==key(id)and items.integer(v.count,1,2147483647)then n=math.min(2147483647,n+v.count)end
 end
 return n
end
local function near(pid,cell,pos)
 if key(tes3mp.GetCell(pid))~=key(cell)or type(pos)~='table'then return false end
 local xyz={tes3mp.GetPosX(pid),tes3mp.GetPosY(pid),tes3mp.GetPosZ(pid)};local d=0
 for i=1,3 do
  local a,b=xyz[i],pos[i]
  if type(a)~='number'or type(b)~='number'or a~=a or b~=b or math.abs(a)==math.huge or math.abs(b)==math.huge then return false end
  d=d+(a-b)^2
 end
 return d<=M.maxDistance^2
end
local function reserve()
 local w=WorldInstance;local n=w and w.coreVariables and w.coreVariables.currentMpNum
 if not items.integer(n,0,2147483645)then return nil end
 local core={};for k,v in pairs(w.coreVariables)do core[k]=v end;core.currentMpNum=n+1
 local ok,saved=pcall(jsonInterface.quicksave or jsonInterface.save,'world/'..(w.coreVariablesFile or'coreVariables.json'),core)
 if not ok or saved~=true then return nil end
 w.coreVariables=core;tes3mp.SetCurrentMpNum(n+1);return '0-'..(n+1),n+1
end
local function list(pid,o)
 tes3mp.ClearObjectList();tes3mp.SetObjectListPid(pid);tes3mp.SetObjectListCell(o.cell)
 tes3mp.SetObjectRefId(o.id);local ref,mp=o.uid:match('^(%d+)%-(%d+)$')
 tes3mp.SetObjectRefNum(tonumber(ref));tes3mp.SetObjectMpNum(tonumber(mp))
end
local function place(pid,o)
 list(pid,o);tes3mp.SetObjectCount(o.quantity or 1);tes3mp.SetObjectCharge((o.meta or{}).charge or -1)
 tes3mp.SetObjectEnchantmentCharge((o.meta or{}).enchantmentCharge or -1);tes3mp.SetObjectSoul((o.meta or{}).soul or'')
 tes3mp.SetObjectPosition(o.pos[1],o.pos[2],o.pos[3]);local r=o.rotation or{0,0,0};tes3mp.SetObjectRotation(r[1],r[2],r[3])
 if o.kind=='N'then tes3mp.SetObjectSummonState(false)elseif tes3mp.SetObjectGoldValue then tes3mp.SetObjectGoldValue(1)end
 tes3mp.AddObject()
 if o.kind=='N'then tes3mp.SendObjectSpawn(false,false)else tes3mp.SendObjectPlace(false,false)end
end
local function state(pid,o,enabled)
 list(pid,{uid=o.sourceUid,id=o.sourceOwner,cell=o.cell})
 tes3mp.SetObjectState(enabled);tes3mp.AddObject();tes3mp.SendObjectState(false,false)
end
local function sourceEnabled(o)
 local c=LoadedCells and LoadedCells[o.cell];local v=c and c.data and c.data.objectData and c.data.objectData[o.sourceUid]
 if v and(v.state==false or v.count==0)then return false end
 for _,uid in pairs(c and c.data and c.data.packets and c.data.packets.delete or{})do if uid==o.sourceUid then return false end end
 return true
end
local function publish(pid,s)
 tes3mp.ClearClientGlobals();local t=enumerations.variableType.LONG
 s.revision=(s.revision or 0)%16000000+1
 tes3mp.AddClientGlobalInteger('btw_qt100_revision',s.revision,t)
 tes3mp.AddClientGlobalInteger('btw_qt100_count',s.size-s.scripted,t)
 local i=0;local ids={};for uid in pairs(s.objects)do ids[#ids+1]=uid end;table.sort(ids)
 for _,uid in ipairs(ids)do
  local o=s.objects[uid]
  if o.kind~='S'then
   tes3mp.AddClientGlobalInteger('btw_qt100_id'..i,o.kind=='I'and o.item or -o.actor,t)
   tes3mp.AddClientGlobalInteger('btw_qt100_mp'..i,tonumber(uid:match('^0%-(%d+)$')),t);i=i+1
  end
 end
 tes3mp.SendClientScriptGlobal(pid,false,false)
end
local function erase(pid,s,uid,send)
 local o=s.objects[uid];if not o then return end
 s.objects[uid]=nil;s.keys[o.requestKey]=nil;M.live[uid]=nil;s.size=s.size-1
 if o.kind=='S'then s.scripted=s.scripted-1 end
 if o.kind=='N'then
  local id=key(o.id);local n=recoveringNPCs[id]-1
  recoveringNPCs[id]=n>0 and n or nil
 end
 if send then
  list(pid,o);tes3mp.AddObject();tes3mp.SendObjectDelete(false,false)
  if o.hidden and sourceEnabled(o)then state(pid,o,true)end
 end
end
function M.clear(pid,cell,send)
 local s=M.sessions[pid];if not s then return end
 local gone={};for uid,o in pairs(s.objects)do if not cell or key(o.cell)==key(cell)then gone[#gone+1]=uid end end
 for _,uid in ipairs(gone)do erase(pid,s,uid,send)end
 if send and #gone>0 then publish(pid,s)end
 if not cell then M.sessions[pid]=nil end
end
local function session(pid,p)
 local s=M.sessions[pid]
 if s and s.owner~=p then M.clear(pid,nil,false);s=nil end
 if not s then s={owner=p,objects={},keys={},size=0,scripted=0,rate=0,stamp=0};M.sessions[pid]=s end
 return s
end
function M.private(pid,cell,uid,id)
 local o=M.live[uid];local s=M.sessions[pid]
 if o and s and s.owner==player(pid)and o.pid==pid and key(o.cell)==key(cell)and key(o.id)==key(id)then return o end
end
local function mount(pid,s,o)
 s.objects[o.uid]=o;s.keys[o.requestKey]=o.uid;s.size=s.size+1;M.live[o.uid]=o
 if o.kind=='S'then s.scripted=s.scripted+1 end
 if o.kind=='N'then
  local id=key(o.id);recoveringNPCs[id]=(recoveringNPCs[id]or 0)+1
 end
 place(pid,o)
end
local function scriptedCopy(pid,s,cell,sourceUid,source,item)
 local requestKey='S:'..sourceUid
 local o=s.objects[s.keys[requestKey]or'']
 if o then return o end
 if s.size>=M.maxLive then return nil end
 local uid=reserve();if not uid then return nil end
 o={kind='S',uid=uid,requestKey=requestKey,pid=pid,id=source.owner,cell=cell,pos=source.pos,meta=source.meta,item=item}
 mount(pid,s,o)
 return o
end
function M.inventoryDestroyed(pid,refId)
 local p,s=player(pid),M.sessions[pid]
 if not p or not s or s.owner~=p then return end
 if count(p,refId)>0 then return end
 local id=key(refId)
 for uid,o in pairs(s.objects)do
  if key(o.id)==id then
   if o.kind=='S'then erase(pid,s,uid,true)
   elseif o.kind=='I'and o.hidden then
    if sourceEnabled(o)then state(pid,o,true)end
    o.hidden=false
   end
  end
 end
 if s.lastScriptId==id then s.lastScript,s.lastScriptId=nil,nil end
end
-- Run native OnActivate on a temporary copy; its normal take/delete never
-- targets the shared ESM reference. The packet is only sent to its owner.
function M.activateScripted(pid,cell,sourceUid,source,item)
 local p=player(pid)
 if not p or not near(pid,cell,source.pos)or count(p,source.owner)>=M.cap(pid,item)then return false end
 local s=session(pid,p)
 local now=tes3mp.GetMillisecondsSinceServerStart()
 if s.lastScript and now>=s.lastScript and now-s.lastScript<250 then return false end
 -- A recovered or dropped item may still be present in the local bag. Native
 -- OnActivate can read GetItemCount before granting the replacement.
 local drop=rawget(_G,'BTWDropConfirm')
 if count(p,source.owner)==0 and drop and drop.Resync and not drop.Resync(pid,true,{refId=source.owner})then return false end
 s.lastScript,s.lastScriptId=now,key(source.owner)
 local o=scriptedCopy(pid,s,cell,sourceUid,source,item)
 if not o then return false end
 list(pid,o);tes3mp.SetObjectActivatingPid(pid);tes3mp.AddObject();tes3mp.SendObjectActivate(false,false)
 return true
end
function M.deleteScripted(status,pid,cell,objects)
 if status and status.validDefaultHandler==false then return end
 for uid,object in pairs(objects or{})do
  local lease=M.live[uid]
  if lease and lease.kind=='S'then
   local own=M.private(pid,cell,uid,object.refId)
   if own then erase(pid,M.sessions[pid],uid,false)end -- native action removes the private object
   return decline()
  end
 end
end
function M.itemSource(pid,cell,uid,id)
 local o=M.private(pid,cell,uid,id)
 if not o then return nil end
 if o.kind~='I'or M.required(player(pid),o.item)==0 then return nil end
 return {cell=cell,owner=o.id,kind=0,pos=o.pos,items={[tostring(o.item)]=1},meta=o.meta,personal100=true}
end
local function activeNPC(p,a,stages)
 for _,r in ipairs(a.rules)do if allowed(stages or M.stages(p),r)then return true end end
 return false
end
--120: use the exact active map POI rather than a deduplicated firstplacement.
local function anchorAllowed120(stages,r)
 return allowed(stages,{r.qid,r.stage,1,r.conditions})
end
local function chooseAnchor120(pid,p,index,a,cell,stages)
 local active,best,distance=false,nil,nil
 for i,r in ipairs((catalog.anchorRules120 or{})[tostring(index)]or{})do
  if anchorAllowed120(stages,r)then
   active=true
   local target=r.cell:gsub('^interior:',''):gsub('^exterior:',''):gsub(',%s*',', ')
   -- Interior names may contain commas too; match the exact name, not separatorformat.
   if r.cell:sub(1,9)=='interior:'then target=r.cell:sub(10)end
   if key(target)==key(cell)then
    local x,y,z=tes3mp.GetPosX(pid),tes3mp.GetPosY(pid),tes3mp.GetPosZ(pid)
    local d=(x-r.pos[1])^2+(y-r.pos[2])^2+(z-r.pos[3])^2
    if not best or d<distance then best={row=r,index=i};distance=d end
   end
  end
 end
 if not active then return a,nil end
 if not best then return nil end
 local r=best.row
 return {id=a.id,cell=cell,pos=r.pos,rotation=r.rotation,uid=r.uid,rules=a.rules},best.index
end
local function validAnchor120(o,stages)
 local rows=(catalog.anchorRules120 or{})[tostring(o.actor)]or{}
 if o.anchor120 then local r=rows[o.anchor120];return r and anchorAllowed120(stages,r)end
 for _,r in ipairs(rows)do if anchorAllowed120(stages,r)then return false end end
 return true
end

local function isUnavailable(actor)
 if not actor then return false end
 local stats=actor.stats
 return actor.state==false or actor.count==0 or actor.cellChangeTo~=nil or actor.btwAsh~=nil
  or (type(actor.deathState)=='number'and actor.deathState>=0)
  or (type(stats)=='table'and type(stats.healthCurrent)=='number'and stats.healthCurrent<=0
      and ((tonumber(stats.healthBase) or 0)>0 or (tonumber(stats.healthModified) or 0)>0))
end

local function needsNPCRecovery(cell,refId,sourceUid)
 local data=cell.data
 local objects=data.objectData or {}
 local actorListReady=data.loadState and data.loadState.hasFullActorList
 if sourceUid then
  -- Unchanged records from the ESM need not have a row in server storage.
  local original=objects[sourceUid]
  -- The saved "full actor list" can belong to an earlier load/authority.
  -- An absent Lua row alone does not mean an ESM actor has vanished.
  local unavailable=isUnavailable(original)
  if not unavailable then
   for _,uid in pairs((data.packets or {}).delete or {})do
    if uid==sourceUid then unavailable=true;break end
   end
  end
  if not unavailable then return false end
 elseif not actorListReady then
  -- An alternate anchor without an exact reference needs the cell's actor list.
  return false
 end
 local id=key(refId)
 for uid,actor in pairs(objects)do
  if uid~=sourceUid and key(actor.refId)==id and not actor.summon
     and not M.live[uid] and not isUnavailable(actor)then return false end
 end
 return true
end

function M.ensure(pid,kind,index,refnum)
 local p=player(pid);if not p then return false end
 local cell=tes3mp.GetCell(pid);local c=LoadedCells and LoadedCells[cell]
 if not c then return false end
 local s=session(pid,p);local now=tes3mp.GetMillisecondsSinceServerStart()
 if now<s.stamp or now-s.stamp>=1000 then s.stamp=now;s.rate=0 end
 if s.rate>=2 then return false end;s.rate=s.rate+1
 local o,requestKey
 if kind=='I'and items.integer(index,1,#policy.itemIds)and items.integer(refnum,1,4294967295)then
  if not protected.IsQuestItem(policy.itemIds[index])then return false end
  local needed=M.required(p,index)
  if needed==0 or count(p,policy.itemIds[index])>=needed then return false end
  local sources=BTWQuest.pickups.sources(cell,tostring(refnum)..'-0')
  local found
  for _,v in ipairs(sources or{})do
   if v.items and v.items[tostring(index)]then if found then return false end;found=v end
  end
  if not found or not near(pid,cell,found.pos)then return false end
  local stored=c.data.objectData[tostring(refnum)..'-0']
  if stored and (stored.lockLevel or 0)>0 then return false end
  if found.activateScript and found.kind==0 then
   -- Recovery only mounts the pickup. Its OnActivate still waits for a click.
   return scriptedCopy(pid,s,cell,tostring(refnum)..'-0',found,index)~=nil
  end
  if found.kind~=0 then
   if not (found.beside or{})[tostring(index)]or (stored and stored.state==false)then return false end
  end
  requestKey='I:'..index -- at most one recoverable copy per item/current cell
  o={kind=kind,id=policy.itemIds[index],cell=cell,pos=(found.beside or{})[tostring(index)]or found.pos,item=index,meta=found.kind==0 and found.meta or{},
   sourceUid=tostring(refnum)..'-0',sourceOwner=found.owner}
 elseif kind=='N'and items.integer(index,1,#catalog.actors)and refnum==0 then
  local stages=M.stages(p)
  local a=catalog.actors[index];if not activeNPC(p,a,stages)then return false end
  local anchor;a,anchor=chooseAnchor120(pid,p,index,a,cell,stages);if not a then return false end
  if key(a.cell)~=key(cell)or not near(pid,cell,a.pos)or not needsNPCRecovery(c,a.id,a.uid)then return false end
  requestKey='N:'..index
  o={kind=kind,id=a.id,cell=cell,pos=a.pos,actor=index,rotation=a.rotation,
   sourceUid=a.uid,anchor120=anchor}
 else return false end
 local existing=s.keys[requestKey]
 if existing then return true end -- reliable ordered transport, no repeat spawn
 if s.size>=M.maxLive then return false end
 local uid=reserve();if not uid then return false end
 o.uid=uid;o.pid=pid;o.requestKey=requestKey
 mount(pid,s,o)
 if o.hidden then state(pid,o,false)end
 publish(pid,s)
 return true
end
function M.refresh(pid)
 local p=player(pid);local s=M.sessions[pid];if not s then return end
 if not p or s.owner~=p then M.clear(pid,nil,false);return end
 if s.size==0 then return end
 local stages=M.stages(p);local gone={};local cellName=tes3mp.GetCell(pid)
 local cell=key(cellName);local loaded=LoadedCells and LoadedCells[cellName]
 for uid,o in pairs(s.objects)do
  if key(o.cell)~=cell or(o.kind=='I'and M.required(p,o.item,stages)==0)
   or(o.kind=='N'and(not activeNPC(p,catalog.actors[o.actor],stages)or not validAnchor120(o,stages)
     or (loaded and not needsNPCRecovery(loaded,o.id,o.sourceUid))))then gone[#gone+1]=uid end
 end
 for _,uid in ipairs(gone)do erase(pid,s,uid,true)end
 if #gone>0 then publish(pid,s)end
end

function M.originalRestored(cell,refId)
 local id=key(refId);if not recoveringNPCs[id]then return end
 for pid,s in pairs(M.sessions)do
  local gone={}
  for uid,o in pairs(s.objects)do
   if o.kind=='N'and o.cell==cell and key(o.id)==id then gone[#gone+1]=uid end
  end
  for _,uid in ipairs(gone)do erase(pid,s,uid,true)end
  if #gone>0 then publish(pid,s)end
 end
end

function M.activate(status,pid,cell,objects,players)
 if status and status.validDefaultHandler==false then return end
 local found,n=nil,0
 for uid,v in pairs(objects or{})do n=n+1;if M.live[uid]then found=M.private(pid,cell,uid,v.refId)end end
 if not found then return end
 if found.kind=='S'then
  if n==1 and not next(players or{})and objects[found.uid].activatingPid==pid then
   local source=BTWQuest.pickups.find(cell,found.requestKey:sub(3),found.id)
   if source and source.activateScript then M.activateScripted(pid,cell,found.requestKey:sub(3),source,found.item)end
  end
  return decline()
 end
 if found.kind~='N'then return end
 if n~=1 or next(players or{})or not near(pid,cell,found.pos)or not activeNPC(player(pid),catalog.actors[found.actor])then return decline()end
 local input=objects[found.uid];if input.activatingPid~=pid then return decline()end
 list(pid,found);tes3mp.SetObjectActivatingPid(pid);tes3mp.AddObject();tes3mp.SendObjectActivate(false,false)
 return decline() -- only owner opens dialogue; never save/broadcast a clone
end

function M.dialogueChoice(status,pid,cell,objects,players)
 if status and (status.validDefaultHandler==false or status.validCustomHandlers==false or status.btwSecurityBlocked)then return end
 for uid,choice in pairs(objects or {})do
  if M.live[uid]then
   local own=M.private(pid,cell,uid,choice.refId)
   if not own or own.kind~='N' or next(objects)~=uid or next(objects,uid) or next(players or {})
      or not near(pid,cell,own.pos) or choice.dialogueChoiceType~=enumerations.dialogueChoice.TOPIC
      or type(choice.dialogueTopic)~='string' or #choice.dialogueTopic==0 or #choice.dialogueTopic>256
      or choice.dialogueTopic:find('[%z\1-\31\127]')then return decline()end
   local p=player(pid);local stages=M.stages(p)
   if not activeNPC(p,catalog.actors[own.actor],stages)or not validAnchor120(own,stages)then return decline()end
   -- CoreScripts echoes the one approved topic to its sender. No cell save.
   return
  end
 end
end

function M.filter(status,pid,cell,objects)
 if status and status.validDefaultHandler==false then return end
 local changed=false
 for uid in pairs(objects or{})do if M.live[uid]then objects[uid]=nil;changed=true end end
 if changed and next(objects)==nil then return decline()end
end
function M.wrapEvents()
 if M.wrapped or not eventHandler or not eventHandler.OnGenericObjectEvent then return end
 local original=eventHandler.OnGenericObjectEvent
 eventHandler.OnGenericObjectEvent=function(pid,cell,packet,...)
  -- Stock validator rejects unknown dynamic refs before custom validators run.
  -- Mount ONLY this owner's lease during activation, then always unmount it.
  local c=LoadedCells and LoadedCells[cell];local s=M.sessions[pid];local mounted={}
  local p=packet=='ObjectActivate'and c and player(pid)
  if p then
   tes3mp.ReadReceivedObjectList()
   local size=tes3mp.GetObjectListSize()
   for i=0,math.min(size,256)-1 do
    local uid=tes3mp.GetObjectRefNum(i)..'-'..tes3mp.GetObjectMpNum(i)
    local o=s and s.owner==p and s.objects[uid]
    if o and key(o.cell)==key(cell)and c.data.objectData[uid]==nil then
     local value={refId=o.id,location={posX=o.pos[1],posY=o.pos[2],posZ=o.pos[3]},count=o.quantity or 1}
     c.data.objectData[uid]=value;mounted[uid]=value
    elseif size==1 and BTWQuest and BTWQuest.pickups
     and tes3mp.GetObjectListOrigin()==enumerations.packetOrigin.CLIENT_GAMEPLAY
     and not tes3mp.IsObjectPlayer(i)and tes3mp.DoesObjectHavePlayerActivating(i)and tes3mp.GetObjectActivatingPid(i)==pid then
     local refId=tes3mp.GetObjectRefId(i)
     if not tableHelper.containsValue(config.disallowedActivateRefIds or{},refId)then
      BTWQuest.pickups.restoreActivatedSource(c,uid,refId,pid)
     end
    end
   end
  end
  local ok,result=pcall(original,pid,cell,packet,...)
  for uid,value in pairs(mounted)do if c.data.objectData[uid]==value then c.data.objectData[uid]=nil end end
  if not ok then error(result)end;return result
 end
 M.wrapped=true
end
if customEventHooks then
 customEventHooks.registerValidator('OnObjectActivate',M.activate)
 customEventHooks.registerValidator('OnObjectDialogueChoice',M.dialogueChoice)
 customEventHooks.registerValidator('OnObjectDelete',M.deleteScripted)
 for _,name in ipairs({'OnObjectPlace','OnObjectSpawn','OnObjectDelete','OnObjectState','OnObjectMove','OnObjectRotate','OnObjectHit',
  'OnObjectLock','OnObjectScale','OnObjectMiscellaneous','OnObjectRestock','OnClientScriptLocal',
  'OnActorList','OnActorEquipment','OnActorSpellsActive'})do customEventHooks.registerValidator(name,M.filter)end
 customEventHooks.registerHandler('OnObjectState',function(status,_,cell,objects)
  if status and status.validDefaultHandler==false then return end
  if not next(recoveringNPCs)then return end
  local c=LoadedCells and LoadedCells[cell]
  local data=c and c.data and c.data.objectData
  if not data then return end
  for uid,object in pairs(objects or {})do
   local stored=data[uid]
   if not M.live[uid] and object.state==true and stored and not isUnavailable(stored)then M.originalRestored(cell,stored.refId)end
  end
 end)
 customEventHooks.registerHandler('OnActorList',function(status,_,cell,actors)
  if (status and status.validDefaultHandler==false)or not next(recoveringNPCs)then return end
  local c=LoadedCells and LoadedCells[cell]
  local data=c and c.data and c.data.objectData
  if not data then return end
  local restored={}
  for uid,actor in pairs(actors or{})do
   local original=data[uid]
   if not M.live[uid]and original and not original.summon and not isUnavailable(original)
      and key(original.refId)==key(actor.refId)and recoveringNPCs[key(actor.refId)]then
    restored[key(actor.refId)]=true
   end
  end
  for id in pairs(restored)do M.originalRestored(cell,id)end
 end)
 customEventHooks.registerValidator('OnActorDeath',function(status,pid,cell,actors)
  if status and status.validDefaultHandler==false then return end
  local s=M.sessions[pid];local gone={}
  for uid,a in pairs(actors or{})do
   local o=M.private(pid,cell,uid,a.refId)
   if o and o.kind=='N'then gone[#gone+1]=uid end
  end
  local result=M.filter(status,pid,cell,actors)
  if s then for _,uid in ipairs(gone)do erase(pid,s,uid,true)end;if #gone>0 then publish(pid,s)end end
  return result
 end)
 customEventHooks.registerValidator('OnContainer',function(status,pid)
  if status and status.validDefaultHandler==false then return end
  for i=0,tes3mp.GetObjectListSize()-1 do
   if M.live[tes3mp.GetObjectRefNum(i)..'-'..tes3mp.GetObjectMpNum(i)]then items.sync(pid);return decline()end
  end
 end)
 for _,name in ipairs({'OnActorAI','OnActorCellChange'})do customEventHooks.registerValidator(name,function(status)
  if status and status.validDefaultHandler==false then return end
  for i=0,tes3mp.GetActorListSize()-1 do
   if M.live[tes3mp.GetActorRefNum(i)..'-'..tes3mp.GetActorMpNum(i)]then return decline()end
  end
 end)end
 customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)M.clear(pid,nil,false)end)
 customEventHooks.registerHandler('OnPlayerAuthentified',function(_,pid)
  M.clear(pid,nil,false);local p=player(pid)
  if p then publish(pid,session(pid,p))end -- clear old client globals on reconnect/account change
 end)
 customEventHooks.registerHandler('OnPlayerCellChange',function(_,pid)M.refresh(pid)end)
 customEventHooks.registerHandler('OnCellUnload',function(_,pid,cell)M.clear(pid,cell,true)end)
 customEventHooks.registerHandler('OnPlayerJournal',function(status,pid)if not status or status.validDefaultHandler~=false then M.refresh(pid)end end)
 customEventHooks.registerHandler('OnServerPostInit',M.wrapEvents)
end
return M
