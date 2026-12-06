-- BTWSkills 1.7.5 / TES3MP 0.8.1
-- Server-authoritative class detection, mastery/common progression and resource economy.
-- 3.6.0 RC12: separate learned secondary-spell weaving, strict offensive chooser,
-- PartyHUD/Animated Pickup integration and node-specific max levels.
local M = {}
local passiveCache116=setmetatable({},{__mode="k"})
M.Effects=require("custom.btwSkillEffects")
local _wlOk,_wl=pcall(require,"custom.btwSecondaryAttackWhitelist")
M.secondaryAttackWhitelist=(_wlOk and type(_wl)=="table") and _wl or {}

local MAX = 2147483647
local ROMAN = {"I","II","III","IV","V","VI","VII","VIII","IX","X"}
local ROMAN_TO_LEVEL = {I=1,II=2,III=3,IV=4,V=5,VI=6,VII=7,VIII=8,IX=9,X=10}
local MAX_CLASS_SKILLS = 31

M.classes = {
    { name="Целитель",     mastery="Исповедь",             stem="O_healPower",      first="O_healPower_I",      firstHasRoman=true },
    { name="Волшебник",    mastery="Объятие элементаля",   stem="O_mage_baff",      first="O_mage_baff",        firstHasRoman=false },
    { name="Колдун",       mastery="Отступник из Шарна",   stem="O_s_blood_SPEED",  first="O_s_blood_SPEED",    firstHasRoman=false },
    { name="Воин",         mastery="Ярость Боя",           stem="O_novice_war",     first="O_novice_war_I",     firstHasRoman=true },
    { name="Защитник",     mastery="Неуязвимость",         stem="O_novice_Def",     first="O_novice_Def",       firstHasRoman=false },
    { name="Кузнец",       mastery="Стальная хватка",      stem="O_novice_smith",   first="O_novice_smith",     firstHasRoman=false },
    { name="Стрелок",      mastery="Непредсказуемость",   stem="O_novice_arrow",   first="O_novice_arrow_I",   firstHasRoman=true },
    { name="Убийца",       mastery="Мобильность",          stem="O_novice_thief",   first="O_novice_thief",     firstHasRoman=false },
    { name="Алхимик",      mastery="Травничество",         stem="O_Tod",            first="O_Tod",              firstHasRoman=false },
}

-- Six saved shared IDs; fourth is world-only, third is retired.
M.commonSkills = {
    { name="Дар торговли", stem="trade_tier", first="trade_tier_1", numeric116=true, maxLevel=10, gold133=true,
      description="Увеличивает число одновременно выставленных лотов. Только Дрейки: I — 250 000, II — 500 000, III — 1 000 000, IV–X — по 2 000 000." },
    { name="Размер дома",       stem="O_house",          first="O_house_I",          maxLevel=10, firstHasRoman=true,
      description="Увеличивает размер дома игрока." },
    { name="Торговля в доме", hidden81=true, disabled=true, stem="O_houseSize", first="O_houseSize_I", maxLevel=1, firstHasRoman=true,
      description="Позволяет игроку торговать в своём доме." },
    { name="Знак",              worldOnly=true, prefix="знак.", maxLevel=0,
      description="Мировой знак. Усиление из меню навыков запрещено." },
    { name="Ускользание", stem="btw_evasion77", first="btw_evasion77_I", maxLevel=10, firstHasRoman=true,
      description="Полностью избегает входящего урона оружия и магии: I 3%, X 40%." },
    { name="Лучший удар", stem="btw_best_attack82", first="btw_best_attack82_I", maxLevel=3, firstHasRoman=true,
      description="I–II: подготовка. III: постоянно выбирает лучший тип удара оружия атакующей руки. Всего 3 очка навыков." },
    { name="Удача искателя сфер",stem="btw_sphere_drop116",first="btw_sphere_drop116_1",numeric116=true,maxLevel=10,
      description="Повышает шанс выпадения сфер: +5 процентных пунктов за уровень, до +50 на X." },
    { name="Удача искателя свитков",stem="btw_scroll_drop116",first="btw_scroll_drop116_1",numeric116=true,maxLevel=10,
      description="Повышает шанс выпадения свитков/обрывков: +2 процентных пункта за уровень, до +20 на X." },
    { name="Адепт алхимии",stem="btw_alchemy_adept120",first="btw_alchemy_adept120_I",maxLevel=3,firstHasRoman=true,excludedClass120=9,
      description="Увеличивает число одновременно действующих зелий сверх базового одного: I +1 (всего2), II +2 (всего3), III +3 (всего4). Для всех классов кроме Алхимика; у него отдельная Высшая алхимия. Длительность каждого эффекта зелья не более600 секунд." },
}

-- Exact effects for sign.* cannot be read from static ESM/ESP records through CoreScripts.
-- Add discovered world signs here without recompiling the client:
-- M.signCatalog["знак.пример"] = { level=3, description="Точный эффект знака..." }
M.signCatalog = {}

-- Read-only normalization for the separate world skill "Созвездия".  We do not
-- invent its effect or allow upgrading it here; during sync we only keep the
-- highest Roman-numeral level when several levels of the same family coexist.
-- Add the exact prefix used by BTW.esp here if it differs.
M.constellationPrefixes = {"Созвездия", "созвездия", "Constellation", "constellation", "O_Constellation", "O_constellation"}

-- Ten class nodes preserved from the working 1.4 tree. Their gameplay record IDs remain
-- configurable because the user has only supplied the real class/mastery record families.
M.classSkillIds = {}
for c=1,9 do
    M.classSkillIds[c] = {}
    for n,d in ipairs(M.Effects.catalog[c] or {}) do M.classSkillIds[c][n] = d.id end
end
local function classSkillCount(c) return #(M.Effects.catalog[c] or {}) end
local function classSkillMax(c,n)
    local d=M.Effects.catalog[c] and M.Effects.catalog[c][n]
    return d and math.max(1,math.min(10,math.floor(tonumber(d.maxLevel) or 10))) or 0
end
local SECONDARY_MAGE_NODE=0
for n,d in ipairs(M.Effects.catalog[2] or {}) do if d.secondaryChooser then SECONDARY_MAGE_NODE=n;break end end
local necroSummonNodes={}
for n,d in ipairs(M.Effects.catalog[3] or {}) do if d.summon75 then necroSummonNodes[d.summon75:lower()]=n end end

-- Legacy dependency map is kept only for the first ten-node trees. Expanded trees
-- are intentionally independent so active skills can sit above passive rows in the GUI.
M.parents = {{}, {1}, {1}, {2}, {3}, {4}, {5}, {6}, {7}, {8,9}}

M.config = {
    maxPurchases=1000,
    quoteSeconds=30,
    activeSkills={},
    levelProvider=nil,
    -- RC226 staging enables the existing authenticated 225+ policy.
    -- Older clients keep their original mechanics; disable for rollout/rollback.
    brutalCombat225=true,
    -- Native engine-source port is enabled explicitly on a verified test server.
    nativeCombat227=false,
    nativeMovement227=false, -- Enable only after the deployment's movement limits are approved.
    nativeCorpse230=false, -- Independent experimental corpse presentation, not a movement opt-in.
    nativeLiving231=false, -- Independent living NPC fall presentation.
    nativeClinch231=false, -- Same-owner confirmed parry contact only.
    nativeFinisher231=false, -- Same-owner already-down NPC; native damage path only.
    nativeBrutal44=false, -- Directional wind-up, adrenaline and authorised movement extensions.
    -- Cost formulas return one scalar. Per-resource multipliers are below.
    -- Point #p (p starts at 0): 10 + 5p + 2p².
    pointScalar=function(p) return 10 + math.floor((5*p + 2*p*p)*0.45+0.5) end,
    -- Class node n, next level L (1..10). Level I preserves the old node price;
    -- higher levels add their own quadratic progression.
    -- S_skill(n,L)=4+2(n-1)+floor((n-1)^2/2)+2(L-1)+floor((L-1)^2/2)
    skillScalar=function(n,level)
        local x=n-1; local y=(level or 1)-1
        return 4 + 2*x + math.floor(x*x/2) + 2*y + math.floor(y*y/2)
    end,
    -- Mastery next level L (2..10): 8 + 3(L-1) + (L-1)².
    masteryScalar=function(level) local x=level-1; return 8 + 3*x + x*x end,
    -- Shared skill next level L: 3 + 2(L-1) + floor((L-1)²/2).
    commonScalar=function(level) local x=level-1; return 3 + 2*x + math.floor(x*x/2) end,
}

M.weaponUnlockPolicy = {}
for c, group in ipairs(M.Effects.catalog) do
    for n, skill in ipairs(group) do
        if skill.meleePair then M.weaponUnlockPolicy[c] = {node=n,minimum=skill.weaponUnlockLevel,mode=skill.meleePair} end
    end
end
M.thrownSpellforgeNodes = { [7]=21, [8]=21 }

M.spellforge = {
    -- RC8: Spellforge has no mutable settings panel. Every value below is derived
    -- from the authoritative 1..10 class-skill tree.
    maxProjectiles = 6,
    spreadMin = 0, spreadMax = 40,
    speedMin = 100, speedMax = 300,
    sizeMin = 100, sizeMax = 100,
    homingMin = 0, homingMax = 1,
    ricochetMin = 0, ricochetMax = 3,
    splitMin = 0, splitMax = 3,
    chainMin = 0, chainMax = 3,
    castSpeedMin = 100, castSpeedMax = 180,
    dropTopMin = 0, dropTopMax = 1,
    secondaryPageSize = 6,
}

M.resources = {
    { id="gold_001",                name="Дрейков",            pointMult=10000, skillMult=5000, masteryMult=15000, commonMult=8000, resetCost=10000000 },
    { id="clas_pieces",             name="Обрывков двемеров",  pointMult=1,     skillMult=1,    masteryMult=2,     commonMult=1,    resetCost=100 },
    { id="w_wave_orb",              name="Золотых сфер",       pointMult=1,     skillMult=1,    masteryMult=2,     commonMult=1,    resetCost=100 },
    { id="arm_orb",                 name="Кристалл магии",     pointMult=1,     skillMult=1,    masteryMult=2,     commonMult=1,    resetCost=100 },
    { id="aaa_nerevar_fallen_39_2", name="Сфер испытаний",     pointMult=1,     skillMult=1,    masteryMult=1,     commonMult=1,    resetCost=100 },
}

local sessions, sfSessions, sequence = {}, {}, 0
local consumeEpochSequence = 0
local oblivionSessions, oblivionChallenges = {}, {}
local CONFIRM_GUI_ID = 9275
local pendingConfirm = {}
local confirmationKey = {}

local function integer(v, lo, hi)
    return type(v)=="number" and v==math.floor(v) and v>=lo and v<=hi
end
local function lower(v) return type(v)=="string" and string.lower(v) or "" end
local function player(pid)
    local p=Players[pid]
    return p and p:IsLoggedIn() and p or nil
end
local function entryId(entry)
    if type(entry)=="table" then return entry.spellId or entry.refId end
    return entry
end
local function spellbookIds(p)
    local result={}
    for _,entry in pairs(p and p.data.spellbook or {}) do
        local id=entryId(entry)
        if type(id)=="string" then result[#result+1]=id end
    end
    return result
end
local function spellbookIndex(p)
    local set={}
    for _,entry in pairs(p and p.data.spellbook or {}) do
        local id=lower(entryId(entry))
        if id~="" then set[id]=true end
    end
    return set
end
local function hasSpell(p,id,index)
    if type(id)~="string" or id=="" then return false end
    local needle=lower(id)
    if index then return index[needle]==true end
    for _,entry in pairs(p and p.data.spellbook or {}) do
        if lower(entryId(entry))==needle then return true end
    end
    return false
end
local function removeSpellExact(p,id)
    local needle=lower(id);local removed=0
    p.data.spellbook=p.data.spellbook or {}
    for i=#p.data.spellbook,1,-1 do
        local owned=entryId(p.data.spellbook[i])
        if type(owned)=="string" and lower(owned)==needle then table.remove(p.data.spellbook,i);removed=removed+1 end
    end
    return removed
end
local function addSpellData(p,id)
    if not hasSpell(p,id) then
        p.data.spellbook=p.data.spellbook or {}
        p.data.spellbook[#p.data.spellbook+1]=id
    end
end
local function copyArray(t)
    local out={}
    for i,v in ipairs(t or {}) do
        if type(v)=="table" then local c={};for k,x in pairs(v) do c[k]=x end;out[i]=c else out[i]=v end
    end
    return out
end

local function sendClientSpellChanges(pid,action,ids)
    if #ids==0 then return end
    tes3mp.ClearSpellbookChanges(pid)
    tes3mp.SetSpellbookChangesAction(pid,action)
    for _,id in ipairs(ids) do tes3mp.AddSpell(pid,id) end
    tes3mp.SendSpellbookChanges(pid)
end

-- REMOVE resolves each ID through Store::find. Do not send old dynamic ranks
-- that were never defined on this connection.
local function removeClientSpells(pid,ids)
    sendClientSpellChanges(pid,enumerations.spellbook.REMOVE,ids)
end
local function removeClientRanks(pid,oldRank,rankId,castId,retainedCast)
    local ids,seen={},{}
    local function add(id,known)
        if not id or id==retainedCast or seen[id] then return end
        if known or M.Effects.WasPublished and M.Effects.WasPublished(pid,id) then
            ids[#ids+1]=id;seen[id]=true
        end
    end
    for rank=1,oldRank do
        add(rankId(rank),not castId and rank==oldRank)
        if castId then add(castId(rank),false) end
    end
    removeClientSpells(pid,ids)
end

local function masteryId(c,level)
    local def=M.classes[c];if not def or not integer(level,1,10) then return nil end
    if level==1 then return def.first end
    return def.stem.."_"..ROMAN[level]
end
local function commonId(k,level)
    local def=M.commonSkills[k];if not def or def.worldOnly or not integer(level,1,def.maxLevel) then return nil end
    if level==1 then return def.first end
    return def.stem.."_"..(def.numeric116 and tostring(level) or ROMAN[level])
end
local staticAbilityRanks194={}
for c=1,#M.classes do
    for rank=1,10 do staticAbilityRanks194[lower(masteryId(c,rank))]=true end
end
for _,k in ipairs({2,3})do
    for rank=1,M.commonSkills[k].maxLevel do staticAbilityRanks194[lower(commonId(k,rank))]=true end
end
local function removeBookDelta194(pid,before,after)
    local retained,seen,ids={},{},{}
    for _,entry in pairs(after or {})do retained[lower(entryId(entry))]=true end
    for _,entry in pairs(before or {})do
        local id=entryId(entry);local key=lower(id)
        if key~="" and not retained[key] and not seen[key] and
           (staticAbilityRanks194[key] or M.Effects.WasPublished and M.Effects.WasPublished(pid,id))then
            seen[key]=true;ids[#ids+1]=id
        end
    end
    removeClientSpells(pid,ids)
end
local function masteryLevel(p,c,index)
    for level=10,1,-1 do local id=masteryId(c,level);if id and hasSpell(p,id,index) then return level end end
    return 0
end
local function commonLevel(p,k)
    local def=M.commonSkills[k];if not def or def.worldOnly then return 0 end
    for level=def.maxLevel,1,-1 do local id=commonId(k,level);if id and hasSpell(p,id) then return level end end
    return 0
end
function M.GetBestAttackLevel82(pid)
    local p=Players[pid];if not p or not p:IsLoggedIn() then return 0 end
    return commonLevel(p,6)
end

function M.GetEvasionLevel77(pid)
    local p=Players and Players[pid]
    if not p or not p:IsLoggedIn() then return 0 end
    return commonLevel(p,5)
end
-- Explicit world-sign IDs; do not grant or infer spells from client packets.
local function signFold136(v)
    return (lower(v):gsub("[\208\209][\128-\191]",function(c)
        local a,b=c:byte(1,2)
        if a==208 and b>=144 and b<=159 then return string.char(208,b+32) end
        if a==208 and b>=160 and b<=175 then return string.char(209,b-32) end
        if c=="Ё" then return "ё" end
        return c
    end))
end
local signPrefixes136={
    {"знак",2},{"sign",2},{"созвездие",1},{"созвездия",1},{"constellation",1},{"o_constellation",1},
}
local function signKey133(id)
    if type(id)~="string" or #id>191 then return nil end
    local t=id:match("^%s*(.-)%s*$")
    for _,p in ipairs(signPrefixes136) do
        local pre,kind=p[1],p[2]
        local tail=t:sub(#pre+1)
        if signFold136(t:sub(1,#pre))==pre and (tail:match("^[%s._:]") or kind==1 and tail=="") then
            local label=tail:gsub("^[%s._:]+","")
            if kind==1 and (label=="" or tail:match("^_[%divxIVX]+$")) then label="Созвездие"..(label=="" and "" or "_"..label) end
            if label=="" then return nil end
            local base,suffix=label:match("^(.-)_([%d]+)$")
            if not suffix then
                local r; base,r=label:match("^(.-)_([iIvVxX]+)$")
                if r and ROMAN_TO_LEVEL[r:upper()] then suffix=ROMAN_TO_LEVEL[r:upper()] end
            end
            local stage=suffix and tonumber(suffix) or 0
            if suffix and (not base or base=="" or not integer(stage,0,5)) then return nil end
            return stage,suffix and base or label,kind
        end
    end
end
local function findSign(p)
    local best,index,stage,label,kind
    for i,entry in pairs(p.data.spellbook or {}) do
        local id=entryId(entry);local n,name,k=signKey133(id)
        if type(i)=="number" and n and
            (not stage or n>stage or n==stage and (k>kind or k==kind and i>index)) then
            best,index,stage,label,kind=id,i,n,name,k
        end
    end
    return best,index,stage,label,kind
end
local function normalizeSign133(p)
    local book=p.data.spellbook or {};local nextBook,signs,best,keys={},{},{},{}
    for i,entry in pairs(book)do
        if type(i)~="number"then return false end
        keys[#keys+1]=i
        local id=entryId(entry);local rank,label,kind=signKey133(id)
        if rank then
            local family=signFold136(label)
            local prev=best[family]
            if not prev or rank>prev.rank or rank==prev.rank and (kind>prev.kind or kind==prev.kind and i>prev.index)then
                best[family]={rank=rank,kind=kind,index=i}
            end
            signs[i]=family
        end
    end
    if not next(best)then return false end
    table.sort(keys)
    local changed=false
    for _,i in ipairs(keys) do
        local entry,family=book[i],signs[i]
        if not family then nextBook[#nextBook+1]=entry
        elseif best[family].index==i then
            nextBook[#nextBook+1]=entryId(entry)
            if type(entry)~="string"then changed=true end
        else changed=true end
    end
    if changed then p.data.spellbook=nextBook end
    return changed
end
local birthSigns136={
    apprentice="Ученик",atronach="Атронах",lady="Леди",lord="Лорд",lover="Любовник",mage="Маг",
    ritual="Ритуал",serpent="Змей",shadow="Тень",steed="Конь",thief="Вор",tower="Башня",warrior="Воин",
}
local function signInfo(p)
    local id,_,stage,label,kind=findSign(p)
    if not id then
        local birth=p.data.character and p.data.character.birthsign
        if type(birth)=="string" and #birth>0 and #birth<=191 and birth:match("%S") then
            local key=lower(birth):gsub("[%s_%-]+","")
            local name=birthSigns136[key] or birthSigns136[key:gsub("^the","")] or birth
            return 0,name,"Знак рождения: "..name..".",1
        end
        return 0,"","Знак не найден у персонажа.",0
    end
    local cfg=M.signCatalog[id] or M.signCatalog[signFold136(id)]
    local desc=(cfg and cfg.description) or ("Созвездие: "..label..". Развитие: "..stage.."/5. Улучшается в мире игры.")
    return stage,id,desc,kind+1
end
local function classMaskAndCurrent(p,index)
    index=index or spellbookIndex(p)
    local mask,current,best=0,0,-1
    for c=1,#M.classes do
        local level=masteryLevel(p,c,index)
        if level>0 then
            mask=mask+2^(c-1)
            if level>best then best=level;current=c end
        end
    end
    return mask,current
end
local function removeLegacyMasteryPassives(p)
    local book=p.data.spellbook or {}
    local changed=false
    for i=#book,1,-1 do
        local rank=lower(entryId(book[i])):match("^btw_mastery_[1-9]_([ivx]+)$")
        if rank and ROMAN_TO_LEVEL[rank:upper()] then
            table.remove(book,i);changed=true
        end
    end
    return changed
end
local function classSkillLevelId(c,n,level)
    if not integer(c,1,9) or not integer(n,1,classSkillCount(c)) or not integer(level,1,classSkillMax(c,n)) then return nil end
    return M.classSkillIds[c][n].."_"..ROMAN[level]
end
local function classSkillCastId(c,n,level)
    if not integer(c,1,9) or not integer(n,1,classSkillCount(c)) or not integer(level,1,classSkillMax(c,n)) then return nil end
    local d=M.Effects.catalog[c] and M.Effects.catalog[c][n]
    -- RC11: every learned class node has a visible spellbook entry.  bookCast
    -- controls whether casting it performs gameplay; passive entries stay informational.
    if not d or not d.castId or d.retired81 or d.balance116 or d.potionCapacity120 or d.elementMastery134 or d.passiveOnly211 then return nil end
    if c==3 and not d.bookCast then return nil end
    return d.summon75 or (d.castId.."_"..ROMAN[level])
end
local function classSkillLevel(p,c,n,index)
    index=index or spellbookIndex(p)
    local best=0
    for level=10,1,-1 do
        if hasSpell(p,classSkillLevelId(c,n,level),index) then best=level;break end
    end
    local d=M.Effects.catalog[c] and M.Effects.catalog[c][n]
    for _,alias in ipairs(d and d.legacySkills75 or {}) do
        if hasSpell(p,alias.id,index) then best=math.max(best,alias.level) end
    end
    if d and d.summon75 and hasSpell(p,d.summon75,index) then best=math.max(best,1) end
    -- Compatibility with 1.7 and older saves.
    if not d.noLegacyRank and (hasSpell(p,M.classSkillIds[c][n],index) or hasSpell(p,c.."_"..n,index)) then best=math.max(best,1) end
    return best
end
local function parseClassSkill(id)
    if type(id)~="string" then return nil end
    local low=lower(id)
    local c,n,r=low:match("^btw_skill_([1-9])_(%d+)_([ivx]+)$")
    if c then
        c,n=tonumber(c),tonumber(n);local level=ROMAN_TO_LEVEL[string.upper(r or "")]
        local canonical=c and n and level and classSkillLevelId(c,n,level)
        if canonical and low==lower(canonical) then return c,n,level end
    end
    c,n=low:match("^btw_skill_([1-9])_(%d+)$")
    if not c then c,n=id:match("^([1-9])_(%d+)$") end
    c,n=tonumber(c),tonumber(n)
    local d=c and M.Effects.catalog[c] and M.Effects.catalog[c][n]
    if d and not d.noLegacyRank and (low==lower(d.id) or id==c.."_"..n) then return c,n,1 end
    return nil
end
local function classSkillOwned(p,index)
    index=index or spellbookIndex(p)
    local owned={};for c=1,9 do owned[c]={};for n=1,classSkillCount(c) do owned[c][n]=classSkillLevel(p,c,n,index) end end
    return owned
end

-- Refund only progression that can be reset without changing the player's class.
-- Mastery I is the permanent class anchor and is never refunded or removed.
local function classPointCost(c,n)
    return M.Effects.catalog[c][n].pointCost or 1
end
local function skillPaymentKey(c,n) return c..":"..n end

local function resettableProgressPoints(p,currentClass)
    if not integer(currentClass,1,9) or masteryLevel(p,currentClass)<1 then return 0 end
    local total=0
    -- Exactly one permanent point remains invested: mastery I of the current class.
    for c=1,9 do
        local ml=masteryLevel(p,c)
        if c==currentClass then total=total+math.max(0,ml-1) else total=total+ml end
    end
    local owned=classSkillOwned(p)
    for c=1,9 do for n=1,classSkillCount(c) do total=total+(owned[c][n] or 0) end end
    for _,k in ipairs({2,3,5,6,7,8,9}) do total=total+commonLevel(p,k) end
    return total
end

-- Reset learned skills while preserving the current class at mastery I.
-- World-only spells (sign.* / Constellation) remain untouched.
local function resetSkillsPreserveClass(p,currentClass)
    if not integer(currentClass,1,9) or masteryLevel(p,currentClass)<1 then return false end
    -- Remove every mastery family, then restore only mastery I of the current class.
    -- This also repairs stale extra mastery records left by older builds without changing class.
    for c=1,9 do for l=1,10 do removeSpellExact(p,masteryId(c,l)) end end
    addSpellData(p,masteryId(currentClass,1))
    -- Remove every learned class-skill level, including compatibility IDs.
    for c=1,9 do
        for n=1,classSkillCount(c) do
            for l=1,classSkillMax(c,n) do
                removeSpellExact(p,classSkillLevelId(c,n,l))
                local cast=classSkillCastId(c,n,l);if cast then removeSpellExact(p,cast) end
                if c==3 and not cast then removeSpellExact(p,M.Effects.catalog[c][n].castId.."_"..ROMAN[l]) end
            end
            for _,alias in ipairs(M.Effects.catalog[c][n].legacySkills75 or {}) do removeSpellExact(p,alias.id) end
            removeSpellExact(p,M.classSkillIds[c][n])
            removeSpellExact(p,c.."_"..n)
        end
    end
    -- Learnable common skills are also reset; world-only status skills are preserved.
    for _,k in ipairs({2,3,5,6,7,8,9}) do
        for l=1,M.commonSkills[k].maxLevel do
            local id=commonId(k,l);if id then removeSpellExact(p,id) end
        end
    end
    removeLegacyMasteryPassives(p)
    return true
end

local function isConstellationId(id)
    if type(id)~="string" then return false end
    local low=lower(id)
    for _,prefix in ipairs(M.constellationPrefixes or {}) do
        if id:find(prefix,1,true) or low:find(lower(prefix),1,true) then return true end
    end
    return false
end
local function splitRomanFamily(id)
    if type(id)~="string" then return nil end
    local base,roman=id:match("^(.-)_([IVX]+)$")
    if base and ROMAN_TO_LEVEL[roman] then return base,ROMAN_TO_LEVEL[roman] end
    return nil
end
-- Stock LoadSpellbook accepts strings/table.spellId, not table.refId. Repair
-- only known trap families here; never reinterpret unrelated spell records.
local function canonicalTrapEntry121(p,id)
    local book=p.data.spellbook;local needle=lower(id);local first,changed
    for i,entry in ipairs(book or {}) do
        if lower(entryId(entry))==needle then
            if first then changed=true
            else first=i;if entry~=id then book[i]=id;changed=true end end
        end
    end
    if first and changed then
        for i=#book,first+1,-1 do if lower(entryId(book[i]))==needle then table.remove(book,i) end end
    end
    return changed or false
end
local function normalizeSpellFamilies(p)
    local changed=false
    -- Mastery families: keep only the highest level present.
    for c=1,9 do
        local keep=masteryLevel(p,c)
        if keep>0 then for l=1,10 do if l~=keep and removeSpellExact(p,masteryId(c,l))>0 then changed=true end end end
    end
    for c, group in ipairs(M.Effects.catalog) do for n,d in ipairs(group) do
        if d.refundExcessRanks then
            local cap,highest=classSkillMax(c,n),0
            for l=cap+1,10 do if hasSpell(p,d.id.."_"..ROMAN[l]) then highest=l end end
            local st=p.data.btwSkills
            local refund=(highest-cap)*classPointCost(c,n)
            if refund>0 and st and integer(tonumber(st.points) or -1,0,MAX-refund) then
                addSpellData(p,classSkillLevelId(c,n,cap))
                for l=cap+1,10 do
                    removeSpellExact(p,d.id.."_"..ROMAN[l])
                    removeSpellExact(p,d.castId.."_"..ROMAN[l])
                end
                st.points=st.points+refund;st.revision=st.revision%(MAX-1)+1;changed=true
            end
        end
        if d.refundOnRetire or ((c==4 or c==6) and d.retired81 and d.name=="Сплетение заклинаний") then
            local level=classSkillLevel(p,c,n)
            if level>0 then
                local st=p.data.btwSkills
                local refund=level*classPointCost(c,n)
                if st and integer(tonumber(st.points)or -1,0,MAX-refund)then
                    for l=1,10 do
                        removeSpellExact(p,M.classSkillIds[c][n].."_"..ROMAN[l])
                        removeSpellExact(p,d.castId.."_"..ROMAN[l])
                    end
                    removeSpellExact(p,M.classSkillIds[c][n]);removeSpellExact(p,c.."_"..n);removeSpellExact(p,d.castId)
                    st.points=st.points+refund;st.revision=st.revision%(MAX-1)+1;changed=true
                end
            end
        end
    end end
    -- RC102: merge old Smith slots10/13 once, without renumbering saved IDs.
    local old10=math.max(classSkillLevel(p,6,10),hasSpell(p,M.classSkillIds[6][10])and 1 or 0,hasSpell(p,"6_10")and 1 or 0)
    if old10>0 then
        local old13=math.max(classSkillLevel(p,6,13),hasSpell(p,M.classSkillIds[6][13])and 1 or 0,hasSpell(p,"6_13")and 1 or 0)
        local st=p.data.btwSkills or {version=2,points=0,purchases=0,revision=1}
        if integer(tonumber(st.points)or -1,0,MAX-10)then
            p.data.btwSkills=st;local retained=math.max(old10,old13);local refund=math.min(old10,old13)
            addSpellData(p,classSkillLevelId(6,13,retained))
            for l=1,10 do removeSpellExact(p,classSkillLevelId(6,10,l));removeSpellExact(p,"btw_cast_6_10_"..ROMAN[l])end
            removeSpellExact(p,M.classSkillIds[6][10]);removeSpellExact(p,"6_10")
            st.points=(tonumber(st.points)or 0)+refund;st.revision=(tonumber(st.revision)or 1)%(MAX-1)+1
            st.smithSlam102={from10=old10,from13=old13,retained=retained,refundedPoints=refund};changed=true
        end
    end
    -- Class skills: migrate legacy level-I IDs and keep exactly the highest I..X.
    for c=1,9 do for n=1,classSkillCount(c) do
        local d=M.Effects.catalog[c][n]
        local legacy=not d.noLegacyRank and (hasSpell(p,M.classSkillIds[c][n]) or hasSpell(p,c.."_"..n))
        if d.summon75 then
            for l=1,10 do if removeSpellExact(p,d.castId.."_"..ROMAN[l])>0 then changed=true end end
        end
        if d.retired81 or d.balance116 or d.potionCapacity120 or d.passiveOnly211 or (c==3 and not d.bookCast) then
            for l=1,10 do if removeSpellExact(p,d.castId.."_"..ROMAN[l])>0 then changed=true end end
        end
        local keep=classSkillLevel(p,c,n)
        if legacy and keep<1 then keep=1 end
        if legacy then
            if removeSpellExact(p,M.classSkillIds[c][n])>0 then changed=true end
            if removeSpellExact(p,c.."_"..n)>0 then changed=true end
            if keep<1 then keep=1 end
        end
        if keep>0 then
            for l=1,classSkillMax(c,n) do
                if l~=keep and removeSpellExact(p,classSkillLevelId(c,n,l))>0 then changed=true end
                local cast=classSkillCastId(c,n,l)
                if cast and cast~=classSkillCastId(c,n,keep) and l~=keep and removeSpellExact(p,cast)>0 then changed=true end
            end
            local keepId=classSkillLevelId(c,n,keep)
            if not hasSpell(p,keepId) then addSpellData(p,keepId);changed=true end
            local keepCast=classSkillCastId(c,n,keep)
            if keepCast and not hasSpell(p,keepCast) then addSpellData(p,keepCast);changed=true end
            if d.trap96 then
                if canonicalTrapEntry121(p,keepId) then changed=true end
                if keepCast and canonicalTrapEntry121(p,keepCast) then changed=true end
            end
        else
            for l=1,classSkillMax(c,n) do local cast=classSkillCastId(c,n,l);if cast and removeSpellExact(p,cast)>0 then changed=true end end
        end
    end end
    -- Shared skills: also keep only the highest level.
    for _,k in ipairs({1,2,3,5,6,7,8,9}) do
        local keep=commonLevel(p,k)
        if keep>0 then for l=1,M.commonSkills[k].maxLevel do if l~=keep and removeSpellExact(p,commonId(k,l))>0 then changed=true end end end
    end
    -- "Созвездия": group only matching families and remove obsolete lower levels.
    local families={}
    for _,id in ipairs(spellbookIds(p)) do
        if isConstellationId(id) then
            local base,level=splitRomanFamily(id)
            if base and level then
                local key=lower(base);local f=families[key] or {base=base,level=0,id=nil}
                if level>f.level then f.level=level;f.id=id end
                families[key]=f
            end
        end
    end
    for key,f in pairs(families) do
        for _,id in ipairs(spellbookIds(p)) do
            if isConstellationId(id) then
                local base,level=splitRomanFamily(id)
                if base and lower(base)==key and level<f.level and removeSpellExact(p,id)>0 then changed=true end
            end
        end
    end
    return changed
end

local function save(p) local ok,result=pcall(p.QuicksaveToDrive,p);return ok and result~=false end
local HOMING_RANK127=5
local homingChecked127=setmetatable({}, {__mode="k"})
local function migrateHoming127(p,s)
    if homingChecked127[p]==s then return true end
    local paid=s.paidHoming125
    local plan,refund={},0
    for _,pair in ipairs({{2,7},{7,7},{9,18}}) do
        local c,n=pair[1],pair[2]
        local base=M.classSkillIds[c][n]
        local before=classSkillLevel(p,c,n)
        local oldMax=c==9 and 1 or 10
        for rank=HOMING_RANK127+1,oldMax do
            if hasSpell(p,base.."_"..ROMAN[rank]) then before=math.max(before,rank) end
        end
        local premium=type(paid)=="table" and tonumber(paid[skillPaymentKey(c,n)]) or 0
        if not integer(premium,0,oldMax) then premium=0 end
        local total=before+4*math.min(before,premium)
        local after=math.min(HOMING_RANK127,total)
        if after~=before or total>HOMING_RANK127 then
            refund=refund+total-after
            plan[#plan+1]={c,n,after}
        end
    end
    if #plan>0 or paid~=nil then
        if s.points>MAX-refund then return false end
        local oldBook,points,rev=p.data.spellbook,s.points,s.revision
        p.data.spellbook=copyArray(oldBook)
        for _,row in ipairs(plan) do
            local c,n,rank=row[1],row[2],row[3]
            local base=M.classSkillIds[c][n];local d=M.Effects.catalog[c][n]
            for i=1,10 do
                removeSpellExact(p,base.."_"..ROMAN[i]);removeSpellExact(p,d.castId.."_"..ROMAN[i])
            end
            removeSpellExact(p,base);removeSpellExact(p,c.."_"..n)
            addSpellData(p,classSkillLevelId(c,n,rank))
            local cast=classSkillCastId(c,n,rank);if cast then addSpellData(p,cast) end
        end
        s.points=s.points+refund;s.revision=s.revision%(MAX-1)+1;s.paidHoming125=nil
        if not save(p) then
            p.data.spellbook=oldBook;s.points=points;s.revision=rev;s.paidHoming125=paid
            return false
        end
    end
    homingChecked127[p]=s
    return true
end

local mageChecked134=setmetatable({},{__mode="k"})
local function oldMageCast134(id)
    local n=tonumber(lower(id):match("^btw_cast_2_(%d+)_[ivx]+$"))
    return n and n>=15 and n<=17 and M.Effects.catalog[2][n].elementMastery134
end
local function migrateMage134(p,st)
    if mageChecked134[p]==st then return true end
    local oldBook,oldActive,revision=p.data.spellbook,p.data.spellsActive,st.revision
    local obsolete,changed={},false
    for _,id in ipairs(spellbookIds(p))do
        if oldMageCast134(id) then obsolete[id]=true end
    end
    if next(obsolete) then
        p.data.spellbook=copyArray(oldBook)
        for id in pairs(obsolete) do removeSpellExact(p,id) end
        changed=true
    end
    local active
    if type(oldActive)=="table" then
        for id in pairs(oldActive)do if oldMageCast134(id) then active={};break end end
        if active then
            for id,v in pairs(oldActive)do if not oldMageCast134(id)then active[id]=v end end
            p.data.spellsActive=active;changed=true
        end
    end
    if changed then
        st.revision=st.revision%(MAX-1)+1
        if not save(p)then
            p.data.spellbook=oldBook;p.data.spellsActive=oldActive;st.revision=revision
            return false
        end
    end
    mageChecked134[p]=st
    return true
end

local function state(pid)
    local p=player(pid);if not p then return nil end
    p.data.btwProgression=p.data.btwProgression or {resourceX=0,learned={}}
    local legacy=p.data.btwProgression
    if not integer(tonumber(legacy.resourceX) or 0,0,MAX) then return nil end
    legacy.resourceX=tonumber(legacy.resourceX) or 0;legacy.learned=legacy.learned or {}
    local s=p.data.btwSkills
    if not s then s={version=2,points=0,purchases=0,revision=1};p.data.btwSkills=s end
    if s.version==1 then s.version=2 end
    if s.version~=2 or not integer(tonumber(s.points) or -1,0,MAX) or not integer(tonumber(s.purchases) or -1,0,MAX) or not integer(tonumber(s.revision) or 0,1,MAX-1) then return nil end
    s.points=tonumber(s.points);s.purchases=tonumber(s.purchases);s.revision=tonumber(s.revision)
    if not migrateHoming127(p,s) or not migrateMage134(p,s) then return nil end
    return s,p,legacy
end

local function sfSession(pid)
    if not sfSessions[pid] then
        consumeEpochSequence=(consumeEpochSequence%1999999999)+1
        sfSessions[pid]={last=0,nonce=0,serial=1,status=0,consumeSeq=0,consumeKind=0,consumeRef="",consumeTrail=0,consumeEpoch=consumeEpochSequence}
    end
    return sfSessions[pid]
end

local function isManagedSpell(id)
    if lower(id):match("^btw_cast_") or lower(id):match("^btw_skill_")
        or lower(id):match("^btw_mastery_") or necroSummonNodes[lower(id)] then return true end
    if type(id)~="string" then return false end
    if parseClassSkill(id) then return true end
    local oldRank=lower(id):match("^o_thegardenpower_([ivx]+)$")
    if oldRank and (ROMAN_TO_LEVEL[oldRank:upper()] or 999)<=5 then return true end
    for c=1,9 do for l=1,10 do if lower(id)==lower(masteryId(c,l)) then return true end end end
    for _,k in ipairs({1,2,3,5,6,7,8,9}) do for l=1,M.commonSkills[k].maxLevel do if lower(id)==lower(commonId(k,l)) then return true end end end
    return false
end
-- Both the character and this skill must reach level V. The persisted
-- character level is the same one CoreScripts loads into TES3MP.
local function spellforgeWeavingCharacterReady(p)
    local l=tonumber(p.data and p.data.stats and p.data.stats.level) or 1
    return l>=5 and l<100000
end
local function spellforgeSecondaryUnlocked(p)
    local _,c=classMaskAndCurrent(p)
    return c==2 and spellforgeWeavingCharacterReady(p) and SECONDARY_MAGE_NODE>0 and classSkillLevel(p,2,SECONDARY_MAGE_NODE)>=5
end
local function spellforgeSecondaryList(p,primary)
    -- RC12.5: server sends the complete learned spellbook. The native client owns
    -- the authoritative RT_Target filter because it can inspect the actual ESM::Spell
    -- effect list in the running OpenMW/TES3MP process. This removes the old static
    -- ESP/ESM whitelist limitation while keeping server selection index validation.
    local out,seen={},{};local primaryLow=lower(primary)
    for _,id in ipairs(spellbookIds(p)) do
        if type(id)=="string" and id~="" then
            local l=lower(id)
            if l~=primaryLow and not seen[l] then
                seen[l]=true;out[#out+1]={id=id,label=id}
            end
        end
    end
    table.sort(out,function(a,b)return lower(a.id)<lower(b.id) end)
    return out
end
-- Hand bindings are independent from the legacy offensive secondary effect.
local function spellforgeHandsUnlocked(p)
    local _,c=classMaskAndCurrent(p)
    if c<1 or c>9 or not spellforgeWeavingCharacterReady(p) then return false end
    for n,d in ipairs(M.Effects.catalog[c] or {}) do
        if d.handChooser and not d.disabled and not d.retired81 and classSkillLevel(p,c,n)>=5 then return true end
    end
    return false
end
local function handSpellId193(p,id)
    if not isManagedSpell(id) then return id end
    local n,roman=lower(id):match("^btw_cast_2_(%d+)_([ivx]+)$")
    n=tonumber(n)
    local skill=n and M.Effects.catalog[2][n]
    if skill and skill.elementalStrike and ROMAN_TO_LEVEL[roman:upper()] then
        local _,c=classMaskAndCurrent(p)
        if c==2 then return classSkillCastId(c,n,classSkillLevel(p,c,n)) end
    end
end
local function spellforgeHandList(p)
    local out,seen={},{}
    for _,id in ipairs(spellbookIds(p)) do
        -- CoreScripts cannot inspect static ESM spell types: native UI/runtime
        -- additionally require ST_Spell. Never reuse the offensive-only filter.
        if type(id)=="string" and id~="" and #id<=180 and not seen[lower(id)] and lower(handSpellId193(p,id))==lower(id) then
            seen[lower(id)]=true;out[#out+1]={id=id,label=id}
        end
    end
    table.sort(out,function(a,b)return lower(a.id)<lower(b.id) end)
    return out
end
local function spellforgeHandSelected(p,key,list)
    if not spellforgeHandsUnlocked(p) then return "" end
    local chosen=p.data.btwSpellforge and p.data.btwSpellforge[key]
    if type(chosen)~="string" then return "" end
    local current=lower(handSpellId193(p,chosen))
    for _,entry in ipairs(list) do if lower(entry.id)==current then return entry.id end end
    return ""
end
local function spellforgeSelectedSecondary(p,primary)
    if not spellforgeSecondaryUnlocked(p) then return "" end
    local legacy=p.data and p.data.btwSpellforge
    -- RC11 auto-selection is intentionally invalid in RC12. Only a selection made
    -- through the separately learned chooser carries secondarySelectionVersion=13.
    if type(legacy)~="table" or tonumber(legacy.secondarySelectionVersion)~=13 then return "" end
    local preferred=legacy.secondarySpell or ""
    if type(preferred)~="string" or preferred=="" then return "" end
    for _,entry in ipairs(spellforgeSecondaryList(p,primary)) do
        if lower(entry.id)==lower(preferred) then return entry.id end
    end
    return ""
end

local function spellforgeTier3(level)
    level=math.max(0,math.min(10,math.floor(tonumber(level) or 0)))
    if level>=10 then return 3 end
    if level>=6 then return 2 end
    if level>=3 then return 1 end
    return 0
end


local function weaponUnlockState(p)
    local _,currentClass=classMaskAndCurrent(p)
    local policy=M.weaponUnlockPolicy[currentClass]
    local ordinary=policy and (classSkillLevel(p,currentClass,policy.node) or 0)>=policy.minimum or false
    local throwNode=M.thrownSpellforgeNodes[currentClass]
    local thrown=throwNode and (classSkillLevel(p,currentClass,throwNode) or 0)>=5 or false
    return ordinary,thrown,currentClass,policy and policy.node or 0,policy and policy.minimum or 0,throwNode or 0,
        ordinary and policy.mode or 0
end
function M.GetWeaponUnlockState(pidOrPlayer)
    local p=type(pidOrPlayer)=="table" and pidOrPlayer or player(pidOrPlayer)
    if not p then return {class=0,twoHand=false,thrown=false,node=0,minimum=0,thrownNode=0,meleeMode=0} end
    local ordinary,thrown,c,node,min,throwNode,mode=weaponUnlockState(p)
    return {class=c,twoHand=ordinary,thrown=thrown,node=node,minimum=min,thrownNode=throwNode,meleeMode=mode}
end

-- WPDT.mType, matching the native ESM::Weapon::Type. Only melee is
-- governed by the light/heavy mastery. Launcher and ammo have native slots.
local handedness = {[0]=1,1,2,1,2,2,2,1,2}
function M.CanUseOffhandWeapon(unlock,right,left)
    local main,off=handedness[right],handedness[left]
    local meleeOrEmpty=right==nil or main~=nil
    if left==11 then
        return unlock.thrown and (meleeOrEmpty or right==11) and (main~=2 or unlock.meleeMode==2)
    end
    if not off then return false end
    if unlock.meleeMode==2 then return meleeOrEmpty or right==11 end
    return unlock.meleeMode==1 and off==1 and (right==nil or main==1 or (right==11 and unlock.thrown))
end

local function spellforgeDerived(pid,p)
    local index=spellbookIndex(p)
    local _,currentClass=classMaskAndCurrent(p,index)
    if currentClass~=2 and currentClass~=7 and currentClass~=8 and currentClass~=9 then
        return {enabled=false,projectiles=1,maxProjectiles=1,spread=0,speed=100,size=100,learned=0,
            homing=0,ricochet=0,split=0,chain=0,castSpeed=100,dropTop=0,secondarySpell="",revision=1}
    end
    local level={}
    for n=1,classSkillCount(currentClass) do level[n]=classSkillLevel(p,currentClass,n,index) or 0 end
    local selected=""
    if pid~=nil then local ok,value=pcall(tes3mp.GetSelectedSpellId,pid);if ok and type(value)=="string" then selected=value end end
    local sf={spread=0,ricochet=0,split=0,chain=0,dropTop=0,homing=0,speed=100,projectiles=1,maxProjectiles=1,learned=0,size=100,castSpeed=100,secondarySpell=""}
    if currentClass==2 then
        sf.enabled=true
        sf.spread=math.min(40,(level[1] or 0)*4)
        sf.castSpeed=100+(level[2] or 0)*8
        sf.ricochet=spellforgeTier3(level[3] or 0)
        sf.split=spellforgeTier3(level[4] or 0)
        sf.chain=spellforgeTier3(level[5] or 0)
        sf.dropTop=(level[6] or 0)>=2 and 1 or 0
        sf.homing=(level[7] or 0)>=HOMING_RANK127 and 1 or 0
        sf.speed=math.min(300,100+(level[8] or 0)*20)
        sf.projectiles=math.min(6,1+math.floor((level[9] or 0)/2));sf.maxProjectiles=sf.projectiles;sf.learned=level[9] or 0
        sf.secondarySpell=spellforgeSelectedSecondary(p,selected)
    elseif currentClass==7 then
        -- Bow and crossbow ranks are their own profile. The rank-V mastery
        -- of paired thrown weapons is only a requirement for type-11 items.
        local throwingUnlocked=(level[21] or 0)>=5
        sf.enabled=throwingUnlocked
        for n=1,9 do if (level[n] or 0)>0 then sf.enabled=true;break end end
        sf.spread=math.min(40,(level[1] or 0)*4)
        sf.ricochet=spellforgeTier3(level[3] or 0);sf.split=spellforgeTier3(level[4] or 0);sf.chain=spellforgeTier3(level[5] or 0)
        sf.dropTop=(level[6] or 0)>0 and 1 or 0;sf.homing=(level[7] or 0)>=HOMING_RANK127 and 1 or 0;sf.speed=math.min(300,100+(level[8] or 0)*20)
        local volley=level[9] or 0
        sf.projectiles=volley==0 and 1 or math.max(2,math.min(6,1+math.floor(volley/2)))
        sf.maxProjectiles=sf.projectiles;sf.learned=volley
    elseif currentClass==8 then
        local knives=level[7] or 0
        local pair=(level[21] or 0)>=5
        sf.projectiles=math.max(pair and 2 or 1,1+math.floor(knives/2))
        sf.maxProjectiles=sf.projectiles;sf.learned=math.max(knives,pair and 1 or 0)
        sf.enabled=pair or sf.projectiles>1
        if pair then
            sf.speed=120;sf.homing=1;sf.ricochet=1;sf.split=1;sf.chain=1
        end
    else -- Alchemist: projectile count, cast speed and five-rank homing.
        sf.enabled=((level[11] or 0)>0 or (level[12] or 0)>0 or (level[18] or 0)>=HOMING_RANK127)
        sf.projectiles=math.min(6,1+math.floor((level[11] or 0)/2));sf.maxProjectiles=sf.projectiles;sf.learned=level[11] or 0
        sf.castSpeed=100+(level[12] or 0)*8
        sf.homing=(level[18] or 0)>=HOMING_RANK127 and 1 or 0
    end
    local bs=p.data.btwSkills or {};sf.revision=math.max(1,math.floor(tonumber(bs.revision) or 1))
    return sf
end
local function spellforgeLimits(p)
    local sf=spellforgeDerived(nil,p)
    return sf.enabled,sf.maxProjectiles,sf.learned
end

-- Legacy settings from RC7 are deliberately ignored. Keep this symbol because reset
-- code from older save migrations calls it; derived values never need clamping.
local function clampSpellforgeToUnlocks(p) return false end

local function inventoryCount(p,refId)
    local total=0;local needle=lower(refId)
    for _,item in ipairs(p.data.inventory or {}) do
        if item and lower(item.refId)==needle then total=total+(tonumber(item.count) or 0) end
    end
    return math.max(0,math.floor(total))
end
local function copyInventory(inv)
    local out={};for i,item in ipairs(inv or {}) do local c={};for k,v in pairs(item) do c[k]=v end;out[i]=c end;return out
end
local function costsFromScalar(kind,scalar)
    if not integer(scalar,1,MAX) then return nil end
    local costs={}
    for i,r in ipairs(M.resources) do
        local mult=r[kind.."Mult"];local value=scalar*mult
        if not integer(value,1,MAX) then return nil end
        costs[i]=value
    end
    return costs
end
local function zeroCosts() return {0,0,0,0,0} end
local function pointCosts(s) return costsFromScalar("point",M.config.pointScalar(s.purchases)) end
-- 1.7.3: learning/upgrading mastery, class skills and shared learnable skills
-- consumes exactly one free skill point. Inventory resources are only used to buy
-- free skill points (and for the explicit reset fee).
local function skillCosts(n,level) return zeroCosts() end
local function masteryCosts(level) return zeroCosts() end
local tradeGold135={250000,500000,1000000,2000000,2000000,2000000,2000000,2000000,2000000,2000000}
local function commonCosts(k,level)
    local costs=zeroCosts()
    if M.commonSkills[k].gold133 then costs[1]=tradeGold135[level] or 0 end
    return costs
end
local function resetCosts() local t={};for i,r in ipairs(M.resources) do t[i]=r.resetCost end;return t end
local function hasCosts(p,costs)
    for i,r in ipairs(M.resources) do if inventoryCount(p,r.id)<(costs[i] or 0) then return false,i end end
    return true
end
local function deductCosts(p,costs)
    local inv=p.data.inventory or {};local removed={}
    for ri,r in ipairs(M.resources) do
        local need=costs[ri] or 0;local needle=lower(r.id)
        for i=#inv,1,-1 do
            local item=inv[i]
            if need>0 and item and lower(item.refId)==needle then
                local count=math.max(0,math.floor(tonumber(item.count) or 0));local take=math.min(need,count)
                if take>0 then
                    local delta={};for k,v in pairs(item) do delta[k]=v end;delta.count=take;removed[#removed+1]=delta
                    item.count=count-take;need=need-take;if item.count<=0 then table.remove(inv,i) end
                end
            end
        end
        if need>0 then return false,nil end
    end
    p.data.inventory=inv;return true,removed
end
local function sendInventoryRemove(p,removed)
    if removed and #removed>0 and p.LoadItemChanges then
        p:LoadItemChanges(removed,enumerations.inventory.REMOVE)
    end
end
local function session(pid)
    local p=Players[pid]
    if not sessions[pid] or sessions[pid].player121~=p then sessions[pid]={last=0,quote=nil,player121=p} end
    return sessions[pid]
end
-- Upgrade saved quick keys only to a cast already owned by the character.
-- Older plugins exposed some rank markers themselves as castable spells.
local legacyQuickTraps={thief_trap_1=8,thief_trap_2=11,thief_trap_4=13}
local function repairCastBindings(p)
    local keys=type(p.data.quickKeys)=="table" and p.data.quickKeys or {}
    local misc=type(p.data.miscellaneous)=="table" and p.data.miscellaneous
    if not next(keys) and not (misc and misc.selectedSpell) then return {} end
    local index=spellbookIndex(p)
    local function replacement(id)
        if type(id)~="string" then return end
        local key=lower(id)
        local c,n,roman=key:match("^btw_cast_([1-9])_(%d+)_([ivx]+)$")
        if c then
            if not ROMAN_TO_LEVEL[roman:upper()] then return end
            c,n=tonumber(c),tonumber(n)
            local d=M.Effects.catalog[c] and M.Effects.catalog[c][n]
            if not d or key~=lower(d.castId).."_"..roman then return end
        elseif key=="btw_cast_3_26" then
            c,n=3,26
        else
            n=legacyQuickTraps[key]
            if n then
                c=8
            else
                c,n=parseClassSkill(id)
                local d=c and M.Effects.catalog[c][n]
                if not d or d.disabled or not (d.active or d.projectile or d.bookCast) then return end
            end
        end
        local rank=classSkillLevel(p,c,n,index)
        local cast=classSkillCastId(c,n,rank)
        if cast and lower(cast)~=key and hasSpell(p,cast,index) then return cast end
    end
    local changes={}
    for _,slot in pairs(keys) do
        if type(slot)=="table" and tonumber(slot.keyType)==1 then
            local cast=replacement(slot.itemId)
            if cast then
                changes[#changes+1]={slot,"itemId",slot.itemId}
                slot.itemId=cast
            end
        end
    end
    local selected=misc and replacement(misc.selectedSpell)
    if selected then
        changes[#changes+1]={misc,"selectedSpell",misc.selectedSpell}
        misc.selectedSpell=selected
    end
    return changes
end
local function restoreCastBindings(changes)
    for _,change in ipairs(changes) do change[1][change[2]]=change[3] end
end
local function sendCastBindings(p,changes)
    local quick,selected=false,false
    for _,change in ipairs(changes) do
        if change[2]=="selectedSpell" then selected=true else quick=true end
    end
    if quick and p.LoadQuickKeys then p:LoadQuickKeys() end
    if selected and p.LoadSelectedSpell then p:LoadSelectedSpell() end
end

local function loadPreparedSpellbook189(pid,p,previousBook)
    -- A second SET can hang TES3MP 0.8.1 when a dynamic record shadows the
    -- static spell object already added by the first book packet. Leave the
    -- stock initial SET to CoreScripts and use explicit spellbook deltas.
    M.Effects.Publish(pid,M)
    local ids=spellbookIds(p)
    local known,added={},{}
    for _,entry in pairs(previousBook or {}) do known[lower(entryId(entry))]=true end
    for _,id in ipairs(ids) do
        local key=lower(id)
        if not known[key] then added[#added+1]=id;known[key]=true end
    end
    sendClientSpellChanges(pid,enumerations.spellbook.ADD,added)
    session(pid).normalizedBook194=table.concat(ids,"\0")
end

local function pruneReplacedEffects193(p)
    local previous,retained,removed=p.data.spellsActive,{},{}
    if type(previous)~="table" then return nil end
    local obsolete={["4_18"]=true,["4_19"]=true,["5_7"]=true,["6_19"]=true,["6_20"]=true,
        ["1_4"]=true,["1_7"]=true,["1_21"]=true,["6_17"]=true,["7_17"]=true,["7_18"]=true,["7_19"]=true,
        ["7_20"]=true,["8_18"]=true,["8_19"]=true,["8_20"]=true,["9_4"]=true,["9_20"]=true}
    for id,instances in pairs(previous)do
        local slot=lower(id):match("^btw_cast_([1-9]_%d+)_[ivx]+$")
        local elemental=slot=="2_11" or slot=="2_12" or slot=="2_13"
        local replaced=obsolete[slot]
        if (elemental or slot=="5_18") and type(instances)=="table" then
            for _,instance in pairs(instances)do
                if type(instance)=="table" and type(instance.effects)=="table" then
                    for _,e in pairs(instance.effects)do
                        if type(e)=="table" and ((elemental and (e.id==27 or e.id==35 or (e.magnitude==0 and e.duration==1))) or
                           (slot=="5_18" and e.id==3)) then replaced=true;break end
                    end
                end
                if replaced then break end
            end
        end
        if replaced then removed[id]={{displayName=id,stackingState=false,effects={}}}
        else retained[id]=instances end
    end
    if not next(removed) then return nil end
    p.data.spellsActive=retained
    return removed
end

-- Replay the saved IDs once after publication. Only add newly normalized
-- spells if the initial book was already replayed on this connection.
local function prepareSpellbook121(pid,p)
    local st=state(pid);if not st then return false end
    local ss=session(pid)
    if ss.bookReady121 and ss.normalizedBook194==table.concat(spellbookIds(p),"\0") then return true end
    local book,points,revision,active=p.data.spellbook,st.points,st.revision,p.data.spellsActive
    p.data.spellbook=copyArray(book)
    local changed=normalizeSpellFamilies(p)
    if removeLegacyMasteryPassives(p) then changed=true end
    if normalizeSign133(p) then changed=true end
    local removed
    if not ss.bookReady121 then removed=pruneReplacedEffects193(p) end
    local bindings=repairCastBindings(p)
    if (changed or removed or #bindings>0) and not save(p) then
        p.data.spellbook=book;st.points=points;st.revision=revision
        p.data.spellsActive=active
        restoreCastBindings(bindings)
        return false
    end
    if not changed then p.data.spellbook=book end
    if changed then removeBookDelta194(pid,book,p.data.spellbook) end
    M.Effects.Prepare(pid,M)
    ss.recordsPrepared121=true
    if changed or not ss.bookReady121 then
        local previousBook
        if ss.bookReady121 then previousBook=book end
        loadPreparedSpellbook189(pid,p,previousBook)
        ss.bookReady121=true
    else ss.normalizedBook194=table.concat(spellbookIds(p),"\0") end
    sendCastBindings(p,bindings)
    if removed then
        local action=enumerations.spellbook.REMOVE
        tes3mp.ClearSpellsActiveChanges(pid)
        tes3mp.SetSpellsActiveChangesAction(pid,action)
        packetBuilder.AddPlayerSpellsActive(pid,removed,action)
        tes3mp.SendSpellsActiveChanges(pid,true)
    end
    return true
end
local function add(name,value) tes3mp.AddClientGlobalInteger("btw_sk_"..name,value,1) end
local function addPackedText(prefix,text,maxBytes)
    text=tostring(text or "");if #text>maxBytes then
        local cut=maxBytes+1
        while cut>1 and text:byte(cut)>=128 and text:byte(cut)<192 do cut=cut-1 end
        text=text:sub(1,cut-1)
    end
    add(prefix.."len",#text)
    local slot=1
    for i=1,#text,3 do
        local a,b,c=string.byte(text,i,i+2);local v=(a or 0)+(b or 0)*256+(c or 0)*65536
        add(prefix..slot,v);slot=slot+1
    end
    local maxSlots=math.ceil(maxBytes/3)
    while slot<=maxSlots do add(prefix..slot,0);slot=slot+1 end
end
local function addSf(name,value) tes3mp.AddClientGlobalInteger("btw_sf_"..name,value,1) end
local function addSfPackedText(prefix,text,maxBytes)
    text=tostring(text or "");if #text>maxBytes then
        local cut=maxBytes+1
        while cut>1 and text:byte(cut)>=128 and text:byte(cut)<192 do cut=cut-1 end
        text=text:sub(1,cut-1)
    end
    addSf(prefix.."len",#text)
    local slot=1
    for i=1,#text,3 do
        local a,b,c=string.byte(text,i,i+2);local v=(a or 0)+(b or 0)*256+(c or 0)*65536
        addSf(prefix..slot,v);slot=slot+1
    end
    local maxSlots=math.ceil(maxBytes/3)
    while slot<=maxSlots do addSf(prefix..slot,0);slot=slot+1 end
end

-- Reuse the existing authenticated login. A single additional integer is
-- sufficient; no independent token, timer, replay queue or packet is created.
local function brutalEpoch225(pid,ss)
    if M.config.brutalCombat225~=true then return 0 end
    local marker,challenge=oblivionSessions[pid],oblivionChallenges[pid]
    if not integer(marker,1,MAX) or not integer(challenge,1,MAX) then return 0 end
    local oblivion=package.loaded["custom.oblivion"]
    local session=type(oblivion)=="table" and type(oblivion.GetSession)=="function" and oblivion.GetSession(pid) or nil
    if type(session)~="table" or not session.verifiedAt or session.rejected or session.id~=marker or
       session.challenge~=challenge or not integer(session.coreVersion,0x00030669,MAX) then return 0 end
    return ss.consumeEpoch,session.coreVersion
end
local function addBrutalGrant226(pid,ss)
    local epoch,coreVersion=brutalEpoch225(pid,ss)
    addSf("brutalepoch225",epoch)
    local nativeEpoch=M.config.nativeCombat227==true and type(coreVersion)=="number" and coreVersion>=0x0003066B and epoch or 0
    addSf("nativeepoch227",nativeEpoch)
    addSf("moveepoch227",M.config.nativeMovement227==true and nativeEpoch or 0)
    addSf("corpseepoch230",M.config.nativeCorpse230==true and nativeEpoch or 0)
    addSf("livingepoch231",M.config.nativeLiving231==true and nativeEpoch or 0)
    addSf("clinchepoch231",M.config.nativeClinch231==true and nativeEpoch or 0)
    addSf("finishepoch231",M.config.nativeFinisher231==true and nativeEpoch or 0)
    addSf("brutal44epoch",M.config.nativeBrutal44==true and nativeEpoch or 0)
    if ss.brutalGranted226~=epoch then
        local previous=ss.brutalGranted226 or 0
        ss.brutalGranted226=epoch
        if (previous>0 or epoch>0) and tes3mp.LogMessage then
            pcall(tes3mp.LogMessage,enumerations and enumerations.log and enumerations.log.INFO or 1,
                "[Brutal226] pid="..tostring(pid)..(epoch>0 and " verified permission published" or " permission withdrawn"))
        end
    end
end

-- A proof accepted after the first Spellforge snapshot must not leave the
-- player permanently at epoch zero. Publish only the already verified grant;
-- the normal login snapshot supplies the remaining state.
function M.RefreshBrutalPermission225(pid)
    if not player(pid) then return false end
    local ss=sfSession(pid)
    tes3mp.ClearClientGlobals()
    addBrutalGrant226(pid,ss)
    tes3mp.SendClientScriptGlobal(pid,false,false)
    return true
end

local function addSpellforgeGlobals(pid,p)
    local sf=spellforgeDerived(pid,p);local ss=sfSession(pid)
    addSf("protocol",9);addSf("nonce",ss.nonce or 0);addSf("serial",ss.serial or 1);addSf("status",ss.status or 0);addSf("revision",sf.revision);addSf("oblivion",oblivionSessions[pid] or 0);addSf("oblivionchallenge",oblivionChallenges[pid] or 0)
    addBrutalGrant226(pid,ss)
    addSf("enabled",sf.enabled and 1 or 0);addSf("projectiles",sf.projectiles);addSf("maxprojectiles",sf.maxProjectiles);addSf("spread",sf.spread);addSf("speed",sf.speed);addSf("size",100);addSf("learned",sf.learned)
    addSf("homing",sf.homing);addSf("ricochet",sf.ricochet);addSf("split",sf.split);addSf("chain",sf.chain);addSf("castspeed",sf.castSpeed);addSf("droptop",sf.dropTop)
    local stealthState,stealthRevision,stealthSequence=0,0,0
    if type(_G.BTWStealthState)=="function" then
        local ok,state,revision,sequence=pcall(_G.BTWStealthState,pid)
        if ok then stealthState=math.max(0,math.min(1,math.floor(tonumber(state) or 0)));stealthRevision=math.max(0,math.floor(tonumber(revision) or 0));stealthSequence=math.max(0,math.floor(tonumber(sequence) or 0)) end
    end
    addSf("stealth",stealthState);addSf("stealthrev",stealthRevision);addSf("stealthseq",stealthSequence)
    addSf("consumeSeq",ss.consumeSeq or 0);addSf("consumeKind",ss.consumeKind or 0)
    addSf("consumeTrail",ss.consumeTrail or 0);addSf("consumeEpoch",ss.consumeEpoch)
    addSfPackedText("consumeRef",ss.consumeRef or "",180)
    local selected="";local ok,value=pcall(tes3mp.GetSelectedSpellId,pid);if ok and type(value)=="string" then selected=value end
    addSfPackedText("sel",selected,180);addSfPackedText("secondary",sf.secondarySpell or "",180)
    local hands=spellforgeHandsUnlocked(p)
    local handList=hands and spellforgeHandList(p) or {}
    addSf("handprotocol",1);addSf("handenabled",hands and 1 or 0)
    addSfPackedText("handright",spellforgeHandSelected(p,"handRight",handList),180)
    addSfPackedText("handleft",spellforgeHandSelected(p,"handLeft",handList),180)
    -- Legacy protocol fields only. RC12.42 never displays these constants;
    -- the native HUD calculates each spell chance from live engine stats.
    addSf("handrightchance",100);addSf("handleftchance",100)
    local handPages=math.max(1,math.ceil(#handList/M.spellforge.secondaryPageSize))
    local handPage=math.max(0,math.min(handPages-1,math.floor(tonumber(ss.handPage) or 0)));ss.handPage=handPage
    addSf("handpage",handPage);addSf("handpages",handPages);addSf("handcount",#handList)
    -- Bind indices to the exact displayed page. Re-check possession on selection.
    ss.handToken=((ss.handToken or 0)%10000000)+1
    addSf("handtoken",ss.handToken)
    ss.handChoices={}
    for i=1,M.spellforge.secondaryPageSize do
        local index=handPage*M.spellforge.secondaryPageSize+i;local entry=handList[index]
        ss.handChoices[index]=entry and entry.id or nil
        addSfPackedText("hp"..i,entry and entry.label or "",180)
        addSfPackedText("hpid"..i,entry and entry.id or "",180)
    end
    local list=spellforgeSecondaryUnlocked(p) and spellforgeSecondaryList(p,selected) or {}
    local pageSize=M.spellforge.secondaryPageSize;local pages=math.max(1,math.ceil(#list/pageSize))
    local page=math.max(0,math.min(pages-1,math.floor(tonumber(ss.spellPage) or 0)));ss.spellPage=page
    addSf("spellpage",page);addSf("spellpages",pages);addSf("spellcount",#list)
    local first=page*pageSize+1
    for i=1,pageSize do local entry=list[first+i-1];addSfPackedText("sp"..i,entry and entry.label or "",180);addSfPackedText("spid"..i,entry and entry.id or "",180) end
end

function M.SyncSpellforge(pid,nonce,status)
    local _,p=state(pid);if not p then return false end
    local ss=sfSession(pid);if nonce~=nil then ss.nonce=nonce end;ss.status=status or 0;ss.serial=(ss.serial or 0)+1
    tes3mp.ClearClientGlobals();addSpellforgeGlobals(pid,p);tes3mp.SendClientScriptGlobal(pid,false,false);return true
end
-- One accepted item-use event -> one local consumption animation
-- event.  The sequence is edge-triggered; repeated skill syncs do not replay it.
function M.NotifyConsumption(pid,refId,kind)
    local _,p=state(pid);if not p or type(refId)~="string" or refId=="" then return false end
    local ss=sfSession(pid);ss.consumeSeq=(tonumber(ss.consumeSeq) or 0)+1
    if ss.consumeSeq>2000000000 then ss.consumeSeq=1 end
    ss.consumeKind=(kind=="ingredient") and 2 or 1;ss.consumeRef=refId
    ss.consumeTrail=((ss.consumeTrail or 0)*2+ss.consumeKind-1)%256
    -- Only the confirmed visual edge is sent, not the entire skill catalogue.
    -- Native btwsync relays one small event; observers play their own KF.
    tes3mp.ClearClientGlobals()
    addSf("consumeSeq",ss.consumeSeq);addSf("consumeKind",ss.consumeKind)
    addSf("consumeTrail",ss.consumeTrail);addSf("consumeEpoch",ss.consumeEpoch)
    tes3mp.SendClientScriptGlobal(pid,false,false)
    return true
end

function M.ClearOblivionSession99(pid)
    local hadSession=oblivionSessions[pid]~=nil or oblivionChallenges[pid]~=nil
    oblivionSessions[pid]=nil;oblivionChallenges[pid]=nil
    if hadSession then return M.RefreshBrutalPermission225(pid) end
    return false
end

-- A stable per-login marker for the optional client capability module. It is
-- separate from skill revision/Spellforge serial, which change during normal
-- play and must never cause another hardware report.
function M.SetOblivionSession(pid, marker, challenge)
    marker=math.max(0,math.floor(tonumber(marker) or 0))
    challenge=math.max(0,math.floor(tonumber(challenge) or 0))
    oblivionSessions[pid]=marker
    oblivionChallenges[pid]=challenge
    return M.SyncSpellforge(pid,nil,0)
end

function M.Sync(pid,nonce,status)
    if Players[pid] then passiveCache116[Players[pid]]=nil end
    local s,p,legacy=state(pid);if not s then return false end
    local index=spellbookIndex(p)
    local owned=classSkillOwned(p,index);local classMask,currentClass=classMaskAndCurrent(p,index);local ss=session(pid);local q=ss.quote
    local point=pointCosts(s) or {0,0,0,0,0};local reset=resetCosts()
    local signLevel,signId,signDesc,signKind=signInfo(p)
    if ss.lastSign133~=signId or ss.lastSignKind136~=signKind or ss.lastSignDesc136~=signDesc then ss.lastSign133=signId;ss.lastSignKind136=signKind;ss.lastSignDesc136=signDesc;ss.signRevision133=(ss.signRevision133 or 0)%8388607+1 end
    tes3mp.ClearClientGlobals()
    add("protocol",6);add("ui",11);add("tradepay",135);add("nonce",nonce or 0);add("status",status or 0);add("revision",s.revision)
    add("points",s.points);add("purchases",s.purchases);add("classes",classMask);add("current",currentClass)
    add("resource",legacy.resourceX or 0);add("price",M.config.pointScalar(s.purchases) or -1)
    for i,r in ipairs(M.resources) do add("r"..i,inventoryCount(p,r.id));add("pk"..i,point[i] or 0);add("rr"..i,reset[i] or 0) end
    for c=1,9 do
        local mask=0;for n=1,classSkillCount(c) do if (owned[c][n] or 0)>0 then mask=mask+2^(n-1) end end;add("c"..c,mask)
        local ml=masteryLevel(p,c,index);add("m"..c,ml)
        local mc=ml<10 and masteryCosts(ml+1) or {0,0,0,0,0};for i=1,5 do add("mk"..c.."_"..i,mc[i] or 0) end
        local activeMask=0
        for n=1,MAX_CLASS_SKILLS do
            local d=M.Effects.catalog[c] and M.Effects.catalog[c][n]
            local id=d and M.classSkillIds[c][n] or nil
            if d and d.active then activeMask=activeMask+2^(n-1) end
            local level=d and (owned[c][n] or 0) or 0
            if d and type(M.config.levelProvider)=="function" then local ok,value=pcall(M.config.levelProvider,pid,id);if ok and integer(value,0,classSkillMax(c,n)) then level=value end end
            add("l"..c.."_"..n,level)
        end
        add("a"..c,activeMask%16777216);add("ah"..c,math.floor(activeMask/16777216))
    end
    local selected=currentClass>0 and currentClass or 1
    for n=1,MAX_CLASS_SKILLS do local mx=classSkillMax(selected,n);local nextLevel=mx>0 and math.min(mx,(owned[selected][n] or 0)+1) or 0;local sc=(mx>0 and skillCosts(n,nextLevel)) or {0,0,0,0,0};for i=1,5 do add("sk"..n.."_"..i,sc[i] or 0) end end
    for _,k in ipairs({1,2,3,5,6,7,8,9}) do
        local level=commonLevel(p,k);add("g"..k,level)
        local gc=level<M.commonSkills[k].maxLevel and commonCosts(k,level+1) or {0,0,0,0,0};for i=1,5 do add("gk"..k.."_"..i,gc[i] or 0) end
    end
    add("signrev",ss.signRevision133 or 0);add("signkind",signKind);add("g4",signLevel);for i=1,5 do add("gk4_"..i,0) end
    addPackedText("si",signId,72);addPackedText("sd",signDesc,180)
    add("quote",q and q.token or 0);add("quoteprice",q and q.price or 0)
    addSpellforgeGlobals(pid,p)
    tes3mp.SendClientScriptGlobal(pid,false,false)
    local combatPerks=package.loaded["custom.btwCombatPerks68"]
    if type(combatPerks)=="table" and combatPerks.Refresh then combatPerks.Refresh(pid) end
    if M.PassivesChanged116 then M.PassivesChanged116(pid) end
    local smith=package.loaded["custom.btwSmithSlam102"];if smith and smith.Refresh then smith.Refresh(pid)end
    return true
end

function M.GetResourceX(pid) local _,_,legacy=state(pid);return legacy and legacy.resourceX or 0 end
function M.AddResourceX(pid,amount)
    local s,p,legacy=state(pid);amount=tonumber(amount)
    if not s or not integer(amount,-MAX,MAX) or not integer(legacy.resourceX+amount,0,MAX) then return false end
    local old=legacy.resourceX;legacy.resourceX=old+amount;s.revision=s.revision+1
    if not save(p) then legacy.resourceX=old;s.revision=s.revision-1;return false end
    M.Sync(pid);return true
end
local function fail(pid,nonce,status) M.Sync(pid,nonce,status);return false end
-- 1.7.2: full inventory reload helper removed. Transactions send only item deltas.


local function costText(costs)
    local lines={}
    for i,r in ipairs(M.resources) do
        lines[#lines+1]=string.format("%d %s", costs[i] or 0, r.name)
    end
    return table.concat(lines,"\n")
end

local function costCompareText(p,costs)
    local lines={}
    for i,r in ipairs(M.resources) do
        local need=costs[i] or 0
        local have=inventoryCount(p,r.id)
        local mark=have>=need and "OK" or "НЕ ХВАТАЕТ"
        lines[#lines+1]=string.format("%s: нужно %d / есть %d [%s]",r.name,need,have,mark)
    end
    return table.concat(lines,"\n")
end

local function reserveNonce(pid,nonce)
    if not integer(nonce,1,MAX) then return false end
    local ss=session(pid)
    local now=os.time()
    if ss.rateTime~=now then ss.rateTime=now;ss.rateCount=0 end
    ss.rateCount=(ss.rateCount or 0)+1
    if ss.rateCount>16 then return false end
    if nonce<=ss.last then return false end
    ss.last=nonce
    return true
end

local function confirmationText(pid,action,a,b)
    local s,p=state(pid);if not s then return nil end
    local _,currentClass=classMaskAndCurrent(p)
    if action=="buy" then
        local q=session(pid).quote
        local costs=pointCosts(s)
        if not q or tonumber(a)~=q.token or os.time()>q.expires or q.purchases~=s.purchases or q.revision~=s.revision or not costs or not hasCosts(p,costs) then return nil end
        return "Получить 1 очко навыков?\n\nБудет списано:\n"..costText(costs).."\n\nПодтвердить покупку?"
    elseif action=="learn" then
        local c,n=tonumber(a),tonumber(b)
        if not integer(c,1,9) or not integer(n,1,classSkillCount(c)) or currentClass==0 or c~=currentClass then return nil end
        if M.Effects.catalog[c][n].disabled then return nil end
        local owned=classSkillOwned(p);local level=owned[c][n] or 0;local mx=classSkillMax(c,n);local cost=classPointCost(c,n);if level>=mx or s.points<cost then return nil end
        local nextLevel=level+1
        return string.format("%s умение «%s» класса «%s» до уровня %s?\n\nСтоимость: %d очк. навыков.\nПодтвердить?",level>0 and "Повысить" or "Изучить",M.Effects.catalog[c][n].name,M.classes[c].name,ROMAN[nextLevel],cost)
    elseif action=="mastery" then
        local c=tonumber(a);if not integer(c,1,9) then return nil end
        local level=masteryLevel(p,c)
        if currentClass~=0 and c~=currentClass then return nil end
        -- If no mastery exists at all (post-reset), mastery I of any selected class
        -- may be learned and becomes the new class.
        if currentClass==0 and level~=0 then return nil end
        if level>=10 or s.points<1 then return nil end
        local nextLevel=level+1
        return string.format("%s мастерство «%s» класса «%s» до уровня %s?\n\nПодтвердить?",level==0 and "Выбрать и изучить" or "Повысить",M.classes[c].mastery,M.classes[c].name,ROMAN[nextLevel])
    elseif action=="common" then
        local k=tonumber(a);if not integer(k,1,#M.commonSkills) or k==4 or M.commonSkills[k].disabled then return nil end
        local def=M.commonSkills[k];if def.excludedClass120==currentClass then return nil end;local level=commonLevel(p,k);if level>=def.maxLevel then return nil end
        local price
        if def.gold133 then
            local costs=commonCosts(k,level+1);if not hasCosts(p,costs) then return nil end
            price=costText(costs)
        else
            if s.points<1 then return nil end
            price="1 очко навыков"
        end
        return string.format("Повысить общий навык «%s» до уровня %d/%d?\n\nСтоимость: %s\n\nПодтвердить?",def.name,level+1,def.maxLevel,price)
    elseif action=="reset" then
        local costs=resetCosts();if not hasCosts(p,costs) then return nil end
        if currentClass==0 or masteryLevel(p,currentClass)<1 then return nil end
        local refund=resettableProgressPoints(p,currentClass);if refund<=0 then return nil end
        return string.format("СБРОС НАВЫКОВ?\n\nБудут сброшены изученные навыки и уровни мастерства выше I. Класс останется прежним, мастерство I сохранится. В свободные очки вернётся: %d. Мировые Знаки, Созвездия и Дар торговли сохраняются.\n\nСтоимость:\n%s\n\nПодтвердить сброс навыков?",refund,costText(costs))
    end
    return nil
end

local function beginConfirmation(pid,action,nonce,a,b)
    local pc=pendingConfirm[pid]
    if pc and pc.expires>=os.time() then
        M.Sync(pid,nonce,27)
        return true
    end
    if action=="point" then
        local s,p=state(pid)
        if not s or not p or not integer(nonce,1,MAX) then return false end
        local costs=pointCosts(s)
        if not costs then return M.Request(pid,action,nonce,a,b) end
        local enough=hasCosts(p,costs)
        local text="Получить 1 очко навыков?\n\nТребования к получению:\n"..costCompareText(p,costs)
        if not enough then
            if not reserveNonce(pid,nonce) then return false end
            M.Sync(pid,nonce,14)
            tes3mp.CustomMessageBox(pid,CONFIRM_GUI_ID,text.."\n\nНедостаточно ресурсов.","Закрыть")
            return true
        end
        if not reserveNonce(pid,nonce) then return false end
        pendingConfirm[pid]={action=action,nonce=nonce,a=a,b=b,expires=os.time()+45,revision=Players[pid].data.btwSkills.revision}
        M.Sync(pid,nonce,27)
        tes3mp.CustomMessageBox(pid,CONFIRM_GUI_ID,text.."\n\nВсе требования выполнены. Получить очко?","Получить;Отмена")
        return true
    end
    local text=confirmationText(pid,action,a,b)
    if not text then
        local result=M.Request(pid,action,nonce,a,b)
        local st,p=state(pid)
        if st and (action=="learn" or action=="mastery" or action=="common" or action=="reset") then
            local text
            if action=="reset" then
                text="Сброс навыков\n\nМастерство I и текущий класс сохраняются.\n\n"..costCompareText(p,resetCosts())
            elseif action=="common" and tonumber(a)==1 then
                local lv=commonLevel(p,1);text=lv<10 and ("Дар торговли\n\n"..costCompareText(p,commonCosts(1,lv+1))) or "Дар торговли: максимальный уровень."
            else
                text="Свободных очков навыков: "..st.points
            end
            tes3mp.CustomMessageBox(pid,CONFIRM_GUI_ID,text,"Закрыть")
        end
        return result
    end
    if not reserveNonce(pid,nonce) then return false end
    pendingConfirm[pid]={action=action,nonce=nonce,a=a,b=b,expires=os.time()+45,revision=Players[pid].data.btwSkills.revision}
    if action=="common" and tonumber(a)==1 then pendingConfirm[pid].tradeRank133=commonLevel(Players[pid],1) end
    M.Sync(pid,nonce,27)
    tes3mp.CustomMessageBox(pid,CONFIRM_GUI_ID,text,"Подтвердить;Отмена")
    return true
end

local function executeConfirmed(pid,pc)
    if not pc or pc.expires<os.time() then return false end
    if pc.revision~=Players[pid].data.btwSkills.revision or (pc.tradeRank133~=nil and pc.tradeRank133~=commonLevel(Players[pid],1)) then return fail(pid,pc.nonce,3) end
    local ss=session(pid)
    -- The original nonce was reserved when the popup was shown. Reuse it for the
    -- authoritative commit so the client's nonce sequence is not advanced server-side.
    return M.Request(pid,pc.action,pc.nonce,pc.a,pc.b,confirmationKey)
end

function M.Request(pid,action,nonce,a,b,confirmed)
    local s,p=state(pid);if not s or not integer(nonce,1,MAX) then return false end
    local ss=session(pid);local now=os.time();if ss.rateTime~=now then ss.rateTime=now;ss.rateCount=0 end;ss.rateCount=(ss.rateCount or 0)+1;if ss.rateCount>16 then return false end
    if nonce<=ss.last and confirmed~=confirmationKey then return fail(pid,nonce,8) end;ss.last=math.max(ss.last,nonce)
    if not ss.recordsPrepared121 and action~="sync" and not prepareSpellbook121(pid,p) then return false end
    if action=="cancel" then pendingConfirm[pid]=nil;return M.Sync(pid,nonce,28) end
    if action=="sync" then
        if not prepareSpellbook121(pid,p) then return false end
        -- Opening Skills is read-only. Resource checks use the authoritative
        -- server-side inventory already stored in Players[pid].data.inventory.
        -- Do not resend inventory/equipment here: doing so needlessly rebuilds
        -- client UI state and can interfere with a modal confirmation window.
        local pc=pendingConfirm[pid]
        if pc and pc.expires<now then pendingConfirm[pid]=nil;pc=nil end
        return M.Sync(pid,nonce,pc and 27 or 0)
    end
    local classMask,currentClass=classMaskAndCurrent(p)

    if action=="activate" then
        if not integer(a,1,9) or not integer(b,1,classSkillCount(a)) or a~=currentClass then return fail(pid,nonce,22) end
        local ok,msg=M.Effects.Activate(pid,a,b,M)
        tes3mp.MessageBox(pid,-1,msg);M.Sync(pid,nonce,0);return ok
    elseif action=="point" then
        local costs=pointCosts(s);if not costs then return fail(pid,nonce,6) end
        if not hasCosts(p,costs) then return fail(pid,nonce,14) end
        if s.points>=MAX-1 then return fail(pid,nonce,6) end
        local oldInventory=copyInventory(p.data.inventory);local oldPoints,oldPurchases,oldRevision=s.points,s.purchases,s.revision
        local ok,removed=deductCosts(p,costs);if not ok then p.data.inventory=oldInventory;return fail(pid,nonce,14) end
        s.points=s.points+1;s.purchases=s.purchases+1;s.revision=s.revision+1
        if not save(p) then p.data.inventory=oldInventory;s.points=oldPoints;s.purchases=oldPurchases;s.revision=oldRevision;return fail(pid,nonce,9) end
        sendInventoryRemove(p,removed);return M.Sync(pid,nonce,5)
    elseif action=="quote" then
        local costs=pointCosts(s);local scalar=M.config.pointScalar(s.purchases);if not costs or not scalar then return fail(pid,nonce,6) end
        sequence=sequence%1000000000+1;ss.quote={token=sequence,price=scalar,costs=costs,purchases=s.purchases,revision=s.revision,expires=os.time()+M.config.quoteSeconds}
        return M.Sync(pid,nonce,1)
    elseif action=="buy" then
        local q=ss.quote;ss.quote=nil
        if not q or a~=q.token or os.time()>q.expires or q.purchases~=s.purchases or q.revision~=s.revision or q.price~=M.config.pointScalar(s.purchases) then return fail(pid,nonce,3) end
        local costs=pointCosts(s);if not costs then return fail(pid,nonce,6) end
        if not hasCosts(p,costs) then return fail(pid,nonce,14) end
        if s.points>=MAX-1 then return fail(pid,nonce,6) end
        local oldInventory=copyInventory(p.data.inventory);local oldPoints,oldPurchases,oldRevision=s.points,s.purchases,s.revision
        local ok,removed=deductCosts(p,costs);if not ok then p.data.inventory=oldInventory;return fail(pid,nonce,14) end
        s.points=s.points+1;s.purchases=s.purchases+1;s.revision=s.revision+1
        if not save(p) then p.data.inventory=oldInventory;s.points=oldPoints;s.purchases=oldPurchases;s.revision=oldRevision;return fail(pid,nonce,9) end
        sendInventoryRemove(p,removed);return M.Sync(pid,nonce,5)
    elseif action=="learn" then
        local c,n=tonumber(a),tonumber(b)
        if not integer(c,1,9) or not integer(n,1,classSkillCount(c)) then return fail(pid,nonce,7) end
        if M.Effects.catalog[c][n].disabled then return fail(pid,nonce,7) end
        if currentClass==0 or c~=currentClass then return fail(pid,nonce,22) end
        local owned=classSkillOwned(p);local level=owned[c][n] or 0;local mx=classSkillMax(c,n);if level>=mx then return fail(pid,nonce,10) end
        local cost=classPointCost(c,n);if s.points<cost then return fail(pid,nonce,12) end
        local nextLevel=level+1
        local oldSpellbook=copyArray(p.data.spellbook);local oldPoints,oldRevision=s.points,s.revision
        for l=1,classSkillMax(c,n) do
            removeSpellExact(p,classSkillLevelId(c,n,l))
            local cast=classSkillCastId(c,n,l);if cast then removeSpellExact(p,cast) end
        end
        removeSpellExact(p,M.classSkillIds[c][n]);removeSpellExact(p,c.."_"..n)
        addSpellData(p,classSkillLevelId(c,n,nextLevel))
        local cast=classSkillCastId(c,n,nextLevel);if cast then addSpellData(p,cast) end
        local bindings=cast and repairCastBindings(p) or {}
        s.points=s.points-cost;s.revision=s.revision+1
        if not save(p) then
            p.data.spellbook=oldSpellbook;s.points=oldPoints;s.revision=oldRevision
            restoreCastBindings(bindings)
            return fail(pid,nonce,9)
        end
        removeClientRanks(pid,level,function(rank) return classSkillLevelId(c,n,rank) end,
            function(rank) return classSkillCastId(c,n,rank) end,cast)
        loadPreparedSpellbook189(pid,p,oldSpellbook);sendCastBindings(p,bindings)
        return M.Sync(pid,nonce,13)
    elseif action=="mastery" then
        local c=tonumber(a);if not integer(c,1,9) then return fail(pid,nonce,7) end
        local level=masteryLevel(p,c)
        if currentClass~=0 and c~=currentClass then return fail(pid,nonce,22) end
        if currentClass==0 and level~=0 then return fail(pid,nonce,22) end
        if level>=10 then return fail(pid,nonce,19) end
        if s.points<1 then return fail(pid,nonce,12) end
        local nextLevel=level+1
        local oldSpellbook=copyArray(p.data.spellbook);local oldPoints,oldRevision=s.points,s.revision
        -- With no mastery selected, learning mastery I explicitly chooses the class.
        -- Remove any stale mastery-family entries before adding the selected one.
        for cc=1,9 do for l=1,10 do if cc==c or currentClass==0 then removeSpellExact(p,masteryId(cc,l)) end end end
        addSpellData(p,masteryId(c,nextLevel));s.points=s.points-1;s.revision=s.revision+1
        if not save(p) then p.data.spellbook=oldSpellbook;s.points=oldPoints;s.revision=oldRevision;return fail(pid,nonce,9) end
        removeBookDelta194(pid,oldSpellbook,p.data.spellbook)
        loadPreparedSpellbook189(pid,p,oldSpellbook);return M.Sync(pid,nonce,18)
    elseif action=="common" then
        local k=tonumber(a);if not integer(k,1,#M.commonSkills) then return fail(pid,nonce,7) end
        if k==4 or M.commonSkills[k].disabled then return fail(pid,nonce,21) end
        local def=M.commonSkills[k];if def.excludedClass120==currentClass then return fail(pid,nonce,21) end
        local level=commonLevel(p,k);if level>=def.maxLevel then return fail(pid,nonce,26) end
        local nextLevel=level+1;local costs=commonCosts(k,nextLevel)
        if def.gold133 then
            if not hasCosts(p,costs) then return fail(pid,nonce,25) end
            -- A debit must only occur in the confirmation callback.
            if confirmed~=confirmationKey then return fail(pid,nonce,7) end
        elseif s.points<1 then return fail(pid,nonce,12) end
        local oldSpellbook=copyArray(p.data.spellbook);local oldPoints,oldRevision=s.points,s.revision
        local oldInventory,removed
        if def.gold133 then
            oldInventory=copyInventory(p.data.inventory)
            local ok;ok,removed=deductCosts(p,costs)
            if not ok then p.data.inventory=oldInventory;return fail(pid,nonce,25) end
        else s.points=s.points-1 end
        for l=1,def.maxLevel do local id=commonId(k,l);if id then removeSpellExact(p,id) end end;addSpellData(p,commonId(k,nextLevel))
        s.revision=s.revision+1
        if not save(p) then
            if oldInventory then p.data.inventory=oldInventory end
            p.data.spellbook=oldSpellbook;s.points=oldPoints;s.revision=oldRevision
            return fail(pid,nonce,9)
        end
        removeClientRanks(pid,level,function(rank) return commonId(k,rank) end)
        sendInventoryRemove(p,removed);loadPreparedSpellbook189(pid,p,oldSpellbook);return M.Sync(pid,nonce,20)
    elseif action=="reset" then
        local rcost=resetCosts();if not hasCosts(p,rcost) then return fail(pid,nonce,16) end
        if currentClass==0 or masteryLevel(p,currentClass)<1 then return fail(pid,nonce,22) end
        local refund=resettableProgressPoints(p,currentClass);if refund<=0 then return fail(pid,nonce,17) end
        if s.points>MAX-refund then return fail(pid,nonce,6) end
        local oldInventory=copyInventory(p.data.inventory);local oldSpellbook=copyArray(p.data.spellbook);local oldPoints,oldRevision=s.points,s.revision
        local ok,removed=deductCosts(p,rcost);if not ok then p.data.inventory=oldInventory;return fail(pid,nonce,16) end
        if not resetSkillsPreserveClass(p,currentClass) then p.data.inventory=oldInventory;p.data.spellbook=oldSpellbook;return fail(pid,nonce,22) end
        clampSpellforgeToUnlocks(p)
        local oldPaid=s.paidHoming125;s.paidHoming125=nil
        s.points=s.points+refund;s.revision=s.revision+1
        if not save(p) then p.data.inventory=oldInventory;p.data.spellbook=oldSpellbook;s.points=oldPoints;s.revision=oldRevision;s.paidHoming125=oldPaid;return fail(pid,nonce,9) end
        removeBookDelta194(pid,oldSpellbook,p.data.spellbook)
        sendInventoryRemove(p,removed);loadPreparedSpellbook189(pid,p,oldSpellbook);return M.Sync(pid,nonce,15)
    end
    return fail(pid,nonce,7)
end

function M.GetPassiveBonus116(pid,effect,arg)
 local p=Players[pid];if not p or not p.data then return 0 end
 local rev=p.data.btwSkills and p.data.btwSkills.revision or 0
 local cached=passiveCache116[p]
 if not cached or cached.book~=p.data.spellbook or cached.revision~=rev then
  cached={book=p.data.spellbook,revision=rev,values={}};passiveCache116[p]=cached
  local function addEffect(e,l)
   local key=e.effect..":"..(e.arg or -1)
   cached.values[key]=(cached.values[key]or 0)+M.Effects.LevelMagnitude116(e,l)
  end
  local index=spellbookIndex(p)
  for c,row in ipairs(M.Effects.catalog)do for n,d in ipairs(row)do
   if not d.disabled and not d.active and not d.mechanicOnly and not d.projectile and d.effect and d.effect>0 then
    local l=classSkillLevel(p,c,n,index)
    if l>0 then
     if d.effects then for _,e in ipairs(d.effects)do addEffect(e,l)end
     else addEffect(d,l)end
    end
   end
  end end
 end
 return cached.values[effect..":"..arg]or 0
end
function M.GetCurrentClassId(pid)
    local p=Players[pid];if not p or not p:IsLoggedIn() then return 0 end
    local _,current=classMaskAndCurrent(p);return current or 0
end

function M.GetSkillLevel(pid,c,n)
    local _,p=state(pid);if not p or not integer(c,1,9) or not integer(n,1,classSkillCount(c)) then return 0 end
    return classSkillLevel(p,c,n)
end
-- Pure metadata query. No potion events, counters, timers or packets are added.
function M.GetPotionLimit120(pid)
    local p=Players and Players[pid];if not p or not p.data or not p.IsLoggedIn or not p:IsLoggedIn() then return 1 end
    if M.GetCurrentClassId(pid)==9 then
        local l=M.GetSkillLevel(pid,9,25)
        return l>0 and 1+({1,2,3,4,5,7,8,9,10,11})[l] or 1
    end
    return 1+commonLevel(p,9)
end
function M.GetSkillSpellId(c,n,level) return classSkillLevelId(c,n,level) end
function M.GetSkillCastId(c,n,level) return classSkillCastId(c,n,level) end

function M.GetSkillCount(c) if not integer(c,1,9) then return 0 end return classSkillCount(c) end
function M.GetSkillMaxLevel(c,n) if not integer(c,1,9) or not integer(n,1,classSkillCount(c)) then return 0 end return classSkillMax(c,n) end

function M.GetMasteryLevel(pid,c)
    local _,p=state(pid);if not p or not integer(c,1,9) then return 0 end
    return masteryLevel(p,c)
end

-- Compatibility adapter for the legacy weaponMastery combat script (which was designed for 5 tiers).
-- The new real class mastery has 10 spell levels; every two mastery levels map to one legacy combat tier.
function M.GetTier(pid,c)
    local _,p=state(pid);if not p or not integer(c,1,9) then return nil end
    local level=masteryLevel(p,c);if level<=0 then return nil end
    return math.min(5,math.floor((level+1)/2))
end

local function requestSpellforge(pid,action,nonce,value,handToken)
    local s,p=state(pid);nonce=tonumber(nonce);value=tonumber(value)
    if not p or not integer(nonce,1,MAX) then return false end
    local ss=sfSession(pid);local now=os.time();if ss.rateTime~=now then ss.rateTime=now;ss.rateCount=0 end
    ss.rateCount=(ss.rateCount or 0)+1;if ss.rateCount>20 then return false end
    if nonce<=ss.last then return M.SyncSpellforge(pid,nonce,2) end
    ss.last=nonce;ss.nonce=nonce
    if action=="sync" then return M.SyncSpellforge(pid,nonce,0) end
    if action=="handpage" or action=="handright" or action=="handleft" then
        if not spellforgeHandsUnlocked(p) then return M.SyncSpellforge(pid,nonce,3) end
        local list=spellforgeHandList(p)
        if action=="handpage" then
            local pages=math.max(1,math.ceil(#list/M.spellforge.secondaryPageSize))
            if not integer(value,0,pages-1) then return M.SyncSpellforge(pid,nonce,2) end
            ss.handPage=value;return M.SyncSpellforge(pid,nonce,0)
        end
        if not integer(value,0,MAX) then return M.SyncSpellforge(pid,nonce,2) end
        local chosen=""
        if value>0 then
            if not integer(handToken,1,10000000) or handToken~=ss.handToken then return M.SyncSpellforge(pid,nonce,2) end
            chosen=ss.handChoices and ss.handChoices[value]
            if not chosen or not hasSpell(p,chosen) or lower(handSpellId193(p,chosen))~=lower(chosen) then return M.SyncSpellforge(pid,nonce,2) end
        end
        local oldSettings=p.data.btwSpellforge
        p.data.btwSpellforge=oldSettings or {}
        local key=action=="handright" and "handRight" or "handLeft"
        local old=p.data.btwSpellforge[key];local oldRev=s.revision
        p.data.btwSpellforge[key]=chosen;s.revision=s.revision+1
        if not save(p) then
            p.data.btwSpellforge[key]=old;p.data.btwSpellforge=oldSettings;s.revision=oldRev
            return M.SyncSpellforge(pid,nonce,9)
        end
        return M.SyncSpellforge(pid,nonce,0)
    end
    local _,currentClass=classMaskAndCurrent(p)
    if currentClass~=2 or not spellforgeSecondaryUnlocked(p) then return M.SyncSpellforge(pid,nonce,3) end
    local selected="";local ok,sel=pcall(tes3mp.GetSelectedSpellId,pid);if ok and type(sel)=="string" then selected=sel end
    local list=spellforgeSecondaryList(p,selected);local pageSize=M.spellforge.secondaryPageSize
    local pages=math.max(1,math.ceil(#list/pageSize))
    if action=="spellpage" then
        if not integer(value,0,pages-1) then return M.SyncSpellforge(pid,nonce,2) end
        ss.spellPage=value;return M.SyncSpellforge(pid,nonce,0)
    elseif action=="secondary" then
        if not integer(value,1,#list) then return M.SyncSpellforge(pid,nonce,2) end
        local chosen=list[value];if not chosen then return M.SyncSpellforge(pid,nonce,2) end
        p.data.btwSpellforge=p.data.btwSpellforge or {}
        local old=p.data.btwSpellforge.secondarySpell;local oldVer=p.data.btwSpellforge.secondarySelectionVersion
        p.data.btwSpellforge.secondarySpell=chosen.id;p.data.btwSpellforge.secondarySelectionVersion=13
        local oldRev=s.revision;s.revision=s.revision+1
        if not save(p) then p.data.btwSpellforge.secondarySpell=old;p.data.btwSpellforge.secondarySelectionVersion=oldVer;s.revision=oldRev;return M.SyncSpellforge(pid,nonce,9) end
        ss.spellPage=math.floor((value-1)/pageSize)
        return M.SyncSpellforge(pid,nonce,0)
    end
    return M.SyncSpellforge(pid,nonce,2)
end

-- These values belong to the verified server session, not client save
-- data. Keep stock quest globals and every unrelated event unchanged.
local combatSessionGlobals227={btw_ob_session=true,btw_ob_challenge=true,btw_sf_oblivion=true,
    btw_sf_oblivionchallenge=true,btw_sf_consumeepoch=true,btw_sf_brutalepoch225=true,
    btw_sf_nativeepoch227=true,btw_sf_moveepoch227=true,btw_sf_corpseepoch230=true,
    btw_sf_livingepoch231=true,btw_sf_clinchepoch231=true,btw_sf_finishepoch231=true,
    btw_sf_brutal44epoch=true,btw_sf_protocol=true}
customEventHooks.registerValidator("OnClientScriptGlobal",function(_,pid,variables)
    if type(variables)~="table" then return end
    for id in pairs(variables) do
        if type(id)=="string" and combatSessionGlobals227[id:lower()] then
            local status=customEventHooks.makeEventStatus(false,false)
            status.btwSecurityBlocked=true
            return status
        end
    end
end)

customEventHooks.registerValidator("OnPlayerSpellbook",function(eventStatus,pid,packet)
    if eventStatus and (eventStatus.validDefaultHandler==false or eventStatus.validCustomHandlers==false) then return end
    if not packet or type(packet.spellbook)~="table" then return end
    local saved
    if packet.action==0 then
        saved=spellbookIds(Players[pid])
        for _,id in ipairs(saved) do if isManagedSpell(id) then return customEventHooks.makeEventStatus(false,false) end end
    end
    for _,entry in pairs(packet.spellbook or {}) do local id=entryId(entry);if isManagedSpell(id) then return customEventHooks.makeEventStatus(false,false) end end
    if saved then
        -- The native SET snapshot lists ST_Spell only. Keep already-owned
        -- world powers/abilities even for a character without a class.
        local sent={}
        for _,entry in pairs(packet.spellbook)do sent[signFold136(entryId(entry))]=true end
        for _,id in ipairs(saved)do
            local key=signFold136(id)
            if not sent[key] and signKey133(id)then
                packet.spellbook[#packet.spellbook+1]=id;sent[key]=true
            end
        end
    end
end)
--118: accepted cast signals and received target effects have different trust
--contracts. A blanket btw_cast denial suppressed player curse snapshots, while
--handlers still executed because CoreScripts does not skip denied callbacks.
local function finite118(v)
    return type(v)=="number" and v==v and v~=math.huge and v~=-math.huge
end
local function copy118(v)
    if type(v)~="table" then return v end
    local out={};for k,x in pairs(v)do out[k]=copy118(x)end;return out
end
local function remaining118(instances,now)
    local out={}
    for _,instance in pairs(type(instances)=="table" and instances or {})do
        if type(instance)=="table" and type(instance.effects)=="table" then
            local saved=copy118(instance);saved.effects={};saved.startTime=now
            saved.displayName=type(saved.displayName)=="string" and saved.displayName or ""
            saved.stackingState=saved.stackingState==true
            local elapsed=math.max(0,now-(tonumber(instance.startTime)or now))
            for _,effect in pairs(instance.effects)do
                if type(effect)=="table" then local left=(tonumber(effect.timeLeft or effect.duration)or 0)-elapsed
                    if left>0 then local e=copy118(effect);e.timeLeft=left;saved.effects[#saved.effects+1]=e end
                end
            end
            if #saved.effects>0 then out[#out+1]=saved end
        end
    end
    return #out>0 and out or nil
end
local function effectMatch118(received,expected,remaining)
    if type(received)~="table" or type(received.effects)~="table" or type(expected)~="table" then return false end
    local seen,count={},0
    for _,effect in pairs(received.effects)do
        if type(effect)~="table" or not finite118(effect.id)or not finite118(effect.magnitude)
            or not finite118(effect.duration)or not finite118(effect.timeLeft)or effect.magnitude<0
            or effect.duration<0 or effect.timeLeft<0 or effect.timeLeft>effect.duration+.5 then return false end
        local matched
        for index,allowed in ipairs(expected)do
            -- Snapshot clocks use native fractions while server startTime is
            -- integer seconds. ACKs are shape/duration bounded; the incoming
            -- lifetime is never saved (canonical server remaining replaces it).
            if type(allowed)=="table" and finite118(allowed.magnitude) and finite118(allowed.duration)
                and not seen[index] and effect.id==allowed.id and (effect.arg or -1)==(allowed.arg or -1)
                and effect.magnitude<=allowed.magnitude+.001 and effect.duration<=allowed.duration+.5
                and effect.timeLeft<=allowed.duration+.5 then matched=index;break end
        end
        if not matched then return false end
        seen[matched]=true;count=count+1;if count>32 then return false end
    end
    return count>0
end
local function retainedMatch118(instances,old)
    if not old then return false end
    local count=0
    for _,instance in pairs(type(instances)=="table" and instances or {})do
        local matched=false
        for _,trusted in ipairs(old)do if effectMatch118(instance,trusted.effects,true)then matched=true;break end end
        if not matched then return false end;count=count+1;if count>32 then return false end
    end
    return count>0
end
local function castDefinition118(id)
    local c,n,r=lower(id):match("^btw_cast_([1-9])_(%d+)_([ivx]+)$")
    c,n=tonumber(c),tonumber(n);local rank=ROMAN_TO_LEVEL[(r or ""):upper()]
    local d=c and n and M.Effects.catalog[c] and M.Effects.catalog[c][n]
    if d and not d.disabled and rank and rank<=classSkillMax(c,n) and not d.balance116 and not d.potionCapacity120 and not d.elementMastery134 and not d.passiveOnly211 then return c,n,rank,d end
end
local function caster118(pid,instance,c,n,rank)
    local who=type(instance)=="table" and type(instance.caster)=="table" and instance.caster
    local source=who and tonumber(who.pid);local p=source and player(source)
    if not p or who.playerName~=p.accountName or M.GetCurrentClassId(source)~=c
        or M.GetSkillLevel(source,c,n)~=rank or lower(M.GetSkillCastId(c,n,rank))~=lower(M.Effects.catalog[c][n].castId.."_"..ROMAN[rank]) then return nil end
    return source,p
end
local function nearCaster118(source,pid)
    local a,b=tes3mp.GetCell(source),tes3mp.GetCell(pid)
    if a==b then return type(a)=="string" and a~="" end
    local ca,cb=LoadedCells and LoadedCells[a],LoadedCells and LoadedCells[b]
    if not(ca and cb and ca.isExterior and cb.isExterior)then return false end
    local visible=false
    for k,v in pairs(Players[source].cellsLoaded or {})do if v==b or k==b then visible=true;break end end
    if not visible then return false end
    local ax,ay,az=tes3mp.GetPosX(source),tes3mp.GetPosY(source),tes3mp.GetPosZ(source)
    local bx,by,bz=tes3mp.GetPosX(pid),tes3mp.GetPosY(pid),tes3mp.GetPosZ(pid)
    return finite118(ax)and finite118(ay)and finite118(az)and finite118(bx)and finite118(by)and finite118(bz)
        and (ax-bx)^2+(ay-by)^2+(az-bz)^2<=65536^2
end
local elementalWeakness193={[14]=28,[16]=29,[15]=30}
local mageMasteryNodes224={}
local mageChance193,magePower193
for n,d in ipairs(M.Effects.catalog[2])do
    if d.criticalChance then mageChance193=n end
    if d.criticalPower then magePower193=n end
    if d.elementMastery134 then mageMasteryNodes224[d.elementMastery134]=n end
end
local function activeWeakness193(p,now)
    local ch=p.data.character or {}
    local highElf=lower(ch.race)=="high elf"
    local sign=lower(ch.birthsign):gsub("[%s_%-]+",""):gsub("^the","")
    local values={[28]=(highElf and 50 or 0)+(sign=="lord" and 100 or 0),
                  [29]=highElf and 25 or 0,[30]=highElf and 25 or 0,
                  [31]=(highElf and 50 or 0)+(sign=="apprentice" and 50 or 0),[35]=0}
    for _,instances in pairs(p.data.spellsActive or {})do
        if type(instances)=="table" then for _,instance in pairs(instances)do
            if type(instance)=="table" and type(instance.effects)=="table" then
                local elapsed=math.max(0,now-(tonumber(instance.startTime) or now))
                for _,effect in pairs(instance.effects)do
                    if type(effect)=="table" and values[effect.id] and finite118(effect.magnitude) and effect.magnitude>0
                       and (tonumber(effect.timeLeft or effect.duration) or 0)>elapsed then
                        values[effect.id]=values[effect.id]+effect.magnitude
                    end
                end
            end
        end end
    end
    return values
end
local function expectedProjectile118(d,rank,source,c,weaknesses,instance)
    local out={}
    local priorWeakness
    -- Lua verifies bounds on the actual native magnitudes. Positive target resistance,
    -- dodge and absorb can only lower them. The weakness in this cast acts before damage.
    local critical=1
    local poisonSpell=c==9 and d==M.Effects.catalog[9][17]
    if d.elementalStrike then
        priorWeakness=weaknesses[31]
        if M.GetSkillLevel(source,2,mageChance193)>0 then critical=2+.25*M.GetSkillLevel(source,2,magePower193) end
    end
    local appliedWeakness=0
    for _,effect in ipairs(d.projectileEffects or {})do
        local magnitude=type(effect.magnitudeLevels)=="table" and effect.magnitudeLevels[rank] or effect.magnitude or 0
        magnitude=tonumber(magnitude) or 0
        local id=effect.effect
        local mastery=c==2 and mageMasteryNodes224[id]
        if mastery then
            local masteryRank=M.GetSkillLevel(source,2,mastery)
            local bonus=M.Effects.catalog[2][mastery].elementMasteryLevels224[masteryRank] or 0
            magnitude=magnitude*(1+bonus*.01)
        end
        if poisonSpell and id==27 then
            local poisonWeakness=weaknesses and weaknesses[35] or 0
            for _,received in pairs(type(instance.effects)=="table" and instance.effects or {}) do
                if type(received)=="table" and received.id==35 and finite118(received.magnitude) then
                    poisonWeakness=poisonWeakness+math.min(25*rank,math.max(0,received.magnitude))
                    break
                end
            end
            magnitude=magnitude*(1+.10*M.GetSkillLevel(source,9,4))*(1+.01*poisonWeakness)*(1+1.e-6)
        end
        if id==14 or id==15 or id==16 or id==18 or id==23 or id==27 or id==86 or id==135 then
            local perks=package.loaded["custom.btwCombatPerks68"]
            if perks and perks.SpiritBonus then magnitude=magnitude*(1+.01*perks.SpiritBonus(source)) end
        end
        if priorWeakness then
            local vulnerability=elementalWeakness193[id]
            if vulnerability then
                magnitude=magnitude*(1+(weaknesses[vulnerability]+appliedWeakness)*.01)*critical
            elseif id>=28 and id<=30 then
                magnitude=magnitude*(1+priorWeakness*.01)
                if type(instance.effects)=="table" then
                    for _,received in pairs(instance.effects)do
                        if type(received)=="table" and received.id==id and finite118(received.magnitude) then
                            appliedWeakness=math.max(appliedWeakness,math.min(magnitude,received.magnitude))
                        end
                    end
                end
            end
            magnitude=magnitude*(1+1.e-6) -- float magnitude on the TES3MP wire
        end
        if c==1 and id==75 and M.GetSkillLevel(source,1,24)>0 then
            magnitude=magnitude*(2+.25*M.GetSkillLevel(source,1,25))
        end
        out[#out+1]={id=id,magnitude=magnitude,duration=math.max(1,tonumber(effect.durationLevels and effect.durationLevels[rank] or effect.duration)or 1),arg=effect.arg or -1}
    end
    return out
end
customEventHooks.registerValidator("OnPlayerSpellsActive",function(status,pid,packet)
    if type(packet)~="table" then return customEventHooks.makeEventStatus(false,false)end
    packet.btwCastValidated118=true;packet.btwCastSignals118={};packet.btwSpellsCanonical118=nil
    if status and(status.validDefaultHandler==false or status.validCustomHandlers==false)then return end
    if packet.action~=0 and packet.action~=1 then return end
    local p=player(pid);if not p or type(packet.spellsActive)~="table" then return customEventHooks.makeEventStatus(false,false)end
    local now=os.time();local trusted,templates={},{};local replacement={};local count=0;local rewrite=false
    local weaknesses
    for id,instances in pairs(p.data.spellsActive or {})do
        -- Preserve authoritative timed buffs across partial snapshots. REMOVE
        -- and natural expiry keep their ordinary CoreScripts semantics.
        if lower(id):match("^btw_cast_")or lower(id):match("^class_")then trusted[id]=remaining118(instances,now);templates[id]=instances end
    end
    for id,instances in pairs(packet.spellsActive)do
        count=count+1;if count>512 or type(id)~="string" then return customEventHooks.makeEventStatus(false,false)end
        if lower(id):match("^btw_skill_") or lower(id):match("^btw_mastery_") or oldMageCast134(id) then
            return customEventHooks.makeEventStatus(false,false)
        end
        if lower(id):match("^class_")then
            -- Class_* buffs are authored by the server, never a client grant.
            if not retainedMatch118(instances,templates[id])then return customEventHooks.makeEventStatus(false,false)end
            if packet.action==0 then replacement[id]=trusted[id]end
            rewrite=true -- ADD acknowledgements cannot duplicate a stacking buff.
        elseif necroSummonNodes[lower(id)] then
            local n=necroSummonNodes[lower(id)]
            local instance=type(instances)=="table" and instances[1]
            local caster=type(instance)=="table" and instance.caster
            if type(caster)~="table" or tonumber(caster.pid)~=pid or caster.playerName~=p.accountName
                or M.GetCurrentClassId(pid)~=3 or M.GetSkillLevel(pid,3,n)<1 or next(instances)~=1 or next(instances,1)~=nil
                or not effectMatch118(instance,{{id=75,magnitude=0,duration=1,arg=-1}}) then
                return customEventHooks.makeEventStatus(false,false)
            end
            if packet.action==1 then packet.btwCastSignals118[M.Effects.catalog[3][n].summon75]=true end
            rewrite=true
        elseif lower(id):match("^btw_cast_")then
            local retained=trusted[id]
            if packet.action==0 and retainedMatch118(instances,templates[id])then
                replacement[id]=retained -- an expired ACK cannot resurrect it
                rewrite=true
            else
                local c,n,rank,d=castDefinition118(id)
                if not d then return customEventHooks.makeEventStatus(false,false)end
                if c==3 and (not d.bookCast or d.summon75) then return customEventHooks.makeEventStatus(false,false) end
                local number,last=0,nil
                for _,instance in pairs(type(instances)=="table" and instances or {})do
                    number=number+1;if number>32 then return customEventHooks.makeEventStatus(false,false)end
                    local source=caster118(pid,instance,c,n,rank)
                    if not source then return customEventHooks.makeEventStatus(false,false)end
                    if d.projectile then
                        if not nearCaster118(source,pid)then return customEventHooks.makeEventStatus(false,false)end
                        if (d.elementalStrike or (c==9 and n==17)) and not weaknesses then weaknesses=activeWeakness193(p,now) end
                        if not effectMatch118(instance,expectedProjectile118(d,rank,source,c,weaknesses,instance))then return customEventHooks.makeEventStatus(false,false)end
                        last=instance
                    else
                        local light=d.trap96 or d.activationLight
                        local signal={{id=light and 41 or 75,magnitude=light and 1 or 0,duration=1,arg=-1}}
                        if source~=pid or not effectMatch118(instance,signal)then return customEventHooks.makeEventStatus(false,false)end
                    end
                end
                if number==0 then return customEventHooks.makeEventStatus(false,false)end
                if d.projectile then
                    -- Generated target spells are non-stacking. Do not turn a
                    -- forged list of duplicates into extra instances on relay.
                    if number>1 or last.stackingState==true then
                        last=copy118(last);last.stackingState=false;replacement[id]={last};rewrite=true
                    else replacement[id]=instances end
                else
                    local canonical=d.castId.."_"..ROMAN[rank]
                    if packet.action==1 then packet.btwCastSignals118[canonical]=true end
                    -- Harmless book carriers trigger once but are never saved
                    -- or relayed over the real server-owned active effect.
                    if packet.action==0 then replacement[id]=retained end
                    rewrite=true
                end
            end
        else replacement[id]=instances end
    end
    if packet.action==0 then
        for id,instances in pairs(trusted)do if not replacement[id]then replacement[id]=instances;rewrite=true end end
    end
    packet.spellsActive=replacement;packet.btwSpellsCanonical118=rewrite
end)
customCommandHooks.registerCommand("btwskills",function(pid,cmd)
    if #cmd<3 or #cmd>5 then return end
    local action=cmd[2]
    local nonce,a,b=tonumber(cmd[3]),tonumber(cmd[4]),tonumber(cmd[5])
    if action=="point" or action=="buy" or action=="learn" or action=="mastery" or action=="common" or action=="reset" then
        return beginConfirmation(pid,action,nonce,a,b)
    end
    return M.Request(pid,action,nonce,a,b)
end)
customCommandHooks.registerCommand("btwspellforge",function(pid,cmd)
    if #cmd<3 or #cmd>5 then return end
    if #cmd==5 and cmd[2]~="handright" and cmd[2]~="handleft" then return end
    return requestSpellforge(pid,cmd[2],tonumber(cmd[3]),tonumber(cmd[4]),tonumber(cmd[5]))
end)

customEventHooks.registerHandler("OnGUIAction",function(eventStatus,pid,idGui,data)
    -- Handle our reserved GUI id before considering validDefaultHandler. Other
    -- GUI handlers are allowed to suppress the default handler; that must not
    -- make our already-open CustomMessageBox silently look like "cancel".
    if tonumber(idGui)~=CONFIRM_GUI_ID then return end
    local pc=pendingConfirm[pid]
    if not pc then return end
    pendingConfirm[pid]=nil
    local choice=tonumber(data)
    if choice==0 and pc.expires>=os.time() then
        executeConfirmed(pid,pc)
    else
        M.Sync(pid,pc.nonce,28)
    end
end)

customEventHooks.registerHandler("OnPlayerSpellbook",function(status,pid,packet)
 local p=player(pid);if not p then return end;passiveCache116[p]=nil
 if status and (status.validDefaultHandler==false or status.validCustomHandlers==false) then return end
 if not packet or type(packet.spellbook)~="table" then return end
 local touched=packet.action==0
 if not touched then
    for _,entry in pairs(packet.spellbook)do if signKey133(entryId(entry))then touched=true;break end end
 end
 if not touched then return end
 if packet.action~=2 then
    local book=p.data.spellbook
    if normalizeSign133(p) and not save(p)then p.data.spellbook=book end
 end
 local ss=session(pid)
 if pendingConfirm[pid] then return end -- preserve the live confirmation nonce
 local _,id,desc,kind=signInfo(p)
 if ss.lastSign133~=id or ss.lastSignKind136~=kind or ss.lastSignDesc136~=desc then M.Sync(pid,ss.last,0) end
end)
customEventHooks.registerHandler("OnPlayerSelectedSpell",function(_,pid)
    if Players[pid] and Players[pid]:IsLoggedIn() then M.SyncSpellforge(pid,nil,0) end
end)

customEventHooks.registerHandler("OnPlayerLevel",function(status,pid)
    if status and (status.validDefaultHandler==false or status.validCustomHandlers==false) then return end
    if player(pid) then M.SyncSpellforge(pid,nil,0) end
end)

-- CoreScripts has verified the password before calling FinishLogin. Queue
-- definitions before the stock player packets so the initial book can use
-- dynamic definitions even when their IDs also exist in an ESP.
customEventHooks.registerHandler("OnPlayerConnect",function(status,pid)
    if status and (status.validDefaultHandler==false or status.validCustomHandlers==false) then return end
    local p=Players[pid]
    if not p or type(p.FinishLogin)~="function" or session(pid).loginWrapped then return end
    local finish=p.FinishLogin
    session(pid).loginWrapped=true
    p.FinishLogin=function(self,...)
        if self.hasAccount then M.Effects.Prepare(self.pid,M) end
        return finish(self,...)
    end
end)

local function finishLogin121(status,pid)
    if status and (status.validDefaultHandler==false or status.validCustomHandlers==false) then return end
    local p=player(pid);if not p then return end
    local ss=session(pid);if ss.loginReady121 then return end
    sfSessions[pid]=nil;pendingConfirm[pid]=nil
    ss.recordsPrepared121=nil;ss.bookReady121=nil
    if prepareSpellbook121(pid,p) then M.Sync(pid);ss.loginReady121=true end
end
-- FinishLogin is the stock CoreScripts event; Authentified is kept for older
-- BTW loaders/new-character integrations. Both can fire for the same login.
customEventHooks.registerHandler("OnPlayerFinishLogin",finishLogin121)
customEventHooks.registerHandler("OnPlayerEndCharGen",finishLogin121)
customEventHooks.registerHandler("OnPlayerAuthentified",finishLogin121)
customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid) sessions[pid]=nil;sfSessions[pid]=nil;oblivionSessions[pid]=nil;oblivionChallenges[pid]=nil;pendingConfirm[pid]=nil;M.Effects.Disconnect(pid) end)
return M
