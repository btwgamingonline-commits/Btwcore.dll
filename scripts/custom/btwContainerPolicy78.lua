-- Container deposits only. Native client refuses them BEFORE any move; this
-- validator also rejects forged ADD packets and never filters just the Lua
-- object table (CoreScripts broadcasts the ORIGINAL native packet).
local M={}
function M.IsBox(id)return type(id)=='string'and id:sub(1,4):lower()=='box_'end
local function actor(cell,uid)
 for _,id in pairs(cell.data.packets and cell.data.packets.actorList or{})do if id==uid then return true end end
 return false
end
local function corpse(cell,uid,obj)
 if obj.btwAsh or type(obj.deathState)=='number' and obj.deathState>=0 then return true end
 local stats=obj.stats
 if type(stats)=='table' and (tonumber(stats.healthCurrent) or 1)<=0
    and ((tonumber(stats.healthBase) or 0)>0 or (tonumber(stats.healthModified) or 0)>0) then return true end
 for _,id in pairs(cell.data.packets and cell.data.packets.death or{})do if id==uid then return true end end
 return false
end
local function reject(pid,cell,uids)
 local p=Players and Players[pid]
 if p and p:IsLoggedIn()then
  tes3mp.SendMessage(pid,'Складывать вещи можно только в контейнеры box_.\n',false)
  if p.LoadInventory then p:LoadInventory()end
  if p.LoadEquipment then p:LoadEquipment()end
  if cell and cell.LoadContainers then
   local known={};for _,uid in ipairs(uids)do if cell.data.objectData[uid]and type(cell.data.objectData[uid].inventory)=='table'then known[#known+1]=uid end end
   if #known>0 then cell:LoadContainers(pid,cell.data.objectData,known)end
  end
 end
 local status=customEventHooks.makeEventStatus(false,false);status.btwSecurityBlocked=true;return status
end
function M.Validate(status,pid,name)
 if status.validDefaultHandler==false or status.btwSecurityBlocked then return end
 if tes3mp.GetObjectListAction()~=enumerations.container.ADD then return end
 if tes3mp.GetObjectListOrigin()~=enumerations.packetOrigin.CLIENT_GAMEPLAY then return end
 local p=Players and Players[pid];if not p or not p:IsLoggedIn()then return end
 local cell=LoadedCells and LoadedCells[name];local uids={};local denied=false
 local size=tes3mp.GetObjectListSize();if size<1 or size>256 then return reject(pid,cell,uids)end
 for i=0,size-1 do
  local uid=tes3mp.GetObjectRefNum(i)..'-'..tes3mp.GetObjectMpNum(i);uids[#uids+1]=uid
  local obj=cell and cell.data and cell.data.objectData[uid]
  if not obj or type(obj.refId)~='string'or obj.refId:lower()~=tes3mp.GetObjectRefId(i):lower()then denied=true
  -- Keep NPC services for living actors while protecting all corpse deposits.
  elseif corpse(cell,uid,obj) or (not M.IsBox(obj.refId) and not actor(cell,uid))then denied=true end
 end
 if denied then return reject(pid,cell,uids)end
end
function M.InstallFirst()
 local rows=customEventHooks.validators and customEventHooks.validators.OnContainer
 if type(rows)=='table'then
  for i=#rows,1,-1 do if rows[i]==M.Validate then table.remove(rows,i)end end
  table.insert(rows,1,M.Validate)
 end
end
customEventHooks.registerValidator('OnContainer',M.Validate)
customEventHooks.registerHandler('OnServerPostInit',M.InstallFirst)
M.InstallFirst()
return M
