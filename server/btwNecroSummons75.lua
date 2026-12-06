-- RC92: this module emits no runtime diagnostics.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
-- Spellforge RC75. Server-created army; bounded runtime leases, no character snapshots.
local C=require('custom.btwNecroConfig75')
local M={Config=C,MAX=16}
local live,sessions,cooldowns,lastReport,lastPublish,disconnected={},{},{},{},{},setmetatable({},{__mode="v"})
local installed,timer,serial,revision=false,nil,0,0
local scanned=setmetatable({},{__mode="k"})
local polling=false
local epoch=math.random(1,8388607)
local classOf,levelOf,applyBuffs,refreshCombat
local function copy(v) if type(v)~='table' then return v end;local t={};for k,x in pairs(v)do t[k]=copy(x)end;return t end
local function player(pid)local p=Players and Players[pid];return p and p~=disconnected[pid] and p.IsLoggedIn and p:IsLoggedIn() and p end
local function known(p,id)for _,s in pairs(p.data.spellbook or {})do if type(s)=='string'and s:lower()==id:lower()then return true end end;return false end
local function lvl(pid,n)return math.max(0,math.min(10,math.floor(tonumber(levelOf(pid,3,n))or 0)))end
local function nodeFor(spell)for n,s in pairs(C.summonNodes)do if s==spell then return n end end end
local function nextToken()serial=serial%8388607+1;return serial end
local function session(pid)local p=player(pid);if not p then return end
 local s=sessions[pid];if not s or s.player~=p then s={player=p,token=nextToken()};sessions[pid]=s end;return s.token
end
function M.Count(level)return level>0 and 1+math.floor(math.min(10,level)/2)or 0 end
function M.Limit(pid)
 local p=player(pid);if not p then return 0 end
 local n=1;for id,bonus in pairs(C.summonTierBonuses)do if known(p,id)then n=n+bonus end end
 -- The current mastery has ten levels; the supplied legacy limit table has
 -- five. VI..X retain the V bonus instead of accidentally dropping back to 1.
 for _,roman in ipairs({'vi','vii','viii','ix','x'})do
  if known(p,'o_s_blood_speed_'..roman)then n=math.max(n,1+C.summonTierBonuses.o_s_blood_speed_v)end
 end
 return math.min(M.MAX,n)
end
function M.Effects(pid)
 local p=player(pid);if not p or classOf(pid)~=3 then return {} end
 local out={}
 for _,group in ipairs(C.groups)do
  local learned=lvl(pid,group.node);local best,tier
  for id,data in pairs(group.spells)do
   -- One selected tier per family: tree skill OR existing legacy spell, never their sum.
   if (known(p,id)or learned>=data.tier)and(not tier or data.tier>tier)then best,tier=data,data.tier end
  end
  if best then out['Class_Necro_'..group.key]={{displayName='Усиление слуги: '..group.key,stackingState=false,effects=copy(best.effects)}}end
 end
 return out
end
function M.Signature(pid)
 local p=player(pid);if not p then return ''end
 local a={};for _,g in ipairs(C.groups)do
  a[#a+1]=tostring(lvl(pid,g.node));for id in pairs(g.spells)do if known(p,id)then a[#a+1]=id end end
 end;table.sort(a);return table.concat(a,':')
end
function M.RefId(pid,kind)
 local p=player(pid);local skill=p and p.data.skills and p.data.skills.Conjuration or {}
 local value=math.max(0,(tonumber(skill.base)or 0)+(tonumber(skill.modifier)or 0)-(tonumber(skill.damage)or 0))
 if tes3mp.GetSkillId and tes3mp.GetSkillBase then
  local id=tes3mp.GetSkillId('Conjuration');if id~=nil then
   value=math.max(0,(tes3mp.GetSkillBase(pid,id)or 0)+(tes3mp.GetSkillModifier(pid,id)or 0)-(tes3mp.GetSkillDamage(pid,id)or 0))
  end
 end
 local best=C.conjurationTiers[1]
 for _,tier in ipairs(C.conjurationTiers)do if value>=tier.skill then best=tier else break end end
 return best[kind]
end
local function resolve(e,load)
 local c=LoadedCells[e.cell];local o=c and c.data and c.data.objectData and c.data.objectData[e.uid]
 if o and not o.cellChangeTo then return c,o end
 if o and type(o.cellChangeTo)=='string'then e.cell=o.cellChangeTo end
 for name,cell in pairs(LoadedCells or {})do local a=cell.data and cell.data.objectData and cell.data.objectData[e.uid]
  if a and not a.cellChangeTo then e.cell=name;return cell,a end
 end
 if load and logicHandler.LoadCell then logicHandler.LoadCell(e.cell);c=LoadedCells[e.cell];o=c and c.data and c.data.objectData and c.data.objectData[e.uid];if o and not o.cellChangeTo then return c,o end end
end
local function save(c)if c.QuicksaveToDrive then c:QuicksaveToDrive()end end
local function owned(e)
 local p=player(e.pid);return p and p.accountName==e.owner and classOf(e.pid)==3 and session(e.pid)==e.session and e.epoch==epoch and p
end
function M.Delete(e)
 local c,o=resolve(e,true)
 if o then
  -- This ledger can never remove an unrelated replacement object with a reused UID.
  local d=o.btwSummon75;if not d or d.token~=e.token or d.owner~=e.owner then live[e.uid]=nil;return false end
  -- Send before clearing ObjectData: CoreScripts DeleteObject needs the refId.
  local recipient
  for _,pid in pairs(c.visitors or {})do if player(pid)then recipient=pid;break end end
  if not recipient and not c.visitors then
   for pid in pairs(Players or{})do if player(pid)and tes3mp.GetCell(pid)==c.description then recipient=pid;break end end
  end
  local ok,result=true,nil
  if recipient then
   if logicHandler.DeleteObject then ok,result=pcall(logicHandler.DeleteObject,recipient,c.description,e.uid,true)
   else ok,result=pcall(logicHandler.DeleteObjectForEveryone,c.description,e.uid)end
  end
  if not ok or result==false then if tes3mp.LogMessage then tes3mp.LogMessage(3,'[Necro75] delete retry: '..tostring(result))end;return false end
  if c.data.objectData[e.uid] and c.DeleteObjectData then c:DeleteObjectData(e.uid)end
  save(c)
 elseif LoadedCells[e.cell]==nil then return false end -- retry durable cell on next poll
 for _,p in pairs(Players or {})do if p.summons then p.summons[e.uid]=nil end end
 live[e.uid]=nil;return true
end
local function list(pid)
 local t={};for _,e in pairs(live)do if e.pid==pid and owned(e)then t[#t+1]=e end end
 table.sort(t,function(a,b)return a.token<b.token end);return t
end
function M.Publish(pid,force)
 if not player(pid)then return end
 local rows=list(pid);local a={tostring(session(pid))}
 for _,e in ipairs(rows)do a[#a+1]=e.uid..':'..e.token..':'..e.expires end
 local key=table.concat(a,';');if not force and lastPublish[pid]==key then return end;lastPublish[pid]=key
 revision=revision%8388607+1
 tes3mp.ClearClientGlobals();local function g(n,v)tes3mp.AddClientGlobalInteger('btw_ns75_'..n,v,1)end
 g('epoch',epoch);g('session',session(pid));g('count',#rows)
 for i,e in ipairs(rows)do
  local r,m=e.uid:match('^(%d+)%-(%d+)$');r,m=tonumber(r),tonumber(m)
  g(i..'t',e.token);g(i..'rl',r%65536);g(i..'rh',math.floor(r/65536));g(i..'ml',m%65536);g(i..'mh',math.floor(m/65536))
  g(i..'left',math.max(0,e.expires-os.time()))
 end
 g('rev',revision);tes3mp.SendClientScriptGlobal(pid,false,false)
end
local function repair(e,c,o)
 local p=owned(e);local d=type(o)=="table" and o.btwSummon75
 if not p or type(d)~="table" or d.token~=e.token or d.owner~=e.owner or d.session~=e.session or d.epoch~=e.epoch then return false end
 local s=type(o.summon)=="table" and o.summon;local owner=s and s.summoner
 local changed=not s or type(owner)~='table'or owner.playerName~=e.owner or owner.pid~=nil
 p.summons=p.summons or {};if p.summons[e.uid]~=o.refId then p.summons[e.uid]=o.refId;changed=true end
 -- A duplicate index in another player's list cannot change the authoritative owner.
 for pid,q in pairs(Players or {})do if pid~=e.pid and q.summons and q.summons[e.uid]then q.summons[e.uid]=nil;changed=true end end
 local authority=c.GetAuthority and c:GetAuthority() or c.authority
 local moved=e.followCell~=c.description or e.followAuthority~=authority
 if changed or moved then
  o.summon={duration=C.duration,startTime=e.expires-C.duration,effectId=102,spellId=e.spell,summoner={playerName=e.owner}}
  logicHandler.SetAIForActor(c,e.uid,enumerations.ai.FOLLOW,e.pid,nil,nil,nil,nil,0,0,false)
  save(c)
  e.followCell=c.description;e.followAuthority=authority
 end
 return true
end
function M.Recover(c)
 if not c or not c.data or not c.data.objectData then return end
 scanned[c]=c.data.objectData
 local remove={}
 for uid,o in pairs(c.data.objectData)do
  if not o.cellChangeTo then
   local d=o.btwSummon75
   if d then
    local pid;for id,p in pairs(Players or {})do if player(id)and p.accountName==d.owner and sessions[id]and sessions[id].token==d.session then pid=id;break end end
    local e={uid=uid,cell=c.description,pid=pid,owner=d.owner,session=d.session,epoch=d.epoch,token=d.token,expires=d.expires,spell=d.spell}
    if pid and type(d.token)=="number" and d.token>=1 and d.token<=8388607 and d.token%1==0 and d.epoch==epoch and type(d.expires)=='number'and d.expires>os.time()and C.summonSpells[d.spell]then
     local old=live[uid]
     if old and old.token==e.token and old.owner==e.owner and old.session==e.session and old.epoch==e.epoch then old.cell=c.description;e=old end
     live[uid]=e;repair(e,c,o)
    else remove[#remove+1]=e end
   elseif o.summon and C.summonSpells[o.summon.spellId] then
    -- Old script's unleased summons must not survive migration/restart. Other summons/NPCs untouched.
    o.btwSummon75={token=nextToken(),owner=o.summon.summoner and o.summon.summoner.playerName or ''}
    remove[#remove+1]={uid=uid,cell=c.description,token=o.btwSummon75.token,owner=o.btwSummon75.owner,expires=0}
   end
  end
 end
 for _,e in ipairs(remove)do live[e.uid]=e;M.Delete(e)end
end
local function pollBody()
 for _,c in pairs(LoadedCells or {})do if scanned[c]~=c.data.objectData then M.Recover(c)end end
 local remove={};for _,e in pairs(live)do
  local c,o=resolve(e);local hp=o and o.stats and tonumber(o.stats.healthCurrent);local death=o and tonumber(o.deathState)
  if not owned(e)or (tonumber(e.expires)or 0)<=os.time()or hp and hp<=0 or death and death>0 then remove[#remove+1]=e
  elseif c and o then repair(e,c,o)
  elseif LoadedCells[e.cell] then remove[#remove+1]=e end
 end
 for _,e in ipairs(remove)do M.Delete(e)end
 for pid in pairs(Players or {})do if player(pid)then
  local rows=list(pid);local excess=#rows-M.Limit(pid)
  -- Reanimated NPCs and non-managed vanilla summons are not deleted by this limiter.
  for i=1,math.max(0,excess)do M.Delete(rows[i])end
  M.Publish(pid)
 end end
end
function M.Poll()
 if polling then return end;polling=true
 local ok,err=pcall(pollBody);polling=false;if not ok then error(err)end
end
function M.Cast(pid,spell)
 local p=player(pid);local n=nodeFor(spell)
 if not p or classOf(pid)~=3 or not n or lvl(pid,n)<1 or(p.data.stats and(p.data.stats.healthCurrent or 0)<=0)then return false,'Призыв не изучен или недоступен.'end
 local cd=cooldowns[pid]or {};cooldowns[pid]=cd
 if (cd[spell]or 0)>os.time()then return false,'Призыв перезаряжается.'end
 session(pid);M.Poll()
 local ref=M.RefId(pid,C.summonSpells[spell].type)
 if type(ref)~='string'or ref==''then return false,'Не задана запись существа.'end
 local cellName=tes3mp.GetCell(pid);local c=LoadedCells[cellName]
 if not c then logicHandler.LoadCell(cellName);c=LoadedCells[cellName]end
 if not c then return false,'Ячейка призыва недоступна.'end
 local old=list(pid);for _,e in ipairs(old)do if e.spell==spell then if not M.Delete(e)then return false,'Ожидается удаление прежнего призыва.'end end end
 local count=math.min(M.Count(lvl(pid,n)),M.Limit(pid))
 old=list(pid);while #old+count>M.Limit(pid)and #old>0 do if not M.Delete(old[1])then return false,'Ожидается освобождение лимита.'end;table.remove(old,1)end
 local created={}
 for i=1,count do
  local angle=2*math.pi*(i-1)/count;local loc={posX=tes3mp.GetPosX(pid)+math.cos(angle)*120,posY=tes3mp.GetPosY(pid)+math.sin(angle)*120,posZ=tes3mp.GetPosZ(pid),rotX=0,rotY=0,rotZ=tes3mp.GetRotZ(pid)}
  local token=nextToken();local expires=os.time()+C.duration
  local d={owner=p.accountName,session=session(pid),epoch=epoch,token=token,expires=expires,spell=spell}
  local obj={refId=ref,count=1,charge=-1,enchantmentCharge=-1,soul='',btwSummon75=d,
   summon={duration=C.duration,startTime=os.time(),effectId=102,spellId=spell,summoner={playerName=p.accountName}}}
  local uid=logicHandler.CreateObjectAtLocation(cellName,loc,obj,'spawn')
  local o=uid and c.data.objectData[uid]
  if not o then for _,e in ipairs(created)do M.Delete(e)end;return false,'Ошибка создания призыва.'end
  -- CoreScripts copies the supplied object table, but explicitly retain our ledger.
  o.btwSummon75=d;o.summon=obj.summon
  local e={uid=uid,cell=cellName,pid=pid,owner=p.accountName,session=d.session,epoch=epoch,token=token,expires=expires,spell=spell}
  live[uid]=e;p.summons=p.summons or {};p.summons[uid]=ref;created[#created+1]=e
  logicHandler.SetAIForActor(c,uid,enumerations.ai.FOLLOW,pid,nil,nil,nil,nil,0,0,false)
 end
 save(c);cd[spell]=os.time()+15
 if applyBuffs then applyBuffs(pid)end;if refreshCombat then refreshCombat(pid)end
 M.Publish(pid,true);return true,'Призвано: '..#created..'. Длительность: '..C.duration..' с. Лимит армии: '..M.Limit(pid)..'.'
end
function M.Report(pid,cmd)
 local p=player(pid);if not p or classOf(pid)~=3 or type(cmd)~='table'then return false end
 local ep,sess,verb,token=tonumber(cmd[2]),tonumber(cmd[3]),cmd[4],tonumber(cmd[5])
 if ep~=epoch or sess~=session(pid)or(verb~='sync'and verb~='expire')then return false end
 local ms=tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart()or os.time()*1000
 if lastReport[pid]and ms-lastReport[pid]<250 then return false end;lastReport[pid]=ms
 if verb=='expire'then
  local found;for _,e in pairs(live)do if e.pid==pid and e.token==token and owned(e)then found=e;break end end
  -- Local clock never authorizes early deletion or duration extension.
  if not found then return false end;if found.expires<=os.time()then M.Delete(found)end
 end
 M.Poll();M.Publish(pid,true);return true
end
function M.WrapCellClass(class)
 if class.btwNecro75Wrapped or type(class.LoadInitialCellData)~='function'then return end
 class.btwNecro75Wrapped=true;local old=class.LoadInitialCellData
 class.LoadInitialCellData=function(cell,pid)M.Recover(cell);M.Poll();return old(cell,pid)end
 -- Observe the actual move before CoreScripts can unload the destination.
 -- Keep the UID, lease, inventory and owner; never spawn a replacement.
 if type(class.MoveObjectData)=="function" then
  local move=class.MoveObjectData
  class.MoveObjectData=function(cell,uid,destination)
   local result=move(cell,uid,destination)
   local e=live[uid];local o=destination and destination.data and destination.data.objectData and destination.data.objectData[uid]
   if e and o then e.cell=destination.description;repair(e,destination,o)end
   return result
  end
 end
end
function M.Install(current,levels,buffs,combat)
 if installed then return M end;installed=true;classOf,levelOf,applyBuffs,refreshCombat=current,levels,buffs,combat
 -- Server owns lifetime. Do not register all same-type actors under one native
 -- SummonKey: the engine would overwrite them or delete them without an active effect.
 local old=packetBuilder.AddObjectSpawn
 packetBuilder.AddObjectSpawn=function(uid,o)if o.btwSummon75 then local safe=copy(o);safe.summon=nil;return old(uid,safe)end;return old(uid,o)end
 customCommandHooks.registerCommand('btwsummons75',function(pid,cmd)M.Report(pid,cmd)end)
 customEventHooks.registerHandler('OnServerPostInit',function()M.WrapCellClass(require('cell.base'))end)
 customEventHooks.registerHandler('OnPlayerAuthentified',function(_,pid)disconnected[pid]=nil;session(pid);M.Poll();M.Publish(pid,true)end)
 customEventHooks.registerHandler('OnCellLoad',function(_,pid,name)M.Recover(LoadedCells[name]);M.Poll()end)
 customEventHooks.registerHandler('OnPlayerCellChange',function(_,pid)M.Poll();M.Publish(pid,true)end)
 customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)
  -- Invalidate first even if IsLoggedIn remains true during this callback.
  disconnected[pid]=Players[pid];sessions[pid]=nil;local remove={};for _,e in pairs(live)do if e.pid==pid then remove[#remove+1]=e end end
  for _,e in ipairs(remove)do M.Delete(e)end;sessions[pid]=nil;cooldowns[pid]=nil;lastReport[pid]=nil;lastPublish[pid]=nil
 end)
 customEventHooks.registerHandler('OnActorDeath',function()M.Poll()end)
 customEventHooks.registerHandler('OnActorCellChange',function(status)if not status or status.validDefaultHandler~=false then M.Poll()end end)
 customEventHooks.registerHandler('OnPlayerSpellsActive',function(status,pid,packet)
  if status and(status.validDefaultHandler==false or status.validCustomHandlers==false)or not packet or packet.action~=enumerations.spellbook.ADD then return end
  if packet.btwCastValidated118 then
   for spell in pairs(packet.btwCastSignals118 or {})do if C.summonSpells[spell]then M.Cast(pid,spell)end end
  else
   -- Preserve standalone setups that install the summon module by itself.
   local p=player(pid);if not p then return end
   for spell,instances in pairs(packet.spellsActive or {}) do
    local instance=type(instances)=='table' and instances[1]
    local caster=type(instance)=='table' and instance.caster
    if C.summonSpells[spell] and type(caster)=='table' and caster.pid==pid and caster.playerName==p.accountName then M.Cast(pid,spell) end
   end
  end
 end)
 _G.BTWNecro75Timer=function()local ok,err=pcall(M.Poll);if not ok and tes3mp.LogMessage then tes3mp.LogMessage(3,'[Necro75] '..tostring(err):sub(1,256))end;if type(timer)=='number'and timer>=0 then tes3mp.RestartTimer(timer,1000)end end
 timer=tes3mp.CreateTimerEx('BTWNecro75Timer',1000,'');if type(timer)=='number'and timer>=0 then tes3mp.StartTimer(timer)end
 return M
end
return M
