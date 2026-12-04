-- BTWSkills 1.7.5 / TES3MP 0.8.1
-- On-demand definitions for learned skill ranks and shared native carriers.
-- Static Spellforge definitions in Morrowind.esm + addon.esp.
local E={catalog=require('custom.btwSkillCatalog')}
local ready={}
local trapNames114={"Установить капкан","Установить огненную ловушку","Установить ядовитую ловушку"}
local ROMAN={"I","II","III","IV","V","VI","VII","VIII","IX","X"}

function E.MasteryPassiveId(c,rank)
    -- Compatibility for identifying the temporary 206 records in old saves.
    if not E.catalog[c] or not ROMAN[rank] then return nil end
    return "btw_mastery_"..c.."_"..ROMAN[rank]
end

local function skillId(d,level)
    if not d or not level or level<1 or level>(tonumber(d.maxLevel) or 10) then return nil end
    return d.id.."_"..ROMAN[level]
end
local function castId(d,level)
    if not d or not level or level<1 or level>(tonumber(d.maxLevel) or 10) then return nil end
    return d.castId.."_"..ROMAN[level]
end
E.CastId=castId
local function levelMagnitude(d,level)
    -- No hidden balance invention: by default the catalog's magnitude is kept.
    -- A skill may opt into exact per-level tuning with levels={...} or levelStep.
    if type(d.levels)=="table" and tonumber(d.levels[level]) then return tonumber(d.levels[level]) end
    local step=tonumber(d.levelStep) or 0
    return math.max(0,math.floor((tonumber(d.magnitude) or 0)+step*(level-1)))
end

E.LevelMagnitude116=levelMagnitude

-- Runtime definitions are selected from saved books and active effects.
-- These records describe spells; they never grant ownership or a skill.
local definitionIndex189,indexedCatalog189
local function definitions189()
    if definitionIndex189 and indexedCatalog189==E.catalog then return definitionIndex189 end
    local all,shared,addedAfterOverlay={},{},{}
    local function add(id,isShared,dynamicOnly)
        if type(id)~="string" then return end
        local key=id:lower()
        all[key]=true
        if isShared then shared[key]=true end
        if dynamicOnly then addedAfterOverlay[key]=true end
    end
    for c,group in ipairs(E.catalog)do for n,d in ipairs(group)do
        for level=1,(tonumber(d.maxLevel)or 10)do
            -- The published legacy ESP has only rank I of each elemental
            -- mastery. New II-X entries must be delivered on demand even
            -- when that exact old overlay passes its data-file checks.
            local newAfterOverlay=d.gladiatorSlow or (type(d.elementMasteryLevels224)=="table" and level>1)
            add(skillId(d,level),(c==1 or c==5)and n==23,newAfterOverlay)
            if not d.potionCapacity120 and not d.elementMastery134 and not d.passiveOnly211 then
                add(castId(d,level),false,d.gladiatorSlow)
            end
        end
        if c==3 then
            if d.summon75 then add(d.summon75,true)end
            for _,alias in ipairs(d.legacySkills75 or{})do add(alias.id)end
        end
    end end
    for level=1,10 do
        add("btw_sphere_drop116_"..level);add("btw_scroll_drop116_"..level)
        add("btw_evasion77_"..ROMAN[level]);add("trade_tier_"..level)
        if level>=2 then add("btw_boss83_"..level,true)end
        if level<=3 then add("btw_alchemy_adept120_"..ROMAN[level]);add("btw_best_attack82_"..ROMAN[level])end
    end
    add("btw_arrow87",true)
    definitionIndex189={all=all,shared=shared,addedAfterOverlay=addedAfterOverlay};indexedCatalog189=E.catalog
    return definitionIndex189
end
-- The legacy catalog was checked against the exact static overlay.
-- Skip dynamic publication only when both files are enforced by CRC.
local staticCRC={["morrowind.esm"]=0xE51A367F,["addon.esp"]=0x9CC5DC4A}
local verifiedStatic
local function staticReady()
    if verifiedStatic~=nil then return verifiedStatic end
    if not config or config.enforceDataFiles~=true or not jsonInterface or type(jsonInterface.load)~="function" then return false end
    if type(tes3mp.GetDataFileEnforcementState)~="function" or not tes3mp.GetDataFileEnforcementState() then return false end
    if type(clientDataFiles)~="table" or #clientDataFiles~=2 or
        tostring(clientDataFiles[1]):lower()~="morrowind.esm" or tostring(clientDataFiles[2]):lower()~="addon.esp" then return false end
    verifiedStatic=false
    local ok,list=pcall(jsonInterface.load,"requiredDataFiles.json")
    if not ok or type(list)~="table" then return false end
    local seen,count={},0
    for _,entry in pairs(list) do
        if type(entry)~="table" then return false end
        for file,values in pairs(entry) do
            if type(file)~="string" or type(values)~="table" then return false end
            local key=file:lower()
            if seen[key] or not staticCRC[key] then return false end
            local n,value=0,nil
            for _,v in pairs(values)do n=n+1;value=tonumber(tostring(v),16) end
            if n~=1 or value~=staticCRC[key] then return false end
            seen[key]=true;count=count+1
        end
    end
    verifiedStatic=count==2
    return verifiedStatic
end
local function staticRecord(id)
    if type(id)~="string" or not staticReady() then return false end
    local key,definitions=id:lower(),definitions189()
    return definitions.all[key]==true and not definitions.addedAfterOverlay[key]
end
local function sent189(pid)
    local p=Players and Players[pid]
    local state=ready[pid]
    if type(state)~="table" or state.player~=p then
        state={player=p,records={}};ready[pid]=state
    end
    return state
end
function E.WasPublished(pid,id)
    if staticRecord(id) then return Players and Players[pid]~=nil end
    local state=ready[pid]
    return state and state.player==Players[pid] and state.records[id:lower()]==true
end
local function collect189(p,required)
    if not p or type(p.data)~="table" then return end
    local all=definitions189().all
    local function add(id)
        if type(id)=="string" and all[id:lower()]then required[id:lower()]=true end
    end
    for _,entry in pairs(p.data.spellbook or{})do
        add(type(entry)=="table" and(entry.spellId or entry.refId or entry.id)or entry)
    end
    for id,instances in pairs(p.data.spellsActive or{})do
        add(id)
        if type(instances)=="table"then for _,instance in pairs(instances)do
            if type(instance)=="table"then add(instance.spellId)end
        end end
    end
end

function E.SendRecords(pid,requested)
    -- Explicit full refresh is retained for existing external callers.
    -- Prepare/Publish always use a selection and per-connection delivery cache.
    local state=sent189(pid)
    local function wanted(id)
        return not staticRecord(id) and (not requested or requested[id:lower()]and not state.records[id:lower()])
    end
    if requested then
        local missing=false
        for id in pairs(requested)do
            if definitions189().all[id]and not staticRecord(id) and not state.records[id]then missing=true;break end
        end
        if not missing then return end
    end
    tes3mp.ClearRecords();tes3mp.SetRecordType(22) -- mwmp::SPELL
    -- TES3MP 0.8.1 rejects packets above 3000 records. Preserve the full
    -- catalogue and its order, but bound each native write buffer.
    local queued,queuedIds=0,{}
    local function sendBatch()
        if queued==0 then return end
        tes3mp.SendRecordDynamic(pid,false,false)
        for _,id in ipairs(queuedIds)do state.records[id]=true end
        tes3mp.ClearRecords();tes3mp.SetRecordType(22)
        queued=0;queuedIds={}
    end
    local subtypeSF,effectCountSF=0,0
    local function setRecordSubtype(value)
        subtypeSF=value
        tes3mp.SetRecordSubtype(value)
    end
    local function addRecord(id)
        if subtypeSF==1 and effectCountSF==0 then
            -- Engine-neutral ownership marker; mechanics remain server-owned.
            tes3mp.SetRecordEffectId(82)
            tes3mp.SetRecordEffectAttribute(-1);tes3mp.SetRecordEffectSkill(-1)
            tes3mp.SetRecordEffectRangeType(0);tes3mp.SetRecordEffectArea(0)
            tes3mp.SetRecordEffectDuration(0)
            tes3mp.SetRecordEffectMagnitudeMin(0);tes3mp.SetRecordEffectMagnitudeMax(0)
            tes3mp.AddRecordEffect()
        end
        effectCountSF=0
        tes3mp.AddRecord();queued=queued+1;queuedIds[#queuedIds+1]=id:lower()
        if queued>=1000 then sendBatch() end
    end
    local function valueAt(v,level,default)
        if type(v)=="table" then return tonumber(v[level]) or default end
        return tonumber(v) or default
    end
    local function addRecordEffect(effect,mag,dur,arg,rangeType,area)
        tes3mp.SetRecordEffectId(effect);tes3mp.SetRecordEffectAttribute(({[17]=true,[22]=true,[74]=true,[79]=true,[85]=true})[effect] and arg or -1)
        tes3mp.SetRecordEffectSkill(({[21]=true,[26]=true,[78]=true,[83]=true,[89]=true})[effect] and arg or -1);tes3mp.SetRecordEffectRangeType(rangeType or 0)
        tes3mp.SetRecordEffectArea(math.max(0,math.floor(tonumber(area) or 0)));tes3mp.SetRecordEffectDuration(subtypeSF==1 and 0 or math.max(1,math.floor(tonumber(dur) or 1)))
        tes3mp.SetRecordEffectMagnitudeMin(math.max(0,math.floor(tonumber(mag) or 0)));tes3mp.SetRecordEffectMagnitudeMax(math.max(0,math.floor(tonumber(mag) or 0)));tes3mp.AddRecordEffect();effectCountSF=effectCountSF+1
    end
    local function record(id,d,isCast,level)
        if not wanted(id)then return end
        local castName=isCast and d.trap96 and trapNames114[d.trap96]
        tes3mp.SetRecordId(id);tes3mp.SetRecordName(castName and (castName.." "..ROMAN[level]) or (isCast and (d.name.." — применение "..ROMAN[level]) or (d.name.." "..ROMAN[level])))
        setRecordSubtype(isCast and 0 or 1)
        tes3mp.SetRecordCost(isCast and math.max(0,math.floor(valueAt(d.baseCostLevels,level,tonumber(d.baseCost) or 0))) or 0)
        tes3mp.SetRecordFlags(isCast and (d.trap96 or d.activationLight) and 4 or 0) -- ESM::Spell::F_Always
        if isCast then
            if d.projectile and type(d.projectileEffects)=="table" then
                local area=valueAt(d.areaLevels,level,0)
                for _,pe in ipairs(d.projectileEffects) do
                    local mag=valueAt(pe.magnitudeLevels,level,tonumber(pe.magnitude) or 0)
                    addRecordEffect(tonumber(pe.effect) or 0,mag,tonumber(valueAt(pe.durationLevels,level,pe.duration)) or 1,tonumber(pe.arg) or -1,2,area)
                end
            elseif d.trap96 or d.activationLight then
                -- A lasting self-only carrier reaches OnPlayerSpellsActive.
                -- No healing, offensive hit, target projectile or placed world object.
                addRecordEffect(41,1,1,-1,0,0) -- Light1 for1s; server owns the ground trap.
            else
                -- Every learned node appears in the spellbook.  Gameplay for active,
                -- mechanic-only and group skills is executed server-side after this harmless cast.
                addRecordEffect(75,0,1,-1,0,0)
            end
        elseif not d.active and not d.mechanicOnly and not d.projectile then
            if d.effects then
                for _,e in ipairs(d.effects)do addRecordEffect(e.effect,levelMagnitude(e,level),d.duration,e.arg,0,0)end
            else
                addRecordEffect(d.effect,levelMagnitude(d,level),d.duration,d.arg,0,0)
            end
        end
        addRecord(id)
    end
    for _,group in ipairs(E.catalog) do
        for _,d in ipairs(group) do
            for level=1,(tonumber(d.maxLevel) or 10) do
                record(skillId(d,level),d,false,level)
                if not d.potionCapacity120 and not d.elementMastery134 and not d.passiveOnly211 then record(castId(d,level),d,true,level) end
            end
        end
    end
    for _,family in ipairs({{id="btw_sphere_drop116",name="Удача искателя сфер"},{id="btw_scroll_drop116",name="Удача искателя свитков"}})do
      for level=1,10 do
       if wanted(family.id.."_"..level)then
        tes3mp.SetRecordId(family.id.."_"..level);tes3mp.SetRecordName(family.name.." "..ROMAN[level])
       setRecordSubtype(1);tes3mp.SetRecordCost(0);tes3mp.SetRecordFlags(0);addRecord(family.id.."_"..level)
        end
      end
    end
    for level=1,10 do
        if wanted("btw_evasion77_"..ROMAN[level])then
        tes3mp.SetRecordId("btw_evasion77_"..ROMAN[level]);tes3mp.SetRecordName("Ускользание "..ROMAN[level])
        setRecordSubtype(1);tes3mp.SetRecordCost(0);tes3mp.SetRecordFlags(0);addRecord("btw_evasion77_"..ROMAN[level])
        end
    end
    for level=1,3 do
        if wanted("btw_alchemy_adept120_"..ROMAN[level])then
        tes3mp.SetRecordId("btw_alchemy_adept120_"..ROMAN[level]);tes3mp.SetRecordName("Адепт алхимии "..ROMAN[level])
        setRecordSubtype(1);tes3mp.SetRecordCost(0);tes3mp.SetRecordFlags(0);addRecord("btw_alchemy_adept120_"..ROMAN[level])
        end
    end
    for level=1,3 do
        if wanted("btw_best_attack82_"..ROMAN[level])then
        tes3mp.SetRecordId("btw_best_attack82_"..ROMAN[level]);tes3mp.SetRecordName("Лучший удар "..ROMAN[level])
        setRecordSubtype(1);tes3mp.SetRecordCost(0);tes3mp.SetRecordFlags(0);addRecord("btw_best_attack82_"..ROMAN[level])
        end
    end
    -- Tier boss instance abilities. Merge equal effect/argument pairs by MAX,
    -- so cross-class copies do not multiply one passive repeatedly.
    for level=2,10 do
        if wanted("btw_boss83_"..level)then
        local merged={}
        for _,row in ipairs(E.catalog)do for _,d in ipairs(row)do
            local passive=d.bossPassive or d
            if not passive.playerOnlyPassive and not passive.active and not passive.disabled and not passive.hidden81 and not passive.mechanicOnly and not passive.bookCast and type(passive.effect)=="number" and passive.effect>0 then
                local key=tostring(passive.effect)..":"..tostring(passive.arg or -1)
                local magnitude=levelMagnitude(passive,level)
                if not merged[key]or magnitude>merged[key].magnitude then merged[key]={effect=passive.effect,arg=passive.arg or -1,magnitude=magnitude}end
            end
        end end
        tes3mp.SetRecordId("btw_boss83_"..level);tes3mp.SetRecordName("Усиления босса "..ROMAN[level])
        setRecordSubtype(1);tes3mp.SetRecordCost(0);tes3mp.SetRecordFlags(0)
        local keys={};for k in pairs(merged)do keys[#keys+1]=k end;table.sort(keys)
        for _,k in ipairs(keys)do local f=merged[k];addRecordEffect(f.effect,f.magnitude,1,f.arg,0,0)end
        addRecord("btw_boss83_"..level)
        end
    end
    -- Override the four actual summon records with harmless cast signals. The
    -- authoritative module creates/scales the army; no parallel vanilla summon.
    for _,d in ipairs(E.catalog[3]) do if d.summon75 then record(d.summon75,d,true,1) end end
    for _,d in ipairs(E.catalog[3]) do
        for _,alias in ipairs(d.legacySkills75 or {}) do
            if wanted(alias.id)then
        tes3mp.SetRecordId(alias.id);tes3mp.SetRecordName(d.name.." "..ROMAN[alias.level])
            setRecordSubtype(1);tes3mp.SetRecordCost(0);tes3mp.SetRecordFlags(0)
            -- Knowledge only; actual effects are applied to owned summons.
            addRecord(alias.id)
        end
        end
    end
    -- Auction capacity is enforced by the server; this is its book entry.
    for level=1,10 do
        if wanted("trade_tier_"..level)then
        tes3mp.SetRecordId("trade_tier_"..level);tes3mp.SetRecordName("Дар торговли "..ROMAN[level])
        setRecordSubtype(1);tes3mp.SetRecordCost(0);tes3mp.SetRecordFlags(0)
        addRecord("trade_tier_"..level)
        end
    end
    -- RC87 native ranged conversion uses one registered instant carrier.
    if wanted("btw_arrow87")then
        tes3mp.SetRecordId("btw_arrow87");tes3mp.SetRecordName("Стихийный снаряд")
    setRecordSubtype(0);tes3mp.SetRecordCost(0);tes3mp.SetRecordFlags(0)
    for _,id in ipairs({14,27,15})do
        addRecordEffect(id,1,1,-1,2,0)
    end
    addRecord("btw_arrow87")
        end
    sendBatch()
end

function E.Prepare(pid,M)
    local p=Players and Players[pid]
    if not p or type(p.data)~="table"then return end
    local required={}
    for id in pairs(definitions189().shared)do required[id]=true end
    collect189(p,required)
    -- The actual books of online casters are needed by observers. Preserve
    -- saved active effects even when the original caster is now offline.
    for _,other in pairs(Players)do
        if other~=p and other.IsLoggedIn and other:IsLoggedIn()then collect189(other,required)end
    end
    E.SendRecords(pid,required)
end

function E.Publish(pid,M)
    local p=Players and Players[pid]
    if not p or type(p.data)~="table"then return end
    E.Prepare(pid,M)
    local required={};collect189(p,required)
    for otherPid,other in pairs(Players)do
        if otherPid~=pid and other.IsLoggedIn and other:IsLoggedIn()then
            E.SendRecords(otherPid,required)
        end
    end
end

function E.Activate(pid,c,n,M)
    local d=E.catalog[c] and E.catalog[c][n];local p=Players[pid]
    if not d or d.disabled or not d.active or not p or not p:IsLoggedIn() or not M.GetTier(pid,c) then return false,'Активное умение недоступно.' end
    if d.bookOnly then return false,'Применяйте изученное умение через книгу заклинаний.' end
    if d.sharedCooldown and M.GetCurrentClassId(pid)~=c then return false,'Активное умение недоступно.' end
    local level=M.GetSkillLevel and M.GetSkillLevel(pid,c,n) or 0
    if not level or level<=0 then return false,'Сначала изучите умение.' end
    if p.data.stats and tonumber(p.data.stats.healthCurrent) and p.data.stats.healthCurrent<=0 then return false,'Персонаж мёртв.' end
    if d.mechanicOnly or d.summonEffects then
        if type(M.ActivateExternalSkill)=="function" then return M.ActivateExternalSkill(pid,c,n,level,d) end
        return false,'Для этого активного умения не загружен исполнитель WeaponMastery.'
    end
    p.data.btwSkillCooldowns=p.data.btwSkillCooldowns or {};local cd=p.data.btwSkillCooldowns
    local key=d.sharedCooldown or d.id;local now=os.time();local previous=cd[key];local expiry=tonumber(previous) or 0
    if now<expiry then return false,'Перезарядка: '..math.ceil(expiry-now)..' с.' end
    E.Prepare(pid,M)
    cd[key]=now+d.cooldown
    local ok,saved=pcall(p.QuicksaveToDrive,p)
    if not ok or saved==false then cd[key]=previous;return false,'Не удалось сохранить перезарядку.' end
    local id=castId(d,level)
    local duration=d.durationLevels and d.durationLevels[level] or d.duration
    local action=enumerations.spellbook
    if d.sharedCooldown then
        local expired={}
        for key,instances in pairs(p.data.spellsActive or {}) do
            if type(key)=="string" and key:lower()~=id:lower() and type(instances)=="table" and next(instances) then
                local oldClass,oldNode=key:lower():match("^btw_cast_(%d+)_(%d+)_[ivx]+$")
                local group=E.catalog[tonumber(oldClass)]
                local previous=group and group[tonumber(oldNode)]
                if previous and previous.sharedCooldown==d.sharedCooldown then expired[key]=instances end
            end
        end
        if next(expired) then
            tes3mp.ClearSpellsActiveChanges(pid);tes3mp.SetSpellsActiveChangesAction(pid,action.REMOVE)
            p:SaveSpellsActive({spellsActive=expired,action=action.REMOVE})
            packetBuilder.AddPlayerSpellsActive(pid,expired,action.REMOVE)
            tes3mp.SendSpellsActiveChanges(pid,true)
        end
    end
    local effects={}
    for _,e in ipairs(d.effects or {d}) do
        effects[#effects+1]={id=e.effect,magnitude=levelMagnitude(e,level),duration=duration,timeLeft=duration,arg=e.arg or -1}
    end
    local spells={[id]={{displayName=d.name.." "..ROMAN[level],stackingState=false,effects=effects}}}
    tes3mp.ClearSpellsActiveChanges(pid);tes3mp.SetSpellsActiveChangesAction(pid,enumerations.spellbook.ADD)
    p:SaveSpellsActive({spellsActive=spells,action=enumerations.spellbook.ADD})
    packetBuilder.AddPlayerSpellsActive(pid,spells,enumerations.spellbook.ADD)
    tes3mp.SendSpellsActiveChanges(pid,true)
    return true,d.name..' '..ROMAN[level]..': применено.'
end
function E.Disconnect(pid) ready[pid]=nil end
return E
