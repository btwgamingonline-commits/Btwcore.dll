-- BTWEntitySync P3 -- server-authoritative spawned-actor lifecycle for TES3MP 0.8.1.
-- ReanimateDead adaptation: one server transaction owns corpse consumption, spawn,
-- inventory/equipment transfer, summon ownership, AI and expiry.  Clients render only.
local M={}
local Clock=require('custom.btwEventClock98')

M.config={
    radiusUnits=660,             -- original 30 ft * ceil(21.333..)
    baseDuration=30,             -- seconds; +10/skill level, capped below
    maxDuration=120,
    baseMagickaCost=20,
    cooldown=15,
    raiseBlendMs=1350,
    allowUndead=false,
    allowDaedra=false,
    allowReraise=false,
    soulTrapImmune=true,
    suppressDialogue=true,
    crime=true,
    factionExpulsion=true,
    murderBounty=1000,
    witnessRadius=2000,
    maxEntitiesPerOwner=8,
}

local entities={}       -- entityId -> {cell,uniqueIndex,ownerPid,sourceKey,expiresAt}
local byUniqueIndex={}   -- uniqueIndex -> entityId
local sourceClaims={}    -- cell|corpseUniqueIndex -> entityId, prevents duplicate raises
local nextEntityId=0
local antiNecroFactions={['temple']=true,['imperial cult']=true,['redoran']=true,['mages guild']=true}
local undeadTokens={'skeleton','bonewalker','bonelord','ancestor','ghost','undead','vampire','zombie','draugr','lich'}
local daedraTokens={'dremora','scamp','clannfear','daedroth','atronach','golden saint','winged twilight','hunger','ogrim','daedra'}
local creatureTokens={'rat','guar','kagouti','alit','nix','kwama','scrib','shalk','cliff','netch','mudcrab','slaughterfish','dreugh','centurion','fabricant','wolf','bear','grahl','spriggan','skeleton','bonewalker','bonelord','ghost','atronach','dremora','scamp','clannfear','daedroth','hunger','ogrim'}

local function now() return os.time() end
local function lower(s) return type(s)=='string' and string.lower(s) or '' end
local function containsToken(id,tokens)
    id=lower(id);for _,v in ipairs(tokens) do if string.find(id,v,1,true) then return true end end
    return false
end
local function deepCopy(v,seen)
    if type(v)~='table' then return v end
    seen=seen or {};if seen[v] then return seen[v] end
    local t={};seen[v]=t;for k,x in pairs(v) do t[deepCopy(k,seen)]=deepCopy(x,seen) end;return t
end
local function insertPacket(cell,packet,uid)
    if not cell or not cell.data or not cell.data.packets or not cell.data.packets[packet] then return end
    if tableHelper and tableHelper.insertValueIfMissing then tableHelper.insertValueIfMissing(cell.data.packets[packet],uid);return end
    for _,v in pairs(cell.data.packets[packet]) do if v==uid then return end end
    table.insert(cell.data.packets[packet],uid)
end
local function splitIndex(uid)
    local a,b=string.match(tostring(uid),'^(%d+)%-(%d+)$');return tonumber(a) or 0,tonumber(b) or 0
end
local function playerName(pid)
    local p=Players[pid];return p and (p.accountName or p.name) or tostring(pid)
end
local function playerAlive(pid)
    local p=Players[pid];return p and p:IsLoggedIn() and (not p.data.stats or (tonumber(p.data.stats.healthCurrent) or 1)>0)
end
local function validCell(pid)
    local p=Players[pid];local c=p and p.data and p.data.location and p.data.location.cell or tes3mp.GetCell(pid)
    return c and LoadedCells[c] and c or nil
end
local function isActor(cell,uid)
    local a=cell and cell.data and cell.data.packets and cell.data.packets.actorList
    if type(a)~='table' then return false end
    for _,v in pairs(a) do if tostring(v)==tostring(uid) then return true end end
    return false
end
local function isDead(d)
    if type(d)~='table' then return false end
    local st=d.stats;if type(st)=='table' and tonumber(st.healthCurrent) then return tonumber(st.healthCurrent)<=0 end
    return d.deathState~=nil
end
local function objectPos(d)
    local l=d and d.location or {};return tonumber(l.posX),tonumber(l.posY),tonumber(l.posZ)
end
local function distanceSqToPlayer(pid,d)
    local x,y,z=objectPos(d);if not x then return 1e100 end
    local dx,dy,dz=x-tes3mp.GetPosX(pid),y-tes3mp.GetPosY(pid),z-tes3mp.GetPosZ(pid)
    return dx*dx+dy*dy+dz*dz
end
local function estimateLevel(d)
    local st=d and d.stats or {};local lv=tonumber(d and d.level) or tonumber(st.level)
    if lv and lv>0 then return math.max(1,math.floor(lv+0.5)) end
    local hp=tonumber(st.healthBase) or tonumber(st.healthModified) or 20
    return math.max(1,math.min(100,math.ceil(hp/20)))
end
local function deathGroup(d)
    local n=tonumber(d and d.deathState);if n then n=math.floor(n)+1 else n=1 end
    if n<1 or n>5 then n=1 end;return 'death'..n
end
local function sourceKey(cell,uid) return tostring(cell)..'|'..tostring(uid) end
local function entityCount(pid)
    local n=0;for _,e in pairs(entities) do if e.ownerPid==pid and not e.dead then n=n+1 end end;return n
end

local function findNearestCorpse(pid,skillLevel)
    local cellDescription=validCell(pid);if not cellDescription then return nil,'Ячейка ещё не синхронизирована.' end
    local cell=LoadedCells[cellDescription];local maxD=M.config.radiusUnits*M.config.radiusUnits
    local bestUid,best,bestD=nil,nil,maxD+1
    for uid,d in pairs(cell.data.objectData or {}) do
        if isActor(cell,uid) and isDead(d) then
            local ds=distanceSqToPlayer(pid,d)
            if ds<=maxD and ds<bestD then bestUid,best,bestD=uid,d,ds end
        end
    end
    if not best then return nil,'Рядом нет подходящего трупа.' end
    local refId=best.refId or ''
    if containsToken(refId,daedraTokens) and not M.config.allowDaedra then return nil,'Даэдра сопротивляется поднятию.' end
    if containsToken(refId,undeadTokens) and not M.config.allowUndead then return nil,'Нежить нельзя поднять повторно.' end
    if (best.btwEntity or best.btwRaisedConsumed or sourceClaims[sourceKey(cellDescription,bestUid)]) and not M.config.allowReraise then
        return nil,'Этот труп уже был использован некромантией.'
    end
    local limit=5+(math.max(1,skillLevel)-1)*5
    local power=estimateLevel(best)
    if power>limit then return nil,'Труп слишком силён для текущего уровня навыка ('..power..' > '..limit..').' end
    return {cell=cellDescription,cellObj=cell,uid=tostring(bestUid),data=best,power=power,deathGroup=deathGroup(best)}
end

local function magicka(pid)
    local p=Players[pid];return p and p.data and p.data.stats and tonumber(p.data.stats.magickaCurrent) or 0
end
local function chargeMagicka(pid,cost)
    local p=Players[pid];if not p or magicka(pid)<cost then return false end
    p.data.stats.magickaCurrent=magicka(pid)-cost
    tes3mp.SetMagickaCurrent(pid,p.data.stats.magickaCurrent);tes3mp.SendStatsDynamic(pid);p:QuicksaveToDrive();return true
end
local function refundMagicka(pid,cost)
    local p=Players[pid];if not p then return end
    local base=tonumber(p.data.stats and p.data.stats.magickaBase) or (magicka(pid)+cost)
    p.data.stats.magickaCurrent=math.min(base,magicka(pid)+cost)
    tes3mp.SetMagickaCurrent(pid,p.data.stats.magickaCurrent);tes3mp.SendStatsDynamic(pid);p:QuicksaveToDrive()
end
local function cooldownReady(pid,key)
    local p=Players[pid];p.data.btwSkillCooldowns=p.data.btwSkillCooldowns or {}
    local exp=tonumber(p.data.btwSkillCooldowns[key]) or 0;if now()<exp then return false,math.ceil(exp-now()) end
    return true,0
end
local function commitCooldown(pid,key,seconds)
    local p=Players[pid];p.data.btwSkillCooldowns=p.data.btwSkillCooldowns or {};p.data.btwSkillCooldowns[key]=now()+seconds;p:QuicksaveToDrive()
end

local function markGeneratedLink(cell,refId,uid)
    if not logicHandler.IsGeneratedRecord or not logicHandler.IsGeneratedRecord(refId) then return true end
    local rt=logicHandler.GetRecordTypeByRecordId(refId);local store=rt and RecordStores[rt]
    if not store then return false end
    cell:AddLinkToRecord(rt,refId,uid)
    for _,vpid in pairs(cell.visitors or {}) do store:LoadGeneratedRecords(vpid,store.data.generatedRecords,{refId}) end
    return true
end
local function allocateEntity(target,pid,duration,entityId)
    local cell=target.cellObj;local src=target.data;local refId=src.refId
    local mpNum=WorldInstance:GetCurrentMpNum()+1;WorldInstance:SetCurrentMpNum(mpNum);tes3mp.SetCurrentMpNum(mpNum)
    local uid='0-'..mpNum
    if not markGeneratedLink(cell,refId,uid) then return nil,'Не удалось загрузить динамическую запись существа.' end
    cell:InitializeObjectData(uid,refId);local d=cell.data.objectData[uid]
    d.location=deepCopy(src.location or {posX=tes3mp.GetPosX(pid),posY=tes3mp.GetPosY(pid),posZ=tes3mp.GetPosZ(pid),rotX=0,rotY=0,rotZ=tes3mp.GetRotZ(pid)})
    d.inventory=deepCopy(src.inventory or {});d.equipment=deepCopy(src.equipment or {})
    d.stats=deepCopy(src.stats or {});local hp=tonumber(d.stats.healthBase) or tonumber(d.stats.healthModified) or 100
    d.stats.healthBase=tonumber(d.stats.healthBase) or hp;d.stats.healthCurrent=math.max(1,hp)
    if tonumber(d.stats.magickaBase) then d.stats.magickaCurrent=d.stats.magickaBase end
    if tonumber(d.stats.fatigueBase) then d.stats.fatigueCurrent=d.stats.fatigueBase end
    d.state=true;d.deathState=nil
    d.summon={effectId=107,spellId='btw_skill_3_16',startTime=now(),duration=duration,summoner={playerName=playerName(pid)}}
    d.btwEntity={version=3,id=entityId,kind='reanimate',ownerPid=pid,ownerName=playerName(pid),sourceCell=target.cell,sourceUniqueIndex=target.uid,createdAt=now(),expiresAt=now()+duration,deathGroup=target.deathGroup,soulTrapImmune=M.config.soulTrapImmune,suppressDialogue=M.config.suppressDialogue}
    for _,pkt in ipairs({'spawn','actorList','container','equipment','statsDynamic'}) do insertPacket(cell,pkt,uid) end
    return uid,d
end

local function syncCorpseConsumed(pid,target)
    local cell=target.cellObj;local d=target.data
    d.inventory={};d.equipment={};d.state=false;d.btwRaisedConsumed=true
    insertPacket(cell,'container',target.uid);insertPacket(cell,'equipment',target.uid);insertPacket(cell,'state',target.uid)
    for _,vpid in pairs(cell.visitors or {}) do
        if cell.LoadContainers then pcall(cell.LoadContainers,cell,vpid,cell.data.objectData,{target.uid}) end
        if cell.LoadActorEquipment then pcall(cell.LoadActorEquipment,cell,vpid,cell.data.objectData,{target.uid}) end
    end
    tes3mp.ClearObjectList();tes3mp.SetObjectListPid(pid);tes3mp.SetObjectListCell(target.cell)
    packetBuilder.AddObjectState(target.uid,d);tes3mp.SendObjectState(true)
end
local function sendSpawn(pid,cellDescription,uid,d,duration)
    local refNum,mpNum=splitIndex(uid)
    tes3mp.ClearObjectList();tes3mp.SetObjectListPid(pid);tes3mp.SetObjectListCell(cellDescription)
    tes3mp.SetObjectRefId(d.refId);tes3mp.SetObjectRefNum(refNum);tes3mp.SetObjectMpNum(mpNum)
    tes3mp.SetObjectSummonState(true);tes3mp.SetObjectSummonEffectId(107);tes3mp.SetObjectSummonSpellId('btw_skill_3_16');tes3mp.SetObjectSummonDuration(duration);tes3mp.SetObjectSummonerPid(pid)
    local l=d.location;tes3mp.SetObjectPosition(l.posX,l.posY,l.posZ);tes3mp.SetObjectRotation(l.rotX or 0,l.rotY or 0,l.rotZ or 0);tes3mp.AddObject();tes3mp.SendObjectSpawn(true)
    local cell=LoadedCells[cellDescription]
    for _,vpid in pairs(cell.visitors or {}) do
        if cell.LoadContainers then pcall(cell.LoadContainers,cell,vpid,cell.data.objectData,{uid}) end
        if cell.LoadActorEquipment then pcall(cell.LoadActorEquipment,cell,vpid,cell.data.objectData,{uid}) end
        if cell.LoadActorStatsDynamic then pcall(cell.LoadActorStatsDynamic,cell,vpid,cell.data.objectData,{uid}) end
    end
end
local function sendAI(pid,cellDescription,uid,action)
    local cell=LoadedCells[cellDescription];local d=cell and cell.data.objectData[uid];if not d then return false end
    local refNum,mpNum=splitIndex(uid);tes3mp.ClearActorList();tes3mp.SetActorListPid(pid);tes3mp.SetActorListCell(cellDescription)
    tes3mp.SetActorRefId(d.refId);tes3mp.SetActorRefNum(refNum);tes3mp.SetActorMpNum(mpNum);tes3mp.SetActorAIAction(action)
    if action==enumerations.ai.FOLLOW then tes3mp.SetActorAITargetToPlayer(pid);tes3mp.SetActorAIDistance(128);tes3mp.SetActorAIDuration(0);tes3mp.SetActorAIRepetition(true) end
    tes3mp.AddActor();tes3mp.SendActorAI();d.ai={action=action,targetPlayerPid=action==enumerations.ai.FOLLOW and pid or nil,distance=128,duration=0,repetition=true};insertPacket(cell,'ai',uid);return true
end
local function sendSilence(pid,cellDescription,uid)
    if not M.config.suppressDialogue then return end
    local cell=LoadedCells[cellDescription];local d=cell and cell.data.objectData[uid];if not d then return end
    local refNum,mpNum=splitIndex(uid);tes3mp.ClearActorList();tes3mp.SetActorListPid(pid);tes3mp.SetActorListCell(cellDescription);tes3mp.SetActorRefId(d.refId);tes3mp.SetActorRefNum(refNum);tes3mp.SetActorMpNum(mpNum);tes3mp.SetActorSound('sound/rd_silence_long.wav');tes3mp.AddActor();tes3mp.SendActorSpeech()
end
local function sendPlayGroup(cellDescription,uid,group)
    local cell=LoadedCells[cellDescription];if not cell then return end
    group=tostring(group or ''):gsub('[^%w_]','');if group=='' then return end
    local cmd='"'..uid..'"->playgroup '..group..' 1'
    for _,vpid in pairs(cell.visitors or {}) do pcall(logicHandler.RunConsoleCommandOnPlayer,vpid,cmd,false) end
end

local function hasWitness(target)
    local cell=target.cellObj;local radius2=M.config.witnessRadius*M.config.witnessRadius
    local x,y,z=objectPos(target.data);if not x then return false end
    for uid,d in pairs(cell.data.objectData or {}) do
        if tostring(uid)~=target.uid and isActor(cell,uid) and not isDead(d) and not d.btwEntity then
            local ox,oy,oz=objectPos(d);if ox then local dx,dy,dz=ox-x,oy-y,oz-z;if dx*dx+dy*dy+dz*dz<=radius2 then return true end end
        end
    end
    return false
end
local function isLikelyNpc(d)
    local id=d and d.refId or ''
    if logicHandler.IsGeneratedRecord and logicHandler.IsGeneratedRecord(id) and logicHandler.GetRecordTypeByRecordId then
        local t=lower(logicHandler.GetRecordTypeByRecordId(id));if t=='npc' then return true elseif t=='creature' then return false end
    end
    return not containsToken(id,creatureTokens)
end
local function applyNecromancyCrime(pid,target)
    if not M.config.crime or not isLikelyNpc(target.data) or not hasWitness(target) then return end
    local p=Players[pid];p.data.fame=p.data.fame or {bounty=0,reputation=0};p.data.fame.bounty=(tonumber(p.data.fame.bounty) or 0)+M.config.murderBounty
    tes3mp.SetBounty(pid,p.data.fame.bounty);tes3mp.SendBounty(pid)
    if M.config.factionExpulsion and p.data.factionRanks then
        p.data.factionExpulsion=p.data.factionExpulsion or {};local changed=false
        for factionId,_ in pairs(p.data.factionRanks) do if antiNecroFactions[lower(factionId)] then p.data.factionExpulsion[factionId]=true;changed=true end end
        if changed then
            tes3mp.ClearFactionChanges(pid);tes3mp.SetFactionChangesAction(pid,enumerations.faction.EXPULSION)
            for factionId,state in pairs(p.data.factionExpulsion) do tes3mp.SetFactionId(factionId);tes3mp.SetFactionExpulsionState(state);tes3mp.AddFaction(pid) end
            tes3mp.SendFactionChanges(pid)
        end
    end
    p:QuicksaveToDrive();tes3mp.SendMessage(pid,'Некромантический ритуал был замечен.\n',false)
end

local function releaseEntityTimers(e,finished)
    local raise=e.raiseTimer
    local expire=finished and e.expireTimer or nil
    e.raiseTimer=nil
    if finished then e.expireTimer=nil end
    if raise==nil and expire==nil then return end
    -- TimerAPI retains completed handles. Free them from the shared clock
    -- after the callback returns to the native timer's main-thread loop.
    local phase=finished and ':expire' or ':raise'
    Clock.After('entity-timers:'..e.id..phase,1,function()
        if raise~=nil then tes3mp.FreeTimer(raise) end
        if expire~=nil then tes3mp.FreeTimer(expire) end
    end)
    if raise~=nil then tes3mp.StopTimer(raise) end
    if expire~=nil then tes3mp.StopTimer(expire) end
end

local function killEntity(entityId,reason)
    local e=entities[entityId];if not e or e.dead then return false end
    local wasLoaded=LoadedCells[e.cell]~=nil;if not wasLoaded then pcall(logicHandler.LoadCell,e.cell) end
    local cell=LoadedCells[e.cell];local d=cell and cell.data.objectData[e.uniqueIndex];e.dead=true
    releaseEntityTimers(e,true)
    local p=Players[e.ownerPid];if p and p.summons then p.summons[e.uniqueIndex]=nil end
    if d then
        sendPlayGroup(e.cell,e.uniqueIndex,'btwclear_'..deathGroup(d))
        d.stats=d.stats or {};d.stats.healthCurrent=0;d.deathState=d.deathState or 0;d.btwEntity=d.btwEntity or {};d.btwEntity.dead=true;d.btwEntity.endReason=reason or 'expired'
        insertPacket(cell,'statsDynamic',e.uniqueIndex);insertPacket(cell,'death',e.uniqueIndex)
        local sendPid=nil;if Players[e.ownerPid] then sendPid=e.ownerPid else for other,_ in pairs(Players) do sendPid=other;break end end
        if sendPid then
            local refNum,mpNum=splitIndex(e.uniqueIndex);tes3mp.ClearActorList();tes3mp.SetActorListPid(sendPid);tes3mp.SetActorListCell(e.cell);tes3mp.SetActorRefId(d.refId);tes3mp.SetActorRefNum(refNum);tes3mp.SetActorMpNum(mpNum);tes3mp.SetActorDeathState(d.deathState);tes3mp.SetActorDeathInstant(false);tes3mp.AddActor();tes3mp.SendActorDeath()
        end
        cell:Save()
    end
    if not wasLoaded and LoadedCells[e.cell] then pcall(logicHandler.UnloadCell,e.cell) end
    return true
end

function BTWEntitySyncFinishRaise(pid,cellDescription,uid,entityId)
    entityId=tonumber(entityId);local e=entities[entityId];if not e or e.dead or e.ownerPid~=pid or e.cell~=cellDescription or e.uniqueIndex~=uid then return end
    releaseEntityTimers(e,false)
    sendPlayGroup(cellDescription,uid,'btwaura_idle');sendAI(pid,cellDescription,uid,enumerations.ai.FOLLOW)
end
_G.BTWEntitySyncFinishRaise=BTWEntitySyncFinishRaise
function BTWEntitySyncExpire(pid,entityId)
    entityId=tonumber(entityId);local e=entities[entityId];if e and e.ownerPid==pid then killEntity(entityId,'duration') end
end
_G.BTWEntitySyncExpire=BTWEntitySyncExpire

function M.ReanimateNearest(pid,skillLevel,d)
    if not playerAlive(pid) then return false,'Нельзя проводить ритуал после смерти.' end
    if entityCount(pid)>=M.config.maxEntitiesPerOwner then return false,'Достигнут предел подконтрольных сущностей.' end
    skillLevel=math.max(1,math.min(10,math.floor(tonumber(skillLevel) or 1)))
    local key=d and d.id or 'btw_skill_3_16';local ok,left=cooldownReady(pid,key);if not ok then return false,'Перезарядка: '..left..' с.' end
    local target,msg=findNearestCorpse(pid,skillLevel);if not target then return false,msg end
    local cost=M.config.baseMagickaCost;if magicka(pid)<cost then return false,'Недостаточно магии: требуется '..cost..'.' end
    nextEntityId=nextEntityId+1;local entityId=nextEntityId;local claim=sourceKey(target.cell,target.uid)
    sourceClaims[claim]=entityId
    local duration=math.min(M.config.maxDuration,M.config.baseDuration+(skillLevel-1)*10)
    local uid,spawn=allocateEntity(target,pid,duration,entityId);if not uid then sourceClaims[claim]=nil;return false,spawn end
    if not chargeMagicka(pid,cost) then target.cellObj.data.objectData[uid]=nil;sourceClaims[claim]=nil;return false,'Недостаточно магии.' end
    local oldInv,oldEq,oldState,oldMark=deepCopy(target.data.inventory),deepCopy(target.data.equipment),target.data.state,target.data.btwRaisedConsumed
    local txOk,err=pcall(function()
        target.data.btwReanimatedEntityId=entityId;syncCorpseConsumed(pid,target);sendSpawn(pid,target.cell,uid,spawn,duration)
    end)
    if not txOk then
        target.data.inventory=oldInv;target.data.equipment=oldEq;target.data.state=oldState;target.data.btwRaisedConsumed=oldMark;target.cellObj.data.objectData[uid]=nil;sourceClaims[claim]=nil;refundMagicka(pid,cost)
        return false,'Транзакция поднятия отменена: '..tostring(err)
    end
    local p=Players[pid];p.summons=p.summons or {};p.summons[uid]=spawn.refId
    local e={id=entityId,cell=target.cell,uniqueIndex=uid,ownerPid=pid,sourceKey=claim,expiresAt=now()+duration,dead=false,timerScheduled=true};entities[entityId]=e;byUniqueIndex[uid]=entityId
    commitCooldown(pid,key,M.config.cooldown);target.cellObj:Save();applyNecromancyCrime(pid,target)
    -- Suppress inherited Wander/Combat during the reverse death animation.
    sendAI(pid,target.cell,uid,enumerations.ai.CANCEL);sendSilence(pid,target.cell,uid);sendPlayGroup(target.cell,uid,'btwraise_'..target.deathGroup)
    e.raiseTimer=tes3mp.CreateTimerEx('BTWEntitySyncFinishRaise',M.config.raiseBlendMs,'issi',pid,target.cell,uid,entityId)
    e.expireTimer=tes3mp.CreateTimerEx('BTWEntitySyncExpire',duration*1000,'ii',pid,entityId)
    tes3mp.StartTimer(e.raiseTimer);tes3mp.StartTimer(e.expireTimer)
    return true,'Восставший подчинён на '..duration..' с. (сила цели '..target.power..').'
end

function M.GetEntityByUniqueIndex(uid)
    local id=byUniqueIndex[tostring(uid)];return id and entities[id] or nil
end
function M.IsOwnedSummon(pid,uid)
    local e=M.GetEntityByUniqueIndex(uid);return e and not e.dead and e.ownerPid==pid or false
end

local clearVisualState109

local function reindexCell(cellDescription)
    local cell=LoadedCells[cellDescription];if not cell or not cell.data then return end
    for uid,d in pairs(cell.data.objectData or {}) do
        local b=d.btwEntity
        if type(b)=='table' and b.kind=='reanimate' and not b.dead then
            local id=tonumber(b.id);if id and id>nextEntityId then nextEntityId=id end
            local owner=type(b.ownerName)=='string' and logicHandler.GetPlayerByName(b.ownerName) or nil
            if id and owner and owner:IsLoggedIn() then
                b.ownerPid=owner.pid;local e=entities[id]
                if not e then
                    e={id=id,cell=cellDescription,uniqueIndex=tostring(uid),ownerPid=owner.pid,sourceKey=sourceKey(b.sourceCell or cellDescription,b.sourceUniqueIndex or ''),expiresAt=tonumber(b.expiresAt) or now(),dead=false,timerScheduled=false}
                    entities[id]=e;byUniqueIndex[tostring(uid)]=id;sourceClaims[e.sourceKey]=id
                end
                owner.summons=owner.summons or {};owner.summons[tostring(uid)]=d.refId
                sendPlayGroup(cellDescription,tostring(uid),'btwaura_idle');sendSilence(owner.pid,cellDescription,tostring(uid));sendAI(owner.pid,cellDescription,tostring(uid),enumerations.ai.FOLLOW)
                if not e.timerScheduled then
                    local remaining=math.max(1,(tonumber(e.expiresAt) or now())-now())
                    e.expireTimer=tes3mp.CreateTimerEx('BTWEntitySyncExpire',remaining*1000,'ii',owner.pid,id)
                    tes3mp.StartTimer(e.expireTimer);e.timerScheduled=true
                end
            end
        end
    end
end
customEventHooks.registerHandler('OnPlayerAuthentified',function(eventStatus,pid)
    local c=validCell(pid);if c then reindexCell(c) end
    M.Clear(pid) -- MERGE109: original lifecycle, then visual reset
end)
customEventHooks.registerHandler('OnPlayerCellChange',function(eventStatus,pid)
    local c=tes3mp.GetCell(pid);if c and LoadedCells[c] then reindexCell(c) end
    M.Clear(pid) -- MERGE109: original lifecycle, then visual reset
end)

-- Reanimated bodies are gameplay entities, not client-owned spawned objects.
-- Prevent dialogue/looting activation while alive.
customEventHooks.registerValidator('OnObjectActivate',function(eventStatus,pid,cellDescription,objects)
    if not M.config.suppressDialogue then return eventStatus end
    for uid,_ in pairs(objects or {}) do local e=M.GetEntityByUniqueIndex(uid);if e and not e.dead then return customEventHooks.makeEventStatus(false,false) end end
    return eventStatus
end)
-- Soultrap immunity mirrors the OpenMW mod for risen creatures. Reject only packets
-- that try to put Soultrap on a BTW entity; other spell-active packets remain intact.
customEventHooks.registerValidator('OnActorSpellsActive',function(eventStatus,pid,cellDescription,actors)
    if not M.config.soulTrapImmune then return eventStatus end
    for uid,a in pairs(actors or {}) do
        local e=M.GetEntityByUniqueIndex(uid)
        if e and not e.dead then
            local spells=a.spellsActive or a.spellsActiveChanges or {}
            for _,instances in pairs(spells) do for _,sp in pairs(instances or {}) do for _,fx in pairs(sp.effects or {}) do if tonumber(fx.id)==58 then return customEventHooks.makeEventStatus(false,false) end end end end
        end
    end
    return eventStatus
end)
customEventHooks.registerHandler('OnActorDeath',function(eventStatus,pid,cellDescription,actors)
    for uid,_ in pairs(actors or {}) do local e=M.GetEntityByUniqueIndex(uid);if e then killEntity(e.id,'killed') end end
end)
customEventHooks.registerHandler('OnPlayerDisconnect',function(eventStatus,pid)
    for id,e in pairs(entities) do if e.ownerPid==pid and not e.dead then killEntity(id,'owner_disconnect') end end
    clearVisualState109(pid) -- MERGE109: no packet to disconnected PID
end)

-- MERGE109: one existing module owns actor lifecycle and cosmetic delivery.
-- Wire names/protocol remain107, matching the unchanged native DLL.
-- The local function scope prevents collisions with P3 helpers/configuration.
local visual109=(function()
local M={};local epoch=math.random(1,8388607);local sequence=0
local rings,rate={},{}
local cueWindow={at=-1,n=0,rows={}}
local kinds={fxc=1,fxs=2,fxt=3,fxi=4,fxb=5,fxm=6,fxg=7,fxend=8}
local function player(pid)local p=Players and Players[pid];return p and p.IsLoggedIn and p:IsLoggedIn()and p end
local function nameKey(n)local a,b=1,7;for i=1,#n do a=(a*131+n:byte(i))%2147483647;b=(b*137+n:byte(i))%2147483647 end;return a,b end
local function hash(s)
 local h=2166136261;for i=1,#s do local c=s:byte(i);if c>=65 and c<=90 then c=c+32 end
  local low=h%256;local x,a,b,k=0,low,c,1;for j=1,8 do if a%2~=b%2 then x=x+k end;a=math.floor(a/2);b=math.floor(b/2);k=k*2 end
  h=h-low+x;h=(h*403+(h%256)*16777216)%4294967296
 end;return h%8388607+1
end
local function cell(pid)return tes3mp.GetCell(pid)end
local function observes(pid,where)
 if cell(pid)==where then return true end
 for k,v in pairs(Players[pid].cellsLoaded or{})do if (type(v)=='string'and v or k)==where then return true end end
 return false
end
local function add(n,v)tes3mp.AddClientGlobalInteger('btw_es107_'..n,v,1)end
clearVisualState109=function(pid) rings[pid]=nil;rate[pid]=nil end
local function clear(pid)
 clearVisualState109(pid)
 if player(pid)then tes3mp.ClearClientGlobals();add('epoch',epoch);add('rev',0);for i=1,8 do add(i..'seq',0)end;tes3mp.SendClientScriptGlobal(pid,false,false)end
end
local function publish(source,kind,hand,level,pos,actor)
 local p=player(source);if not p then return false end
 local where=actor and actor.cell or cell(source);if type(where)~='string'then return false end
 local r,m=nameKey(tes3mp.GetName(source));if actor then r,m=actor.r,actor.m end;local c=LoadedCells and LoadedCells[where];local world=hash(c and c.isExterior and'exterior'or where)
 local row
 for pid in pairs(Players or{})do if (pid~=source or actor and actor.includeSource)and player(pid)and observes(pid,where)then
  local ring=rings[pid];if not ring or ring.owner~=Players[pid]then ring={owner=Players[pid],head=0};rings[pid]=ring end
  ring.head=ring.head%8+1;sequence=sequence%8388607+1
  tes3mp.ClearClientGlobals();add('epoch',epoch)
  if not row then row={r=r,m=m,p=actor and 0 or 1,k=kind,h=hand,level=level or 0,x=math.floor(pos[1]),y=math.floor(pos[2]),z=math.floor(pos[3]),world=world} end
  row.seq=sequence
  for k,v in pairs(row)do add(ring.head..k,v)end;add('rev',sequence);tes3mp.SendClientScriptGlobal(pid,false,false)
 end end
 return true
end
function M.Smith(pid,level,pos,token)
 if not player(pid)or type(level)~='number'or level<1 or level>10 or type(pos)~='table'then return false end
 for i=1,3 do if type(pos[i])~='number'or pos[i]~=pos[i]or math.abs(pos[i])>8000000 then return false end end
 return publish(pid,9,1,level,pos)
end
function M.SmithActor116(pid,where,uid,level,pos)
 if not player(pid)or type(pos)~='table'or type(level)~='number'or level<1 or level>10 then return false end
 local c=LoadedCells and LoadedCells[where];local o=c and c.data and c.data.objectData and c.data.objectData[uid]
 local authority=c and(c.GetAuthority and c:GetAuthority()or c.authority)
 local r,m;if type(uid)=='string'then r,m=uid:match('^(%d+)%-(%d+)$')end
 if not o or authority~=pid or not r then return false end
 for i=1,3 do if type(pos[i])~='number'or pos[i]~=pos[i]or math.abs(pos[i])>8000000 then return false end end
 return publish(pid,9,1,level,pos,{r=tonumber(r),m=tonumber(m),cell=where,includeSource=true})
end
local function command(pid,c)
 if not player(pid)or type(c)~='table'or #c~=6 then return false end
 local v={};for i=2,6 do local n=tonumber(c[i]);if not n or n~=math.floor(n)then return false end;v[i-1]=n end
 if v[1]<0 or v[1]>2147483646 or v[2]<0 or v[2]>2147483646 or(v[3]~=0 and v[3]~=1)or v[4]<1 or v[4]>8 or(v[5]~=1 and v[5]~=2)then return false end
 local now=os.time();local budget=rate[pid];if not budget or budget.owner~=Players[pid]or budget.at~=now then budget={owner=Players[pid],at=now,n=0};rate[pid]=budget end
 if budget.n>=24 then return false end;budget.n=budget.n+1
 local source,actor
 if v[3]==1 then
  for other in pairs(Players or{})do if player(other)and observes(pid,cell(other))then local a,b=nameKey(tes3mp.GetName(other));if a==v[1]and b==v[2]then source=other;break end end end
 else
  local where=cell(pid);local loaded=LoadedCells and LoadedCells[where];local uid=v[1]..'-'..v[2]
  local o=loaded and loaded.data and loaded.data.objectData and loaded.data.objectData[uid]
  if o and not o.deathState then source=pid;actor={r=v[1],m=v[2],object=o}end
 end
 if not source then return false end
 local eq=actor and actor.object.equipment or Players[source].data and Players[source].data.equipment or{}
 if v[4]~=6 and not eq[v[5]==2 and 17 or 16]then return false end
 local ms=tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart()or now*1000
 local key=cell(source)..':'..table.concat(v,':')
 if cueWindow.at~=now then cueWindow={at=now,n=0,rows={}}end
 if cueWindow.rows[key]and ms>=cueWindow.rows[key]and ms-cueWindow.rows[key]<120 then return true end
 if cueWindow.n>=256 then return false end
 if not cueWindow.rows[key]then cueWindow.n=cueWindow.n+1 end;cueWindow.rows[key]=ms

 local pos={tes3mp.GetPosX(source),tes3mp.GetPosY(source),tes3mp.GetPosZ(source)}
 if actor then local l=actor.object.location;if not l or type(l.posX)~='number'or type(l.posY)~='number'or type(l.posZ)~='number'then return false end;pos={l.posX,l.posY,l.posZ}end
 return publish(source,v[4],v[5],0,pos,actor)
end
M.Command=command;M.Clear=clear;M.NameKey=nameKey;M.kinds=kinds
customCommandHooks.registerCommand('btwentity107',command)
return M
end)()
M.Visual=visual109 -- retained108 public table; no second require/module
M.Smith=visual109.Smith
M.SmithActor116=visual109.SmithActor116
M.Command=visual109.Command
M.NameKey=visual109.NameKey
M.Clear=visual109.Clear
M.ClearVisuals=visual109.Clear
M.kinds=visual109.kinds
return M
