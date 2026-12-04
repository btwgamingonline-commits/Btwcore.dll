-- Shared, readiness-independent item classification for drops and auction adapters.
local profile=require('custom.btwQuestPolicyProfile')
local M={};local ammunition={
    btw_ammo215_silver=true,btw_ammo215_glass=true,btw_ammo215_daedric=true,btw_ammo215_elements=true,
}
local ids,ordinary={},{}
function M.IsBoundAmmo215(id)return type(id)=="string" and ammunition[id:lower()]==true end
for _,id in ipairs(profile.itemIds)do ids[id:lower()]=true end
-- Retain the two literal IDs in the supplied auction JSON as aliases too.
ids.bk_hanginggardenwasten=true;ids.bk_divinemethaphysics=true
for _,id in ipairs(profile.ordinaryIds or{})do ordinary[id]=true;ids[id]=nil end
function M.IsOrdinaryId(id)return type(id)=='string'and ordinary[id:lower()]==true end
function M.IsQuestItem(id)
 if type(id)~='string'or id==''then return false end
 if id:lower():find("^bound_") then return true end
 local seen={}
 for _=1,8 do
  local key=id:lower();if ordinary[key]then return false end;if ids[key]or ammunition[key]then return true end
  if seen[key]then return false end;seen[key]=true
  if not logicHandler or not logicHandler.IsGeneratedRecord or not logicHandler.IsGeneratedRecord(id)then return false end
  local store=logicHandler.GetRecordStoreByRecordId and logicHandler.GetRecordStoreByRecordId(id)
  local record=store and store.data and store.data.generatedRecords and store.data.generatedRecords[id]
  id=record and record.baseId;if type(id)~='string'or id==''then return false end
 end
 return false
end
function M.CanAuction(id)return not M.IsQuestItem(id)end
return M
