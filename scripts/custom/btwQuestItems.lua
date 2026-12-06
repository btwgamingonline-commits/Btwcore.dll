-- BTWQuest 0.7.2. No lfs. Only committed server inventory owns a drop debit.
local profile=require('custom.btwQuestItemsProfile')
local policy=require('custom.btwQuestPolicyProfile')
local M={version='0.7.2',policyVersion=702};local counts={}
function M.key(s)if type(s)~='string'then return nil end;return(s:gsub('[A-Z]',function(c)return string.char(c:byte()+32)end))end
local key=M.key
function M.integer(n,a,b)return type(n)=='number'and n==math.floor(n)and n>=a and n<=b end
local integer=M.integer
local dropPolicy78=require('custom.btwQuestDropPolicy78')
function M.isQuestItem(id)return dropPolicy78.IsQuestItem(id)end
function M.getItemCount()return #policy.itemIds end
function M.getValue(id)if M.isQuestItem(id)then return 0 end end
function M.refresh(pid)
 local p=Players and Players[pid];if not p or not p.data or type(p.data.inventory)~='table'then counts[pid]=nil;return false end
 local found={};for _,i in pairs(p.data.inventory)do local id=key(i.refId);if id and profile.items[id]and not dropPolicy78.IsOrdinaryId(id)and integer(i.count,1,2147483647)then found[id]=math.min(2147483647,(found[id]or 0)+i.count)end end
 counts[pid]=found;return true
end
function M.getCount(pid,id)return counts[pid]and counts[pid][key(id)]or 0 end
function M.disconnect(pid)counts[pid]=nil end
local function float32(n)
 local sign=n>=2147483648 and -1 or 1;n=n%2147483648;local exp=math.floor(n/8388608);local mant=n%8388608
 if exp==255 then return nil end;return sign*(exp==0 and mant*2^-149 or(1+mant/8388608)*2^(exp-127))
end
function M.planDestroy(pid,qid,amount,payload)
 local p=Players and Players[pid]
 if not p or not p.data or not integer(qid,1,#policy.itemIds)or not integer(amount,1,2147483647)or type(payload)~='string'then return nil end
 local charge,bits,soul=payload:match('^702:(%-?%d+):(%x%x%x%x%x%x%x%x):([0-9a-f]*)$');charge=tonumber(charge);bits=bits and tonumber(bits,16)
 if not integer(charge,-2147483648,2147483647)or not bits or not soul or #soul>176 or #soul%2~=0 then return nil end
 local enchant=float32(bits);if not enchant then return nil end
 soul=soul:gsub('..',function(c)return string.char(tonumber(c,16))end);if soul:find('[%z\1-\31\127]')then return nil end
 local id=key(policy.itemIds[qid]);if not M.isQuestItem(id)then return nil end
 local out={};local remain=amount;local removed=0
 for _,i in pairs(p.data.inventory or{})do
  local c={};for k,v in pairs(i)do c[k]=v end
  if key(i.refId)==id and(i.charge or -1)==charge and(i.enchantmentCharge or -1)==enchant and key(i.soul or'')==key(soul)and integer(i.count,1,2147483647)then local n=math.min(remain,i.count);c.count=i.count-n;remain=remain-n;removed=removed+n end
  if c.count and c.count>0 then out[#out+1]=c end
 end
 return out,removed
end
function M.sync(pid)local p=Players and Players[pid];if p and p.LoadInventory then p:LoadInventory()end;M.refresh(pid)end
function M.publishAdd(pid,changes)
 -- Acquisition has not mutated the client yet. A bounded ADD preserves all
 -- other inventory item-script locals; don't rebuild the whole bag on pickup.
 if not packetBuilder or not packetBuilder.AddPlayerInventoryItemChange or not tes3mp.ClearInventoryChanges then return false end
 tes3mp.ClearInventoryChanges(pid);tes3mp.SetInventoryChangesAction(pid,enumerations.inventory.ADD)
 for _,item in ipairs(changes)do packetBuilder.AddPlayerInventoryItemChange(pid,item)end
 local sent=tes3mp.SendInventoryChanges(pid)
 if sent==false then return false end
 pcall(M.refresh,pid)
 return true
end
function M.notifyPickup(pid,changes)
 local rows={}
 for index,item in ipairs(changes)do
  if index>6 then rows[#rows+1]="+ ещё "..(#changes-index+1);break end
  local entry=profile.items[key(item.refId)]
  rows[#rows+1]=string.format("%s ×%d",entry and entry.name or item.refId,item.count or 1)
 end
 pcall(tes3mp.SendMessage,pid,"Подобрано: "..table.concat(rows,", ").."\n",false)
 pcall(function()
  local cell=tes3mp.GetCell(pid)
  if not cell or cell==""then return end
  tes3mp.ClearObjectList()
  tes3mp.SetObjectListPid(pid)
  tes3mp.SetObjectListCell(cell)
  tes3mp.SetPlayerAsObject(pid)
  tes3mp.SetObjectSound("Item Misc Up",1,1)
  tes3mp.AddObject()
  tes3mp.SendObjectSound(false,false)
 end)
end
function M.rejectPlace(status,pid,cell,objects)
 if status and status.validDefaultHandler==false then return end
 local rejected=false;for uid,o in pairs(objects or{})do if M.isQuestItem(o.refId)then objects[uid]=nil;rejected=true end end
 if rejected then
  -- Stock HUD already deletes its provisional dropped object and waits for
  -- server echo. Filter before persistence/broadcast. Don't debit a second time.
  M.sync(pid);if next(objects)==nil then return customEventHooks.makeEventStatus(false,false)end
 end
end
local function changed(s,pid)if not s or s.validDefaultHandler~=false then M.refresh(pid)end end
if customEventHooks then
 customEventHooks.registerHandler('OnPlayerAuthentified',changed)
 customEventHooks.registerHandler('OnPlayerInventory',changed)
 customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)M.disconnect(pid)end)
 customEventHooks.registerValidator('OnObjectPlace',M.rejectPlace)
end
return M
