-- Spellforge assassin traps: volatile bounded leases, targeted private views.
-- No player JSON rollback, public spawned object, per-trap timer or client HP.
local casefold=require("custom.btwCasefold")
local M={MAX_OWNER=24,MAX_TOTAL=256,MAX_VIEW=32,MAX_TARGETS=32}
local live,pending,cooldowns,published,classes,reportRate={},{},{},{},{},{}
local epoch=math.random(1,8388607);local sequence,revision,timer=0,0,nil
local H,hash,partyCache,ownerCache
local loginPlayers121={}
local nextPublish=0
local actorCooldown={}
local ACTOR_TRAP_CAP,ACTOR_COOLDOWN_CAP=32,128
local npcTrapKind={1,1,1,1,2,2,2,2,3,3}
local CELL_SIZE=8192
local AUDIO_RADIUS_SQ131=(300*22)^2 -- World::feetToGameUnits
local AUDIO_FRESH_MS131=1500
local function finite(x)local n=tonumber(x);return n and n==n and n>-math.huge and n<math.huge and n end
local function integer(x,a,b)local n=finite(x);return n and n==math.floor(n)and n>=a and n<=b and n end
local function now()return tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart()or os.time()*1000 end
local function position(pid)
 local x,y,z=H.pos(pid);x,y,z=finite(x),finite(y),finite(z)
 if x and y and z and math.abs(x)<=8000000 and math.abs(y)<=8000000 and math.abs(z)<=8000000 then return x,y,z end
end
local function player(pid)local p=Players and Players[pid];return p and p.IsLoggedIn and p:IsLoggedIn()and p end
local function key(s)return type(s)=='string'and casefold(s)or ''end
function M.Tuning(level)
 level=math.max(1,math.min(10,math.floor(tonumber(level)or 1)));local f=(level-1)/9
 return {level=level,feet=20+40*f,radius=(20+40*f)*22,damage=1+5*f,cooldown=10000-8000*f,life=30000+15000*f,interval=4000-2000*f,scale=2+1.2*f}
end
local function names(pid)
 if partyCache and partyCache[pid]then return partyCache[pid]end
 local p=player(pid);local t={};if partyCache then partyCache[pid]=t end;if not p then return t end;t[key(p.accountName or p.name)]=true
 local team=_G.BTWTeamGroupMethods or package.loaded['custom.teamGroup']or package.loaded.teamGroup
 if team and type(team.getGroupData)=='function'then local ok,g=pcall(team.getGroupData,pid);if ok and type(g)=='table'then for n,v in pairs(g)do if v then t[key(n)]=true end end end end
 return t
end
function M.Allies(pid,other)
 if pid==other then return true end;local p,q=player(pid),player(other);if not p or not q then return false end
 -- Membership is resolved in both directions while a group update is in flight.
 return names(pid)[key(q.accountName or q.name)]==true or names(other)[key(p.accountName or p.name)]==true
end
local function exterior(cell)
 local loaded=LoadedCells and LoadedCells[cell]
 if loaded then return loaded.isExterior==true end
 return type(cell)=='string'and cell:match('^%-?%d+, %-?%d+$')~=nil
end
local function sameWorld(a,b)
 if not a or not b then return false end;if a==b then return true end
 return exterior(a)and exterior(b)
end
local function dist2(x,y,z,a,b,c)if not x or not y or not z or not a or not b or not c then return math.huge end;return(x-a)^2+(y-b)^2+(z-c)^2 end
local function ownerOK(t)
 if t.actor then
  local c=LoadedCells and LoadedCells[t.cell]
  local o=c and c.data and c.data.objectData and c.data.objectData[t.actorUid]
  local hp=o and o.stats and finite(o.stats.healthCurrent)
  return o==t.actor and hp and hp>0 and not o.deathState and not o.cellChangeTo and o.refId==t.actorRef
     and player(t.victimPid)==t.victim and H.alive(t.victimPid) and H.cell(t.victimPid)==t.cell
 end
 local state=ownerCache and ownerCache[t.pid]
 if not state then
  local p=player(t.pid)
  state={p=p,valid=p and H.alive(t.pid)and H.class(t.pid)==8,cell=p and H.cell(t.pid)}
  if ownerCache then ownerCache[t.pid]=state end
 end
 return state.p==t.player and state.valid and sameWorld(state.cell,t.cell)
end
local function put(n,v)tes3mp.AddClientGlobalInteger('btw_t96_'..n,v,1)end
local function inTrapGrid(t,c)
 if not c or not c.gridX or not c.gridY then return true end
 return c.gridX>=math.floor((t.x-t.radius)/CELL_SIZE)and c.gridX<=math.floor((t.x+t.radius)/CELL_SIZE)
    and c.gridY>=math.floor((t.y-t.radius)/CELL_SIZE)and c.gridY<=math.floor((t.y+t.radius)/CELL_SIZE)
end
local function watched(pid,cell)
 if not next(live)then return 0 end
 local ext=exterior(cell)
 if not ext then
  for _,t in pairs(live)do if not t.actor and cell==t.cell then return 1 end end
  return 0
 end
 local p=player(pid);if not p then return 0 end
 -- Authority can sit in a different grid cell from its actors. Derive
 -- interest from the cells the player loads, not from a radius around PID.
 for _,t in pairs(live)do
  if not t.actor and exterior(t.cell)then
   if inTrapGrid(t,LoadedCells[cell])then return 1 end
   if type(p.cellsLoaded)~='table'then return 1 end
   for _,name in pairs(p.cellsLoaded)do
    local c=LoadedCells[name]
    if c and c.isExterior and c.authority==pid and inTrapGrid(t,c)then return 1 end
   end
  end
 end
 return 0
end
function M.Publish(pid,force)
 if not player(pid)then return end;local cell=H.cell(pid);local x,y,z=position(pid);local rows={}
 for _,t in pairs(live)do
  if sameWorld(cell,t.cell)and ownerOK(t) then
   local visible
   if t.actor then visible=dist2(x,y,z,t.x,t.y,t.z)<=1200^2
   else visible=M.Allies(t.pid,pid)end
   if visible then rows[#rows+1]=t end
  end
 end
 table.sort(rows,function(a,b)if(a.pid==pid)~=(b.pid==pid)then return a.pid==pid end;local da,db=dist2(x,y,z,a.x,a.y,a.z),dist2(x,y,z,b.x,b.y,b.z);return da==db and a.token<b.token or da<db end)
 while #rows>M.MAX_VIEW do table.remove(rows)end
 local stamp=now();local probe=pending[pid];local watch=watched(pid,cell);local bits={tostring(epoch),tostring(watch),tostring(probe and probe.token or 0),tostring(cell)}
 for _,t in ipairs(rows)do bits[#bits+1]=t.token..':'..t.pulse end;local signature=table.concat(bits,'|')
 if not force and published[pid]==signature then return end;published[pid]=signature;revision=revision%8388607+1
 tes3mp.ClearClientGlobals();put('epoch',epoch);put('world',hash(exterior(cell) and 'exterior'or(cell or '')));put('watch',watch);put('probe',probe and probe.token or 0);put('count',#rows)
 for i,t in ipairs(rows)do put(i..'t',t.token);put(i..'k',t.kind);put(i..'l',t.level);put(i..'p',t.pulse);put(i..'x',math.floor(t.x+.5));put(i..'y',math.floor(t.y+.5));put(i..'z',math.floor(t.z+.5));put(i..'left',math.max(1,math.ceil(t.expires-stamp)))
  local sound=0
  if dist2(x,y,z,t.x,t.y,t.z)<AUDIO_RADIUS_SQ131 then
   if t.placedAt131 and stamp-t.placedAt131<=AUDIO_FRESH_MS131 then sound=sound+1 end
   if t.pulseAt131 and stamp-t.pulseAt131<=AUDIO_FRESH_MS131 then sound=sound+2 end
  end
  put(i..'sound',sound)
 end
 put('rev',revision);tes3mp.SendClientScriptGlobal(pid,false,false)
end
local function allPublish()
 nextPublish=now()+1000
 for pid in pairs(Players or{})do M.Publish(pid)end
end
local function token()sequence=sequence%8388607+1;while live[sequence]do sequence=sequence%8388607+1 end;return sequence end
local function count(pid)
 local a,b=0,0
 for _,t in pairs(live)do if not t.actor then b=b+1;if t.pid==pid then a=a+1 end end end
 return a,b
end
local function armTimer()
 if not timer and(next(live)or next(pending))then
  local runtime=rawget(_G,'BTWTimerCompat230')
  if runtime and runtime.installed then
   timer=runtime.After(250,function()timer=nil;M.Poll()end)
  else
   timer=tes3mp.CreateTimerEx('BTWTraps96Tick',250,'')
   if type(timer)=='number'and timer>=0 then tes3mp.StartTimer(timer)end
  end
  if type(timer)~='number'or timer<0 then timer=nil end
 end
end
hash=function(id)
 local h=2166136261;for i=1,#id do local c=id:byte(i);if c>=65 and c<=90 then c=c+32 end
  -- FNV multiplication through 16-bit limbs; no imprecise 32*32 double product.
  local low=h%256;local byte=0;local power=1;local a,b=low,c;for j=1,8 do local aa,bb=a%2,b%2;if aa~=bb then byte=byte+power end;a=math.floor(a/2);b=math.floor(b/2);power=power*2 end
  h=h-low+byte;h=(h*403+(h%256)*16777216)%4294967296
 end;return h%8388607+1
end
local function record(id)
 local s=RecordStores and RecordStores.weapon;local d=s and s.data
 return d and((d.generatedRecords or{})[id]or(d.permanentRecords or{})[id])
end
local function metadata(pid,item,v)
 if not item or type(item.refId)~='string'or item.refId==''or(item.count~=nil and(not finite(item.count)or finite(item.count)<=0))then return 0 end
 if v[10]~=1 or v[1]~=hash(item.refId)or not(v[2]<=8 or v[2]==11)then return nil end
 local t=v[2];local health=v[3];local max=math.max(v[5],v[7],v[9]);local rec=record(item.refId)
 if rec then
  local r=rec;local seen={};for _=1,8 do if not r or not r.baseId or seen[r.baseId]then break end;seen[r.baseId]=true;local parent=record(r.baseId);if not parent then break end;r=parent end
  -- CoreScripts dynamic weapon format. Exact server record wins over native metadata.
  local chop=finite(rec.chopMax or(r and r.chopMax));local slash=finite(rec.slashMax or(r and r.slashMax));local thrust=finite(rec.thrustMax or(r and r.thrustMax))
  if chop and slash and thrust then max=math.max(chop,slash,thrust);health=finite(rec.health or(r and r.health))or health;t=finite(rec.subtype or(r and r.subtype))or t end
 end
 if t==11 then max=max*2 elseif health>0 then local charge=finite(item.charge);if charge and charge>=0 then max=max*math.min(1,charge/health)end end
 return max,t
end
function M.Cast(pid,kind,level)
 local p=player(pid);local node=kind==1 and 8 or kind==2 and 11 or kind==3 and 13
 if not H or not p or not node or H.class(pid)~=8 or not H.alive(pid)or H.level(pid,8,node)<=0 then return false,'Ловушка не изучена.'end
 level=math.min(H.level(pid,8,node),10);local t=M.Tuning(level);local stamp=now()
 if pending[pid]and pending[pid].expires>stamp then return false,'Подождите подтверждения установки.'end
 if stamp<(cooldowns[pid]or 0)then return false,'Восстановление ловушки: '..string.format('%.1f',((cooldowns[pid]or 0)-stamp)/1000)..' с.'end
 local a,b=count(pid);if a>=M.MAX_OWNER or b>=M.MAX_TOTAL then return false,'Достигнут лимит действующих ловушек.'end
 local cell=H.cell(pid);local x,y,z=position(pid);if not cell or not x or not y or not z then return false,'Не удалось определить поверхность.'end
 local eq=p.data.equipment or{};local right=eq[16];if not right or not right.refId or right.refId==''then return false,'Для расчёта ловушки возьмите оружие.'end
 pending[pid]={token=token(),pid=pid,player=p,kind=kind,level=level,expires=stamp+5000,cell=cell,x=x,y=y,z=z,right=right.refId,left=eq[17]and eq[17].refId}
 M.Publish(pid,true);armTimer();return true,'Установка ловушки: сверка оружия и поверхности…'
end
local function weapons(pid,cmd)
 local q=pending[pid];local stamp=now();if #cmd~=25 or not q or q.player~=player(pid)or q.expires<stamp or tonumber(cmd[3])~=epoch or tonumber(cmd[4])~=q.token then return false end
 local z=integer(cmd[5],-8000000,8000000);local v={};for i=1,20 do v[i]=integer(cmd[i+5],0,(i==1 or i==11)and 8388607 or(i==3 or i==13)and 65535 or 255);if not v[i]then return false end end
 -- Command has name/action/epoch/token/z +20 fields =25 tokens.
 local p=player(pid);local eq=p.data.equipment or{};local x,y,pz=position(pid)
 if not H.alive(pid)or H.class(pid)~=8 or not sameWorld(H.cell(pid),q.cell) or not z or not x or dist2(x,y,pz,q.x,q.y,q.z)>64^2 or math.abs(z-pz)>160 or not eq[16]or eq[16].refId~=q.right or(eq[17]and eq[17].refId)~=q.left then pending[pid]=nil;M.Publish(pid,true);return false end
 local base,rightType=metadata(pid,eq[16],v);if not base then return false end
 if eq[17]then
  local left={};for i=1,10 do left[i]=v[i+10]end
  local other,leftType=metadata(pid,eq[17],left)
  if other and H.allowOffhand(H.unlock(pid),rightType,leftType)then base=base+other end
 end
 local strength=math.max(0,finite(H.strength(p))or 0);base=base*(.5+strength*.01)
 if base<=0 then pending[pid]=nil;M.Publish(pid,true);return false end
 local tune=M.Tuning(q.level);local a,b=count(pid);if a>=M.MAX_OWNER or b>=M.MAX_TOTAL then pending[pid]=nil;M.Publish(pid,true);return false end
 -- Recheck learned level after asynchronous proof, e.g. skill reset while waiting.
 local node=q.kind==1 and 8 or q.kind==2 and 11 or 13;if H.level(pid,8,node)<q.level then pending[pid]=nil;M.Publish(pid,true);return false end
 q.placedAt131=stamp;q.x,q.y,q.z,q.cell=x,y,z,H.cell(pid);q.damage=base*tune.damage;q.radius=tune.radius;q.interval=tune.interval;q.expires=stamp+tune.life;q.next=stamp;q.pulse=0
 live[q.token]=q;pending[pid]=nil;cooldowns[pid]=stamp+tune.cooldown;allPublish();return true
end
local function objOwner(uid,o)
 local summ=o.summon and o.summon.summoner;if type(summ)=='table'then
  local name=key(summ.playerName or summ.accountName or summ.name)
  if summ.pid~=nil then return tonumber(summ.pid)or false end
  for pid,p in pairs(Players or{})do if key(p.accountName or p.name)==name then return pid end end;return false
 end
 local owner
 for pid,p in pairs(Players or{})do if p.summons and p.summons[uid]then if owner and owner~=pid then return false end;owner=pid end end;return owner
end
-- Use the native ObjectHit event from the cell authority. Coordinates, tier,
-- encounter lifetime and the single eligible victim are resolved server-side.
local function actorHit178(pid,cell,target,hit)
 if not H.tierLevel or not H.authority or not H.damagePlayer101 or not hit.hit
  or hit.hittingPid~=nil or hit.hit.success~=true or(finite(hit.hit.damage)or 0)<=0
  or not player(pid)or H.authority(cell)~=pid then return false end
 local uid=hit.hittingUniqueIndex
 if type(uid)~='string'or #uid>21 or uid=='0-0'or not uid:match('^%d+%-%d+$')then return false end
 local c=LoadedCells[cell];local o=c and c.data and c.data.objectData and c.data.objectData[uid]
 local level=o and H.tierLevel(o.refId)
 if not npcTrapKind[level]or o.cellChangeTo or o.deathState or o.summon
    or key(hit.hittingRefId)~=key(o.refId)or not o.stats or(finite(o.stats.healthCurrent)or 0)<=0 then return false end
 local victim=player(target)
 if not victim or H.cell(target)~=cell or not H.alive(target)then return false end
 local stamp=now();local actorKey=cell..'|'..uid
 if (actorCooldown[actorKey]or 0)>stamp then return false end
 local existing=0
 for _,t in pairs(live)do if t.actor then
  if t.cell==cell and t.actorUid==uid then return false end
  existing=existing+1
 end end
 if existing>=ACTOR_TRAP_CAP or objOwner(uid,o)~=nil then return false end
 local x,y,z=H.objPos(o);x,y,z=finite(x),finite(y),finite(z)
 if not x or not y or not z or math.abs(x)>8000000 or math.abs(y)>8000000 or math.abs(z)>8000000 then return false end
 local a,b,d=position(target)
 if dist2(x,y,z,a,b,d)>384^2 then return false end
 local entries=0
 for k,untilAt in pairs(actorCooldown)do
  if untilAt<=stamp then actorCooldown[k]=nil else entries=entries+1 end
 end
 if entries>=ACTOR_COOLDOWN_CAP then return false end
 actorCooldown[actorKey]=stamp+17000-level*500
 local id=token()
 live[id]={token=id,actor=o,actorUid=uid,actorRef=o.refId,cell=cell,victimPid=target,victim=victim,
  kind=npcTrapKind[level],level=level,x=x,y=y,z=z,radius=88+16*level,damage=8+3*level,
  pulse=0,next=stamp+1000,expires=stamp+8500,placedAt131=stamp}
 allPublish();armTimer()
 if H.actorSlow then H.actorSlow(cell,uid,x,y,z,level) end
 return true
end
local function targetKind(cell,uid,o,stamp)
 local c=classes[cell..'|'..uid];if c and c.authority==LoadedCells[cell].authority and c.untilAt>=stamp then return c.kind end
 if o.isCreature==true then return 1 end
 local ai=o.ai;if ai and enumerations.ai and ai.action==enumerations.ai.COMBAT then return 2 end
 local s=RecordStores and RecordStores.creature;local d=s and s.data;if d and((d.generatedRecords or{})[o.refId]or(d.permanentRecords or{})[o.refId])then return 1 end
 return 0
end
local function exteriorGrid()
 local grid,unknown={},{}
 for name,c in pairs(LoadedCells or{})do
  if c.isExterior==true then
   local x,y=c.gridX,c.gridY
   if not x or not y then x,y=name:match('^(%-?%d+),%s*(%-?%d+)$');x,y=tonumber(x),tonumber(y)end
   if x and y then
    local row=grid[x]or{};grid[x]=row
    local entries=row[y]or{};row[y]=entries;entries[#entries+1]=name
   else unknown[#unknown+1]=name end
  end
 end
 return {grid=grid,unknown=unknown}
end
local function findCellTargets(t,cellName,stamp,snapshots,seen,out,r2)
 local c=LoadedCells and LoadedCells[cellName]
 if not c or not c.data or not c.data.objectData then return end
 if not snapshots[c]then
  if c.SaveActorPositions then c:SaveActorPositions()end
  if c.SaveActorStatsDynamic then c:SaveActorStatsDynamic()end
  snapshots[c]=true
 end
 for _,uid in pairs(c.data.packets and c.data.packets.actorList or{})do
  uid=tostring(uid);local o=c.data.objectData[uid];local hp=o and o.stats and finite(o.stats.healthCurrent)
  if not seen[uid]and hp and hp>0 and not o.cellChangeTo then
   local x,y,z=H.objPos(o);local distance=dist2(t.x,t.y,t.z,x,y,z)
   if distance<=r2 then
    local owner=objOwner(uid,o)
    if owner~=false and(owner==nil or not M.Allies(t.pid,owner))then
     local kind=targetKind(cellName,uid,o,stamp)
     if kind>0 and kind<=2 then out[#out+1]={cell=cellName,uid=uid,distance=distance};seen[uid]=true end
    end
   end
  end
 end
end
local function targets(t,stamp,snapshots)
 local out={};local r2=t.radius^2;local seen={}
 if H.damagePlayer101 then for pid in pairs(Players or{})do
  if player(pid)and H.alive(pid)and sameWorld(H.cell(pid),t.cell)then
   local x,y,z=position(pid);local distance=dist2(t.x,t.y,t.z,x,y,z)
   if distance<=r2 and not M.Allies(t.pid,pid)then out[#out+1]={pid=pid,uid='p:'..pid,distance=distance}end
  end
 end end
 findCellTargets(t,t.cell,stamp,snapshots,seen,out,r2)
 if exterior(t.cell)then
  if not snapshots.exterior then snapshots.exterior=exteriorGrid()end
  local grid=snapshots.exterior
  local radius=t.radius
 for x=math.floor((t.x-radius)/CELL_SIZE),math.floor((t.x+radius)/CELL_SIZE)do
   local row=grid.grid[x]
   if row then for y=math.floor((t.y-radius)/CELL_SIZE),math.floor((t.y+radius)/CELL_SIZE)do
    for _,name in ipairs(row[y]or{})do
     if name~=t.cell then findCellTargets(t,name,stamp,snapshots,seen,out,r2)end
    end
   end end
  end
  for _,name in ipairs(grid.unknown)do
   if name~=t.cell then findCellTargets(t,name,stamp,snapshots,seen,out,r2)end
  end
 end
 table.sort(out,function(a,b)return a.distance==b.distance and a.uid<b.uid or a.distance<b.distance end);while #out>M.MAX_TARGETS do table.remove(out)end;return out
end
function M.Poll()
 local runtime=rawget(_G,'BTWTimerCompat230')
 if timer and runtime and runtime.installed then runtime.Retire(timer)end
 timer=nil;local stamp=now();local snapshots={};local criticalDirty101,dirty=false,false;partyCache={};ownerCache={}
 for id,t in pairs(live)do
  if not ownerOK(t)or stamp>=t.expires then live[id]=nil;dirty=true
  elseif t.actor then
   if stamp>=t.next then
    local x,y,z=position(t.victimPid)
    if dist2(t.x,t.y,t.z,x,y,z)<=t.radius^2 then
     H.damagePlayer101(t.victimPid,t.damage,nil,t.kind,t.token)
     t.pulse=1;t.pulseAt131=stamp;t.next=math.huge;t.expires=math.min(t.expires,stamp+1650);dirty=true
    end
   end
  elseif stamp>=t.next then
   local list=targets(t,stamp,snapshots)
   if #list>0 then
    -- Recheck immunity at the damage edge, including party-owned summons.
    for _,a in ipairs(list)do
     if a.pid~=nil then
      if player(a.pid)and H.alive(a.pid)and not M.Allies(t.pid,a.pid)then
       local mult=H.critical101 and H.critical101(t.pid)or 1
       H.damagePlayer101(a.pid,t.damage*mult,t.pid,t.kind,t.token)
       if mult>1 and H.noticePlayer101 then H.noticePlayer101(a.pid,t.pid);criticalDirty101=true end
      end
     else
     local o=LoadedCells[a.cell].data.objectData[a.uid];local owner=o and objOwner(a.uid,o)
     if o and owner~=false and(owner==nil or not M.Allies(t.pid,owner))then
      local mult=H.critical101 and H.critical101(t.pid)or 1
      H.damage(a.cell,a.uid,t.damage*mult,t.pid,t.kind,t.token)
      if mult>1 and H.notice101 then H.notice101(a.cell,a.uid,t.pid);criticalDirty101=true end
     end end
    end
    t.pulse=t.pulse%8388607+1;t.pulseAt131=stamp;t.next=stamp+t.interval;dirty=true
   end
  end
 end
 for pid,q in pairs(pending)do if q.player~=player(pid)or q.expires<=stamp then pending[pid]=nil;dirty=true end end
 for k,c in pairs(classes)do if c.untilAt<stamp then classes[k]=nil end end
 if criticalDirty101 and H.flush101 then H.flush101()end
 if dirty or (next(live) and stamp>=nextPublish)then allPublish()end
 partyCache=nil;ownerCache=nil;armTimer()
end
function M.Command(pid,cmd)
 if not player(pid)or type(cmd)~='table'then return false end
 if cmd[2]=='weapons'then return weapons(pid,cmd)end
 if cmd[2]~='actors'or tonumber(cmd[3])~=epoch or #cmd<6 or(#cmd-3)%3~=0 or #cmd>27 then return false end
 local stamp=now();local rr=reportRate[pid];if not rr or stamp-rr.at>=1000 then rr={at=stamp,n=0};reportRate[pid]=rr end;if rr.n>=8 then return false end;rr.n=rr.n+1
 local cell=H.cell(pid);local c=cell and LoadedCells[cell]
 if not c or(not c.isExterior and c.authority~=pid)or watched(pid,cell)~=1 then return false end
 local candidates,seen={},{ }
 local function add(name)
  local loaded=LoadedCells[name]
  if not loaded or seen[name]or loaded.authority~=pid or not sameWorld(cell,name)then return end
  seen[name]=true
  for _,t in pairs(live)do
   if not t.actor and sameWorld(name,t.cell)and(not loaded.isExterior or inTrapGrid(t,loaded))then
    candidates[#candidates+1]=name;return
   end
  end
 end
 add(cell)
 local p=player(pid)
 if c.isExterior and p then
  if type(p.cellsLoaded)=='table'then
   for _,name in pairs(p.cellsLoaded)do add(name)end
  else
   for name in pairs(LoadedCells)do add(name)end
  end
 end
 for i=4,#cmd,3 do local r,m,k=integer(cmd[i],0,4294967295),integer(cmd[i+1],0,4294967295),integer(cmd[i+2],1,3)
  if r and m and k then local uid=r..'-'..m;for _,name in ipairs(candidates)do
   local loaded=LoadedCells[name];local o=loaded.data and loaded.data.objectData and loaded.data.objectData[uid]
    if o and o.stats and not o.cellChangeTo then classes[name..'|'..uid]={kind=k,authority=pid,untilAt=stamp+2500};break end
  end end
 end;return true
end
function M.Clear(pid)
 for id,t in pairs(live)do if t.pid==pid or t.victimPid==pid then live[id]=nil end end;pending[pid]=nil;cooldowns[pid]=nil;published[pid]=nil;reportRate[pid]=nil
end
function M.Install(host)
 H=host
 _G.BTWTraps96Tick=M.Poll
 customCommandHooks.registerCommand('btwtrap96',M.Command)
 customEventHooks.registerHandler('OnObjectHit',function(status,pid,cell,_,targets)
  if status and(status.validDefaultHandler==false or status.validCustomHandlers==false)then return end
  for target,hit in pairs(targets or{})do actorHit178(pid,cell,target,hit)end
 end)
 customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)loginPlayers121[pid]=nil;M.Clear(pid);allPublish()end)
 customEventHooks.registerHandler('OnPlayerDeath',function(_,pid)M.Clear(pid);allPublish()end)
 local function finishLogin121(status,pid)
  if status and(status.validDefaultHandler==false or status.validCustomHandlers==false)then return end
  local p=player(pid);if not p or loginPlayers121[pid]==p then return end
  M.Clear(pid);M.Publish(pid,true);loginPlayers121[pid]=p
 end
 customEventHooks.registerHandler('OnPlayerFinishLogin',finishLogin121)
 customEventHooks.registerHandler('OnPlayerEndCharGen',finishLogin121)
 customEventHooks.registerHandler('OnPlayerAuthentified',finishLogin121)
 customEventHooks.registerHandler('OnPlayerCellChange',function(_,pid)
  local where=H.cell(pid)
  for id,t in pairs(live)do if(t.pid==pid and not sameWorld(where,t.cell))or(t.victimPid==pid and where~=t.cell)then live[id]=nil end end
  local q=pending[pid];if q and not sameWorld(H.cell(pid),q.cell)then pending[pid]=nil end
  published[pid]=nil;allPublish()
 end)
 return M
end
M._test={live=live,pending=pending,classes=classes,epoch=function()return epoch end,hash=hash,weapons=weapons,metadata=metadata}
return M
