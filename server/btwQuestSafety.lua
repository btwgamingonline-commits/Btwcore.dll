local profile=require('custom.btwQuestPolicyProfile');local M={}
function M.isFailure(id,index)local f=type(id)=='string'and profile.failures[id:lower()];return f and f[tostring(index)]==true or false end
function M.cleanJournal(p)
 if not p or not p.data then return false end
 local out,removed={},false
 for _,item in ipairs(p.data.journal or{})do
  if M.isFailure(item.quest,item.index)then removed=true else out[#out+1]=item end
 end
 if not removed then return false end
 p.data.journal=out;if p.QuicksaveToDrive then p:QuicksaveToDrive()end;return true
end
function M.clearExpulsion(pid,packet)
 local p=Players and Players[pid];if not p or not p.data then return end
 local f=p.data.factionExpulsion or{};p.data.factionExpulsion=f;for id in pairs(f)do f[id]=false end
 if packet then for i=0,tes3mp.GetFactionChangesSize(pid)-1 do local id=tes3mp.GetFactionId(pid,i);if type(id)=='string'and #id<=200 then f[id]=false end end end
 if p.QuicksaveToDrive then p:QuicksaveToDrive()end;if p.LoadFactionExpulsion then p:LoadFactionExpulsion()end
end
if customEventHooks then
 customEventHooks.registerValidator('OnPlayerFaction',function(s,pid,action)
  if s.validDefaultHandler==false then return end
  if action==enumerations.faction.EXPULSION then M.clearExpulsion(pid,true);return customEventHooks.makeEventStatus(false,false)end
 end)
 customEventHooks.registerHandler('OnPlayerAuthentified',function(s,pid)
  if s.validDefaultHandler==false then return end
  local p=Players and Players[pid];if p and p.data then for _,v in pairs(p.data.factionExpulsion or{})do if v then M.clearExpulsion(pid,false);break end end end
 end)
 customEventHooks.registerValidator('OnPlayerJournal',function(s,pid,packet)
  if s.validDefaultHandler==false then return end
  for _,i in pairs(packet and packet.journal or{})do if M.isFailure(i.quest,i.index)then if Players[pid].LoadJournal then Players[pid]:LoadJournal()end;return customEventHooks.makeEventStatus(false,false)end end
 end)
end
return M
