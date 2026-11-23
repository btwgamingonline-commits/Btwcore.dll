-- Disabled. Preserved script for rollback and old save provenance.
--[====[
-- RC92: this module emits no runtime diagnostics.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
-- RC12.77 Reanimate integration; based on RC12.22 ASH Hotfix1; CoreScripts 0.8.1 SHA 3e397a11eaf7d0d4ff08df4bb9925e67748b4db8.
-- All real loot moves in ONE checked cell snapshot, before network placement.
local Ash = {}
local json = require("dkjson")
local function adjacentHelperPath()
 -- require() resolves scripts from pluginHome, not the process cwd. In 0.8.1
 -- GetModDir() actually returns the DATA directory, so it is not this folder.
 local info=debug and debug.getinfo and debug.getinfo(1,"S")
 local source=info and info.source
 if type(source)~="string" or source:sub(1,1)~="@" then return nil end
 local path=source:sub(2);return (path:match("^(.*[/\\])") or "").."BTWAtomicReplace.exe"
end
local SETTINGS = {enabled=true, delaySeconds=4, requestRetrySeconds=5, tickMilliseconds=1000,migrationsPerTick=2,
 atomicHelperPath=adjacentHelperPath()}
local RECORD_ID = "btw_ash_remains_rc20"
-- Organic=1 forbids normal UI deposits natively; Respawn=2 deliberately absent.
local RECORD = {name="Прах",model="btw\\ashcontainer\\ash_pile.nif",weight=0,flags=1,items={}}
local requests = {}
local pending = {}
local migrations = {}
local fullRequests = {}
local latestRequests = {}
local timerStarted = false
local timerId
local NEVER_LOOT = {
 bound_dagger=true,bound_longsword=true,bound_mace=true,bound_battle_axe=true,
 bound_spear=true,bound_longbow=true,bound_cuirass=true,bound_helm=true,
 bound_boots=true,bound_shield=true,bound_gauntlet_left=true,bound_gauntlet_right=true,
}
local function log(message) tes3mp.LogMessage(enumerations.log.INFO,"[BTWAsh] "..message) end
local function copy(value)
 if type(value)~="table" then return value end
 local result={};for k,v in pairs(value) do result[copy(k)]=copy(v) end;return result
end
local function finite(n) return type(n)=="number" and n==n and n~=math.huge and n~=-math.huge end
local function positiveInteger(n) return finite(n) and n>0 and n<=2147483647 and n==math.floor(n) end
local function insert(array,value)
 for _,v in pairs(array) do if v==value then return end end;array[#array+1]=value
end
local function remove(array,value)
 local out={};for _,v in pairs(array or {}) do if v~=value then out[#out+1]=v end end;return out
end
local function key(cell,uid) return cell.."\n"..uid end
local function watch(description,uid)
 pending[description]=pending[description] or {};pending[description][uid]=true
end
local function validIndex(uid) return type(uid)=="string" and uid:match("^%d+%-%d+$")~=nil end
local function loggedIn(pid) return pid~=nil and Players[pid]~=nil and Players[pid]:IsLoggedIn() end
local function visitor(cell,preferred)
 -- Authority owns the freshest actor inventory. The death sender may be an
 -- observer; use it only if no logged-in authority visits this cell.
 for _,pid in pairs(cell.visitors or {}) do if pid==cell.authority and loggedIn(pid) then return pid end end
 for _,pid in pairs(cell.visitors or {}) do if pid==preferred and loggedIn(pid) then return pid end end
 for _,pid in pairs(cell.visitors or {}) do if loggedIn(pid) then return pid end end
end
-- CoreScripts JSON save truncates its destination and ignores write errors.
-- Checked temp + rename provides process-crash consistency; Lua has no fsync.
-- Windows uses the supplied UTF-8/MoveFileExW helper, never unlink + rename.
-- Non-JSON backends and failed replacement fail closed.
local function u32(n)
 local out={};for i=1,4 do out[i]=string.char(n%256);n=math.floor(n/256) end;return table.concat(out)
end
local function writeChecked(path,content,library)
 local file,err=library.open(path,"wb");if not file then error(err or "open failed") end
 local wrote,e=file:write(content)
 if wrote==false or (library==io and not wrote) then file:close();error(e or "write failed") end
 if library==io then
  local flushed,fe=file:flush();if not flushed then file:close();error(fe or "flush failed") end
  local closed,ce=file:close();if not closed then error(ce or "close failed") end
 else
  -- TES3MP's Windows io2 returns VOID from write/close and has no flush.
  -- Check complete readback instead of mistaking nil for an I/O failure.
  file:close()
  local verify,ve=library.open(path,"rb");if not verify then error(ve or "readback open failed") end
  local actual=verify:read("*all");verify:close()
  if actual~=content then error("snapshot readback mismatch") end
 end
end
local function replaceFile(temporary,target,ioLibrary)
 local windows=(tes3mp.GetOperatingSystemType and tes3mp.GetOperatingSystemType()=="Windows") or package.config:sub(1,1)=="\\"
 if not windows then return os.rename(temporary,target) end
 local helper=SETTINGS.atomicHelperPath
 -- Quote the executable path, including spaces/non-ASCII module directories.
 -- Reject cmd expansion/control characters rather than rejecting those paths.
 if type(helper)~="string" or helper=="" or helper:find('[%c"%%!%^&|<>]') then return nil,"invalid atomic helper path" end
 if #temporary>16384 or #target>16384 then return nil,"snapshot path too long" end
 local requestName="BTW_ash_replace_request.bin"
 -- This fixed ASCII cwd filename needs no io2 Unicode adapter. Standard io
 -- preserves the NUL bytes in little-endian lengths and reports write errors.
 writeChecked(requestName,"BTA1"..u32(#temporary)..u32(#target)..temporary..target,io)
 -- Only the trusted, whitelisted executable path enters the command. File paths
 -- and JSON content stay in the binary request, including Unicode cell names.
 local result,kind,code=os.execute('"'..helper..'"')
 os.remove(requestName)
 if result==0 or (result==true and (code==0 or code==nil)) then return true end
 return nil,"atomic helper failed: "..tostring(result).."/"..tostring(kind).."/"..tostring(code)
end
local function atomicSave(relativeName,data)
 if type(config.dataPath)~="string" or type(relativeName)~="string" then return false end
 local target=config.dataPath.."/"..relativeName
 local temporary=target..".btwash20.tmp"
 local ioLibrary=(jsonInterface and jsonInterface.ioLibrary) or io
 local ok,result=pcall(function()
  local content=json.encode(data,{indent=true})
  writeChecked(temporary,content,ioLibrary)
  local renamed,re=replaceFile(temporary,target,ioLibrary);if not renamed then error(re or "replace failed") end
  return true
 end)
 if not ok or not result then
  os.remove(temporary);os.remove("BTW_ash_replace_request.bin")
  log("No commit for "..relativeName..": "..tostring(result));return false
 end
 return true
end
local function saveCell(cell,data)
 if type(cell.entryFile)~="string" then log("JSON cell required; corpse retained in "..cell.description);return false end
 if not atomicSave("cell/"..cell.entryFile,data) then return false end;cell.hasEntry=true;return true
end
local function protectPersistence(cell)
 if cell.btwAshAtomicPersistence or type(cell.entryFile)~="string" then return end
 cell.btwAshAtomicPersistence=true
 cell.SaveToDrive=function(self) return saveCell(self,self.data) end
 cell.QuicksaveToDrive=cell.SaveToDrive
end
local function commit(cell,data)
 if not saveCell(cell,data) then return false end;cell.data=data;protectPersistence(cell);return true
end
local function ensureRecord()
 local store=RecordStores and RecordStores.container
 if not store or type(store.recordstoreFile)~="string" then log("JSON container store required");return false end
 local r=store.data.permanentRecords[RECORD_ID]
 if r and r.model==RECORD.model and r.flags==1 and r.weight==0 and type(r.items)=="table" and next(r.items)==nil then return true end
 local data=copy(store.data);data.permanentRecords[RECORD_ID]=copy(RECORD)
 if not atomicSave("recordstore/"..store.recordstoreFile,data) then return false end
 store.data=data;store.hasEntry=true;return true
end
local function sendRecord(pid)
 if ensureRecord() then
  local s=RecordStores.container;s:LoadRecords(pid,s.data.permanentRecords,{RECORD_ID});return true
 end;return false
end
local function forVisitors(cell,callback)
 for _,pid in pairs(cell.visitors or {}) do if loggedIn(pid) then callback(pid) end end
end
local function generatedStore(refId)
 local ok,store=pcall(logicHandler.GetRecordStoreByRecordId,refId)
 if not ok or not store or not store.data.generatedRecords[refId] then return nil end
 return store
end
local function ensureLootLinks(cell,inventory)
 local changed={}
 for _,item in pairs(inventory) do
  if logicHandler.IsGeneratedRecord(item.refId) then
   local store=generatedStore(item.refId)
   if not store or type(store.recordstoreFile)~="string" then log("Missing generated loot record "..item.refId);return false end
   local data=changed[store] or copy(store.data);changed[store]=data
   data.recordLinks[item.refId]=data.recordLinks[item.refId] or {}
   local links=data.recordLinks[item.refId];links.cells=links.cells or {};insert(links.cells,cell.description)
  end
 end
 -- Save dependencies first. Failure can leave a harmless record retention link,
 -- but never a loot reference whose generated base record was garbage-collected.
 for store,data in pairs(changed) do
  if not atomicSave("recordstore/"..store.recordstoreFile,data) then return false end
  store.data=data
 end
 return true
end
local function sendLootRecords(cell,uid,pid)
 local object=cell.data.objectData[uid];local perType={}
 for _,item in pairs(object.inventory or {}) do
  if logicHandler.IsGeneratedRecord(item.refId) then
   local store=generatedStore(item.refId);if not store then return false end
   perType[store.storeType]=perType[store.storeType] or {};insert(perType[store.storeType],item.refId)
  end
 end
 for _,types in ipairs(config.recordStoreLoadOrder) do
  for _,storeType in ipairs(types) do
   local ids=perType[storeType]
   if ids then
    local store=RecordStores[storeType]
    -- Actual CoreScripts method loads generated enchantments before weapons.
    store:LoadGeneratedRecords(pid,store.data.generatedRecords,ids)
   end
  end
 end
 return true
end
local function sendAsh(cell,uid)
 forVisitors(cell,function(pid)
  if sendRecord(pid) and sendLootRecords(cell,uid,pid) then
   cell:LoadObjectsPlaced(pid,cell.data.objectData,{uid});cell:LoadContainers(pid,cell.data.objectData,{uid})
  end
 end)
end
local function isDead(cell,uid,object)
 if not object then return false end
 if object.btwAsh and object.btwAsh.phase then return true end
 if tonumber(object.deathState) and tonumber(object.deathState)>0 then return true end
 for _,id in pairs(cell.data.packets.death or {}) do if id==uid then return true end end;return false
end
local function playerActor(uid,object)
 return uid=="0-0" or object.isPlayer==true or object.playerName~=nil or object.pid~=nil or string.lower(object.refId or "")=="player"
end
local function protectedRemains(cell,uid,object)
 if not object then return false end
 -- Existing transactions and ash stay protected when new conversion is off.
 -- Ordinary corpses must remain lootable when the module is disabled.
 if object.btwAsh then return true end
 return SETTINGS.enabled and not playerActor(uid,object) and object.summon==nil and isDead(cell,uid,object)
end
local function validLocation(location)
 if type(location)~="table" then return false end
 for _,axis in ipairs({"posX","posY","posZ","rotX","rotY","rotZ"}) do if not finite(location[axis]) then return false end end;return true
end
local function cachedActorLocation(cell,uid)
 -- SaveActorList/SaveActorDeath do not save positions in CoreScripts 0.8.1.
 -- Read the target in this cell's native cache, never the player or another UID.
 local ok,location=pcall(function()
  tes3mp.ReadCellActorList(cell.description)
  for i=0,tes3mp.GetActorListSize()-1 do
   local index=tes3mp.GetActorRefNum(i).."-"..tes3mp.GetActorMpNum(i)
   if index==uid and tes3mp.DoesActorHavePosition(i)==true then
    local current={posX=tes3mp.GetActorPosX(i),posY=tes3mp.GetActorPosY(i),posZ=tes3mp.GetActorPosZ(i),
     rotX=tes3mp.GetActorRotX(i),rotY=tes3mp.GetActorRotY(i),rotZ=tes3mp.GetActorRotZ(i)}
    if validLocation(current) then return current end
   end
  end
 end)
 -- ReadCellActorList switches the native actor reader. Restore even on failure,
 -- so later custom handlers still see the original received actor packet.
 local restored,err=pcall(tes3mp.ReadReceivedActorList)
 if not ok or not restored then log("Actor position read failed for "..uid..": "..tostring(ok and err or location));return nil end
 return location
end
local function sameLocation(a,b)
 if not validLocation(a) then return false end
 for _,axis in ipairs({"posX","posY","posZ","rotX","rotY","rotZ"}) do if a[axis]~=b[axis] then return false end end;return true
end
local function requestInventory(cell,uid,preferred)
 local pid=visitor(cell,preferred);if not pid then return end
 local id=key(cell.description,uid);local old=requests[id]
 if old and old.player==Players[pid] and os.time()-old.at<SETTINGS.requestRetrySeconds then return end
 requests[id]={pid=pid,player=Players[pid],at=os.time()};cell:RequestContainers(pid,{uid})
end
local function reserveIndex()
 if not WorldInstance or type(WorldInstance.coreVariablesFile)~="string" then return nil end
 local n=WorldInstance:GetCurrentMpNum();if not finite(n) or n<0 or n>=2147483646 then return nil end
 local vars=copy(WorldInstance.coreVariables);vars.currentMpNum=n+1
 if not atomicSave("world/"..WorldInstance.coreVariablesFile,vars) then return nil end
 WorldInstance.coreVariables=vars;tes3mp.SetCurrentMpNum(n+1);return "0-"..tostring(n+1)
end
local function canonical(item)
 if type(item)~="table" or type(item.refId)~="string" or item.refId=="" or not positiveInteger(item.count) then return nil end
 local charge=item.charge or -1;local ec=item.enchantmentCharge or -1;local soul=item.soul or ""
 if not finite(charge) or not finite(ec) or type(soul)~="string" then return nil end
 return {refId=item.refId,count=item.count,charge=charge,enchantmentCharge=ec,soul=soul}
end
local function sameItem(a,b)
 -- Match the exact native REMOVE identity (IDs/souls are case-insensitive,
 -- charge and enchantmentCharge are compared without CoreScripts' flooring).
 return string.lower(a.refId)==string.lower(b.refId) and a.charge==b.charge and
  a.enchantmentCharge==b.enchantmentCharge and string.lower(a.soul)==string.lower(b.soul)
end
local function coalesce(inventory)
 local out={}
 for _,item in pairs(inventory) do
  local exact=canonical(item);if not exact then return nil end
  local found=false
  for _,existing in ipairs(out) do
   if sameItem(existing,exact) then
    local total=existing.count+exact.count;if not positiveInteger(total) then return nil end
    existing.count=total;found=true;break
   end
  end
  if not found then out[#out+1]=exact end
 end
 return out
end
local function convert(cell,uid)
 local source=cell.data.objectData[uid];local meta=source and source.btwAsh
 if not meta or meta.phase~="ready" or source.btwReanimateSource73 then return false end
 local current=cachedActorLocation(cell,uid)
 if current and not sameLocation(source.location,current) then
  local positioned=copy(cell.data);positioned.objectData[uid].location=current;insert(positioned.packets.position,uid)
  -- Persist the exact cached position before reserving/placing a loot container.
  if not commit(cell,positioned) then return false end;source=cell.data.objectData[uid]
 end
 if not validLocation(source.location) then return false end
 if not ensureRecord() then return false end
 local inventory={}
 for _,item in pairs(source.inventory or {}) do
  local exact=canonical(item);if not exact then log("Invalid loot, retaining "..uid);return false end
  if not NEVER_LOOT[string.lower(exact.refId)] then inventory[#inventory+1]=exact end
 end
 inventory=coalesce(inventory);if not inventory then log("Invalid aggregate loot, retaining "..uid);return false end
 if not ensureLootLinks(cell,inventory) then return false end
 local ashIndex=reserveIndex();if not ashIndex then return false end
 local data=copy(cell.data);local location=copy(source.location);location.rotX=0;location.rotY=0
 data.objectData[ashIndex]={refId=RECORD_ID,count=1,charge=-1,enchantmentCharge=-1,soul="",droppedByPlayer=false,
  originalRefId=source.originalRefId or source.refId,btwActorOrigin98=copy(source.btwActorOrigin98),
  location=location,inventory=inventory,equipment=copy(source.equipment or {}),btwAsh={isAsh=true,source=uid,sourceCell=cell.description,createdAt=os.time(),
   sourceRefId=source.originalRefId or source.refId,sourceDeath=source.deathState,sourceReanimated=source.btwReanimate73~=nil}}
 local corpse=data.objectData[uid];corpse.inventory={};corpse.equipment={};corpse.btwAsh.phase="converted";corpse.btwAsh.ashIndex=ashIndex
 insert(data.packets.place,ashIndex);insert(data.packets.container,ashIndex);insert(data.packets.container,uid);insert(data.packets.equipment,uid)
 -- Generated loot already has a record-store link to this same cell.
 for _,item in ipairs(inventory) do
  if logicHandler.IsGeneratedRecord(item.refId) then
   local store=generatedStore(item.refId)
   if store then
    data.recordLinks=data.recordLinks or {};data.recordLinks[store.storeType]=data.recordLinks[store.storeType] or {}
    local links=data.recordLinks[store.storeType];links[item.refId]=links[item.refId] or {};insert(links[item.refId],ashIndex)
   end
  end
 end
 if not commit(cell,data) then return false end
 requests[key(cell.description,uid)]=nil
 forVisitors(cell,function(pid) cell:LoadActorEquipment(pid,cell.data.objectData,{uid});cell:LoadContainers(pid,cell.data.objectData,{uid}) end)
 sendAsh(cell,ashIndex);log("Committed "..uid.." -> "..ashIndex..", loot stacks="..#inventory);return true
end
local function tombstone(data,uid,refId,ashIndex,sourceCell)
 local old=data.objectData[uid]or{}
 for p,array in pairs(data.packets) do data.packets[p]=remove(array,uid) end
 data.objectData[uid]={refId=refId,originalRefId=old.originalRefId or refId,
  btwActorOrigin98=copy(old.btwActorOrigin98),btwRespawn98=copy(old.btwRespawn98),
  btwAsh={phase="deleted",sourceRefId=old.originalRefId or refId,sourceCell=sourceCell,ashIndex=ashIndex}};insert(data.packets.delete,uid)
end
local function finalize(cell,uid)
 local corpse=cell.data.objectData[uid];local meta=corpse and corpse.btwAsh
 if not meta or meta.phase~="converted" or corpse.btwReanimateSource73 or os.time()<(meta.notBefore or 0) then return false end
 local ash=cell.data.objectData[meta.ashIndex]
 if not ash or not ash.btwAsh or not ash.btwAsh.isAsh or type(ash.inventory)~="table" then log("Missing ash; refusing delete "..uid);return false end
 -- Migrated native refs must stay deleted in both current and original cells.
 local originalDescription=corpse.cellChangeFrom
 if type(originalDescription)=="string" and originalDescription~=cell.description then
  local temporary=LoadedCells[originalDescription]==nil;if temporary then logicHandler.LoadCell(originalDescription) end
  local original=LoadedCells[originalDescription];if not original then return false end
  local od=copy(original.data);tombstone(od,uid,corpse.refId,meta.ashIndex,cell.description);local saved=commit(original,od)
  if temporary then logicHandler.UnloadCell(originalDescription) end;if not saved then return false end
 end
 local data=copy(cell.data);tombstone(data,uid,corpse.refId,meta.ashIndex,cell.description)
 if not commit(cell,data) then return false end
 cell.unusableContainerUniqueIndexes=remove(cell.unusableContainerUniqueIndexes,uid)
 forVisitors(cell,function(pid) cell:LoadObjectsDeleted(pid,cell.data.objectData,{uid}) end)
 log("Permanent deletion "..uid);return true
end
local function processActorDeath(pid,cellDescription,uid)
 if not SETTINGS.enabled then return false end
 local cell=LoadedCells[cellDescription];local object=cell and cell.data.objectData[uid]
 if not object or not validIndex(uid) or playerActor(uid,object) or object.summon~=nil or object.btwReanimateSource73 or object.btwReanimate73 and object.btwReanimate73.phase~="expired" or not isDead(cell,uid,object) or object.btwAsh then return false end
 -- RC12.19 already moved loot to loose world items. Never request native
 -- defaults again for that corpse: transfer only its saved remaining inventory.
 if object.betterCombatLooseGearProcessed==true and type(object.inventory)~="table" then
  log("Legacy scatter lacks saved inventory; leaving corpse "..uid);return false
 end
 local data=copy(cell.data)
 data.objectData[uid].originalRefId=object.originalRefId or object.refId
 local legacy=object.betterCombatLooseGearProcessed==true
 local current=cachedActorLocation(cell,uid)
 if current then data.objectData[uid].location=current;insert(data.packets.position,uid) end
 -- os.time has whole-second precision: +1 prevents a nearly one-second-short
 -- deadline. Default delay=4 guarantees >=4 seconds (normally 4..5 at poll).
 data.objectData[uid].btwAsh={phase=legacy and "ready" or "waiting",notBefore=os.time()+SETTINGS.delaySeconds+1}
 if not commit(cell,data) then return false end
 watch(cellDescription,uid)
 if legacy then convert(cell,uid) else requestInventory(cell,uid,pid) end
 return true
end
local function reject(pid,message)
 if loggedIn(pid) then Players[pid]:Message(message.."\n") end;return customEventHooks.makeEventStatus(false,false)
end
local function completeRequest(cell,pid,seen,full)
 local latest=latestRequests[cell.description]
 if latest and latest.pid==pid and latest.player==Players[pid] then
  local matches=latest.indices~=nil
  if latest.indices then for _,uid in pairs(latest.indices) do if not seen[uid] then matches=false end end
  else matches=full end
  if matches then cell.isRequestingContainerData=false;cell.containerRequestPid=nil;latestRequests[cell.description]=nil end
 end
 if full then fullRequests[cell.description]=nil end
end
local function rawItem(i,j)
 return canonical({refId=tes3mp.GetContainerItemRefId(i,j),count=tes3mp.GetContainerItemCount(i,j),
  charge=tes3mp.GetContainerItemCharge(i,j),enchantmentCharge=tes3mp.GetContainerItemEnchantmentCharge(i,j),soul=tes3mp.GetContainerItemSoul(i,j)})
end
local function validateContainer(status,pid,description,objects)
 if not status.validDefaultHandler then return end
 local cell=LoadedCells[description];if not cell then return end
 local size=tes3mp.GetObjectListSize();local protected={};local seen={}
 for i=0,size-1 do
  local uid=tes3mp.GetObjectRefNum(i).."-"..tes3mp.GetObjectMpNum(i);local object=cell.data.objectData[uid]
  if protectedRemains(cell,uid,object) then
   if seen[uid] then return reject(pid,"Повтор контейнера в пакете запрещён.") end;seen[uid]=true
   if tes3mp.GetObjectRefId(i)~=object.refId then return reject(pid,"Неверный контейнер праха.") end
   protected[#protected+1]={i=i,uid=uid,object=object}
  elseif string.lower(tes3mp.GetObjectRefId(i))==RECORD_ID then return reject(pid,"Неизвестный контейнер праха.") end
 end
 if #protected==0 then return end
 for _,entry in ipairs(protected) do
  if entry.object.btwReanimateSource73 then return reject(pid,"Останки используются для воскрешения.") end
 end
 local action=tes3mp.GetObjectListAction();local sub=tes3mp.GetObjectListContainerSubAction()
 if action==enumerations.container.SET and sub==enumerations.containerSub.REPLY_TO_REQUEST then
  local full=fullRequests[description]
  if full and full.pid==pid and full.player==Players[pid] then
   -- A legitimate full-cell request can include persistent ash. Never accept
   -- its client-provided contents. Capture ordinary containers, preserve ash /
   -- legacy scatter / already-transferred bodies, then resync authoritative SET.
   local data=copy(cell.data);local received={};local ready={};local resync={}
   for i=0,size-1 do
    local uid=tes3mp.GetObjectRefNum(i).."-"..tes3mp.GetObjectMpNum(i)
    local refId=tes3mp.GetObjectRefId(i)
    if received[uid] then return reject(pid,"Повтор контейнера в полном ответе.") end;received[uid]=true
    local object=data.objectData[uid];local meta=object and object.btwAsh
    local preserve=(object and object.btwReanimateSource73~=nil) or meta and (meta.isAsh or meta.phase=="converted" or meta.phase=="deleted" or meta.phase=="ready")
    if object and object.betterCombatLooseGearProcessed==true then preserve=true end
    if meta and meta.phase=="waiting" then
     local requested=requests[key(description,uid)]
     if not requested or requested.pid~=pid or requested.player~=Players[pid] then preserve=true end
    end
    if not preserve then
     local inventory={}
     for j=0,tes3mp.GetContainerChangesSize(i)-1 do
      local exact=rawItem(i,j);if not exact then return reject(pid,"Неверный инвентарь в полном ответе.") end
      inventory[#inventory+1]=exact
     end
     inventory=coalesce(inventory);if not inventory or not ensureLootLinks(cell,inventory) then return reject(pid,"Не удалось сохранить полный инвентарь.") end
     object=object or {refId=refId};data.objectData[uid]=object;object.inventory=inventory
     insert(data.packets.container,uid)
     for _,item in ipairs(inventory) do
      if logicHandler.IsGeneratedRecord(item.refId) then
       local store=generatedStore(item.refId)
       data.recordLinks=data.recordLinks or {};data.recordLinks[store.storeType]=data.recordLinks[store.storeType] or {}
       local links=data.recordLinks[store.storeType];links[item.refId]=links[item.refId] or {};insert(links[item.refId],uid)
      end
     end
     if meta and meta.phase=="waiting" then object.btwAsh.phase="ready";ready[#ready+1]=uid end
    end
    if object and type(object.inventory)=="table" and not (meta and meta.phase=="deleted") then resync[#resync+1]=uid end
   end
   data.loadState.hasFullContainerData=true
   if not commit(cell,data) then return reject(pid,"Не удалось сохранить полный ответ клетки.") end
   completeRequest(cell,pid,received,true)
   for _,uid in ipairs(ready) do requests[key(description,uid)]=nil;convert(cell,uid);finalize(cell,uid) end
   local activeResync={}
   for _,uid in ipairs(resync) do
    local current=cell.data.objectData[uid]
    if current and type(current.inventory)=="table" and not (current.btwAsh and current.btwAsh.phase=="deleted") then
     activeResync[#activeResync+1]=uid
    end
   end
   forVisitors(cell,function(visitorPid)
    local canSend=true
    for _,uid in ipairs(activeResync) do if not sendLootRecords(cell,uid,visitorPid) then canSend=false end end
    if canSend and #activeResync>0 then cell:LoadContainers(visitorPid,cell.data.objectData,activeResync) end
   end)
   return customEventHooks.makeEventStatus(false,false)
  end
  if #protected~=size then return reject(pid,"Смешанный ответ контейнеров запрещён.") end
  local data=copy(cell.data)
  for _,entry in ipairs(protected) do
   local meta=entry.object.btwAsh;local request=requests[key(description,entry.uid)]
   if not meta or meta.phase~="waiting" or not request or request.pid~=pid or request.player~=Players[pid] then return reject(pid,"Прах не принимает изменение содержимого.") end
   local inventory={}
   for j=0,tes3mp.GetContainerChangesSize(entry.i)-1 do
    local exact=rawItem(entry.i,j);if not exact then return reject(pid,"Неверный состав инвентаря.") end
    inventory[#inventory+1]=exact
   end
   inventory=coalesce(inventory);if not inventory then return reject(pid,"Неверный общий размер предметов.") end
   if not ensureLootLinks(cell,inventory) then return reject(pid,"Не найден базовый предмет праха.") end
   data.objectData[entry.uid].inventory=inventory
   data.objectData[entry.uid].btwAsh.phase="ready"
   insert(data.packets.container,entry.uid)
   for _,item in ipairs(inventory) do
    if logicHandler.IsGeneratedRecord(item.refId) then
     local store=generatedStore(item.refId)
     data.recordLinks=data.recordLinks or {};data.recordLinks[store.storeType]=data.recordLinks[store.storeType] or {}
     local links=data.recordLinks[store.storeType];links[item.refId]=links[item.refId] or {};insert(links[item.refId],entry.uid)
    end
   end
  end
  if not commit(cell,data) then return reject(pid,"Не удалось сохранить содержимое останков.") end
  completeRequest(cell,pid,seen,false)
  for _,entry in ipairs(protected) do
   requests[key(description,entry.uid)]=nil;convert(cell,entry.uid);finalize(cell,entry.uid)
  end
  -- Consume the initial reply ourselves: the stock SaveContainers sends first,
  -- saves later and may broadcast unknown generated loot before its records.
  return customEventHooks.makeEventStatus(false,false)
 end
 if action~=enumerations.container.REMOVE or (sub~=enumerations.containerSub.DRAG and sub~=enumerations.containerSub.TAKE_ALL) or #protected~=size then
  return reject(pid,"В останки нельзя складывать предметы.")
 end
 local data=copy(cell.data)
 for _,entry in ipairs(protected) do
  if not entry.object.btwAsh or not entry.object.btwAsh.isAsh then return reject(pid,"Подождите завершения превращения в прах.") end
  local inventory=data.objectData[entry.uid].inventory;if type(inventory)~="table" then return reject(pid,"Содержимое праха ещё не синхронизировано.") end
  for j=0,tes3mp.GetContainerChangesSize(entry.i)-1 do
   local wanted=rawItem(entry.i,j);local amount=tes3mp.GetContainerItemActionCount(entry.i,j)
   local pickups=BTWQuest and BTWQuest.pickups
   if pickups and pickups.maskedCount and pickups.maskedCount(pid,description,entry.i,j)then
    amount=0 -- BTWQuest already persisted the personal grant for this row.
   elseif not wanted or not positiveInteger(amount) or amount>wanted.count then return reject(pid,"Неверное количество предметов.") end
   local remaining=amount
   for itemKey,item in pairs(inventory) do
    local exact=canonical(item)
    if exact and sameItem(exact,wanted) and remaining>0 then
     local take=math.min(item.count,remaining);item.count=item.count-take;remaining=remaining-take;if item.count==0 then inventory[itemKey]=nil end
    end
   end
   if remaining~=0 then return reject(pid,"Этот предмет уже забрали или количество неверно.") end
  end
  local compact={};for _,item in pairs(inventory) do compact[#compact+1]=item end;data.objectData[entry.uid].inventory=compact
 end
 if not commit(cell,data) then return reject(pid,"Не удалось сохранить прах; повторите позже.") end
 tes3mp.CopyReceivedObjectListToStore()
 local pickups=BTWQuest and BTWQuest.pickups
 if pickups and pickups.maskStoredPacket then pickups.maskStoredPacket(pid,description)end
 tes3mp.SendContainer(true,false)
 return customEventHooks.makeEventStatus(false,false) -- handled once, already saved.
end
customEventHooks.registerHandler("OnActorDeath",function(status,pid,description,actors)
 if status.validDefaultHandler then for uid,_ in pairs(actors or {}) do processActorDeath(pid,description,uid) end end
end)
Ash.ValidateContainer=validateContainer
customEventHooks.registerValidator("OnContainer",validateContainer)
customEventHooks.registerValidator("OnObjectActivate",function(status,pid,description,objects)
 if not status.validDefaultHandler then return end;local cell=LoadedCells[description];if not cell then return end
 for uid,packet in pairs(objects or {}) do
  local object=cell.data.objectData[packet.uniqueIndex or uid]
  if protectedRemains(cell,packet.uniqueIndex or uid,object) and not (object.btwAsh and object.btwAsh.isAsh) then return reject(pid,"Подождите появления праха.") end
 end
end)
local function protectObjects(status,pid,description,objects)
 if not status.validDefaultHandler then return end;local cell=LoadedCells[description];if not cell then return end
 for uid,packet in pairs(objects or {}) do
  local object=cell.data.objectData[packet.uniqueIndex or uid]
  if string.lower(packet.refId or "")==RECORD_ID or (object and object.btwAsh) then return reject(pid,"Защищённые останки нельзя изменять этим пакетом.") end
 end
end
for _,event in ipairs({"OnObjectDelete","OnObjectPlace","OnObjectSpawn","OnObjectState","OnObjectScale","OnObjectMove","OnObjectRotate"}) do customEventHooks.registerValidator(event,protectObjects) end
for _,event in ipairs({"OnActorList","OnActorEquipment","OnActorSpellsActive","OnActorDeath"}) do
 local callbackEvent=event
 customEventHooks.registerValidator(event,function(status,pid,description,actors)
  if not status.validDefaultHandler then return end;local cell=LoadedCells[description];if not cell then return end
  for uid,_ in pairs(actors or {}) do
   local object=cell.data.objectData[uid]
   if object and object.btwAsh and
    (callbackEvent=="OnActorDeath" or object.btwAsh.phase=="deleted" or object.btwAsh.phase=="converted") then actors[uid]=nil end
  end
 end)
end
-- CoreScripts exposes NO actors argument for these two callbacks. Inspect raw
-- actor list rather than registering a silently ineffective table validator.
for _,event in ipairs({"OnActorCellChange","OnActorAI"}) do
 customEventHooks.registerValidator(event,function(status,pid,description)
  if not status.validDefaultHandler then return end
  local cell=LoadedCells[description];if not cell then return end
  tes3mp.ReadReceivedActorList()
  for i=0,tes3mp.GetActorListSize()-1 do
   local uid=tes3mp.GetActorRefNum(i).."-"..tes3mp.GetActorMpNum(i)
   local object=cell.data.objectData[uid]
   if object and object.btwAsh then return customEventHooks.makeEventStatus(false,false) end
  end
 end)
end
function Ash.tick()
 if not SETTINGS.enabled then return end
 for description in pairs(latestRequests) do
  if not LoadedCells[description] then latestRequests[description]=nil;fullRequests[description]=nil end
 end
 -- Old saved corpses are migrated at a bounded rate, avoiding a burst of whole
 -- cell JSON snapshots when a heavily populated cell is first loaded.
 local budget=SETTINGS.migrationsPerTick
 for description,indexes in pairs(migrations) do
  local cell=LoadedCells[description]
  if not cell then migrations[description]=nil
  else
   for uid,_ in pairs(indexes) do
    local object=cell.data.objectData[uid]
    if not object or object.btwAsh or playerActor(uid,object) or object.summon~=nil or object.btwReanimateSource73 or object.btwReanimate73 and object.btwReanimate73.phase~="expired" or not isDead(cell,uid,object) then indexes[uid]=nil
    elseif budget>0 then
     budget=budget-1
     if processActorDeath(visitor(cell),description,uid) then indexes[uid]=nil end
    end
   end
   if next(indexes)==nil then migrations[description]=nil end
  end
 end
 -- Iterate active transactions only. Persistent ash/tombstones incur no poll.
 for description,indexes in pairs(pending) do
  local cell=LoadedCells[description]
  if not cell then
   for uid,_ in pairs(indexes) do requests[key(description,uid)]=nil end
   pending[description]=nil
  else for uid,_ in pairs(indexes) do
   local object=cell.data.objectData[uid];local meta=object and object.btwAsh
   if object and object.btwReanimateSource73 then indexes[uid]=nil;requests[key(description,uid)]=nil
   elseif meta and meta.phase=="waiting" then requestInventory(cell,uid)
   elseif meta and meta.phase=="ready" then convert(cell,uid);finalize(cell,uid)
   elseif meta and meta.phase=="converted" then finalize(cell,uid) end
   local current=cell.data.objectData[uid]
   local phase=current and current.btwAsh and current.btwAsh.phase
   if phase~="waiting" and phase~="ready" and phase~="converted" then indexes[uid]=nil;requests[key(description,uid)]=nil end
  end
  if next(indexes)==nil then pending[description]=nil end
  end
 end
end
local function schedule()
 -- Native TimerAPI retains ended timers in its map. Reuse the same timer as
 -- CoreScripts UpdateTime does; never insert a timer while Tick iterates it.
 if timerId~=nil then tes3mp.RestartTimer(timerId,SETTINGS.tickMilliseconds)
 else timerId=tes3mp.CreateTimer("BTWAshRemainsTick",SETTINGS.tickMilliseconds);tes3mp.StartTimer(timerId) end
end
local function safeTick()
 local ok,err=pcall(Ash.tick)
 if not ok then log("Tick failed; transactions retained for retry: "..tostring(err)) end
 return ok
end
function BTWAshRemainsTick() safeTick();schedule() end
customEventHooks.registerHandler("OnServerInit",function(status)
 if status.validDefaultHandler then ensureRecord();if not timerStarted then timerStarted=true;schedule() end end
end)
customEventHooks.registerHandler("OnPlayerConnect",function(status,pid) if status.validDefaultHandler then sendRecord(pid) end end)
-- Observe the REAL CoreScripts request kind before its cell-global flags are
-- overwritten by another targeted request. This wrapper delegates unchanged.
local BaseCell=require("cell.base")
BaseCell.btwAshRequestObserver=function(cell,pid,indices)
 latestRequests[cell.description]={pid=pid,player=Players[pid],indices=copy(indices)}
 if indices==nil then fullRequests[cell.description]={pid=pid,player=Players[pid]} end
end
if not BaseCell.btwAshOriginalRequestContainers then
 BaseCell.btwAshOriginalRequestContainers=BaseCell.RequestContainers
 BaseCell.RequestContainers=function(cell,pid,indices)
  if BaseCell.btwAshRequestObserver then BaseCell.btwAshRequestObserver(cell,pid,indices) end
  return BaseCell.btwAshOriginalRequestContainers(cell,pid,indices)
 end
end
customEventHooks.registerHandler("OnContainer",function(status,pid,description)
 -- Pure ordinary replies still use CoreScripts; retire only the bookkeeping
 -- token after that standard handler has saved them.
 if status.validDefaultHandler and tes3mp.GetObjectListAction()==enumerations.container.SET and
  tes3mp.GetObjectListContainerSubAction()==enumerations.containerSub.REPLY_TO_REQUEST then
  local full=fullRequests[description]
  if full and full.pid==pid and full.player==Players[pid] then fullRequests[description]=nil end
 end
end)
customEventHooks.registerHandler("OnCellLoad",function(status,pid,description)
 if not status.validDefaultHandler then return end;local cell=LoadedCells[description];if not cell then return end
 -- One scan on load rehydrates pending transactions after unload/restart.
 for uid,object in pairs(cell.data.objectData) do
  local meta=object.btwAsh
  if meta then
   protectPersistence(cell)
   if meta.phase=="waiting" or meta.phase=="ready" or meta.phase=="converted" then watch(description,uid) end
  elseif validIndex(uid) and not playerActor(uid,object) and object.summon==nil and not object.btwReanimateSource73 and not(object.btwReanimate73 and object.btwReanimate73.phase~="expired") and isDead(cell,uid,object) then
   if object.betterCombatLooseGearProcessed==true and type(object.inventory)~="table" then
    log("Legacy scatter lacks saved inventory; migration retained "..uid)
   else migrations[description]=migrations[description] or {};migrations[description][uid]=true end
  end
 end
 sendRecord(pid);safeTick()
end)
-- Durable provenance bridge. Old RC22 ash resolves its existing tombstone;
-- no client-provided base record, inventory or count can enter this bridge.
function Ash.ResumeReanimate77(cell,uid)
 local o=cell and cell.data and cell.data.objectData[uid];local m=o and o.btwAsh
 if m and (m.phase=="waiting" or m.phase=="ready" or m.phase=="converted") and not o.btwReanimateSource73 then watch(cell.description,uid) end
end
function Ash.ReanimateSource77(cell,uid)
 local o=cell and cell.data and cell.data.objectData and cell.data.objectData[uid]
 local m=o and o.btwAsh
 if not m or not m.isAsh or m.phase=="deleted" or m.phase=="retired" or m.sourceReanimated or o.btwReanimateSource73 or type(o.inventory)~="table" then return nil end
 local origin=Ash.OriginalActor98(cell,uid)
 local id=origin and origin.refId
 if type(id)~="string" or id=="" or #id>192 or id:lower():find("_btw_reanimate73",1,true) then return nil end
 return {refId=id,inventory=o.inventory,equipment=o.equipment or {},location=o.location,deathState=m.sourceDeath or 38}
end
-- Server-only provenance. The visible ash keeps its container refId; consumers
-- receive the original NPC/CREA record without guessing it from the ash model.
function Ash.OriginalActor98(cell,uid)
 local objects=cell and cell.data and cell.data.objectData;local o=objects and objects[uid]
 if type(o)~="table" then return nil end
 local m=o.btwAsh;local source=m and m.isAsh and objects[m.source]or o
 local origin=o.btwActorOrigin98 or source and source.btwActorOrigin98
 local id=o.originalRefId or m and m.sourceRefId or source and(source.originalRefId or source.refId)
 if type(id)~="string" or id=="" or #id>192 or id:lower()==RECORD_ID or id:lower():find("_btw_reanimate73",1,true)then return nil end
 return {refId=id,source=m and m.isAsh and m.source or uid,cell=cell.description,
  initialCell=origin and origin.cell or cell.description,initialLocation=copy(origin and origin.location or o.location),location=copy(o.location)}
end
function Ash.RespawnBusy98(cell,uid)
 local o=cell and cell.data and cell.data.objectData[uid];local m=o and o.btwAsh
 local ash=m and m.ashIndex and cell.data.objectData[m.ashIndex]or o
 for _,source in ipairs({o or false,ash or false})do
  local claim=source and source.btwReanimateSource73
  if claim then
   local born=cell.data.objectData[claim.uid]
   if not born then for _,c in pairs(LoadedCells or{})do born=c.data and c.data.objectData and c.data.objectData[claim.uid];if born then break end end end
   local d=born and born.btwReanimate73
   if not d or d.phase=="raising"or d.phase=="active"then return true end
  end
 end
 return false
end
function Ash.RetireForRespawn98(cell,uid,newUid)
 local o=cell and cell.data and cell.data.objectData[uid];if not o or Ash.RespawnBusy98(cell,uid)then return false end
 local data=copy(cell.data);local ashUid=o.btwAsh and o.btwAsh.ashIndex
 local deleted={};local packetObjects={}
 for _,id in ipairs({uid,ashUid or false})do
  if id and data.objectData[id]then
   local obj=data.objectData[id];packetObjects[id]=copy(obj);deleted[#deleted+1]=id
   for name,list in pairs(data.packets or{})do data.packets[name]=remove(list,id)end
   if id:match('^0%-')then data.objectData[id]=nil
   else data.objectData[id]={refId=obj.refId,originalRefId=obj.originalRefId or obj.refId,
     btwActorOrigin98=copy(obj.btwActorOrigin98),btwRespawn98={phase='complete',newUid=newUid}}
    insert(data.packets.delete,id)
   end
  end
 end
 if not commit(cell,data)then return false end
 forVisitors(cell,function(pid)if #deleted>0 then cell:LoadObjectsDeleted(pid,packetObjects,deleted)end end)
 return true
end
Ash.Commit98=commit
Ash.settings=SETTINGS;Ash.recordId=RECORD_ID;Ash.processActorDeath=processActorDeath;Ash.validateContainer=validateContainer
return Ash
]====]
