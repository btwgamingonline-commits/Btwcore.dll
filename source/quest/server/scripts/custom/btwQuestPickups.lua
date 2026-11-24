-- Personal copies of statically catalogued quest sources. Source remains in
-- the shared world. No lfs, frame timer or full-world scan. Lua 5.1.
local items=require('custom.btwQuestItems');local profile=require('custom.btwQuestPolicyProfile')
local M={maxDistance=1024,maxClaims=8192,maxCachedShards=8};local key=items.key
local byId={};for i,id in ipairs(profile.itemIds)do if items.isQuestItem(id)then byId[key(id)]=i end end
local cache,age,tick,masks={},{},0,{}
local repairedCells=setmetatable({},{__mode='k'})
local missingWarnings={}
local ringDiagnostics={}
local fargothRingCell,fargothRingUid,fargothRingId='-2, -9','2481058-0','ring_keley'
local function isFargothRing(cell,uid,refId)
 return uid==fargothRingUid and key(cell)==fargothRingCell and key(refId)==fargothRingId
end
local function logFargothPickup(pid,reason)
 if not tes3mp.LogAppend or not enumerations.log then return end
 local seen=ringDiagnostics[pid]
 if not seen then seen={};ringDiagnostics[pid]=seen end
 if seen[reason]then return end
 seen[reason]=true
 tes3mp.LogAppend(enumerations.log.INFO or enumerations.log.WARN,
  'BTWQuest: ring_keley 2481058-0, PID '..pid..': '..reason)
end
local function decline()return customEventHooks.makeEventStatus(false,false)end
local function shard(uid)
 -- A global CRC check gates journal/script integration. An exact placed
 -- refNum + cell + base ID entry is usable independently for source protection.
 if type(uid)~='string'then return nil end
 local n,mp=uid:match('^(%d+)%-(%d+)$');n,mp=tonumber(n),tonumber(mp)
 if not items.integer(n,1,4294967295)or mp~=0 then return nil end
 local name=string.format('%02x',n%256);tick=tick+1
 if not cache[name]then
  local ok,data=pcall(jsonInterface.load,'custom/btwquest_pickups/'..name..'.json');if not ok or type(data)~='table'then return nil end
  local count=0;local oldest
  for k in pairs(cache)do count=count+1;if not oldest or age[k]<age[oldest]then oldest=k end end
  if count>=M.maxCachedShards and oldest then cache[oldest]=nil;age[oldest]=nil end
  cache[name]=data
 end
 age[name]=tick;return cache[name][uid]
end
function M.sources(cell,uid)
 local out={}
 for _,v in ipairs(shard(uid)or{})do if key(v.cell)==key(cell)then out[#out+1]=v end end
 return out
end
function M.find(cell,uid,refId,pid)
 if pid and BTWQuest and BTWQuest.targets100 then
  local personal=BTWQuest.targets100.itemSource(pid,cell,uid,refId)
  if personal then return personal end
  if BTWQuest.targets100.live and BTWQuest.targets100.live[uid]then return nil end
 end
 -- Dynamic sources must already exist in the server's cell ledger. Packet
 -- fields never create a source or define its quantity.
 local ref,mp
 if type(uid)=='string'then ref,mp=uid:match('^(%d+)%-(%d+)$')end
 if tonumber(mp)and tonumber(mp)>0 then
  local c=LoadedCells and LoadedCells[cell];local o=c and c.data and c.data.objectData and c.data.objectData[uid]
  if not o or key(o.refId)~=key(refId)or not o.location then return nil end
  local entry={cell=cell,owner=refId,pos={o.location.posX,o.location.posY,o.location.posZ},items={}}
  local iid=byId[key(refId)]
  if not o.droppedByPlayer and iid and items.integer(o.count,1,2147483647)then entry.kind=0;entry.items[tostring(iid)]=o.count;entry.meta={charge=o.charge or -1,enchantmentCharge=o.enchantmentCharge or -1,soul=o.soul or''};return entry end
  entry.kind=1
  for _,item in pairs(o.inventory or{})do
   local id=byId[key(item.refId)]
   if id and items.integer(item.count,1,2147483647)then entry.items[tostring(id)]=math.min(2147483647,(entry.items[tostring(id)]or 0)+item.count)end
  end
  return next(entry.items)and entry or nil
 end
 local list=shard(uid);if not list then return nil end
 local found
 for _,v in ipairs(list)do
  if key(v.cell)==key(cell)and key(v.owner)==key(refId)then if found then return nil end;found=v end
 end
 return found
end
local function warnMissing(pid,uid,id)
 if missingWarnings[pid] then return end
 missingWarnings[pid]=true
 if tes3mp.LogAppend and enumerations.log then
  tes3mp.LogAppend(enumerations.log.WARN,string.format('BTWQuest: placement missing from pickup index (%s, %s).',uid,id))
 end
end
local function near(pid,cell,uid,source)
 local p=Players and Players[pid];if not p or not p.data or not p.IsLoggedIn or not p:IsLoggedIn()then return false end
 if key(tes3mp.GetCell(pid))~=key(cell)then return false end
 local pos=source.pos
 local loaded=LoadedCells and LoadedCells[cell];local object=loaded and loaded.data and loaded.data.objectData and loaded.data.objectData[uid]
 if object and key(object.refId)==key(source.owner)and object.location then local l=object.location;pos={l.posX,l.posY,l.posZ}end
 local x,y,z=tes3mp.GetPosX(pid),tes3mp.GetPosY(pid),tes3mp.GetPosZ(pid)
 local function finite(v)return type(v)=='number'and v==v and math.abs(v)~=math.huge end
 if not pos or not finite(pos[1])or not finite(pos[2])or not finite(pos[3])or not finite(x)or not finite(y)or not finite(z)then return false end
 local d=(x-pos[1])^2+(y-pos[2])^2+(z-pos[3])^2;return d==d and d<=M.maxDistance^2
end
local function clone(t)local out={};for k,v in pairs(t or{})do if type(v)=='table'then out[k]=clone(v)else out[k]=v end end;return out end
local function add(inv,id,n,charge,enchant,soul)
 for _,i in pairs(inv)do
  if key(i.refId)==key(id)and(i.charge or -1)==charge and(i.enchantmentCharge or -1)==enchant and key(i.soul or'')==key(soul)then
   if not items.integer(i.count,0,2147483647-n)then return false end;i.count=i.count+n;return true
  end
 end
 inv[#inv+1]={refId=id,count=n,charge=charge,enchantmentCharge=enchant,soul=soul};return true
end
--120: receipts are bounded audit metadata, never a lifetime acquisition ban.
-- Inventory and current quest stage remain the sole quantity authority.
local function trimClaims120(claims,keep,limit)
 local keys={};for k in pairs(claims)do if k~=keep then keys[#keys+1]=k end end
 table.sort(keys,function(a,b)return tostring(a)<tostring(b)end)
 local remove=math.max(0,#keys-limit+1)
 for i=1,remove do claims[keys[i]]=nil end
 return #keys-remove+1 -- includes the new/preserved receipt written below
end
local function plan(pid,cell,uid,source,requests,inv,claims,delta)
 if not near(pid,cell,uid,source)then return nil end
 local total=0;local claimCount=0;for _ in pairs(claims)do claimCount=claimCount+1 end
 local claimLimit=items.integer(M.maxClaims,1,2147483647)and M.maxClaims or 8192
 for _,r in ipairs(requests)do
  local iid=byId[key(r.id)];local cap=iid and source.items[tostring(iid)]
  if cap and items.integer(cap,1,2147483647)and items.integer(r.count,1,2147483647)then
   local claimKey=key(source.cell)..'\31'..uid..'\31'..key(source.owner)..'\31'..iid
   local old=claims[claimKey];if not items.integer(old,0,2147483647)then old=0 end
   -- A claim is an audit receipt, never a lifetime ban on reacquiring a lost
   -- objective. Count every variant/source in the authoritative inventory.
   local owned=0
   for _,v in pairs(inv)do if key(v.refId)==key(r.id)and items.integer(v.count,1,2147483647)then owned=math.min(2147483647,owned+v.count)end end
   local limit=BTWQuest and BTWQuest.targets100 and BTWQuest.targets100.cap(pid,iid)or 1
   local n=math.min(cap,r.count,math.max(0,limit-owned))
   if n>0 then
    if (old==0 and claimCount>=claimLimit)or claimCount>claimLimit then claimCount=trimClaims120(claims,claimKey,claimLimit)
    elseif old==0 then claimCount=claimCount+1 end
    -- Inventory metadata is from the server's stored container, never copied
    -- from the received item selector. A pristine static item defaults to -1.
    local meta=source.kind==0 and source.meta or{};local charge,enchant,soul=meta.charge or -1,meta.enchantmentCharge or -1,meta.soul or''
    local c=LoadedCells and LoadedCells[cell];local o=c and c.data and c.data.objectData and c.data.objectData[uid]
    if source.kind~=0 and o and key(o.refId)==key(source.owner)then
     local matched=false
     for _,i in pairs(o.inventory or{})do
      if key(i.refId)==key(r.id)and(i.charge or -1)==r.charge and(i.enchantmentCharge or -1)==r.enchantmentCharge and key(i.soul or'')==key(r.soul or'')then
       charge=i.charge or -1;enchant=i.enchantmentCharge or -1;soul=i.soul or'';matched=true;break
      end
     end
     if o.inventory and not matched then return nil end
    end
    if not items.integer(charge,-2147483648,2147483647)or type(enchant)~='number'or enchant~=enchant or math.abs(enchant)==math.huge or type(soul)~='string'then return nil end
    if not add(inv,profile.itemIds[iid],n,charge,enchant,soul)then return nil end
    delta[#delta+1]={refId=profile.itemIds[iid],count=n,charge=charge,enchantmentCharge=enchant,soul=soul}
    claims[claimKey]=math.max(old,n);total=total+n
   end
  end
 end
 return total
end
function M.activate(status,pid,cell,objects,players)
 if status and status.validDefaultHandler==false then
  local ring=objects and objects[fargothRingUid]
  if ring and isFargothRing(cell,fargothRingUid,ring.refId)then
   logFargothPickup(pid,status.btwSecurityBlocked and 'blocked before pickup by inventory guard' or 'blocked by an earlier activation validator')
  end
  return
 end
 if tes3mp.GetObjectListOrigin and tes3mp.GetObjectListOrigin()~=enumerations.packetOrigin.CLIENT_GAMEPLAY then return end
 local targets=BTWQuest and BTWQuest.targets100;local live=targets and targets.live or{}
 local candidate,unlisted;local count=0
 for uid,o in pairs(objects or{})do
  count=count+1
  if byId[key(o.refId)]or live[uid]then
   local source=M.find(cell,uid,o.refId,pid)
   if source and source.kind==0 then candidate={uid=uid,object=o,source=source}
   elseif byId[key(o.refId)]then unlisted={uid,o.refId}end
  end
 end
 if not candidate then
  if unlisted then warnMissing(pid,unlisted[1],unlisted[2]);return decline()end
  for uid in pairs(objects or{})do
   if live[uid]then return decline()end
  end
  return
 end
 -- The stock activation handler echoes the ORIGINAL native list. Never allow
 -- a mixed packet to bypass the policy by removing entries only from Lua.
 if count~=1 or next(players or{})then return decline()end
 local o=candidate.object;local source=candidate.source
 if not source or source.kind~=0 or o.activatingPid~=pid then return decline()end
 local p=Players and Players[pid];if not p or not p.data then return decline()end
 local iid=byId[key(o.refId)]
 local isRing=isFargothRing(cell,candidate.uid,o.refId)
 local drop=rawget(_G,'BTWDropConfirm')
 if drop and drop.RetryQuestCorrection and near(pid,cell,candidate.uid,source)
  and not drop.RetryQuestCorrection(pid,o.refId)then
  if isRing then logFargothPickup(pid,'inventory correction is pending')end
  return decline()
 end
 if source.activateScript then
  if targets and targets.activateScripted then targets.activateScripted(pid,cell,candidate.uid,source,iid)end
  return decline()
 end
 local inv=clone(p.data.inventory);local claims=clone((p.data.customVariables or{}).btwQuestClaims)
 local amount=source.items[tostring(iid)]
 local delta={};local n=plan(pid,cell,candidate.uid,source,{{id=o.refId,count=amount}},inv,claims,delta)
 if n and n>0 and BTWQuest and BTWQuest.commitInventoryChange then
  if BTWQuest.commitInventoryChange(pid,inv,claims,delta)then
   if isRing then logFargothPickup(pid,'saved and sent to inventory')end
  elseif tes3mp.LogAppend and enumerations.log then
   tes3mp.LogAppend(enumerations.log.WARN,'BTWQuest: could not save a quest pickup for PID '..pid)
  end
 elseif n==0 then
  if isRing then logFargothPickup(pid,'already owned according to server inventory')end
  if drop and drop.Resync then drop.Resync(pid,false,{refId=o.refId})end
 elseif isRing then
  logFargothPickup(pid,near(pid,cell,candidate.uid,source) and 'invalid pickup data' or 'server position does not match the pickup cell or range')
 end
 return decline() -- no vanilla ActionTake, ADD or ObjectDelete; source stays
end
function M.container(status,pid,cell,objects)
 masks[pid]=nil;if status and status.validDefaultHandler==false then return end
 if tes3mp.GetObjectListAction()~=enumerations.container.REMOVE then return end
 local sub=tes3mp.GetObjectListContainerSubAction()
 if sub~=enumerations.containerSub.DRAG and sub~=enumerations.containerSub.TAKE_ALL then return end
 if tes3mp.GetObjectListOrigin()~=enumerations.packetOrigin.CLIENT_GAMEPLAY then return end
 local boxCount=0;local listSize=tes3mp.GetObjectListSize()
 if listSize>256 then return decline()end
 local c=LoadedCells and LoadedCells[cell]
 for oi=0,listSize-1 do
  local uid=tes3mp.GetObjectRefNum(oi)..'-'..tes3mp.GetObjectMpNum(oi)
  local o=c and c.data.objectData[uid]
  if o and key(o.refId)==key(tes3mp.GetObjectRefId(oi))and key(o.refId):sub(1,4)=='box_'then boxCount=boxCount+1 end
 end
 if boxCount>0 then
  -- A mixed box/source packet cannot be partially passed to the original native list.
  if boxCount~=listSize then return decline()end
  return
 end
 local p=Players[pid];if not p then return end
 local inv,claims
 local delta={};local mask={};local total,ordinary,quest=0,0,0
 for oi=0,listSize-1 do
  local uid=tes3mp.GetObjectRefNum(oi)..'-'..tes3mp.GetObjectMpNum(oi);local id=tes3mp.GetObjectRefId(oi)
  local source,checked
  local req={};local n=tes3mp.GetContainerChangesSize(oi);if n>8192 then return decline()end
  for ii=0,n-1 do
   local itemId=tes3mp.GetContainerItemRefId(oi,ii)
   local iid=byId[key(itemId)]
   if iid and not checked then checked=true;source=M.find(cell,uid,id,pid)end
   if iid then
    quest=quest+1;mask[oi]=mask[oi]or{};mask[oi][ii]=itemId
    if source and source.kind~=0 and source.items[tostring(iid)]then
     req[#req+1]={id=itemId,count=tes3mp.GetContainerItemActionCount(oi,ii),charge=tes3mp.GetContainerItemCharge(oi,ii),enchantmentCharge=tes3mp.GetContainerItemEnchantmentCharge(oi,ii),soul=tes3mp.GetContainerItemSoul(oi,ii)}
    else warnMissing(pid,uid,itemId)end
   else ordinary=ordinary+1 end
  end
  if #req>0 then
   if not inv then inv=clone(p.data.inventory);claims=clone((p.data.customVariables or{}).btwQuestClaims)end
   local got=plan(pid,cell,uid,source,req,inv,claims,delta)
   if got==nil then return decline()end
   total=total+got
  end
 end
 if quest==0 then return end
 if total>0 then
  local drop=rawget(_G,'BTWDropConfirm')
  if drop and drop.RetryQuestCorrection then
   for _,item in ipairs(delta)do if not drop.RetryQuestCorrection(pid,item.refId)then return decline()end end
  end
  if not BTWQuest or not BTWQuest.commitInventoryChange or not BTWQuest.commitInventoryChange(pid,inv,claims,delta)then return decline()end
 end
 if ordinary==0 then return decline()end
 masks[pid]={cell=cell,items=mask}
end
function M.maskedCount(pid,cell,oi,ii)
 local mask=masks[pid];local row=mask and mask.items[oi]
 return mask and key(mask.cell)==key(cell)and row and key(row[ii])==key(tes3mp.GetContainerItemRefId(oi,ii))
end
function M.maskStoredPacket(pid,cell)
 local mask=masks[pid];if not mask or key(mask.cell)~=key(cell)then return end
 for oi,row in pairs(mask.items)do
  for ii in pairs(row)do if M.maskedCount(pid,cell,oi,ii)then tes3mp.SetContainerItemActionCountByIndex(oi,ii,0)end end
 end
end
local function deletedSource(cell,uid,refId)
 local object=cell.data.objectData[uid]
 if object and refId and key(refId)~=key(object.refId)then return nil end
 local owner=object and object.refId or refId
 local source
 for _,candidate in ipairs(M.sources(cell.description,uid))do
  if candidate.kind==0 and byId[key(candidate.owner)]and(not owner or key(owner)==key(candidate.owner))then
   if source then return nil end
   source=candidate
  end
 end
 return source
end
local function clearDeletes(cell,removed)
 local rows={};for _,uid in pairs(cell.data.packets.delete)do if not removed[uid]then rows[#rows+1]=uid end end
 cell.data.packets.delete=rows
 for uid in pairs(removed)do
  local object=cell.data.objectData[uid]
  if object then
   if object.count==0 then object.count=nil end
   if next(object)=='refId'and not next(object,'refId')then cell.data.objectData[uid]=nil end
  end
 end
end
local function restoreFargothRing(cell)
 if key(cell.description)~=fargothRingCell then return false end
 local data=cell.data;local object=data.objectData[fargothRingUid]
 if not object or not isFargothRing(cell.description,fargothRingUid,object.refId)
  or (object.state~=false and object.count~=0) or not deletedSource(cell,fargothRingUid,object.refId)then return false end
 -- CoreScripts stores Enable/Disable separately from Delete. Replay Enable
 -- to visitors whose local cell still has a disabled copy of this reference.
 if object.count==0 then object.count=nil end
 object.state=true
 local rows=data.packets.state or {};data.packets.state=rows
 for _,uid in pairs(rows)do if uid==fargothRingUid then return true end end
 rows[#rows+1]=fargothRingUid
 return true
end
function M.restoreActivatedSource(cell,uid,refId,pid)
 if not byId[key(refId)] or not uid:match('^%d+%-0$')then return end
 for _,deleted in pairs((cell.data.packets or{}).delete or{})do
  if deleted==uid then
   local source=deletedSource(cell,uid,refId)
   if source and near(pid,cell.description,uid,source)then
    clearDeletes(cell,{[uid]=true})
    if cell.QuicksaveToDrive then cell:QuicksaveToDrive()end
   end
   return
  end
 end
end
local function restoreContainerStock(cell)
 local touched=false
 for _,uid in pairs((cell.data.packets or{}).container or{})do
  local object=cell.data.objectData[uid]
  if type(object)=='table'and type(object.inventory)=='table'and uid:match('^%d+%-0$')then
   local source=M.find(cell.description,uid,object.refId)
   -- Only the initial stock of an exact ordinary ESM holder can be repaired.
   -- Script-authored and nearby placements keep their own lifecycle.
   if source and source.kind==1 and not source.scripted and not source.beside then
    local owned={}
    for _,item in pairs(object.inventory)do
     local id=byId[key(item.refId)]
     if id and items.integer(item.count,1,2147483647)then owned[id]=math.min(2147483647,(owned[id]or 0)+item.count)end
    end
    for index,amount in pairs(source.items)do
     local id=tonumber(index);local refId=profile.itemIds[id]
     if refId and byId[key(refId)]and items.integer(amount,1,2147483647)then
      local missing=amount-(owned[id]or 0)
      if missing>0 and add(object.inventory,refId,missing,-1,-1,'')then touched=true end
     end
    end
   end
  end
 end
 return touched
end
function M.wrapCellClass(base)
 if M.wrapped then return end
 local original=base.SaveContainers;assert(type(original)=='function','CoreScripts 0.8.1 SaveContainers missing')
 base.SaveContainers=function(self,pid,...)
  local mask=masks[pid]
  if not mask or key(mask.cell)~=key(self.description)then return original(self,pid,...)end
  local readAction,copy=tes3mp.GetContainerItemActionCount,tes3mp.CopyReceivedObjectListToStore
  tes3mp.GetContainerItemActionCount=function(oi,ii)
   if M.maskedCount(pid,self.description,oi,ii)then return 0 end;return readAction(oi,ii)
  end
  tes3mp.CopyReceivedObjectListToStore=function(...)
   copy(...);M.maskStoredPacket(pid,self.description)
  end
  local ok,result=pcall(original,self,pid,...)
  masks[pid]=nil
  tes3mp.GetContainerItemActionCount=readAction;tes3mp.CopyReceivedObjectListToStore=copy
  if not ok then error(result)end;return result
 end
 local loadInitial=base.LoadInitialCellData
 if loadInitial then
  base.LoadInitialCellData=function(self,...)
   -- Old shared delete packets erased both the local scene reference and the
   -- stock activation permission. Repair exact static identities before load.
   if not repairedCells[self]and BTWQuest then
    local stale={}
    for _,uid in pairs((self.data.packets or{}).delete or{})do
     if deletedSource(self,uid)then stale[uid]=true end
    end
    local restored=restoreFargothRing(self)
    if restoreContainerStock(self)then restored=true end
    if next(stale)then clearDeletes(self,stale);restored=true end
    if restored and self.QuicksaveToDrive then self:QuicksaveToDrive()end
    repairedCells[self]=true
   end
   return loadInitial(self,...)
  end
 end
 M.wrapped=true
end
function M.rejectDisabled(status,pid,cell,objects)
 local gameplay=not(status and status.validDefaultHandler==false)
  and tes3mp.GetObjectListOrigin()==enumerations.packetOrigin.CLIENT_GAMEPLAY
 local removed,blocked=false,false
 for uid,o in pairs(objects or{})do
  if o.state==false then
   if isFargothRing(cell,uid,o.refId)then
    -- Rejected ObjectState packets still reach the stock state-spam handler.
    -- Remove this row so that handler cannot delete it for this visitor.
    objects[uid]=nil;removed=true
   elseif gameplay and not blocked and byId[key(o.refId)]then
    local source=M.find(cell,uid,o.refId)
    blocked=(source and source.kind==0)or uid:match('^%d+%-0$')
   end
  end
 end
 if blocked or (removed and not next(objects))then return decline()end
end
function M.delete(status,pid,cell,objects)
 if status and status.validDefaultHandler==false then return end
 local gameplay=tes3mp.GetObjectListOrigin and tes3mp.GetObjectListOrigin()==enumerations.packetOrigin.CLIENT_GAMEPLAY
 for uid,o in pairs(objects or{})do
  if byId[key(o.refId)]then
   local source=M.find(cell,uid,o.refId)
   if (source and source.kind==0 and (gameplay or not source.scripted or isFargothRing(cell,uid,o.refId)))
    or(gameplay and uid:match('^%d+%-0$'))then return decline()end
  end
 end
end
if customEventHooks then
 customEventHooks.registerValidator('OnObjectActivate',M.activate)
 customEventHooks.registerValidator('OnContainer',M.container)
 customEventHooks.registerHandler('OnContainer',function(_,pid)masks[pid]=nil end)
 customEventHooks.registerValidator('OnObjectDelete',M.delete)
 customEventHooks.registerValidator('OnObjectState',M.rejectDisabled)
 customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)masks[pid]=nil;missingWarnings[pid]=nil;ringDiagnostics[pid]=nil end)
 customEventHooks.registerHandler('OnServerPostInit',function()
  M.wrapCellClass(require('cell.base'))
  -- WeaponMastery can load the ash authority before this module.
  -- Its REMOVE handler must see the protected rows before it saves/sends.
  local rows=customEventHooks.validators and customEventHooks.validators.OnContainer
  if type(rows)=='table'and M.ashContainerValidator then
   local questIndex,ashIndex
   for i,callback in ipairs(rows)do
    if callback==M.container then questIndex=i end
    if callback==M.ashContainerValidator then ashIndex=i end
   end
   if questIndex and ashIndex and ashIndex<questIndex then
    table.remove(rows,questIndex);table.insert(rows,ashIndex,M.container)
   end
  end
 end)
end
return M
