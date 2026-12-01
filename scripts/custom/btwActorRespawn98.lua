--[[author: Nkfree mode by GoogleRa]]

local script = {}
script.resurrectTimes = {}
script.refIdGroupPairs = {}
script.actorsToResurrect = {}

-- Время воскрешения для каждой группы (в секундах)
script.resurrectTimes["A"] = 900   -- 15 минут
script.resurrectTimes["B"] = 7200  -- 2 часа
script.resurrectTimes["C"] = 3600  -- 1 час

-- Время удаления трупа после смерти (секунды)
script.corpseRemovalDelay = 30

-- ======================== ТАБЛИЦА ГРУПП ========================
-- Группа "A":
script.refIdGroupPairs["alit"] = "A"
script.refIdGroupPairs["alit_blighted"] = "A"
script.refIdGroupPairs["alit_diseased"] = "A"
script.refIdGroupPairs["ancestor_ghost"] = "A"
script.refIdGroupPairs["ascended_sleeper"] = "A"
script.refIdGroupPairs["ash_ghoul"] = "A"
script.refIdGroupPairs["ash_slave"] = "A"
script.refIdGroupPairs["ash_zombie"] = "A"
script.refIdGroupPairs["ash_zombie_fgaz"] = "A"
script.refIdGroupPairs["atronach_flame"] = "A"
script.refIdGroupPairs["atronach_flame_az"] = "A"
script.refIdGroupPairs["atronach_flame_ttmk"] = "A"
script.refIdGroupPairs["atronach_frost"] = "A"
script.refIdGroupPairs["atronach_frost_ttmk"] = "A"
script.refIdGroupPairs["atronach_storm"] = "A"
script.refIdGroupPairs["atronach_storm_az"] = "A"
script.refIdGroupPairs["atronach_storm_ttmk"] = "A"
script.refIdGroupPairs["balyn omavel"] = "A"
script.refIdGroupPairs["bonelord"] = "A"
script.refIdGroupPairs["bonewalker"] = "A"
script.refIdGroupPairs["bonewalker_greater"] = "A"
script.refIdGroupPairs["bonewalker_weak"] = "A"
script.refIdGroupPairs["centurion_shock_baladas"] = "A"
script.refIdGroupPairs["centurion_sphere"] = "A"
script.refIdGroupPairs["centurion_sphere_hts2"] = "A"
script.refIdGroupPairs["centurion_sphere_nchur"] = "A"
script.refIdGroupPairs["centurion_spider_nchur"] = "A"
script.refIdGroupPairs["centurion_steam"] = "A"
script.refIdGroupPairs["centurion_steam_exhibit"] = "A"
script.refIdGroupPairs["centurion_steam_hts"] = "A"
script.refIdGroupPairs["centurion_steam_nchur"] = "A"
script.refIdGroupPairs["clannfear"] = "A"
script.refIdGroupPairs["cliff racer"] = "A"
script.refIdGroupPairs["cliff racer_blighted"] = "A"
script.refIdGroupPairs["cliff racer_diseased"] = "A"
script.refIdGroupPairs["corprus_lame"] = "A"
script.refIdGroupPairs["corprus_stalker"] = "A"
script.refIdGroupPairs["daedroth"] = "A"
script.refIdGroupPairs["daedroth_az"] = "A"
script.refIdGroupPairs["daedroth_baladas"] = "A"
script.refIdGroupPairs["dreugh"] = "A"
script.refIdGroupPairs["dwarven ghost"] = "A"
script.refIdGroupPairs["guar"] = "A"
script.refIdGroupPairs["guar_feral"] = "A"
script.refIdGroupPairs["hunger"] = "A"
script.refIdGroupPairs["hunger_az_01"] = "A"
script.refIdGroupPairs["hunger_az_02"] = "A"
script.refIdGroupPairs["kagouti"] = "A"
script.refIdGroupPairs["kagouti_blighted"] = "A"
script.refIdGroupPairs["kagouti_diseased"] = "A"
script.refIdGroupPairs["kwama forager blighted"] = "A"
script.refIdGroupPairs["kwama forager"] = "A"
script.refIdGroupPairs["kwama forager_tb"] = "A"
script.refIdGroupPairs["kwama queen_abaesen"] = "A"
script.refIdGroupPairs["kwama queen_ahanibi"] = "A"
script.refIdGroupPairs["kwama queen_akimaes"] = "A"
script.refIdGroupPairs["kwama queen_eluba"] = "A"
script.refIdGroupPairs["kwama queen_eretammus"] = "A"
script.refIdGroupPairs["kwama queen_gnisis"] = "A"
script.refIdGroupPairs["kwama queen_hairat"] = "A"
script.refIdGroupPairs["kwama queen_hhem"] = "A"
script.refIdGroupPairs["kwama queen_madas"] = "A"
script.refIdGroupPairs["kwama queen_maesa"] = "A"
script.refIdGroupPairs["kwama queen_matus"] = "A"
script.refIdGroupPairs["kwama queen_panabanit"] = "A"
script.refIdGroupPairs["kwama queen_sarimisun"] = "A"
script.refIdGroupPairs["kwama queen_shurdan"] = "A"
script.refIdGroupPairs["kwama queen_sinamusa"] = "A"
script.refIdGroupPairs["kwama queen_zalkin"] = "A"
script.refIdGroupPairs["kwama warrior blighted"] = "A"
script.refIdGroupPairs["kwama warrior shurdan"] = "A"
script.refIdGroupPairs["kwama warrior"] = "A"
script.refIdGroupPairs["kwama worker blighted"] = "A"
script.refIdGroupPairs["kwama worker diseased"] = "A"
script.refIdGroupPairs["kwama worker entrance"] = "A"
script.refIdGroupPairs["kwama worker"] = "A"
script.refIdGroupPairs["mudcrab"] = "A"
script.refIdGroupPairs["mudcrab-diseased"] = "A"
script.refIdGroupPairs["mudcrab_hrmudcrabnest"] = "A"
script.refIdGroupPairs["netch_betty"] = "A"
script.refIdGroupPairs["netch_betty_ranched"] = "A"
script.refIdGroupPairs["netch_bull"] = "A"
script.refIdGroupPairs["netch_bull_ranched"] = "A"
script.refIdGroupPairs["nix-hound blighted"] = "A"
script.refIdGroupPairs["nix-hound"] = "A"
script.refIdGroupPairs["nix-hound_dampworm"] = "A"
script.refIdGroupPairs["ogrim titan"] = "A"
script.refIdGroupPairs["ogrim"] = "A"
script.refIdGroupPairs["ogrim_az"] = "A"
script.refIdGroupPairs["rat"] = "A"
script.refIdGroupPairs["rat_blighted"] = "A"
script.refIdGroupPairs["rat_diseased"] = "A"
script.refIdGroupPairs["scamp"] = "A"
script.refIdGroupPairs["scrib blighted"] = "A"
script.refIdGroupPairs["scrib diseased"] = "A"
script.refIdGroupPairs["scrib"] = "A"
script.refIdGroupPairs["shalk"] = "A"
script.refIdGroupPairs["shalk_blighted"] = "A"
script.refIdGroupPairs["shalk_diseased"] = "A"
script.refIdGroupPairs["skeleton archer"] = "A"
script.refIdGroupPairs["skeleton champion"] = "A"
script.refIdGroupPairs["skeleton warrior"] = "A"
script.refIdGroupPairs["skeleton"] = "A"
script.refIdGroupPairs["skeleton_weak"] = "A"
script.refIdGroupPairs["slaughterfish"] = "A"
script.refIdGroupPairs["slaughterfish_small"] = "A"
script.refIdGroupPairs["winged twilight"] = "A"
script.refIdGroupPairs["dremora"] = "B"
script.refIdGroupPairs["dremora_lord"] = "A"
script.refIdGroupPairs["golden saint"] = "A"
script.refIdGroupPairs["heart_akulakhan"] = "A"
script.refIdGroupPairs["dagoth_ur_2"] = "A"
script.refIdGroupPairs["dagoth_ur_1"] = "A"
script.refIdGroupPairs["dagoth_ur_2"] = "A"
script.refIdGroupPairs["bolvyn venim"] = "A"
script.refIdGroupPairs["calvario"] = "A"
script.refIdGroupPairs["x32_cre_kagiounalpha_q2"] = "A"
script.refIdGroupPairs["navil ienith"] = "A"
script.refIdGroupPairs["ranes ienith"] = "A"

-- Группа "B":
script.refIdGroupPairs["golden_saint_staada"] = "B"
script.refIdGroupPairs["RB_tier_1_8"] = "B"
script.refIdGroupPairs["Rb_tier_1_3"] = "B"
script.refIdGroupPairs["Rb_tier_1_15"] = "B"
script.refIdGroupPairs["RB_tier_1_14"] = "B"
script.refIdGroupPairs["RB_tier_1_11"] = "B"
script.refIdGroupPairs["RB_tier_1_10"] = "B"
script.refIdGroupPairs["RB_Dae_Cre_Devourer_01"] = "B"
script.refIdGroupPairs["RB_tier_1_13"] = "B"
script.refIdGroupPairs["RB_tier_1_12"] = "B"
script.refIdGroupPairs["Rb_tier_1_Seyda"] = "B"
script.refIdGroupPairs["RB_tier_2"] = "B"
script.refIdGroupPairs["RB_Tier_1_kwama warrio"] = "B"
script.refIdGroupPairs["draugr_aesliip"] = "B"
script.refIdGroupPairs["lich_barilzar"] = "B"
script.refIdGroupPairs["tr_m1_cr_i2_drekhva"] = "B"

-- Группа "C":
-- script.refIdGroupPairs["trebonius artorius"] = "C"
script.refIdGroupPairs["arsyn salas"] = "C"
script.refIdGroupPairs["gragull lleran"] = "C"
script.refIdGroupPairs["kwama worker_01"] = "C"
script.refIdGroupPairs["inganar"] = "C"
script.refIdGroupPairs["dro'zhirr"] = "C"

-- RC98: retain authored groups; replace native per-actor timers and unsafe
-- corpse deletion with server-owned provenance and one shared event clock.
local M=script
-- local Ash=require('custom.BTWAshRemains')
local Clock=require('custom.btwEventClock98')
local groups={};for id,g in pairs(M.refIdGroupPairs)do groups[id:lower()]=g end;M.refIdGroupPairs=groups
M.MAX_TRACKED=8192
local scans={}
local function copy(t)if type(t)~='table'then return t end;local r={};for k,v in pairs(t)do r[k]=copy(v)end;return r end
-- Preserve checked JSON commits for NPC respawn independently of BTWAshRemains.
local json=require("dkjson")
local function adjacentHelperPath()
 -- require() resolves scripts from pluginHome, not the process cwd. In 0.8.1
 -- GetModDir() actually returns the DATA directory, so it is not this folder.
 local info=debug and debug.getinfo and debug.getinfo(1,"S")
 local source=info and info.source
 if type(source)~="string" or source:sub(1,1)~="@" then return nil end
 local path=source:sub(2);return (path:match("^(.*[/\\])") or "").."BTWAtomicReplace.exe"
end
local atomicHelperPath=adjacentHelperPath()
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
local function replaceFile(temporary,target)
 local windows=(tes3mp.GetOperatingSystemType and tes3mp.GetOperatingSystemType()=="Windows") or package.config:sub(1,1)=="\\"
 if not windows then return os.rename(temporary,target) end
 local helper=atomicHelperPath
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
 local temporary=target..".btwrespawn98.tmp"
 local ioLibrary=(jsonInterface and jsonInterface.ioLibrary) or io
 local ok,result=pcall(function()
  local content=json.encode(data,{indent=true})
  writeChecked(temporary,content,ioLibrary)
  local renamed,re=replaceFile(temporary,target);if not renamed then error(re or "replace failed") end
  return true
 end)
 if not ok or not result then
  os.remove(temporary);os.remove("BTW_ash_replace_request.bin")
  return false
 end
 return true
end
local function saveCell(cell,data)
 if type(cell.entryFile)~="string" then return false end
 if not atomicSave("cell/"..cell.entryFile,data) then return false end;cell.hasEntry=true;return true
end
local function protectPersistence(cell)
 if cell.btwRespawnAtomicPersistence98 or type(cell.entryFile)~="string" then return end
 cell.btwRespawnAtomicPersistence98=true
 cell.SaveToDrive=function(self) return saveCell(self,self.data) end
 cell.QuicksaveToDrive=cell.SaveToDrive
end
local function commit(cell,data)
 if not saveCell(cell,data) then return false end;cell.data=data;protectPersistence(cell);return true
end
local function validUid(s)return type(s)=='string'and s:match('^%d+%-%d+$')and s~='0-0'end
local function validLocation(l)
 if type(l)~='table'then return false end
 for _,k in ipairs({'posX','posY','posZ','rotX','rotY','rotZ'})do local n=l[k];if type(n)~='number'or n~=n or math.abs(n)>8000000 then return false end end;return true
end
local function loadCell(name)
 if type(name)~='string'or name==''then return end
 if not LoadedCells[name]and logicHandler.LoadCell then pcall(logicHandler.LoadCell,name)end
 local c=LoadedCells[name];return c and c.data and c.data.objectData and c
end
local function capacity(uid)
 if M.actorsToResurrect[uid]then return true end
 local n=0;for _ in pairs(M.actorsToResurrect)do n=n+1 end;return n<M.MAX_TRACKED
end
function M.GetActorResurrectTime(refId)
 local g=type(refId)=='string'and M.refIdGroupPairs[refId:lower()]
 local n=g and M.resurrectTimes[g];if type(n)=='number'and n>0 and n<315360000 then return n end
end
local function excluded(o)
 return not o or o.summon~=nil or o.isPlayer or o.playerName~=nil or o.pid~=nil
  or o.btwReanimate73 or o.btwWorldBoss97 or type(o.refId)=="string" and o.refId:lower()=="player"
end
local function originalRef(o)
 local old=o.btwAsh
 if old and old.isAsh then return nil end
 return o.originalRefId or old and old.sourceRefId or o.refId
end
local function remember(cell,uid,data)
 local o=data.objectData[uid];if not validUid(uid)or excluded(o)then return end
 local refId=originalRef(o)
 if not M.GetActorResurrectTime(refId)or not capacity(uid)then return end
 if o.btwAsh and(o.btwAsh.isAsh or o.btwAsh.sourceCell and o.btwAsh.sourceCell~=cell.description)then return end -- track its original UID once
 if o.btwRespawn98 and o.btwRespawn98.phase=='complete'then return end
 local before=o.btwActorOrigin98
 if not before and validLocation(o.location)then
  o.btwActorOrigin98={refId=refId,cell=cell.description,location=copy(o.location)}
  o.originalRefId=refId
 end
 local p=o.btwActorOrigin98;if not p or not validLocation(p.location)then return end
 local old=M.actorsToResurrect[uid]or{}
 old.refId=refId;old.resurrectCellDescription=p.cell;old.resurrectLocation=copy(p.location)
 old.cell=cell.description;M.actorsToResurrect[uid]=old
 return old,not before
end
function M.CreateInitalActorEntry(cellName,uid,refId,location)
 local cell=loadCell(cellName);if not cell then return false end
 local o=cell.data.objectData[uid]
 if not validUid(uid)or excluded(o)or not M.GetActorResurrectTime(originalRef(o))then return false end
 if o.btwActorOrigin98 then return remember(cell,uid,cell.data)~=nil end
 local data=copy(cell.data);local e,changed=remember(cell,uid,data)
 if not e then return false end
 if changed and not commit(cell,data)then M.actorsToResurrect[uid]=nil;return false end;return true
end
function M.MarkActorDeathCell(name,uid)
 local e=M.actorsToResurrect[uid];if not e or type(name)~='string'then return false end
 e.deathCellDescription=name;return true
end
local function later(uid,seconds)
 Clock.After('actor-respawn98:'..uid,math.max(1,seconds),function()M.ResurrectActor(uid)end)
end
-- Compatibility entry for the old timer callback. Ordinary bodies stay until respawn.
--[=[
function M.RemoveDeadBody(uid)
 -- Visual replacement belongs to Ash, including all observers, inventory and
 -- durable tombstones. Never erase the original actor's metadata by hand.
 local e=M.actorsToResurrect[uid];local c=e and loadCell(e.deathCellDescription)
 if not c then return false end
 local o=c.data.objectData[uid];if not o then return false end
 if not o.btwAsh then Ash.processActorDeath(c.authority,c.description,uid)end
 Ash.tick();return true
end
]=]
function M.RemoveDeadBody()return false end
local function resolve(e,uid)
 local c=loadCell(e.deathCellDescription);local o=c and c.data.objectData[uid]
 for _=1,8 do
  if not(o and o.cellChangeTo)then break end
  c=loadCell(o.cellChangeTo);o=c and c.data.objectData[uid]
 end
 if c and o then e.deathCellDescription=c.description;return c,o end
end
local function queued(cell,uid)
 local e=M.actorsToResurrect[uid];local o=cell.data.objectData[uid]
 if not e or not o or excluded(o)then return false end
 local seconds=M.GetActorResurrectTime(e.refId);if not seconds then return false end
 local old=o.btwRespawn98
 if old and old.phase=='complete'then return false end
 local dead=(tonumber(o.deathState)or 0)>0 or o.btwAsh~=nil
 if not dead then for _,id in pairs(cell.data.packets.death or{})do if id==uid then dead=true;break end end end
 if not dead then return false end
 if not old then
  local data=copy(cell.data);data.objectData[uid].btwRespawn98={phase='scheduled',due=os.time()+seconds,refId=e.refId}
  if not commit(cell,data)then return false end
 end
 e.deathCellDescription=cell.description;e.due=cell.data.objectData[uid].btwRespawn98.due or os.time()+seconds
 later(uid,math.max(1,e.due-os.time()));return true
end
local function respawnBusy(cell,object)
 local old=object.btwAsh
 local legacyContainer=old and old.ashIndex and cell.data.objectData[old.ashIndex]
 local claim=object.btwReanimateSource73 or legacyContainer and legacyContainer.btwReanimateSource73
 if not claim then return false end
 local born=cell.data.objectData[claim.uid]
 if not born then
  for _,other in pairs(LoadedCells or{})do
   born=other.data and other.data.objectData and other.data.objectData[claim.uid]
   if born then break end
  end
 end
 local state=born and born.btwReanimate73
 return not state or state.phase=='raising' or state.phase=='active'
end
local function retireCorpse(cell,uid,newUid)
 local data=copy(cell.data)
 local corpse=cell.data.objectData[uid]
 for name,list in pairs(data.packets)do
  local remaining={}
  for _,id in pairs(list)do if id~=uid then remaining[#remaining+1]=id end end
  data.packets[name]=remaining
 end
 if uid:match('^0%-')then data.objectData[uid]=nil
 else
  data.objectData[uid]={refId=corpse.refId,originalRefId=corpse.originalRefId or corpse.refId,
   btwActorOrigin98=copy(corpse.btwActorOrigin98),btwRespawn98={phase='complete',newUid=newUid}}
  data.packets.delete=data.packets.delete or {}
  data.packets.delete[#data.packets.delete+1]=uid
 end
 if not commit(cell,data)then return false end
 for _,pid in pairs(cell.visitors or {})do
  local player=Players[pid]
  if player and player:IsLoggedIn()then cell:LoadObjectsDeleted(pid,{[uid]=corpse},{uid})end
 end
 return true
end
function M.ResurrectActor(uid)
 local e=M.actorsToResurrect[uid];if not e or not e.deathCellDescription then return false end
 if logicHandler.GetConnectedPlayerCount and logicHandler.GetConnectedPlayerCount()<1 then later(uid,30);return false end
 local c,o=resolve(e,uid);if not c or not o then later(uid,30);return false end
 local d=o.btwRespawn98
 if not d or d.phase=='complete'then M.actorsToResurrect[uid]=nil;return false end
 if type(d.due)=='number'and os.time()<d.due then later(uid,d.due-os.time());return false end
 if respawnBusy(c,o)then later(uid,10);return false end
 local target=loadCell(e.resurrectCellDescription)
 if not target or not validLocation(e.resurrectLocation)or not M.GetActorResurrectTime(e.refId)then later(uid,30);return false end
 local newborn=d.newUid
 if not newborn then
  for id,obj in pairs(target.data.objectData)do if obj.btwRespawnParent98==uid then newborn=id;break end end
 end
 if d.phase=='spawning'and not newborn then
  -- An OS crash inside CreateObjectAtLocation is not safe to replay blindly.
  M.lastUncertainUid=uid;return false
 end
 if not newborn then
  local data=copy(c.data);data.objectData[uid].btwRespawn98.phase='spawning'
  if not commit(c,data)then later(uid,30);return false end
  local ok,id=pcall(logicHandler.CreateObjectAtLocation,target.description,e.resurrectLocation,
   {refId=e.refId,count=1,charge=-1,enchantmentCharge=-1,soul=''},'spawn')
  if not ok then M.lastUncertainUid=uid;return false end
  if not validUid(id)then
   data=copy(c.data);data.objectData[uid].btwRespawn98.phase='scheduled';commit(c,data);later(uid,30);return false
  end
  newborn=id
  local birth=target.data.objectData[newborn]
  if not birth then M.lastUncertainUid=uid;return false end
  birth.originalRefId=e.refId;birth.btwRespawnParent98=uid
  birth.btwActorOrigin98={refId=e.refId,cell=e.resurrectCellDescription,location=copy(e.resurrectLocation)}
  if not commit(target,copy(target.data))then later(uid,30);return false end
 end
 if not retireCorpse(c,uid,newborn)then later(uid,30);return false end
 M.actorsToResurrect[uid]=nil;Clock.Cancel('actor-respawn98:'..uid)
 M.CreateInitalActorEntry(target.description,newborn,e.refId,e.resurrectLocation)
 local quest=rawget(_G,'BTWQuest')
 local targets=quest and quest.targets100
 if targets and targets.originalRestored then targets.originalRestored(target.description,e.refId)end
 return true
end
function M.SaveInitialActorPositions(name)
 scans[name]=nil;local c=loadCell(name);if not c then return false end
 if c.SaveActorPositions then pcall(c.SaveActorPositions,c)end
 local data=copy(c.data);local changed=false
 for _,uid in pairs(data.packets.actorList or{})do local _,added=remember(c,uid,data);changed=changed or added end
 if changed and not commit(c,data)then return false end
 return true
end
function M.RecoverCell(name)
 local c=loadCell(name);if not c then return false end
 M.SaveInitialActorPositions(name)
 for uid,o in pairs(c.data.objectData)do
  if (o.btwRespawn98 or o.btwAsh or(tonumber(o.deathState)or 0)>0)and not(o.btwRespawn98 and o.btwRespawn98.phase=='complete')then
   if not M.actorsToResurrect[uid]then M.CreateInitalActorEntry(name,uid)end
   queued(c,uid)
  end
 end
 return true
end
function M.OnActorListHandler(status,pid,name)
 if status and status.validDefaultHandler==false or type(name)~='string'or scans[name]then return end
 scans[name]=true;Clock.After('actor-scan98:'..name,1,function()scans[name]=nil;M.RecoverCell(name)end)
end
function M.OnObjectSpawnHandler(status,pid,name,objects)
 if status and status.validDefaultHandler==false then return end
 local c=LoadedCells[name];if not c then return end
 for uid in pairs(objects or{})do M.CreateInitalActorEntry(name,uid)end
end
function M.OnActorDeathHandler(status,pid,name,actors)
 if status and(status.validDefaultHandler==false or status.validCustomHandlers==false)then return end
 local c=LoadedCells[name];if not c then return end
 for uid in pairs(actors or{})do
  if not M.actorsToResurrect[uid]then M.CreateInitalActorEntry(name,uid)end
  queued(c,uid)
 end
end
function M.OnPlayerAuthentifiedHandler()
 for uid,e in pairs(M.actorsToResurrect)do if e.deathCellDescription and e.due and M.GetActorResurrectTime(e.refId)then later(uid,math.max(1,e.due-os.time()))end end
end
function M.OnServerPostInitHandler()for name in pairs(LoadedCells or{})do M.RecoverCell(name)end end
for name,fn in pairs({OnActorList=M.OnActorListHandler,OnActorDeath=M.OnActorDeathHandler,OnObjectSpawn=M.OnObjectSpawnHandler,
 OnPlayerAuthentified=M.OnPlayerAuthentifiedHandler,OnServerPostInit=M.OnServerPostInitHandler})do customEventHooks.registerHandler(name,fn)end
customEventHooks.registerHandler('OnCellLoad',function(status,pid,name)if not status or status.validDefaultHandler~=false then M.RecoverCell(name)end end)
customEventHooks.registerHandler('OnCellUnload',function(_,pid,name)
 local c=LoadedCells[name];if c and next(c.visitors or{})then return end
 for uid,e in pairs(M.actorsToResurrect)do if e.cell==name and not e.deathCellDescription then M.actorsToResurrect[uid]=nil end end
 scans[name]=nil;Clock.Cancel('actor-scan98:'..name)
end)
-- Compatibility for the supplied main's public timer names; new schedules use
-- only the shared clock and never create one native timer per NPC.
ResurrectActor=M.ResurrectActor;SaveInitialActorPositions=M.SaveInitialActorPositions;RemoveDeadBody=M.RemoveDeadBody
return M
