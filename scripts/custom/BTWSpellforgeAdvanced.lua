-- BTW Spellforge Advanced P5 / TES3MP 0.8.1
-- Multiplayer-safe adaptation of Nifty Spell Pack mechanics for BTW.
-- Projection, Contingency, Alacrity and Pocket are authoritative on the server.
local M = {}
local Skills = require("custom.btwSkills")

M.version = 5
M.config = {
    maxPockets = 5,
    maxPocketStacks = 64,
    pocketCapacityPerMastery = 50, -- magnitude-equivalent weight units
    alacrityDuration = 60,
    alacrityMagnitudePerMastery = 10, -- 100 magnitude -> 4x
    alacrityMaxMagnitude = 100,
    castSpeedMax = 400,
    contingencyDuration = 3600,
    soulStrainSeconds = 24 * 60 * 60,
    contingencyPayloadMax = 8,
    projectionDuration = 60,
    projectionRadiusBase = 400,
    projectionRadiusPerMastery = 160,
    greaterProjectionRadiusBase = 300,
    greaterProjectionRadiusPerMastery = 100,
    projectionTickMs = 500,
    projectionBodyHealth = 100000,
    projectionGreaterLevel = 6,
    safeAnchorLimit = 96,
    wildCooldown = 120,
    wildRadiusCellsBase = 4,
    wildRadiusCellsPerLevel = 2,
    wildAirborneChance = 0.08,
    wildAirborneMin = 900,
    wildAirborneMax = 2400,
}

local LEGACY_SPELL = {
    projection = {id="btw_p4_projection"}, greater = {id="btw_p4_projection_greater"},
    alacrity = {id="btw_p4_alacrity"}, pocket = {id="btw_p4_pocket"}, contingency = {id="btw_p4_contingency"},
}
local P4_IDS = {}
for _,d in pairs(LEGACY_SPELL) do P4_IDS[d.id]=true end

local GUI_POCKETS = 9480
local GUI_ACTION = 9481
local GUI_DEPOSIT = 9482
local GUI_WITHDRAW = 9483
local GUI_COLLAPSE = 9484

local ready, runtime, gui = {}, {}, {}
local tickTimer = nil

local function now() return os.time() end
local function lower(v) return type(v)=="string" and string.lower(v) or "" end
local function player(pid)
    local p=Players[pid]
    return p and p:IsLoggedIn() and p or nil
end
local function p4data(p)
    p.data.btwP4 = p.data.btwP4 or {}
    local d=p.data.btwP4
    d.pockets=d.pockets or {}
    d.contingencyPayload=d.contingencyPayload or {}
    d.nextPocketId=math.max(1,math.floor(tonumber(d.nextPocketId) or 1))
    return d
end
local function save(p)
    local ok,r=pcall(p.QuicksaveToDrive,p)
    return ok and r~=false
end
local function mastery(pid)
    return math.max(0,math.min(10,math.floor(tonumber(Skills.GetMasteryLevel(pid,3)) or 0)))
end
local function sorcerer(pid) return mastery(pid)>0 end
local function deep(v,seen)
    if type(v)~="table" then return v end
    seen=seen or {};if seen[v] then return seen[v] end
    local o={};seen[v]=o;for k,x in pairs(v) do o[deep(k,seen)]=deep(x,seen) end;return o
end
local function entryId(entry)
    if type(entry)=="table" then return entry.spellId or entry.refId end
    return entry
end
local function hasSpell(p,id)
    local n=lower(id)
    for _,e in pairs(p.data.spellbook or {}) do if lower(entryId(e))==n then return true end end
    return false
end
local function addSpell(p,id)
    if hasSpell(p,id) then return false end
    p.data.spellbook=p.data.spellbook or {};p.data.spellbook[#p.data.spellbook+1]=id;return true
end
local function removeSpell(p,id)
    local n=lower(id);local changed=false
    for i=#(p.data.spellbook or {}),1,-1 do if lower(entryId(p.data.spellbook[i]))==n then table.remove(p.data.spellbook,i);changed=true end end
    return changed
end
local function syncSpellforge(pid)
    if Skills and Skills.SyncSpellforge then pcall(Skills.SyncSpellforge,pid,nil,0) end
end

-- P5 migration: the P4 mechanics are no longer standalone spells.  They are
-- exposed by existing/additional BTW skill-book entries, so remove stale P4 IDs
-- without creating another parallel progression layer.
function M.Prepare(pid)
    local p=player(pid);if not p then return false end
    local changed=false
    for _,d in pairs(LEGACY_SPELL) do changed=removeSpell(p,d.id) or changed end
    if changed then save(p);p:LoadSpellbook() end
    ready[pid]=true
    return true
end

-- ---------------- Central CastTiming / Alacrity ----------------
local function alacrityState(pid)
    local p=player(pid);if not p then return 0 end
    local d=p4data(p);local expiry=tonumber(d.alacrityUntil) or 0
    if expiry<=now() then return 0 end
    return math.max(0,math.min(M.config.alacrityMaxMagnitude,math.floor(tonumber(d.alacrityMagnitude) or 0)))
end
function M.GetCastSpeedPercent(pid,basePercent)
    local base=math.max(100,math.min(M.config.castSpeedMax,math.floor(tonumber(basePercent) or 100)))
    local mag=alacrityState(pid);if mag<=0 then return base end
    local value=math.min(M.config.castSpeedMax,math.floor(base*(100+3*mag)/100+0.5))
    -- Existing Spellforge transport stores speed in 20% steps. One quantizer keeps animation/network timing identical.
    value=100+math.floor((value-100+10)/20)*20
    return math.max(100,math.min(M.config.castSpeedMax,value))
end
function M.StartAlacrity(pid,skillLevel)
    local p=player(pid);local level=math.max(0,math.min(10,math.floor(tonumber(skillLevel) or tonumber(Skills.GetSkillLevel(pid,2,2)) or 0)))
    if not p or level<=0 then return false,"Проворство недоступно: изучите Скорость колдовства." end
    local d=p4data(p);d.alacrityMagnitude=math.min(M.config.alacrityMaxMagnitude,level*M.config.alacrityMagnitudePerMastery)
    d.alacrityUntil=now()+M.config.alacrityDuration;save(p);syncSpellforge(pid)
    tes3mp.SendMessage(pid,"Проворство: скорость сотворения "..M.GetCastSpeedPercent(pid,100).."% на "..M.config.alacrityDuration.." с.\n",false)
    return true
end

-- ---------------- Projection / physical body anchor ----------------
local function insertPacket(cell,name,uid)
    if not cell or not cell.data or not cell.data.packets then return end
    cell.data.packets[name]=cell.data.packets[name] or {}
    if tableHelper and tableHelper.insertValueIfMissing then tableHelper.insertValueIfMissing(cell.data.packets[name],uid)
    else for _,v in pairs(cell.data.packets[name]) do if v==uid then return end end;cell.data.packets[name][#cell.data.packets[name]+1]=uid end
end
local function removeActive(pid,id)
    local p=player(pid);if not p then return end
    if p.data.spellsActive then p.data.spellsActive[id]=nil end
    local spells={[id]={{displayName=id,stackingState=false,effects={}}}}
    tes3mp.ClearSpellsActiveChanges(pid);tes3mp.SetSpellsActiveChangesAction(pid,enumerations.spellbook.REMOVE)
    p:SaveSpellsActive({spellsActive=spells,action=enumerations.spellbook.REMOVE})
    packetBuilder.AddPlayerSpellsActive(pid,spells,enumerations.spellbook.REMOVE);tes3mp.SendSpellsActiveChanges(pid,true)
end
local function addProjectionVeil(pid,duration)
    local p=player(pid);if not p then return end
    local id="btw_p5_projection_veil"
    local spells={[id]={{displayName="Астральная проекция",stackingState=false,effects={{id=40,magnitude=100,duration=duration,timeLeft=duration,arg=-1}}}}}
    tes3mp.ClearSpellsActiveChanges(pid);tes3mp.SetSpellsActiveChangesAction(pid,enumerations.spellbook.ADD)
    p:SaveSpellsActive({spellsActive=spells,action=enumerations.spellbook.ADD});packetBuilder.AddPlayerSpellsActive(pid,spells,enumerations.spellbook.ADD);tes3mp.SendSpellsActiveChanges(pid,true)
end
local function returnToOrigin(pid,r)
    if not r or not r.origin then return end
    local o=r.origin
    tes3mp.SetCell(pid,o.cell);tes3mp.SetPos(pid,o.x,o.y,o.z);tes3mp.SetRot(pid,o.rx,o.rz);tes3mp.SendCell(pid);tes3mp.SendPos(pid)
    local p=player(pid);if p then p.data.location=p.data.location or {};local l=p.data.location;l.cell=o.cell;l.posX=o.x;l.posY=o.y;l.posZ=o.z;l.rotX=o.rx;l.rotZ=o.rz;save(p) end
end
local function projectionBodyOwner(cellDescription,uid)
    local cell=LoadedCells[cellDescription];local d=cell and cell.data and cell.data.objectData and cell.data.objectData[uid]
    local b=d and d.btwProjectionBody;if not b then return nil,nil,d end
    local pid=tonumber(b.ownerPid)
    if pid and player(pid) and (not b.ownerName or Players[pid].accountName==b.ownerName) then return pid,b,d end
    if b.ownerName and logicHandler.IsPlayerNameLoggedIn and logicHandler.IsPlayerNameLoggedIn(b.ownerName) then
        local p=logicHandler.GetPlayerByName(b.ownerName);if p then return p.pid,b,d end
    end
    return nil,b,d
end
local function spawnProjectionBody(pid,pr)
    local p=player(pid);if not p then return false,"Игрок недоступен." end
    local store=RecordStores and RecordStores["npc"];if not store or not store.GetGeneratedRecordId or not store.SaveGeneratedRecords then return false,"NPC record store недоступен." end
    local ch=p.data.character or {};local st=p.data.stats or {}
    local id=store:GetGeneratedRecordId();local classId=ch.class
    if not classId or classId=="custom" then classId="warrior" end
    local rec={name="Астральное тело: "..tostring(p.name or p.accountName or pid),gender=ch.gender,race=ch.race,hair=ch.hair,head=ch.head,class=classId,
        level=math.max(1,math.floor(tonumber(st.level) or 1)),health=M.config.projectionBodyHealth,magicka=math.max(1,math.floor(tonumber(st.magickaBase) or 100)),
        fatigue=math.max(1,math.floor(tonumber(st.fatigueBase) or 100)),aiFight=0,aiFlee=0,aiAlarm=0,aiServices=0,autoCalc=0}
    store:SaveGeneratedRecords({[id]=rec});if store.QuicksaveToDrive then store:QuicksaveToDrive() end
    local o=pr.origin;local loc={posX=o.x,posY=o.y,posZ=o.z,rotX=o.rx or 0,rotY=0,rotZ=o.rz or 0}
    local ok,uid=pcall(logicHandler.CreateObjectAtLocation,o.cell,loc,{refId=id},"spawn")
    if not ok or not uid then return false,"Не удалось создать физическое тело." end
    local cell=LoadedCells[o.cell];local d=cell and cell.data.objectData[uid]
    if not d then return false,"Body-anchor не появился в ячейке." end
    d.equipment=deep(p.data.equipment or {})
    d.stats={healthBase=M.config.projectionBodyHealth,healthCurrent=M.config.projectionBodyHealth,healthModified=M.config.projectionBodyHealth,
        magickaBase=rec.magicka,magickaCurrent=rec.magicka,magickaModified=rec.magicka,fatigueBase=rec.fatigue,fatigueCurrent=rec.fatigue,fatigueModified=rec.fatigue}
    d.ai={action=enumerations.ai.CANCEL};d.btwProjectionBody={ownerPid=pid,ownerName=p.accountName,createdAt=now(),recordId=id}
    insertPacket(cell,"equipment",uid);insertPacket(cell,"statsDynamic",uid);insertPacket(cell,"ai",uid)
    for _,vpid in pairs(cell.visitors or {}) do
        if cell.LoadActorEquipment then pcall(cell.LoadActorEquipment,cell,vpid,cell.data.objectData,{uid}) end
        if cell.LoadActorStatsDynamic then pcall(cell.LoadActorStatsDynamic,cell,vpid,cell.data.objectData,{uid}) end
        if cell.LoadActorAI then pcall(cell.LoadActorAI,cell,vpid,cell.data.objectData,{uid}) end
    end
    if cell.Save then cell:Save() end
    pr.bodyCell=o.cell;pr.bodyUniqueIndex=uid;pr.bodyRefId=id
    return true
end
local function deleteProjectionBody(pr)
    if not pr or not pr.bodyCell or not pr.bodyUniqueIndex then return end
    local cell=LoadedCells[pr.bodyCell];local refId=pr.bodyRefId
    if logicHandler.DeleteObjectForEveryone then pcall(logicHandler.DeleteObjectForEveryone,pr.bodyCell,pr.bodyUniqueIndex) end
    cell=LoadedCells[pr.bodyCell]
    if cell and refId and logicHandler.IsGeneratedRecord and logicHandler.IsGeneratedRecord(refId) and cell.RemoveLinkToRecord then pcall(cell.RemoveLinkToRecord,cell,"npc",refId,pr.bodyUniqueIndex) end
end
function M.EndProjection(pid,reason)
    local r=runtime[pid];if not r or not r.projection then return false end
    local pr=r.projection
    if pr.greater and pr.noclip then pcall(logicHandler.RunConsoleCommandOnPlayer,pid,"tcl",false) end
    removeActive(pid,"btw_p5_projection_veil");returnToOrigin(pid,pr);deleteProjectionBody(pr);r.projection=nil
    if reason then tes3mp.SendMessage(pid,"Проекция завершена: "..reason..".\n",false) end
    return true
end
function M.StartProjection(pid,skillLevel)
    local p=player(pid);local level=math.max(0,math.min(10,math.floor(tonumber(skillLevel) or tonumber(Skills.GetSkillLevel(pid,3,17)) or 0)))
    if not p or level<=0 then return false,"Астральная проекция не изучена." end
    runtime[pid]=runtime[pid] or {}
    if runtime[pid].projection then M.EndProjection(pid,"возвращение в тело");return true end
    local greater=level>=M.config.projectionGreaterLevel
    local cell=tes3mp.GetCell(pid);local x,y,z=tes3mp.GetPosX(pid),tes3mp.GetPosY(pid),tes3mp.GetPosZ(pid)
    local radius=(greater and M.config.greaterProjectionRadiusBase or M.config.projectionRadiusBase)+level*(greater and M.config.greaterProjectionRadiusPerMastery or M.config.projectionRadiusPerMastery)
    local pr={greater=greater,radius=radius,expires=now()+M.config.projectionDuration,
        origin={cell=cell,x=x,y=y,z=z,rx=tes3mp.GetRotX(pid),rz=tes3mp.GetRotZ(pid)},noclip=false}
    local ok,msg=spawnProjectionBody(pid,pr);if not ok then return false,msg end
    runtime[pid].projection=pr;addProjectionVeil(pid,M.config.projectionDuration+5)
    if greater then local xok=pcall(logicHandler.RunConsoleCommandOnPlayer,pid,"tcl",false);pr.noclip=xok end
    tes3mp.SendMessage(pid,(greater and "Высшая проекция" or "Проекция")..": физическое тело оставлено в мире; радиус "..radius..", длительность "..M.config.projectionDuration.." с. Повторное применение возвращает в тело.\n",false)
    return true
end
function M.IsProjected(pid) return runtime[pid] and runtime[pid].projection~=nil end
local function projectionTick(pid,r)
    local pr=r.projection;if not pr then return end
    local p=player(pid);if not p then runtime[pid]=nil;return end
    if now()>=pr.expires then M.EndProjection(pid,"истекло время");return end
    if not LoadedCells[pr.bodyCell] or not LoadedCells[pr.bodyCell].data.objectData[pr.bodyUniqueIndex] then M.EndProjection(pid,"физическое тело потеряно");return end
    if tes3mp.GetCell(pid)~=pr.origin.cell then M.EndProjection(pid,"слишком далеко от тела");return end
    local x,y,z=tes3mp.GetPosX(pid),tes3mp.GetPosY(pid),tes3mp.GetPosZ(pid)
    local dx,dy,dz=x-pr.origin.x,y-pr.origin.y,z-pr.origin.z;local d2=dx*dx+dy*dy+dz*dz;local max=pr.radius
    if d2>max*max and d2>0 then local len=math.sqrt(d2);local q=max/len;tes3mp.SetPos(pid,pr.origin.x+dx*q,pr.origin.y+dy*q,pr.origin.z+dz*q);tes3mp.SetRot(pid,tes3mp.GetRotX(pid),tes3mp.GetRotZ(pid));tes3mp.SendPos(pid) end
end

-- ---------------- Wild Intervention ----------------
local function exteriorGrid(cell)
    local a,b=string.match(tostring(cell or ""),"^%s*(-?%d+)%s*,%s*(-?%d+)%s*$")
    if not a then return nil end;return tonumber(a),tonumber(b)
end
local function rememberSafeAnchor(pid)
    local p=player(pid);if not p then return end;local cell=tes3mp.GetCell(pid);local gx,gy=exteriorGrid(cell);if not gx then return end
    local d=p4data(p);d.safeAnchors=d.safeAnchors or {};local key=tostring(gx)..","..tostring(gy)
    local e={cell=cell,x=tes3mp.GetPosX(pid),y=tes3mp.GetPosY(pid),z=tes3mp.GetPosZ(pid),rx=tes3mp.GetRotX(pid),rz=tes3mp.GetRotZ(pid),gx=gx,gy=gy,seen=now()}
    local found=nil;for i,v in ipairs(d.safeAnchors) do if v and v.key==key then found=i;break end end;e.key=key
    if found then d.safeAnchors[found]=e else d.safeAnchors[#d.safeAnchors+1]=e end
    while #d.safeAnchors>M.config.safeAnchorLimit do table.remove(d.safeAnchors,1) end;save(p)
end
local function wildCandidates(pid,level)
    local p=player(pid);local d=p and p4data(p);local out={};if not d then return out end
    local cgx,cgy=exteriorGrid(tes3mp.GetCell(pid));local radius=M.config.wildRadiusCellsBase+level*M.config.wildRadiusCellsPerLevel
    for _,a in ipairs(d.safeAnchors or {}) do if a and a.cell and a.x and (not cgx or ((a.gx-cgx)^2+(a.gy-cgy)^2<=radius*radius)) and a.cell~=tes3mp.GetCell(pid) then out[#out+1]=a end end
    for opid,op in pairs(Players) do if opid~=pid and op and op:IsLoggedIn() then local c=tes3mp.GetCell(opid);local gx,gy=exteriorGrid(c);if gx and (not cgx or ((gx-cgx)^2+(gy-cgy)^2<=radius*radius)) then out[#out+1]={cell=c,x=tes3mp.GetPosX(opid),y=tes3mp.GetPosY(opid),z=tes3mp.GetPosZ(opid),rx=0,rz=tes3mp.GetRotZ(opid),gx=gx,gy=gy} end end end
    return out
end
local function addArrivalProtection(pid,airborne)
    local p=player(pid);if not p then return end
    p.data.stats=p.data.stats or {};p.data.stats.fatigueCurrent=0;tes3mp.SetFatigueCurrent(pid,0);tes3mp.SendStatsDynamic(pid)
    local effects={{id=45,magnitude=1,duration=2,timeLeft=2,arg=-1}}
    if airborne then effects[#effects+1]={id=10,magnitude=25,duration=12,timeLeft=12,arg=-1} end
    local id="btw_p5_wild_arrival";local spells={[id]={{displayName="Дикое вмешательство",stackingState=false,effects=effects}}}
    tes3mp.ClearSpellsActiveChanges(pid);tes3mp.SetSpellsActiveChangesAction(pid,enumerations.spellbook.ADD);p:SaveSpellsActive({spellsActive=spells,action=enumerations.spellbook.ADD});packetBuilder.AddPlayerSpellsActive(pid,spells,enumerations.spellbook.ADD);tes3mp.SendSpellsActiveChanges(pid,true)
end
function M.WildIntervention(pid,skillLevel)
    local p=player(pid);local level=math.max(0,math.min(10,math.floor(tonumber(skillLevel) or tonumber(Skills.GetSkillLevel(pid,3,20)) or 0)))
    if not p or level<=0 then return false,"Дикое вмешательство не изучено." end
    if M.IsProjected(pid) then M.EndProjection(pid,"Дикое вмешательство") end
    local d=p4data(p);local left=(tonumber(d.wildUntil) or 0)-now();if left>0 then return false,"Дикое вмешательство: перезарядка "..math.ceil(left).." с." end
    rememberSafeAnchor(pid);local cand=wildCandidates(pid,level);if #cand<1 then return false,"Нет подтверждённой безопасной наружной точки в доступном радиусе." end
    local a=cand[math.random(1,#cand)];local airborne=math.random()<M.config.wildAirborneChance;local z=a.z
    if airborne then z=z+math.random(M.config.wildAirborneMin,M.config.wildAirborneMax) end
    tes3mp.SetCell(pid,a.cell);tes3mp.SetPos(pid,a.x,a.y,z);tes3mp.SetRot(pid,a.rx or 0,a.rz or 0);tes3mp.SendCell(pid);tes3mp.SendPos(pid)
    p.data.location=p.data.location or {};local l=p.data.location;l.cell=a.cell;l.posX=a.x;l.posY=a.y;l.posZ=z;l.rotX=a.rx or 0;l.rotZ=a.rz or 0
    d.wildUntil=now()+M.config.wildCooldown;save(p);addArrivalProtection(pid,airborne)
    tes3mp.SendMessage(pid,"Дикое вмешательство: нестабильный перенос завершён"..(airborne and " — выброс высоты, активирован Slowfall" or "")..".\n",false)
    return true
end

-- ---------------- Contingency ----------------
local function payloadCount(t) local n=0;for _ in pairs(t or {}) do n=n+1 end;return n end
local function refreshEffects(spells)
    local out=deep(spells or {})
    for _,instances in pairs(out) do for _,inst in pairs(instances or {}) do for _,e in ipairs(inst.effects or {}) do e.timeLeft=e.duration end end end
    return out
end
local function clearAllActive(pid,p)
    p.data.spellsActive={}
    tes3mp.ClearSpellsActiveChanges(pid);tes3mp.SetSpellsActiveChangesAction(pid,enumerations.spellbook.SET);tes3mp.SendSpellsActiveChanges(pid,true)
end
local function applyPayload(pid,p,payload)
    local spells=refreshEffects(payload);if payloadCount(spells)==0 then return end
    tes3mp.ClearSpellsActiveChanges(pid);tes3mp.SetSpellsActiveChangesAction(pid,enumerations.spellbook.ADD)
    p:SaveSpellsActive({spellsActive=spells,action=enumerations.spellbook.ADD});packetBuilder.AddPlayerSpellsActive(pid,spells,enumerations.spellbook.ADD);tes3mp.SendSpellsActiveChanges(pid,true)
end
function M.ArmContingency(pid,skillLevel)
    local p=player(pid);local level=math.max(0,math.min(10,math.floor(tonumber(skillLevel) or tonumber(Skills.GetSkillLevel(pid,3,18)) or 0)))
    if not p or level<=0 then return false,"Непредвиденность не изучена." end
    local d=p4data(p);local t=now();if (tonumber(d.soulStrainUntil) or 0)>t then return false,"Душевное истощение: ещё "..math.ceil(d.soulStrainUntil-t).." с." end
    d.contingencyUntil=t+M.config.contingencyDuration;save(p)
    tes3mp.SendMessage(pid,"Непредвиденность подготовлена на "..M.config.contingencyDuration.." с. Payload: "..payloadCount(d.contingencyPayload)..".\n",false)
    return true
end
local function contingencyReady(pid)
    local p=player(pid);if not p then return false end;local d=p4data(p);local t=now()
    return (tonumber(d.contingencyUntil) or 0)>t and (tonumber(d.soulStrainUntil) or 0)<=t
end
local function triggerContingency(pid)
    local p=player(pid);if not p or not contingencyReady(pid) then return false end
    local d=p4data(p);local payload=deep(d.contingencyPayload);d.contingencyUntil=0;d.soulStrainUntil=now()+M.config.soulStrainSeconds
    if p.resurrectTimerId then pcall(tes3mp.StopTimer,p.resurrectTimerId);p.resurrectTimerId=nil end
    tes3mp.Resurrect(pid,enumerations.resurrect.REGULAR);clearAllActive(pid,p);p.data.stats=p.data.stats or {};p.data.stats.healthCurrent=1
    tes3mp.SetHealthCurrent(pid,1);tes3mp.SendStatsDynamic(pid);applyPayload(pid,p,payload);save(p);syncSpellforge(pid)
    tes3mp.SendMessage(pid,"Непредвиденность сработала: 1 HP, активные эффекты рассеяны, payload активирован. Душевное истощение — 24 ч.\n",false)
    return true
end

function M.ContingencyCommand(pid,cmd)
    local p=player(pid);if not p then return end;local d=p4data(p);local sub=lower(cmd[2] or "list")
    if sub=="clear" then d.contingencyPayload={};save(p);tes3mp.SendMessage(pid,"Payload очищен.\n",false);return end
    if sub=="add" then
        local id=cmd[3];if not id or not p.data.spellsActive or not p.data.spellsActive[id] or P4_IDS[id] or string.match(id,"^btw_cast_") or id=="btw_p5_projection_veil" or id=="btw_p5_wild_arrival" then tes3mp.SendMessage(pid,"Активный spellId не найден или недоступен.\n",false);return end
        if not d.contingencyPayload[id] and payloadCount(d.contingencyPayload)>=M.config.contingencyPayloadMax then tes3mp.SendMessage(pid,"Payload заполнен (макс. "..M.config.contingencyPayloadMax..").\n",false);return end
        d.contingencyPayload[id]=deep(p.data.spellsActive[id]);save(p);tes3mp.SendMessage(pid,"Добавлено в payload: "..id..".\n",false);return
    end
    if sub=="remove" then local id=cmd[3];if id then d.contingencyPayload[id]=nil;save(p) end;return end
    local ids={};for id in pairs(d.contingencyPayload) do ids[#ids+1]=id end;table.sort(ids)
    tes3mp.SendMessage(pid,"Contingency payload ("..#ids.."/"..M.config.contingencyPayloadMax.."): "..(#ids>0 and table.concat(ids,", ") or "пусто")..". Команды: /btwcontingency add <spellId>, remove <spellId>, clear.\n",false)
end

-- ---------------- Pocket ----------------
local function recordWeight(refId)
    for _,store in pairs(RecordStores or {}) do
        local rec=store and store.data and store.data.permanentRecords and store.data.permanentRecords[refId]
        if rec then
            local w=tonumber(rec.weight) or tonumber(rec.data and rec.data.weight)
            if w and w>=0 then return math.max(0.01,w) end
        end
    end
    return 1 -- deterministic fallback for vanilla records not loaded by CoreScripts
end
local function pocketUsed(pk)
    local total=0;for _,it in ipairs(pk.items or {}) do total=total+recordWeight(it.refId)*math.max(0,tonumber(it.count) or 0) end;return total
end
local function pocketCapacity(pid) return math.max(1,math.max(0,tonumber(Skills.GetSkillLevel(pid,3,19)) or 0)*M.config.pocketCapacityPerMastery) end
local function pocketLabel(pid,pk,i)
    return string.format("Карман %d — %.1f/%.1f",i,pocketUsed(pk),tonumber(pk.capacity) or pocketCapacity(pid))
end
local function pocketCompact(d)
    for i=#d.pockets,1,-1 do if not d.pockets[i] or #(d.pockets[i].items or {})==0 and d.pockets[i].collapsed then table.remove(d.pockets,i) end end
end
local function showPockets(pid)
    local p=player(pid);if not p then return end;local d=p4data(p);pocketCompact(d);local lines,map={},{}
    for i,pk in ipairs(d.pockets) do lines[#lines+1]=pocketLabel(pid,pk,i);map[#map+1]={kind="pocket",index=i} end
    if #d.pockets<M.config.maxPockets then lines[#lines+1]="[+] Создать новый карман";map[#map+1]={kind="new"} end
    if #lines==0 then lines[1]="[+] Создать новый карман";map[1]={kind="new"} end
    gui[pid]={screen="pockets",map=map};tes3mp.ListBox(pid,GUI_POCKETS,"Карманное пространство",table.concat(lines,"\n"))
end
local function createPocket(pid)
    local p=player(pid);if not p then return nil end;local d=p4data(p);if #d.pockets>=M.config.maxPockets then return nil end
    local pk={id=d.nextPocketId,capacity=pocketCapacity(pid),items={}};d.nextPocketId=d.nextPocketId+1;d.pockets[#d.pockets+1]=pk;save(p);return #d.pockets
end
local function showPocketActions(pid,index)
    local p=player(pid);local d=p and p4data(p);local pk=d and d.pockets[index];if not pk then return showPockets(pid) end
    gui[pid]={screen="action",index=index};tes3mp.CustomMessageBox(pid,GUI_ACTION,pocketLabel(pid,pk,index).."\nСтеков: "..#(pk.items or {}),"Положить;Забрать;Свернуть;Назад")
end
local function equippedRefIds(p)
    local t={};for _,it in pairs(p.data.equipment or {}) do if it and it.refId and it.refId~="" then t[lower(it.refId)]=true end end;return t
end
local function showDeposit(pid,index)
    local p=player(pid);if not p then return end;local map,lines={},{};local eq=equippedRefIds(p)
    for _,it in ipairs(p.data.inventory or {}) do if it and it.refId and (tonumber(it.count) or 0)>0 and not eq[lower(it.refId)] then map[#map+1]=deep(it);lines[#lines+1]=it.refId.." x"..math.floor(tonumber(it.count) or 0).." ("..string.format("%.2f",recordWeight(it.refId)).."/шт)" end end
    if #lines==0 then lines[1]="Нет доступных предметов" end;gui[pid]={screen="deposit",index=index,map=map};tes3mp.ListBox(pid,GUI_DEPOSIT,"Положить в карман",table.concat(lines,"\n"))
end
local function showWithdraw(pid,index)
    local p=player(pid);local d=p and p4data(p);local pk=d and d.pockets[index];if not pk then return end;local map,lines={},{}
    for i,it in ipairs(pk.items or {}) do map[#map+1]=i;lines[#lines+1]=it.refId.." x"..math.floor(tonumber(it.count) or 0) end
    if #lines==0 then lines[1]="Карман пуст" end;gui[pid]={screen="withdraw",index=index,map=map};tes3mp.ListBox(pid,GUI_WITHDRAW,"Забрать из кармана",table.concat(lines,"\n"))
end
local function invRemoveExact(p,it,count)
    local left=count
    local function sameCharge(a,b) return math.floor(tonumber(a) or -1)==math.floor(tonumber(b) or -1) end
    for i=#p.data.inventory,1,-1 do
        local x=p.data.inventory[i]
        if x and lower(x.refId)==lower(it.refId) and (x.soul or "")==((it.soul) or "") and sameCharge(x.charge,it.charge) and sameCharge(x.enchantmentCharge,it.enchantmentCharge) and left>0 then
            local have=math.floor(tonumber(x.count) or 0);local take=math.min(have,left);x.count=have-take;left=left-take;if x.count<=0 then table.remove(p.data.inventory,i) end
        end
    end
    return count-left
end
local function pocketAdd(pk,it,count)
    for _,x in ipairs(pk.items) do if lower(x.refId)==lower(it.refId) and (x.soul or "")==((it.soul) or "") and (x.charge or -1)==(it.charge or -1) and (x.enchantmentCharge or -1)==(it.enchantmentCharge or -1) then x.count=(tonumber(x.count) or 0)+count;return end end
    local c=deep(it);c.count=count;pk.items[#pk.items+1]=c
end
local function deposit(pid,index,it)
    local p=player(pid);local d=p and p4data(p);local pk=d and d.pockets[index];if not pk or not it then return end
    local free=(tonumber(pk.capacity) or pocketCapacity(pid))-pocketUsed(pk);local w=recordWeight(it.refId);local count=math.min(math.floor(tonumber(it.count) or 0),math.floor(free/w+1e-6))
    if count<1 then tes3mp.MessageBox(pid,-1,"Недостаточно вместимости.");return showPocketActions(pid,index) end
    if #pk.items>=M.config.maxPocketStacks then tes3mp.MessageBox(pid,-1,"Лимит стеков кармана достигнут.");return end
    local moved=invRemoveExact(p,it,count);if moved<1 then return end;pocketAdd(pk,it,moved);save(p)
    local delta=deep(it);delta.count=moved;if p.LoadItemChanges then p:LoadItemChanges({delta},enumerations.inventory.REMOVE) else p:LoadInventory() end
    tes3mp.MessageBox(pid,-1,"В карман помещено: "..it.refId.." x"..moved);showPocketActions(pid,index)
end
local function withdraw(pid,index,itemIndex)
    local p=player(pid);local d=p and p4data(p);local pk=d and d.pockets[index];local it=pk and pk.items[itemIndex];if not it then return end
    local delta=deep(it);p.data.inventory=p.data.inventory or {};inventoryHelper.addItem(p.data.inventory,it.refId,it.count,it.charge,it.enchantmentCharge,it.soul);table.remove(pk.items,itemIndex)
    if #pk.items==0 then table.remove(d.pockets,index) end;save(p);if p.LoadItemChanges then p:LoadItemChanges({delta},enumerations.inventory.ADD) else p:LoadInventory() end
    tes3mp.MessageBox(pid,-1,"Из кармана возвращено: "..it.refId.." x"..math.floor(tonumber(it.count) or 0));showPockets(pid)
end
function M.OpenPocket(pid,skillLevel) local level=math.max(0,math.min(10,math.floor(tonumber(skillLevel) or tonumber(Skills.GetSkillLevel(pid,3,19)) or 0)));if level<=0 then return false,"Карман Обливиона не изучен." end;showPockets(pid);return true end

-- ---------------- Ability hooks / projection authority ----------------
local lastSignal={}
local function setPlayerHealth(pid,hp)
    local p=player(pid);if not p then return end;hp=math.max(0,tonumber(hp) or 0);p.data.stats=p.data.stats or {};p.data.stats.healthCurrent=hp
    tes3mp.SetHealthCurrent(pid,hp);tes3mp.SendStatsDynamic(pid);save(p)
end
local function applyProjectionDamage(pid,amount)
    local p=player(pid);if not p then return end;local hp=tonumber(tes3mp.GetHealthCurrent(pid)) or tonumber(p.data.stats and p.data.stats.healthCurrent) or 1
    local nextHp=hp-math.max(0,tonumber(amount) or 0)
    if nextHp<=0 then
        if triggerContingency(pid) then M.EndProjection(pid,"Непредвиденность вернула сознание в тело");return end
        M.EndProjection(pid,"физическое тело смертельно ранено");setPlayerHealth(pid,0);return
    end
    setPlayerHealth(pid,nextHp)
end
local function transferBodySpell(pid,actor)
    local p=player(pid);if not p or type(actor)~="table" or type(actor.spellsActive)~="table" then return end
    local action=tonumber(actor.spellActiveChangesAction) or enumerations.spellbook.ADD
    if action~=enumerations.spellbook.ADD then return end -- never let a proxy SET wipe the owner's real effects
    local spells=deep(actor.spellsActive);if next(spells)==nil then return end
    tes3mp.ClearSpellsActiveChanges(pid);tes3mp.SetSpellsActiveChangesAction(pid,enumerations.spellbook.ADD)
    p:SaveSpellsActive({spellsActive=spells,action=enumerations.spellbook.ADD});packetBuilder.AddPlayerSpellsActive(pid,spells,enumerations.spellbook.ADD);tes3mp.SendSpellsActiveChanges(pid,true)
end

customEventHooks.registerValidator("OnPlayerSpellbook",function(eventStatus,pid,packet)
    -- P4 standalone records are retired; reject clients trying to reintroduce them.
    for _,e in pairs(packet and packet.spellbook or {}) do if P4_IDS[lower(entryId(e))] then return customEventHooks.makeEventStatus(false,false) end end
    return eventStatus
end)
customEventHooks.registerValidator("OnPlayerSpellsActive",function(eventStatus,pid,packet)
    if not M.IsProjected(pid) then return eventStatus end
    -- The learned Projection book entry is the only spell action allowed while astral;
    -- casting it again is the intentional return-to-body command.
    local found=false;for id in pairs(packet and packet.spellsActive or {}) do found=true;if not string.match(lower(id),"^btw_cast_3_17_") then return customEventHooks.makeEventStatus(false,false) end end
    return found and eventStatus or customEventHooks.makeEventStatus(false,false)
end)
customEventHooks.registerValidator("OnPlayerInventory",function(eventStatus,pid) if M.IsProjected(pid) then return customEventHooks.makeEventStatus(false,false) end return eventStatus end)
customEventHooks.registerValidator("OnPlayerEquipment",function(eventStatus,pid) if M.IsProjected(pid) then return customEventHooks.makeEventStatus(false,false) end return eventStatus end)
customEventHooks.registerValidator("OnObjectActivate",function(eventStatus,pid,cell,objects,targetPlayers)
    for uid,data in pairs(objects or {}) do
        local owner=projectionBodyOwner(cell,uid);if owner then return customEventHooks.makeEventStatus(false,false) end
        if data and data.activatingPid and M.IsProjected(data.activatingPid) then return customEventHooks.makeEventStatus(false,false) end
    end
    for targetPid,data in pairs(targetPlayers or {}) do if (data and data.activatingPid and M.IsProjected(data.activatingPid)) or (targetPid==pid and M.IsProjected(pid)) then return customEventHooks.makeEventStatus(false,false) end end
    return eventStatus
end)
customEventHooks.registerValidator("OnObjectHit",function(eventStatus,pid,cell,objects,targetPlayers)
    -- The astral carrier cannot attack and cannot be damaged directly.  Damage must
    -- reach the visible body-anchor, which is transferred in the handler below.
    for targetPid,data in pairs(targetPlayers or {}) do if M.IsProjected(targetPid) or (data and data.hittingPid and M.IsProjected(data.hittingPid)) then return customEventHooks.makeEventStatus(false,false) end end
    for _,data in pairs(objects or {}) do if data and data.hittingPid and M.IsProjected(data.hittingPid) then return customEventHooks.makeEventStatus(false,false) end end
    return eventStatus
end)
customEventHooks.registerHandler("OnObjectHit",function(eventStatus,pid,cell,objects)
    if eventStatus and eventStatus.validDefaultHandler==false then return end
    for uid,data in pairs(objects or {}) do
        local owner=projectionBodyOwner(cell,uid);local hit=data and data.hit
        if owner and hit and hit.success then applyProjectionDamage(owner,tonumber(hit.damage) or 0) end
    end
end)
customEventHooks.registerHandler("OnActorSpellsActive",function(eventStatus,pid,cell,actors)
    if eventStatus and eventStatus.validDefaultHandler==false then return end
    for uid,actor in pairs(actors or {}) do local owner=projectionBodyOwner(cell,uid);if owner then transferBodySpell(owner,actor) end end
end)
customEventHooks.registerValidator("OnActorDeath",function(eventStatus,pid,cell,actors)
    for uid in pairs(actors or {}) do local owner=projectionBodyOwner(cell,uid);if owner then applyProjectionDamage(owner,M.config.projectionBodyHealth);return customEventHooks.makeEventStatus(false,false) end end
    return eventStatus
end)
customEventHooks.registerValidator("OnPlayerCellChange",function(eventStatus,pid)
    if M.IsProjected(pid) then M.EndProjection(pid,"граница ячейки");return customEventHooks.makeEventStatus(false,false) end
    return eventStatus
end)
customEventHooks.registerHandler("OnPlayerCellChange",function(eventStatus,pid) if not eventStatus or eventStatus.validDefaultHandler~=false then rememberSafeAnchor(pid) end end)
customEventHooks.registerValidator("OnPlayerDeath",function(eventStatus,pid)
    if M.IsProjected(pid) then M.EndProjection(pid,"тело получило смертельный урон") end
    if eventStatus and eventStatus.validDefaultHandler==false then return eventStatus end
    if triggerContingency(pid) then return customEventHooks.makeEventStatus(false,true) end
    return eventStatus
end)

customEventHooks.registerHandler("OnGUIAction",function(_,pid,id,data)
    id=tonumber(id);data=tonumber(data);local s=gui[pid];if not s then return end
    if id==GUI_POCKETS and s.screen=="pockets" then
        local e=s.map[(data or -1)+1];if not e then return end
        if e.kind=="new" then local idx=createPocket(pid);if idx then showPocketActions(pid,idx) else tes3mp.MessageBox(pid,-1,"Доступно не более "..M.config.maxPockets.." карманов.") end else showPocketActions(pid,e.index) end
    elseif id==GUI_ACTION and s.screen=="action" then
        if data==0 then showDeposit(pid,s.index) elseif data==1 then showWithdraw(pid,s.index) elseif data==2 then gui[pid]={screen="collapse",index=s.index};tes3mp.CustomMessageBox(pid,GUI_COLLAPSE,"Содержимое кармана будет уничтожено. Свернуть?","Свернуть;Отмена") else showPockets(pid) end
    elseif id==GUI_DEPOSIT and s.screen=="deposit" then local it=s.map[(data or -1)+1];if it then deposit(pid,s.index,it) else showPocketActions(pid,s.index) end
    elseif id==GUI_WITHDRAW and s.screen=="withdraw" then local ii=s.map[(data or -1)+1];if ii then withdraw(pid,s.index,ii) else showPocketActions(pid,s.index) end
    elseif id==GUI_COLLAPSE and s.screen=="collapse" then
        if data==0 then local p=player(pid);local d=p and p4data(p);if d and d.pockets[s.index] then table.remove(d.pockets,s.index);save(p);tes3mp.MessageBox(pid,-1,"Карман свернут. Его содержимое потеряно.") end end;showPockets(pid)
    end
end)

customCommandHooks.registerCommand("btwcontingency",function(pid,cmd) M.ContingencyCommand(pid,cmd) end)
customCommandHooks.registerCommand("btwpocket",function(pid) local ok,msg=M.OpenPocket(pid);if msg then tes3mp.MessageBox(pid,-1,msg) end end)
customCommandHooks.registerCommand("btwprojection",function(pid) local ok,msg=M.StartProjection(pid);if msg then tes3mp.MessageBox(pid,-1,msg) end end)
customCommandHooks.registerCommand("btwalacrity",function(pid) local ok,msg=M.StartAlacrity(pid);if msg then tes3mp.MessageBox(pid,-1,msg) end end)
customCommandHooks.registerCommand("btwwild",function(pid) local ok,msg=M.WildIntervention(pid);if msg then tes3mp.MessageBox(pid,-1,msg) end end)

function BTWP4Tick()
    tickTimer=nil
    for pid,r in pairs(runtime) do if r.projection then projectionTick(pid,r) end end
    for pid,p in pairs(Players) do if p and p:IsLoggedIn() then local d=p4data(p);if d.alacrityUntil and d.alacrityUntil>0 and d.alacrityUntil<=now() then d.alacrityUntil=0;d.alacrityMagnitude=0;save(p);syncSpellforge(pid);tes3mp.SendMessage(pid,"Проворство закончилось.\n",false) end end end
    tickTimer=tes3mp.CreateTimerEx("BTWP4Tick",M.config.projectionTickMs,"");tes3mp.StartTimer(tickTimer)
end
_G.BTWP4Tick=BTWP4Tick
customEventHooks.registerHandler("OnServerPostInit",function() if not tickTimer then tickTimer=tes3mp.CreateTimerEx("BTWP4Tick",M.config.projectionTickMs,"");tes3mp.StartTimer(tickTimer) end end)
customEventHooks.registerHandler("OnPlayerAuthentified",function(_,pid) runtime[pid]={};gui[pid]=nil;lastSignal[pid]=nil;M.Prepare(pid);rememberSafeAnchor(pid);syncSpellforge(pid) end)
customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid) if M.IsProjected(pid) then M.EndProjection(pid) end;runtime[pid]=nil;gui[pid]=nil;ready[pid]=nil;lastSignal[pid]=nil end)

_G.BTWSpellforgeAdvanced=M
return M
