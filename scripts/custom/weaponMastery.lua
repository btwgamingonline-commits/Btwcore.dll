-- RC92: this module emits no runtime diagnostics.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
-- weaponMastery.lua (объединённый модуль с таймером)
local weaponMastery = {}
local rc9Tick = nil
local rc10Tick = nil
local necromancerControl
do
    local ok, value = pcall(require, "custom.necromancerControl")
    if ok and type(value) == "table" then necromancerControl = value end
end

local itemPrefix = "Class_"

-- ======================== ЗАГРУЗКА JSON-ТАБЛИЦ ========================
local shortBladeRefs = {}
local dualWieldRefs = {}
local bowRefs = {}
local crossbowRefs = {}
local thrownRefs = {}

local function loadJsonOrEmpty(path)
    local data = jsonInterface.load(path)
    return data or {}
end

shortBladeRefs = loadJsonOrEmpty("custom/WeaponType/shortsword.json")
dualWieldRefs  = loadJsonOrEmpty("custom/WeaponType/dualwield.json")
bowRefs        = loadJsonOrEmpty("custom/WeaponType/bow_refs.json")
crossbowRefs   = loadJsonOrEmpty("custom/WeaponType/crossbow_refs.json")
thrownRefs     = loadJsonOrEmpty("custom/WeaponType/thrown_refs.json")

-- ======================== ХРАНЕНИЕ СОСТОЯНИЯ ========================
local rc12EnforceLeftHandGate
local mergedWeapons,mergedShields,mergedLights={},{},{}

-- ======================== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ========================
local function isShortBlade(refId)
    if not refId then return false end
    if shortBladeRefs[refId] then return true end
    local weaponStore = RecordStores["weapon"]
    if weaponStore and weaponStore.data.permanentRecords[refId] then
        return weaponStore.data.permanentRecords[refId].skill == "ShortBlade"
    end
    return false
end

local function isDualWield(refId)
    return dualWieldRefs[refId] or false
end

-- A left-hand item is not a shield merely because it is not in the old
-- dual-wield whitelist.  The previous check removed every newly-supported
-- one-handed sword/dagger from slot 17.  Classify the actual record first;
-- unknown records are left alone so a new weapon never gets destroyed by a
-- compatibility poll.
local function GetWeaponType(pid)
    local weapon = Players[pid].data.equipment[enumerations.equipment.CARRIED_RIGHT]
    if not weapon or not weapon.refId then return "thrown" end
    local refId = weapon.refId
    if crossbowRefs[refId] then return "crossbow"
    elseif bowRefs[refId] then return "bow"
    elseif thrownRefs[refId] then return "thrown"
    end
    return "thrown"
end

-- ======================== ОСНОВНОЙ ТАЙМЕР ========================
local function checkPlayer(pid)
    local player = Players[pid]
    if not player or not player:IsLoggedIn() then return end

    if rc12EnforceLeftHandGate then rc12EnforceLeftHandGate(pid) end

    -- RC12.42: ordinary one-handed weapons, including short blades, allow a shield.
    if rc9Tick then
        local ok,err=pcall(rc9Tick,pid)
        if not ok then tes3mp.LogMessage(enumerations.log.ERROR,"[WeaponMastery] RC9/RC12 tick isolated for pid "..tostring(pid)..": "..tostring(err)) end
    end
    if rc10Tick then
        local ok,err=pcall(rc10Tick,pid)
        if not ok then tes3mp.LogMessage(enumerations.log.ERROR,"[WeaponMastery] RC10/RC12 tick isolated for pid "..tostring(pid)..": "..tostring(err)) end
    end
end

-- TES3MP Timer.cpp takes integer milliseconds. The old 0.5 truncated to0
-- and allocated a new timer on every pass. Keep one half-second timer.
local weaponMasteryTimer75=nil
local function deferred230(name,delay,types,...)
    local runtime=rawget(_G,"BTWTimerCompat230")
    if runtime and runtime.installed then return runtime.Once(name,delay,types,...) end
    local id=tes3mp.CreateTimerEx(name,delay,types,...)
    if type(id)=="number" and id>=0 then tes3mp.StartTimer(id) end
    return id
end
local function poll()
    for pid in pairs(Players) do
        local ok,err=pcall(checkPlayer,pid)
        if not ok then tes3mp.LogMessage(enumerations.log.ERROR,"[WeaponMastery] poll: "..tostring(err)) end
    end
    if type(weaponMasteryTimer75)=="number" and weaponMasteryTimer75>=0 then tes3mp.RestartTimer(weaponMasteryTimer75,500) end
end

customEventHooks.registerHandler("OnServerPostInit", function()
    if type(weaponMasteryTimer75)=="number" and weaponMasteryTimer75>=0 then return end
    weaponMasteryTimer75=tes3mp.CreateTimerEx("WeaponMasteryPoll",500,"")
    if type(weaponMasteryTimer75)=="number" and weaponMasteryTimer75>=0 then tes3mp.StartTimer(weaponMasteryTimer75) end
end)

function WeaponMasteryPoll() poll() end
_G.WeaponMasteryPoll = WeaponMasteryPoll

-- ============================================================
--  ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ (эффективные навыки / атрибуты)
-- ============================================================
local function getEffectiveSkill(player, skillName)
    if not player or not player.data.skills or not player.data.skills[skillName] then return 0 end
    local sk = player.data.skills[skillName]
    local module=package.loaded["custom.btwSkills"];local bonus=0
    if module and module.GetPassiveBonus116 and player.pid~=nil then bonus=module.GetPassiveBonus116(player.pid,83,tes3mp.GetSkillId(skillName))end
    return math.max(0,(sk.base or 0)+(tonumber(sk.modifier)or bonus)-(sk.damage or 0))
end
local function getEffectiveAttribute(player, attributeName)
    if not player or not player.data.attributes or not player.data.attributes[attributeName] then return 0 end
    local attr = player.data.attributes[attributeName]
    local module=package.loaded["custom.btwSkills"];local bonus=0
    if module and module.GetPassiveBonus116 and player.pid~=nil then bonus=module.GetPassiveBonus116(player.pid,79,tes3mp.GetAttributeId(attributeName))end
    return math.max(0,(attr.base or 0)+(tonumber(attr.modifier)or bonus)-(attr.damage or 0))
end

-- ============================================================
--  ЗАКЛИНАНИЯ ДЛЯ СНАРЯДОВ (лучник)
-- ============================================================
local arrowTiers = { ["arrow_tier_1"] = 1, ["arrow_tier_2"] = 2, ["arrow_tier_3"] = 3, ["arrow_tier_4"] = 4, ["arrow_tier_5"] = 5 }
local ammunitionTypes = {
    bow      = { [1] = "00 arrow cruel flame", [2] = "00 arrow cruel flame", [3] = "00 arrow cruel flame", [4] = "00 arrow cruel flame", [5] = "00 arrow cruel flame" },
    crossbow = { [1] = "dire flame bolt",      [2] = "dire flame bolt",      [3] = "dire flame bolt",      [4] = "dire flame bolt",      [5] = "dire flame bolt" },
    thrown   = { [1] = "o_marksman_magic_1",   [2] = "o_marksman_magic_1",   [3] = "o_marksman_magic_1",   [4] = "o_marksman_magic_1",   [5] = "o_marksman_magic_1" }
}
ammunitionTypes.btwArrow={
    {"btw_ammo215_silver","silver arrow","Серебряная стрела боекомплекта"},
    {"btw_ammo215_glass","glass arrow","Стеклянная стрела боекомплекта"},
    {"btw_ammo215_daedric","daedric arrow","Даэдрическая стрела боекомплекта"},
    {"btw_ammo215_elements","daedric arrow","Стрела трёх стихий"},
}
function ammunitionTypes.isArrow(id)
    for _,row in ipairs(ammunitionTypes.btwArrow) do if id==row[1] then return true end end
    return false
end
function ammunitionTypes.send(pid,broadcast)
    tes3mp.ClearRecords();tes3mp.SetRecordType(10) -- ENCHANTMENT
    tes3mp.SetRecordId("btw_ammo215_enchant");tes3mp.SetRecordSubtype(1)
    tes3mp.SetRecordCharge(100);tes3mp.SetRecordCost(0)
    for _,effect in ipairs({14,15,16}) do
        tes3mp.SetRecordEffectId(effect);tes3mp.SetRecordEffectAttribute(-1);tes3mp.SetRecordEffectSkill(-1)
        tes3mp.SetRecordEffectRangeType(1);tes3mp.SetRecordEffectArea(0);tes3mp.SetRecordEffectDuration(1)
        tes3mp.SetRecordEffectMagnitudeMin(100);tes3mp.SetRecordEffectMagnitudeMax(100)
        tes3mp.AddRecordEffect()
    end
    tes3mp.AddRecord();tes3mp.SendRecordDynamic(pid,broadcast,false)
    tes3mp.ClearRecords();tes3mp.SetRecordType(24) -- WEAPON
    for n,row in ipairs(ammunitionTypes.btwArrow) do
        tes3mp.SetRecordId(row[1]);tes3mp.SetRecordBaseId(row[2]);tes3mp.SetRecordName(row[3]);tes3mp.SetRecordValue(0)
        if n==4 then
            tes3mp.SetRecordEnchantmentId("btw_ammo215_enchant");tes3mp.SetRecordEnchantmentCharge(100)
        end
        tes3mp.AddRecord()
    end
    tes3mp.SendRecordDynamic(pid,broadcast,false);tes3mp.ClearRecords()
end

local MAX_AMMO = 25

-- ============================================================
--  ЗАКЛИНАНИЯ ВОРА (ловушки) – новая система
-- ============================================================
-- Старые ID используют тот же валидируемый путь установки, что и Spellforge.
local legacyTrapNodes131={thief_trap_1=8,thief_trap_2=11,thief_trap_4=13}
-- refId ловушек: [тип][сила] -> refId
local trapStrengthRefs = {
    [1] = { [1]="trap_physical_1",  [2]="trap_physical_2",  [3]="trap_physical_3",  [4]="trap_physical_4",  [5]="trap_physical_5", [ 6]="trap_physical_6",  [7]="trap_physical_7",  [8]="trap_physical_8",  [9]="trap_physical_9" },
    [2] = { [1]="trap_fire_1",      [2]="trap_fire_2",      [3]="trap_fire_3",      [4]="trap_fire_4",      [5]="trap_fire_5",      [6]="trap_fire_6",      [7]="trap_fire_7",      [8]="trap_fire_8",      [9]="trap_fire_9" },
    [3] = { [1]="trap_frost_1",     [2]="trap_frost_2",     [3]="trap_frost_3",     [4]="trap_frost_4",     [5]="trap_frost_5",     [6]="trap_frost_6",     [7]="trap_frost_7",     [8]="trap_frost_8",     [9]="trap_frost_9" },
    [4] = { [1]="trap_poison_1",    [2]="trap_poison_2",    [3]="trap_poison_3",    [4]="trap_poison_4",    [5]="trap_poison_5",    [6]="trap_poison_6",    [7]="trap_poison_7",    [8]="trap_poison_8",    [9]="trap_poison_9" }
}

-- ============================================================
--  ЗАКЛИНАНИЯ ЖРЕЦА (алтари)
-- ============================================================
local priestSpells = { ["priest_tier_1"] = "healer1", ["priest_tier_2"] = "healer2", ["priest_tier_3"] = "healer3", ["priest_tier_4"] = "healer4", ["priest_tier_5"] = "healer5" }
local function healer1(pid) logicHandler.RunConsoleCommandOnPlayer(pid, "startscript priest_altar_1", false) end
local function healer2(pid) logicHandler.RunConsoleCommandOnPlayer(pid, "startscript priest_altar_2", false) end
local function healer3(pid) logicHandler.RunConsoleCommandOnPlayer(pid, "startscript priest_altar_3", false) end
local function healer4(pid) logicHandler.RunConsoleCommandOnPlayer(pid, "startscript priest_altar_4", false) end
local function healer5(pid) logicHandler.RunConsoleCommandOnPlayer(pid, "startscript priest_altar_5", false) end
local priestAction = { ["priest_tier_1"] = healer1, ["priest_tier_2"] = healer2, ["priest_tier_3"] = healer3, ["priest_tier_4"] = healer4, ["priest_tier_5"] = healer5 }

-- ============================================================
--  ФУНКЦИИ ДЛЯ СНАРЯДОВ
-- ============================================================
local function GetWeaponType(pid)
    local weapon = Players[pid].data.equipment[enumerations.equipment.CARRIED_RIGHT]
    if weapon and weapon.refId then
        local refId = weapon.refId:lower()
        if string.find(refId, "crossbow") then return "crossbow"
        elseif string.find(refId, "bow") then return "bow"
        elseif string.find(refId, "knife") or string.find(refId, "dagger") or string.find(refId, "throwing") then return "thrown"
        end
    end
    return "thrown"
end

local function GetAmmunitionId(weaponType, tier)
    local typeTable = ammunitionTypes[weaponType]
    return typeTable and typeTable[tier] or ammunitionTypes.bow[1]
end

local function RemoveAllAmmunition(pid, weaponType)
    local typeTable = ammunitionTypes[weaponType]
    if not typeTable then return end
    local ammoIds = {}
    for _, id in pairs(typeTable) do ammoIds[id] = true end
    for i = #Players[pid].data.inventory, 1, -1 do
        local item = Players[pid].data.inventory[i]
        if item and item.refId and ammoIds[item.refId] then
            table.remove(Players[pid].data.inventory, i)
        end
    end
    Players[pid]:QuicksaveToDrive()
    Players[pid]:LoadInventory()
end

local function GiveAmmunition(pid, tier, rank)
    local weaponType = GetWeaponType(pid)
    local auction=package.loaded["custom.btwAuction"]
    if auction and auction.isSynchronizing and auction.isSynchronizing(pid) then return false end
    local drops=package.loaded["custom.btwDropConfirm"]
    if drops and drops.pending and drops.pending[pid] then return false end
    local ammoId
    if weaponType=="bow" and rank and rank>0 then
        local branch=rank>=10 and 4 or rank>=5 and 3 or rank>=3 and 2 or 1
        ammoId=ammunitionTypes.btwArrow[branch][1]
        ammunitionTypes.send(pid,true)
        local items=Players[pid].data.inventory
        for i=#items,1,-1 do
            local ref=items[i].refId
            if type(ref)=="string" and ammunitionTypes.isArrow(ref:lower()) then table.remove(items,i) end
        end
    else
        ammoId = GetAmmunitionId(weaponType, tier)
        if not ammoId then return end
        RemoveAllAmmunition(pid, weaponType)
    end
    local p=Players[pid]
    table.insert(p.data.inventory, { refId = ammoId, count = MAX_AMMO, charge = -1 })
    if weaponType ~= "none" then
        p.data.equipment[enumerations.equipment.AMMUNITION] = { refId = ammoId, count = MAX_AMMO, charge = -1, enchantmentCharge = -1 }
    end
    p:QuicksaveToDrive()
    p:LoadInventory()
    if weaponType ~= "none" then
        tes3mp.EquipItem(pid, enumerations.equipment.AMMUNITION, ammoId, MAX_AMMO, -1, -1)
        tes3mp.SendEquipment(pid)
    end
    tes3mp.MessageBox(pid, -1, string.format("Вы получили %d %s.", MAX_AMMO, ammoId))
    return true
end

-- ============================================================
--  РЕГИСТРАЦИЯ СКРИПТОВ АЛТАРЕЙ
-- ============================================================
local function registerPriestScripts()
    local scripts = {
        priest_altar_1 = "Altar_Healing_1",
        priest_altar_2 = "Altar_Healing_2",
        priest_altar_3 = "Altar_Healing_3",
        priest_altar_4 = "Altar_Healing_4",
        priest_altar_5 = "Altar_Healing_5",
    }
    for id, altar in pairs(scripts) do
        RecordStores["script"].data.permanentRecords[id] = {
            scriptText = [[
                begin ]]..id..[[
                    PlaceAtPC "]]..altar..[[" 1 4 0 0
                    StopScript ]]..id..[[
                endif
                end
            ]]
        }
    end
    RecordStores["script"]:Save()
end

-- ============================================================
--  ПРОВЕРКА СПЕЦПРЕДМЕТОВ (нельзя выбрасывать/удалять)
-- ============================================================
local specialItemIds = {}
for _, weaponType in ipairs({"bow", "crossbow", "thrown"}) do
    for _, id in ipairs(ammunitionTypes[weaponType]) do specialItemIds[id:lower()] = true end
end
for _, row in ipairs(ammunitionTypes.btwArrow) do specialItemIds[row[1]:lower()] = true end
for _, strengthTable in pairs(trapStrengthRefs) do
    for _, id in pairs(strengthTable) do specialItemIds[id:lower()] = true end
end
local function isSpecialItem(refId)
    return type(refId) == "string" and specialItemIds[refId:lower()] == true
end

-- ============================================================
--  КЛАССОВЫЕ ЗАКЛИНАНИЯ (основные и скриптовые)
-- ============================================================
local classMainSpells = {
    Gladiator = { ["o_novice_war"]=1,     ["gladiator_2"]=2, ["gladiator_3"]=3, ["gladiator_4"]=4, ["gladiator_5"]=5 },
    Archer    = { ["o_novice_war"]=1,     ["archer_2"]=2,    ["archer_3"]=3,    ["archer_4"]=4,    ["archer_5"]=5 },
    Thief     = { ["o_novice_war"]=1,     ["thief_2"]=2,     ["thief_3"]=3,     ["thief_4"]=4,     ["thief_5"]=5 },
    Guardian  = { ["o_novice_war"]=1,     ["guardian_2"]=2,  ["guardian_3"]=3,  ["guardian_4"]=4,  ["guardian_5"]=5 },
    Healer    = { ["o_novice_war"]=1,     ["healer_2"]=2,    ["healer_3"]=3,    ["healer_4"]=4,    ["healer_5"]=5 },
    Smith     = { ["o_novice_war"]=1,     ["healer_2"]=2,    ["healer_3"]=3,    ["healer_4"]=4,    ["healer_5"]=5 },
    Summoner  = { ["o_novice_war"]=1,     ["healer_2"]=2,    ["healer_3"]=3,    ["healer_4"]=4,    ["healer_5"]=5 },
    Alchemist = { ["o_novice_war"]=1,     ["healer_2"]=2,    ["healer_3"]=3,    ["healer_4"]=4,    ["healer_5"]=5 },
}
local classScriptSpells = {
    Gladiator = { ["o_novice_war"]=1, ["gladiator_script_2"]=2, ["gladiator_script_3"]=3, ["gladiator_script_4"]=4, ["gladiator_script_5"]=5 },
    Thief     = { ["o_novice_war"]=1, ["thief_script_2"]=2,     ["thief_script_3"]=3,     ["thief_script_4"]=4,     ["thief_script_5"]=5 },
    Guardian  = { ["o_novice_war"]=1, ["guardian_script_2"]=2,  ["guardian_script_3"]=3,  ["guardian_script_4"]=4,  ["guardian_script_5"]=5 },
    Healer    = { ["o_novice_war"]=1, ["healer_2"]=2,            ["healer_3"]=3,            ["healer_4"]=4,            ["healer_5"]=5 },
    Smith     = { ["o_novice_war"]=1, ["healer_2"]=2,            ["healer_3"]=3,            ["healer_4"]=4,            ["healer_5"]=5 },
    Summoner  = { ["o_novice_war"]=1, ["healer_2"]=2,            ["healer_3"]=3,            ["healer_4"]=4,            ["healer_5"]=5 },
    Alchemist = { ["o_novice_war"]=1, ["healer_2"]=2,            ["healer_3"]=3,            ["healer_4"]=4,            ["healer_5"]=5 },
    Archer    = { ["o_novice_war"]=1, ["archer_script_2"]=2,    ["archer_script_3"]=3,    ["archer_script_4"]=4,    ["archer_script_5"]=5 },
    ArcherFire  = { ["archer_fire_1"]=1,  ["archer_fire_2"]=2,  ["archer_fire_3"]=3,  ["archer_fire_4"]=4,  ["archer_fire_5"]=5 },
    ArcherFrost = { ["archer_frost_1"]=1, ["archer_frost_2"]=2, ["archer_frost_3"]=3, ["archer_frost_4"]=4, ["archer_frost_5"]=5 },
    ArcherShock = { ["archer_shock_1"]=1, ["archer_shock_2"]=2, ["archer_shock_3"]=3, ["archer_shock_4"]=4, ["archer_shock_5"]=5 },
}


-- ============================================================
--  BTW PROGRESSION GUI / 9 CLASS SKILL SYSTEM (v1)
--  Server-authoritative state. Resource X is temporary currency.
-- ============================================================
local btwSkills = require("custom.btwSkills")
local function nodeLevel(pid,c,n) return btwSkills.GetSkillLevel(pid,c,n) or 0 end
local combatPerks68=require("custom.btwCombatPerks68").Install(btwSkills.GetCurrentClassId,nodeLevel)
local skill205={}

local foldWeaponId=require("custom.btwCasefold")
local function recordKey(refId)
    if refId:find("[\128-\255]") then
        local ok,key=pcall(foldWeaponId,refId)
        if ok then return key end
    end
    return refId:lower()
end
local function itemType(storeName,refId)
    local store=RecordStores and RecordStores[storeName]
    local data=store and store.data
    local generated,permanent=data and data.generatedRecords,data and data.permanentRecords
    -- Generated records can inherit their subtype from another record. Bound
    -- the walk so a malformed base chain never extends the equipment poll.
    for _=1,8 do
        if type(refId)~="string" or refId=="" then return nil end
        local key=recordKey(refId)
        local rec=(generated and (generated[refId] or generated[key])) or
            (permanent and (permanent[refId] or permanent[key]))
        if storeName=="light" then return rec~=nil or mergedLights[key]==true end
        if not rec then
            if storeName=="armor" then return mergedShields[key] and 8 or nil end
            if mergedWeapons[key]~=nil then return mergedWeapons[key] end
            if thrownRefs[refId] or thrownRefs[key] then return 11 end
            if shortBladeRefs[refId] or shortBladeRefs[key] then return 0 end
            if bowRefs[refId] or bowRefs[key] then return 9 end
            if crossbowRefs[refId] or crossbowRefs[key] then return 10 end
            return nil
        end
        local subtype=tonumber(rec.subtype) or tonumber(rec.type)
        if subtype and subtype>=0 and subtype<=(storeName=="armor" and 10 or 13) and subtype==math.floor(subtype) then
            return subtype
        end
        refId=rec.baseId
    end
end
customEventHooks.registerHandler("OnServerPostInit",function()
    local ok,index=pcall(jsonInterface.load,"custom/WeaponType/merged_types.json")
    if not ok or type(index)~="table" or type(index.weapon)~="table" or type(index.shield)~="table" or
        type(index.crc32)~="table" then return end
    if type(config)~="table" or not config.enforceDataFiles or index.master~="Morrowind.esm" then return end
    local loaded,required=pcall(jsonInterface.load,"requiredDataFiles.json")
    if not loaded or type(required)~="table" then return end
    local seen=false
    for _,row in ipairs(required)do
        if type(row)~="table" then return end
        for filename,checksums in pairs(row)do
            if type(filename)~="string" then return end
            local name=recordKey(filename)
            if name~="addon.esp" then
                if seen or name~="morrowind.esm" or type(checksums)~="table" or #checksums==0 then return end
                seen=true
                for _,crc in ipairs(checksums)do
                    local match=false
                    for _,known in ipairs(index.crc32)do if type(crc)=="string" and crc:lower()==known then match=true;break end end
                    if not match then return end
                end
            end
        end
    end
    if seen then
        mergedWeapons,mergedShields=index.weapon,index.shield
        if type(index.light)=="table" then mergedLights=index.light end
    end
end)
local function offhandRejection(p,equipment)
    local leftSlot=enumerations.equipment.CARRIED_LEFT
    local left=equipment[leftSlot]
    local id=left and left.refId
    if type(id)~="string" or id=="" then return end
    local typ=itemType("weapon",id)
    local rightSlot=enumerations.equipment.CARRIED_RIGHT
    local right=equipment[rightSlot]
    local rt=right and itemType("weapon",right.refId)
    local hasRightWeapon=rt~=nil and rt<=11
    local hasLeftWeapon=typ~=nil and typ<=11
    -- HARD_ is the existing defender-only shield family. It must still
    -- participate in the ordinary bow/two-handed conflict test when a new
    -- static variant has not yet been indexed in merged_types.json.
    local hardShield=typ==nil and id:sub(1,5):lower()=="hard_"
    local leftShield=hardShield or (typ==nil and itemType("armor",id)==8)
    if hasRightWeapon and typ==nil and not leftShield and itemType("light",id) then
        return "Светильник убран в сумку при экипировке оружия.","unequipLight"
    end
    if hardShield
        and (btwSkills.GetCurrentClassId(p.pid)~=5 or nodeLevel(p.pid,5,11)<1) then
        return "Тяжёлые щиты доступны Защитнику с изученным владением тяжёлыми щитами."
    end
    local rightTwo=rt==2 or rt==4 or rt==5 or rt==6 or rt==8
    local conflict=((rt==9 or rt==10) and (hasLeftWeapon or leftShield)) or
        ((typ==9 or typ==10) and hasRightWeapon) or (leftShield and (rightTwo or rt==11))
    if conflict then
        return "Лук и арбалет используются без второго оружия. Для щита совместимо одноручное оружие."
    end
    if not typ or typ>=12 then return end
    if typ==9 or typ==10 then return "Лук и арбалет экипируются в правую руку." end
    local unlock=btwSkills.GetWeaponUnlockState(p)
    if btwSkills.CanUseOffhandWeapon(unlock,rt,typ) then return end
    if typ==11 and not unlock.thrown then
        return "Парное метание ножей и звёзд доступно Стрелку и Убийце с V рангом навыка метания."
    end
    return "Для двух оружий нужен V ранг парного боя. Двуручное оружие в паре доступно Воину и Кузнецу."
end
weaponMastery.CheckOffhand=offhandRejection
rc12EnforceLeftHandGate=function(pid)
    local p=Players[pid]
    if not p or not p:IsLoggedIn() or not p.data or not p.data.equipment then return end
    local why=offhandRejection(p,p.data.equipment)
    if not why then return end
    p.data.equipment[enumerations.equipment.CARRIED_LEFT]=nil
    p:LoadEquipment();p:QuicksaveToDrive()
    if tes3mp.MessageBox then tes3mp.MessageBox(pid,-1,why) end
end
local function legacyTier(level)
    level=math.max(0,math.min(10,math.floor(tonumber(level) or 0)))
    if level<=0 then return 0 end
    return math.min(5,math.max(1,math.ceil(level/2)))
end
weaponMastery.GetResourceX = btwSkills.GetResourceX
weaponMastery.AddResourceX = btwSkills.AddResourceX
local btwProgressionTableMeta = {}
local classNumbers = { Healer=1, Summoner=3, Gladiator=4, Guardian=5, Smith=6, Archer=7, Thief=8, Alchemist=9 }
local legacyPrefixes = {Gladiator="glad",Archer="arch",Thief="thief",Guardian="guard",Healer="heal",Smith="smith",Summoner="summ",Alchemist="alch"}
for name,list in pairs(classMainSpells) do if classNumbers[name] then btwProgressionTableMeta[list]=name end end
for name,list in pairs(classScriptSpells) do if classNumbers[name] then btwProgressionTableMeta[list]=name end end
local function getBtwClassTier(pid,name)
    local c=classNumbers[name]
    local tier=c and btwSkills.GetTier(pid,c)
    if tier~=nil then return tier end
    -- Preserve already purchased legacy combat progression without converting it into class access.
    local p=Players[pid];local progress=p and p.data.btwProgression
    local prefix=legacyPrefixes[name];local learned=progress and progress.learned
    if not prefix or not learned then return 0 end
    local result=0
    for i=1,5 do if learned[string.format("%s_%02d",prefix,i)] then result=i else break end end
    return result
end

local skillToClass = {
    Bluntweapon = "Gladiator", LongBlade = "Gladiator", Axe = "Gladiator", Spear = "Gladiator",
    ShortBlade  = "Thief",    Marksman  = "Archer",    Block = "Guardian",
}

-- ============================================================
--  ОПРЕДЕЛЕНИЕ ОРУЖИЯ
-- ============================================================
local function getWeaponSkillName(refId)
    if not refId then return nil end
    local s = string.lower(refId)
    if s:find("bs_w_order_mace1") or s:find("hammer") or s:find("club") or s:find("staff") or s:find("blunt") then return "Bluntweapon"
    elseif s:find("bs_steel longsword_uni") or s:find("claymore") or s:find("katana") or s:find("dai") or s:find("broadsword") then return "LongBlade"
    elseif s:find("aa22_w_glassrawaxe") then return "Axe"
    elseif s:find("unic_spear_lance1") or s:find("halberd") or s:find("lance") then return "Spear"
    elseif s:find("pc_q1_str05_dagger") or s:find("dagger") or s:find("wakizashi") or s:find("tanto") then return "ShortBlade"
    elseif s:find("tier_2_crossbow_1") or s:find("crossbow") or s:find("bolt") or s:find("arrow")
        or s:find("throwing") or s:find("throw") or s:find("knife") or s:find("shuriken")
        or s:find("star") or s:find("dart") then return "Marksman"
    end
    return nil
end

-- ============================================================
--  ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ (заклинания, эффекты, скрипты)
-- ============================================================
local function getHighestTier(pid, spellList)
    -- New GUI progression is authoritative for the 8 supplied base classes.
    local progressionClass = btwProgressionTableMeta[spellList]
    if progressionClass ~= nil then
        return getBtwClassTier(pid, progressionClass)
    end

    -- Preserve old spellbook behaviour for unrelated/branch spell lists.
    local player = Players[pid]
    if not player or not player.data.spellbook then return 0 end
    if not spellList then return 0 end
    local best = 0
    for spellId, tier in pairs(spellList) do
        if tableHelper.containsValue(player.data.spellbook, spellId) and tier > best then best = tier end
    end
    return best
end

local addEffectToPlayer = function(pid, effectArray, creditPid)
    if Players[pid] ~= nil and Players[pid]:IsLoggedIn() and effectArray ~= nil then
        tes3mp.ClearSpellsActiveChanges(pid)
        tes3mp.SetSpellsActiveChangesAction(pid, enumerations.spellbook.ADD)
        local packetTable = { spellsActive = {}, action = enumerations.spellbook.ADD }
        packetTable.spellsActive = effectArray or {}
        Players[pid]:SaveSpellsActive(packetTable)
        packetBuilder.AddPlayerSpellsActive(pid, packetTable.spellsActive, enumerations.spellbook.ADD)
        tes3mp.SendSpellsActiveChanges(pid, true)
        if effectArray[itemPrefix.."Glad_longblade"] then
            require("custom.btwSkillFx101").BleedPlayer(pid)
        end
        if creditPid~=nil then skill205.creditEffects216(creditPid,pid,Players[pid].data.stats,effectArray) end
    end
end

local addEffectToActor = function(pid, cellDescription, uniqueIndex, effectArray, creditPid)
    if (pid == nil or (Players[pid] ~= nil and Players[pid]:IsLoggedIn())) and uniqueIndex ~= nil and effectArray ~= nil then
        local cell = LoadedCells[cellDescription]
        if cell ~= nil then
            local data = cell.data.objectData[uniqueIndex]
            if data ~= nil then
                if data.spellsActive == nil then data.spellsActive = {} end
                for spellId,spellData in pairs(effectArray) do data.spellsActive[spellId] = spellData end
                local authPid = cell:GetAuthority() or pid
                if authPid == nil then return end
                tes3mp.ClearActorList()
                tes3mp.SetActorListPid(authPid)
                tes3mp.SetActorListCell(cellDescription)
                local splitIndex = uniqueIndex:split("-")
                tes3mp.SetActorRefNum(splitIndex[1])
                tes3mp.SetActorMpNum(splitIndex[2])
                local spellToApply = tableHelper.deepCopy(effectArray)
                packetBuilder.AddActorSpellsActive(uniqueIndex, spellToApply, enumerations.spellbook.ADD)
                tes3mp.SendActorSpellsActiveChanges()
                tableHelper.insertValueIfMissing(cell.data.packets.spellsActive, uniqueIndex)
                if creditPid~=nil then skill205.creditEffects216(creditPid,nil,data.stats,effectArray) end
            end
        end
    end
end

local function runScriptOnPlayer(pid, scriptName)
    logicHandler.RunConsoleCommandOnPlayer(pid, "startscript " .. scriptName, false)
end

-- ============================================================
--  БИЛДЕРЫ ЭФФЕКТОВ (классовые)
-- ============================================================
local spellBuilders = {
    GladiatorReady = {},
    GladiatorNode = {Bluntweapon=3,LongBlade=4,Axe=5,Spear=6},
    Bluntweapon = function(tier)
        local magnitude = tier * 200
        local magic = tier * 1000
        local duration = tier * 50
        return { [itemPrefix .. "Glad_blunt"] = {{ displayName = "Оглушение", stackingState = true,
            effects = {{ id = 19, magnitude = magnitude, duration = duration, timeLeft = duration, arg = -1 },{ id = 19, magnitude = magic, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
    LongBlade = function(tier)
        local magnitude = 5 + tier * 50
        local duration = tier * 2
        return { [itemPrefix .. "Glad_longblade"] = {{ displayName = "Кровотечение", stackingState = true,
            effects = {{ id = 23, magnitude = magnitude, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
    Axe = function(tier)
        local magnitude = 70 * tier
        local duration = tier * 2
        return { [itemPrefix .. "Glad_axe"] = {{ displayName = "Пробитие брони", stackingState = true,
            effects = {{ id = 38, magnitude = magnitude, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
    Spear = function(tier)
        local magnitude = 5 + tier * 10
        local duration = tier * 3
        return { [itemPrefix .. "Glad_spear"] = {{ displayName = "Увечье", stackingState = true,
            effects = {{ id = 25, magnitude = magnitude, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
    Marksman = function(tier)
        local magnitude = 50 * tier
        local duration = tier * 2
        return { [itemPrefix .. "marksman_blind"] = {{ displayName = "Ослепление", stackingState = true,
            effects = {{ id = 47, magnitude = magnitude, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
    Block = function(rank,counter,bonus,critical)
        local d=btwSkills.Effects.catalog[5][counter and 10 or 2]
        local hit=d.onHit
        local magnitude=math.floor(hit.levels[rank]*(1+.01*(bonus or 0))*(critical or 1)+.5)
        return { [itemPrefix .. (counter and "counter" or "block_shield")] = {{ displayName=d.name,stackingState=false,
            effects={{id=hit.effect,magnitude=magnitude,duration=hit.duration,timeLeft=hit.duration,arg=-1}} }} }
    end,
    ThiefDodge = function(tier)
        local duration = tier * 1
        return { [itemPrefix .. "Thief_dodge"] = {{ displayName = "Уворот", stackingState = true,
            effects = {{ id = 39, magnitude = 1000, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
    GladiatorSelfHeal = function(tier)
        local magnitude = 20 + tier * 15
        return { [itemPrefix .. "Glad_recovery"] = {{ displayName = "Восстановление гладиатора", stackingState = true,
            effects = {{ id = 75, magnitude = magnitude, duration = 3, timeLeft = 3, arg = -1 }} }} }
    end,
    SmithSelfHeal = function(tier)
        local magnitude = 20 + tier * 25
        return { [itemPrefix .. "Smith_endurance"] = {{ displayName = "Мастерская хватка", stackingState = true,
            effects = {{ id = 77, magnitude = magnitude, duration = 3, timeLeft = 3, arg = -1 }} }} }
    end,
    SummonExplosion = function(tier)
        local duration = tier * 3
        local magnitude = 50 + tier * 100
        return { [itemPrefix .. "Summon_Explosion"] = {{ displayName = "Зов кадавра", stackingState = true,
            effects = {{ id = 107, magnitude = 1000, duration = duration, timeLeft = duration, arg = -1 },{ id = 90, magnitude = magnitude, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
    AlchemistImmune = function(tier)
        local duration = tier * 3
        local magnitude = 5 + tier * 10
        return { [itemPrefix .. "Alchemist_Immune"] = {{ displayName = "Метаболизм", stackingState = true,
            effects = {{ id = 97, magnitude = magnitude, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
    AlchemistToxins = function(tier)
        return { [itemPrefix .. "Alchemist_Toxins"] = {{ displayName = "Иммунитет", stackingState = true,
            effects = {{ id = 72, magnitude = 1000, duration = 1, timeLeft = 1, arg = -1 }} }} }
    end,
    AlchemistDesiase = function(tier)
        return { [itemPrefix .. "Alchemist_cure"] = {{ displayName = "Излечение", stackingState = true,
            effects = {{ id = 69, magnitude = 1, duration = 1, timeLeft = 1, arg = -1 },{ id = 73, magnitude = 1, duration = 1, timeLeft = 1, arg = -1 }} }} }
    end,
    ArcherFire = function(tier)
        local magnitude = 10 + tier * 20
        local duration = 5 + tier
        return { [itemPrefix .. "archer_fire"] = {{ displayName = "Горящая стрела", stackingState = true,
            effects = {{ id = 14, magnitude = magnitude, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
    ArcherFrost = function(tier)
        local magnitude = 20 + tier * 30
        local duration = 1 + tier
        return { [itemPrefix .. "archer_frost"] = {{ displayName = "Ледяная стрела", stackingState = true,
            effects = {{ id = 16, magnitude = magnitude, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
    ArcherShock = function(tier)
        local magnitude = 15 + tier * 12
        local duration = 2 + tier
        return { [itemPrefix .. "archer_shock"] = {{ displayName = "Шоковая стрела", stackingState = true,
            effects = {{ id = 15, magnitude = magnitude, duration = duration, timeLeft = duration, arg = -1 }} }} }
    end,
}

local function getScriptName(className, tier)
    return itemPrefix .. className:lower() .. "_" .. tier
end

-- ============================================================
--  ИНИЦИАЛИЗАЦИЯ СКРИПТОВ (выполняется один раз)
-- ============================================================
customEventHooks.registerHandler("OnServerPostInit", function(eventStatus)
    if not eventStatus.validDefaultHandler then return end

    -- Retired class_smith_aoe console route; Smith102 owns the replacement.
    RecordStores["script"].data.permanentRecords[itemPrefix.."dodgescript"]=nil

    -- скрипты алтарей
    registerPriestScripts()

    RecordStores["script"]:Save()

    -- чистка снарядов и ловушек при рестарте
    for pid, player in pairs(Players) do
        if player:IsLoggedIn() then
            local weaponType = GetWeaponType(pid)
            RemoveAllAmmunition(pid, weaponType)
            RemoveAllTraps(pid)
        end
    end
end)

-- ============================================================
--  ОБРАБОТЧИК ЗАКЛИНАНИЙ (снаряды, ловушки, алтари)
-- ============================================================
customEventHooks.registerHandler("OnPlayerFinishLogin",function(status,pid)
    if status and(status.validDefaultHandler==false or status.validCustomHandlers==false) then return end
    local p=Players[pid]
    if not p or not p:IsLoggedIn() then return end
    for _,item in pairs(p.data.inventory or {}) do
        if type(item.refId)=="string" and ammunitionTypes.isArrow(item.refId:lower()) then
            ammunitionTypes.send(pid,false)
            p:LoadInventory()
            if p.LoadEquipment then p:LoadEquipment() end
            return
        end
    end
end)

customEventHooks.registerHandler("OnPlayerSpellsActive", function(eventStatus, pid, playerPacket)
    if eventStatus and(eventStatus.validDefaultHandler==false or eventStatus.validCustomHandlers==false)then return end
    if not playerPacket or playerPacket.action~=enumerations.spellbook.ADD then return end
    for spellId, _ in pairs(playerPacket.spellsActive) do
        if arrowTiers[spellId] then
            GiveAmmunition(pid, arrowTiers[spellId],btwSkills.GetCurrentClassId(pid)==7 and nodeLevel(pid,7,15) or nil)
        elseif priestAction[spellId] then
            priestAction[spellId](pid)
        end
    end
end)

-- ============================================================
--  ВАЛИДАТОРЫ: запрет выбрасывания/удаления спецпредметов
-- ============================================================
customEventHooks.registerValidator("OnObjectPlace", function(eventStatus, pid, cellDescription, objects)
    for _, obj in pairs(objects) do
        if isSpecialItem(obj.refId) then
            tes3mp.MessageBox(pid, -1, "Вы не можете выбросить этот предмет.")
            return customEventHooks.makeEventStatus(false, false)
        end
    end
    return eventStatus
end)

customEventHooks.registerValidator("OnObjectDelete", function(eventStatus, pid, cellDescription, objects)
    for _, obj in pairs(objects) do
        if isSpecialItem(obj.refId) then
            tes3mp.MessageBox(pid, -1, "Вы не можете удалить этот предмет.")
            return customEventHooks.makeEventStatus(false, false)
        end
    end
    return eventStatus
end)

-- ============================================================
--  ОБРАБОТЧИК УДАРОВ (все классовые события) – расширен на объекты
-- ============================================================
function spellBuilders.Gladiator(pid,skillName,weaponSkill,rank)
    if rank<=0 or btwSkills.GetCurrentClassId(pid)~=4 then return end
    local d=btwSkills.Effects.catalog[4][spellBuilders.GladiatorNode[skillName]]
    local tuning=d and d.onHit
    if not tuning then
        if math.random(100)<=weaponSkill/100 then return spellBuilders[skillName](legacyTier(rank)) end
        return
    end
    local now=os.time()
    if tuning.cooldown and (spellBuilders.GladiatorReady[pid] or 0)>now then return end
    local chance=tuning.chanceLevels[rank]+math.min(25,math.max(0,math.floor(weaponSkill/100)))
    if math.random(100)>chance then return end
    if tuning.cooldown then spellBuilders.GladiatorReady[pid]=now+tuning.cooldown end
    local duration=tuning.durationLevels and tuning.durationLevels[rank] or tuning.duration
    return {["Class_Glad_"..skillName]={{displayName=d.name,stackingState=false,
        effects={{id=tuning.effect,magnitude=tuning.levels[rank],duration=duration,timeLeft=duration,arg=-1}}}}}
end

customEventHooks.registerHandler("OnObjectHit", function(eventStatus, pid, cellDescription, objects, targetPlayers)
    -- 1. Обработка попаданий по игрокам
    for targetPid, targetData in pairs(targetPlayers) do
        if targetData.hit.success then
            local attackerPid = targetData.hittingPid
            if attackerPid ~= nil and attackerPid ~= targetPid then
                local targetPlayer = Players[targetPid]
                local attackerPlayer = Players[attackerPid]
                -- НЕВИДИМОСТЬ (Thief)
                if targetPlayer and targetPlayer.data and targetPlayer.data.skills and targetPlayer.data.skills.Sneak then
                    if nodeLevel(targetPid, 8, 5) > 0 then
                        local tier = legacyTier(nodeLevel(targetPid, 8, 5))
                        local sneakSkill = getEffectiveSkill(targetPlayer, "Sneak")
                        if sneakSkill >= 500 then
                            local dodgeChance = sneakSkill / 30
                            if math.random(100) <= dodgeChance then
                                addEffectToPlayer(targetPid, spellBuilders.ThiefDodge(tier))
                                tes3mp.PlaySpeech(targetPid, "thief.wav")
                                return
                            end
                        end
                    end
                end
                -- СМЕЩЕНИЕ (Archer)
                if targetPlayer and targetPlayer.data.skills and targetPlayer.data.skills.Marksman then
                    if nodeLevel(targetPid, 7, 14) > 0 then
                        local tier = legacyTier(nodeLevel(targetPid, 7, 14))
                        local marksmanSkill = getEffectiveSkill(targetPlayer, "Marksman")
                        if marksmanSkill >= 500 then
                            local evadeChance = marksmanSkill / 30
                            if math.random(100) <= evadeChance then
                                local angle = math.random() * 2 * math.pi
                                local distance = 200 + tier * 100 + math.random(200)
                                local newX = tes3mp.GetPosX(targetPid) + math.cos(angle) * distance
                                local newY = tes3mp.GetPosY(targetPid) + math.sin(angle) * distance
                                local newZ = tes3mp.GetPosZ(targetPid)
                                tes3mp.SetPos(targetPid, newX, newY, newZ)
                                tes3mp.SendPos(targetPid)
                                tes3mp.PlaySpeech(targetPid, "mage.wav")
                                return
                            end
                        end
                    end
                end
                if (not eventStatus or (eventStatus.validDefaultHandler~=false and eventStatus.validCustomHandlers~=false))
                    and spellBuilders.CadaverHit215(targetPid,targetData,cellDescription,pid) then return end
                -- МЕТОБОЛИЗМ/ИММУНИТЕТ (Alchemist)
                if targetPlayer and targetPlayer.data and targetPlayer.data.skills and targetPlayer.data.skills.Alchemy then
                    local tierMain = getHighestTier(targetPid, classMainSpells["Alchemist"])
                    local tierScript = getHighestTier(targetPid, classScriptSpells["Alchemist"])
                    local tier = math.max(tierMain, tierScript)
                    if tier > 0 then
                        local alchemySkill = getEffectiveSkill(targetPlayer, "Alchemy")
                        if alchemySkill >= 800 then
                            local chance = alchemySkill / 40+5*nodeLevel(targetPid,9,3)
                            if math.random(100) <= chance then
                                addEffectToPlayer(targetPid, spellBuilders.AlchemistToxins(tier))
                                tes3mp.PlaySpeech(targetPid, "mage.wav")
                                return
                            end
                        end
                        if alchemySkill >= 650 then
                            local chance = alchemySkill / 30+5*nodeLevel(targetPid,9,6)
                            if math.random(100) <= chance then
                                addEffectToPlayer(targetPid, spellBuilders.AlchemistDesiase(tier))
                                tes3mp.PlaySpeech(targetPid, "mage.wav")
                                return
                            end
                        end
                        if alchemySkill >= 500 then
                            local chance = alchemySkill / 30+3*nodeLevel(targetPid,9,5)
                            if math.random(100) <= chance then
                                addEffectToPlayer(targetPid, spellBuilders.AlchemistImmune(tier))
                                tes3mp.PlaySpeech(targetPid, "mage.wav")
                                return
                            end
                        end
                    end
                end
                -- Стамина (Smith) – при получении урона
                if targetPlayer and targetPlayer.data and targetPlayer.data.attributes and targetPlayer.data.attributes.Endurance then
                    local tier = legacyTier(nodeLevel(targetPid, 6, 7))
                    if tier > 0 then
                        local SmithSkill = getEffectiveAttribute(targetPlayer, "Endurance")
                        if SmithSkill >= 500 then
                            local SmithRegChance = SmithSkill / 30
                            if math.random(100) <= SmithRegChance then
                                addEffectToPlayer(targetPid, spellBuilders.SmithSelfHeal(tier))
                                tes3mp.PlaySpeech(targetPid, "mage.wav")
                                return
                            end
                        end
                    end
                end
                -- Регенерация (Gladiator)
                if targetPlayer and targetPlayer.data and targetPlayer.data.attributes and targetPlayer.data.attributes.Strength then
                    local tier = legacyTier(nodeLevel(targetPid, 4, 7))
                    if tier > 0 then
                        local GladRegSkill = getEffectiveAttribute(targetPlayer, "Strength")
                        if GladRegSkill >= 500 then
                            local GladRegChance = GladRegSkill / 30
                            if math.random(100) <= GladRegChance then
                                addEffectToPlayer(targetPid, spellBuilders.GladiatorSelfHeal(tier))
                                tes3mp.PlaySpeech(targetPid, "mage.wav")
                                return
                            end
                        end
                    end
                end
                -- ОРУЖИЕ АТАКУЮЩЕГО (применяется к цели-игроку)
                if attackerPlayer and attackerPlayer.data.skills then
                    local weapon = attackerPlayer.data.equipment and attackerPlayer.data.equipment[enumerations.equipment.CARRIED_RIGHT]
                    local weaponRefId = weapon and weapon.refId
                    local subtype=itemType("weapon",weaponRefId)
                    local skillName = subtype and subtype>=9 and subtype<=11 and "Marksman" or getWeaponSkillName(weaponRefId)
                    if skillName then
                        -- RC68: native criticals already own the actual damage.
                        local requiredClass = skillToClass[skillName]
                        if requiredClass then
                            local skillValue = getEffectiveSkill(attackerPlayer, skillName)
                            local tierMain,tierScript=0,0
                            if requiredClass=="Gladiator" then
                                tierMain=nodeLevel(attackerPid,4,spellBuilders.GladiatorNode[skillName] or 3)
                            elseif requiredClass=="Thief" then tierScript=legacyTier(nodeLevel(attackerPid,8,5))
                            elseif requiredClass=="Archer" then tierMain=nodeLevel(attackerPid,7,10);tierScript=legacyTier(nodeLevel(attackerPid,7,14))
                            elseif requiredClass=="Guardian" then tierMain=legacyTier(nodeLevel(attackerPid,5,2))
                            end
                            if tierMain > 0 then
                                local chance = skillValue / 100
                                local effects
                                if requiredClass=="Gladiator" then effects=spellBuilders.Gladiator(attackerPid,skillName,skillValue,tierMain)
                                elseif math.random(100)<=chance then effects=spellBuilders[skillName](tierMain) end
                                if effects then addEffectToPlayer(targetPid,effects,pid==attackerPid and attackerPid or nil) end
                            end
                            if tierScript > 0 then
                                local chance = skillValue / 100
                                if math.random(100) <= chance then
                                    runScriptOnPlayer(targetPid, getScriptName(requiredClass, tierScript))
                                end
                            end
                        end
                    end
                end
            end
        end
    end

    -- 2. Обработка попаданий по объектам (монстры, NPC)
    for uniqueIndex, object in pairs(objects) do
        if object.hit.success and object.hittingPid then
            local attackerPid = object.hittingPid
            local attackerPlayer = Players[attackerPid]
            if not attackerPlayer then break end

            local parts = uniqueIndex:split("-")
            local refNum, mpNum = parts[1], parts[2]

            -- RC87: ranged conversion is executed once by native projectileHit; no random legacy DoT.


            -- ОРУЖИЕ АТАКУЮЩЕГО (классовые удары) по объектам
            if attackerPlayer.data.skills then
                local weapon = attackerPlayer.data.equipment and attackerPlayer.data.equipment[enumerations.equipment.CARRIED_RIGHT]
                local weaponRefId = weapon and weapon.refId
                local subtype=itemType("weapon",weaponRefId)
                local skillName = subtype and subtype>=9 and subtype<=11 and "Marksman" or getWeaponSkillName(weaponRefId)
                if skillName then
                    -- RC68: native criticals already own the actual damage.
                        local requiredClass = skillToClass[skillName]
                    if requiredClass then
                        local skillValue = getEffectiveSkill(attackerPlayer, skillName)
                        local tierMain,tierScript=0,0
                        if requiredClass=="Gladiator"then tierMain=nodeLevel(attackerPid,4,spellBuilders.GladiatorNode[skillName] or 3)
                        elseif requiredClass=="Thief"then tierScript=legacyTier(nodeLevel(attackerPid,8,5))
                        elseif requiredClass=="Guardian"then tierMain=legacyTier(nodeLevel(attackerPid,5,2))
                        elseif requiredClass=="Archer"then tierMain=nodeLevel(attackerPid,7,10);tierScript=legacyTier(nodeLevel(attackerPid,7,14))end
                        -- Эффекты от основного заклинания
                        if tierMain > 0 then
                            local chance = skillValue / 100
                            local effects
                            if requiredClass=="Gladiator" then effects=spellBuilders.Gladiator(attackerPid,skillName,skillValue,tierMain)
                            elseif math.random(100)<=chance then effects=spellBuilders[skillName](tierMain) end
                            if effects then addEffectToActor(pid,cellDescription,uniqueIndex,effects,pid==attackerPid and attackerPid or nil) end
                        end
                        -- Скрипты (запуск на акторе)
                        if tierScript > 0 then
                            local chance = skillValue / 100
                            if math.random(100) <= chance then
                                local scriptName = getScriptName(requiredClass, tierScript)
                                local command = string.format('"%s-%s"->startscript %s', refNum, mpNum, scriptName)
                                logicHandler.RunConsoleCommandOnPlayer(attackerPid, command, false)
                            end
                        end
                    end
                end
            end
        end
    end
end)


-- ============================================================
-- RC9 INTEGRATION LAYER
-- The original WeaponMastery code above is intentionally preserved.  New tree
-- ownership only routes/extends mechanics; weapon/trap/altar tables remain intact.
-- ============================================================
local rc9NecroApplied, rc9AmmoState = {}, {}
local necro75=require("custom.btwNecroSummons75")
local summonGear81=require("custom.btwSummonEquipment81")

local function rc9Cooldown(pid,key,seconds)
    local p=Players[pid];if not p then return false,0 end
    p.data.btwSkillCooldowns=p.data.btwSkillCooldowns or {}
    local now=os.time();local exp=tonumber(p.data.btwSkillCooldowns[key]) or 0
    if now<exp then return false,math.ceil(exp-now) end
    p.data.btwSkillCooldowns[key]=now+seconds;p:QuicksaveToDrive();return true,0
end

local function rc9FindSummon(pid,uniqueIndex)
    local p=Players[pid];if not p or not p.cellsLoaded then return nil,nil end
    for _,cellDescription in pairs(p.cellsLoaded) do
        local cell=LoadedCells[cellDescription]
        if cell and cell.data and cell.data.objectData and cell.data.objectData[uniqueIndex] then
            return cellDescription,cell.data.objectData[uniqueIndex]
        end
    end
    return nil,nil
end

local function rc9NecroSignature(pid)
    local p=Players[pid];if not p then return "" end
    local t={necro75.Signature(pid)}
    for n=4,15 do t[#t+1]=tostring(nodeLevel(pid,3,n)) end
    t[#t+1]=tostring(nodeLevel(pid,3,17))
    return table.concat(t,":")
end

local function rc9NecroEffects(pid)
    local p=Players[pid];if not p then return {} end
    local out=necro75.Effects(pid)
    local function add(key,name,id,mag,dur,arg)
        if mag<=0 then return end
        out[key]={{displayName=name,stackingState=false,effects={{id=id,magnitude=mag,duration=dur or 600,timeLeft=dur or 600,arg=arg or -1}}}}
    end
    -- Additional existing skills absent from the supplied script remain separate.
    local l=nodeLevel(pid,3,7);add("Class_Necro_Fatigue","Неутомимость",82,l*60,600,-1)
    l=nodeLevel(pid,3,15);add("Class_Necro_Reflect","Тайный слуга",68,l*3,600,-1)
    l=nodeLevel(pid,3,17);add("Class_Necro_Absorb","Поглощение слуги",67,l*3,600,-1)
    return out
end

local function rc9ApplyNecro(pid)
    local p=Players[pid];if not p or not p.summons then return end
    rc9NecroApplied[pid]=rc9NecroApplied[pid] or {}
    for uid in pairs(rc9NecroApplied[pid]) do if p.summons[uid]==nil then rc9NecroApplied[pid][uid]=nil end end
    local sig=rc9NecroSignature(pid)
    for uniqueIndex,_ in pairs(p.summons) do
        local key=tostring(uniqueIndex)
        if rc9NecroApplied[pid][key]~=sig then
            local cellDescription=rc9FindSummon(pid,uniqueIndex)
            if cellDescription then
                local effects=rc9NecroEffects(pid)
                local obj=LoadedCells[cellDescription].data.objectData[uniqueIndex]
                local obsolete={};for id,data in pairs(obj.spellsActive or {})do
                    if type(id)=="string" and id:match("^Class_Necro_") then obsolete[id]=data end
                end
                if next(obsolete) then
                    for id in pairs(obsolete)do obj.spellsActive[id]=nil end
                    local auth=LoadedCells[cellDescription]:GetAuthority() or pid
                    local ref,mp=key:match("^(%d+)%-(%d+)$")
                    tes3mp.ClearActorList();tes3mp.SetActorListPid(auth);tes3mp.SetActorListCell(cellDescription)
                    tes3mp.SetActorRefNum(tonumber(ref));tes3mp.SetActorMpNum(tonumber(mp))
                    packetBuilder.AddActorSpellsActive(uniqueIndex,obsolete,enumerations.spellbook.REMOVE)
                    tes3mp.SendActorSpellsActiveChanges()
                end
                if next(effects) then addEffectToActor(pid,cellDescription,uniqueIndex,effects) end
                rc9NecroApplied[pid][key]=sig
            end
        end
    end
end

local function rc9InventoryCount(p,refId)
    local n=0;refId=type(refId)=="string" and refId:lower() or ""
    local inv=p and p.data and p.data.inventory or {}
    -- Player inventory is not guaranteed to remain a dense Lua array while
    -- ObjectPlace/PlayerInventory packets are being processed.  pairs() and
    -- an explicit table guard keep temporary holes from truncating/crashing
    -- the multishot ammunition accounting path.
    for _,it in pairs(inv) do
        if type(it)=="table" and type(it.refId)=="string" and it.refId:lower()==refId then
            n=n+(tonumber(it.count) or 0)
        end
    end
    return math.floor(n)
end
local function rc9RemoveInventory(p,refId,count)
    local need=math.max(0,math.floor(tonumber(count) or 0));local removed={}
    if need<=0 then return true end
    refId=type(refId)=="string" and refId:lower() or "";if refId=="" then return false end
    local inv=p and p.data and p.data.inventory or nil;if type(inv)~="table" then return false end
    -- Never index inventory by 1..#inventory here: the table may be sparse
    -- for a short window after dropping/picking an item.  Snapshot only valid
    -- matching numeric slots, then mutate those slots from highest to lowest.
    local slots={}
    for i,it in pairs(inv) do
        if type(i)=="number" and type(it)=="table" and type(it.refId)=="string" and it.refId:lower()==refId then
            slots[#slots+1]=i
        end
    end
    table.sort(slots,function(a,b) return a>b end)
    for _,i in ipairs(slots) do
        if need<=0 then break end
        local it=inv[i]
        if type(it)=="table" then
            local have=math.max(0,math.floor(tonumber(it.count) or 0));local take=math.min(need,have)
            if take>0 then
                local d={};for k,v in pairs(it) do d[k]=v end;d.count=take;removed[#removed+1]=d
                have=have-take;need=need-take
                if have<=0 then inv[i]=nil else it.count=have end
            end
        end
    end
    if #removed>0 then
        -- Compact only after all slot references above are finished.
        if tableHelper and type(tableHelper.cleanNils)=="function" then tableHelper.cleanNils(inv) end
        p:QuicksaveToDrive()
        if p.LoadItemChanges then p:LoadItemChanges(removed,enumerations.inventory.REMOVE) else p:LoadInventory() end
    end
    return need==0
end
local function rc9AmmoTick(pid)
    local p=Players[pid];if not p then return end
    local level=nodeLevel(pid,7,9);local count=math.min(6,1+math.floor(level/2))
    local ammo=p.data.equipment and p.data.equipment[enumerations.equipment.AMMUNITION]
    if not ammo or not ammo.refId or ammo.refId=="" or count<=1 then rc9AmmoState[pid]=nil;return end
    local now=rc9InventoryCount(p,ammo.refId);local old=rc9AmmoState[pid]
    if old and old.refId==ammo.refId and old.count-now==1 then
        -- Vanilla consumed one projectile. Charge exactly N-1 more for the local multishot.
        rc9RemoveInventory(p,ammo.refId,count-1);now=rc9InventoryCount(p,ammo.refId)
    end
    rc9AmmoState[pid]={refId=ammo.refId,count=now}
end

local function rc9SyncArcherBranch(pid)
    local p=Players[pid];if not p then return end
    -- Keep the original arrow-tier subsystem reachable from the new node 15.
    local lv=nodeLevel(pid,7,15);if lv<=0 then return end
    local tier=legacyTier(lv);local spell="arrow_tier_"..tier
    p.data.spellbook=p.data.spellbook or {}
    local book=p.data.spellbook
    if tableHelper.containsValue(book,spell) then return end
    local added=#book+1
    book[added]=spell
    local ok,saved=pcall(p.QuicksaveToDrive,p)
    if not ok or saved==false then
        book[added]=nil
        return
    end
    tes3mp.ClearSpellbookChanges(pid)
    tes3mp.SetSpellbookChangesAction(pid,enumerations.spellbook.ADD)
    tes3mp.AddSpell(pid,spell)
    tes3mp.SendSpellbookChanges(pid)
end

rc9Tick=function(pid)
    summonGear81.Poll(pid);combatPerks68.Refresh(pid)
    rc9ApplyNecro(pid);rc9AmmoTick(pid);rc9SyncArcherBranch(pid)
end

local function rc9NearestDeadPriestTarget(pid)
    local best,bestD=nil,1e30;local px,py=tes3mp.GetPosX(pid),tes3mp.GetPosY(pid)
    local me=Players[pid];local myCell=me and me.data.location and me.data.location.cell
    for other,p in pairs(Players) do
        if other~=pid and p:IsLoggedIn() and p.data.stats and (tonumber(p.data.stats.healthCurrent) or 0)<=0 then
            local cell=p.data.location and p.data.location.cell
            if not myCell or not cell or cell==myCell then
                local dx,dy=tes3mp.GetPosX(other)-px,tes3mp.GetPosY(other)-py;local d=dx*dx+dy*dy
                if d<bestD and d<=500*500 then best,bestD=other,d end
            end
        end
    end
    return best
end
local function rc9SetReviveHealth(pid,percent)
    local p=Players[pid];if not p then return end
    local base=tonumber(p.data.stats and p.data.stats.healthBase) or 100
    local hp=math.max(1,math.floor(base*percent/100+0.5));p.data.stats.healthCurrent=hp
    tes3mp.SetHealthCurrent(pid,hp);tes3mp.SendStatsDynamic(pid);p:QuicksaveToDrive()
end
local function rc9CancelRespawnTimer(pid)
    local p=Players[pid];if p and p.resurrectTimerId then pcall(tes3mp.StopTimer,p.resurrectTimerId);p.resurrectTimerId=nil end
end

necro75.Install(btwSkills.GetCurrentClassId,nodeLevel,rc9ApplyNecro,combatPerks68.Refresh)

summonGear81.Install(btwSkills.GetCurrentClassId,nodeLevel)

local reanimate73=require("custom.btwReanimate73").Install(btwSkills.GetCurrentClassId,nodeLevel,rc9ApplyNecro,combatPerks68.Refresh)

btwSkills.ActivateExternalSkill=function(pid,c,n,level,d)
    if c==4 and d.gladiatorSlow then return skill205.gladiatorSlow.Cast(pid,level,d) end
    if c==6 and d.smithSlam102 then return false,"Гнев Даэдра срабатывает при ударе оружием." end
    if c==3 and d.summon75 then return necro75.Cast(pid,d.summon75) end
    if c==3 and n==26 and d.reanimate73 then return reanimate73.Cast(pid) end
    if c~=1 then return false,"Для этого активного навыка нет внешнего обработчика." end
    if n==11 then
        local ok,left=rc9Cooldown(pid,d.id,d.cooldown or 30);if not ok then return false,"Перезарядка: "..left.." с." end
        local tier=legacyTier(level);local id="priest_tier_"..tier
        if priestAction[id] then priestAction[id](pid);return true,"Алтарь исцеления призван." end
        return false,"Скрипт алтаря не найден."
    elseif n==12 then
        local ok,left=rc9Cooldown(pid,d.id,d.cooldown or 45);if not ok then return false,"Перезарядка: "..left.." с." end
        local target=rc9NearestDeadPriestTarget(pid);if not target then return false,"Рядом нет погибшего союзника для воскрешения." end
        rc9CancelRespawnTimer(target);tes3mp.Resurrect(target,enumerations.resurrect.REGULAR)
        local pct=math.floor(10+(level-1)*90/9+0.5);rc9SetReviveHealth(target,pct)
        tes3mp.SendMessage(target,"Жрец вернул вас к жизни ("..pct.."% здоровья).\n",false)
        return true,"Союзник воскрешён: "..pct.."% здоровья."
    end
    return false,"Активное умение не поддерживается."
end

require("custom.btwSecondLife68").Install(function(pid)
    return btwSkills.GetCurrentClassId(pid)==1 and nodeLevel(pid,1,13) or 0
end,combatPerks68.GetEpoch)

-- Original SummonExplosion/cadaver reaction is retained and reassigned to the 12th
-- independent necromancer reinforcement (node 15).
customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid)
    rc9NecroApplied[pid]=nil;rc9AmmoState[pid]=nil
end)

-- ============================================================
-- RC10 EXPANDED CLASS COMBAT (preserved)
-- Keeps the user's original WeaponMastery code and RC9 restoration intact.
-- New mechanics below are server-authoritative whenever they alter health,
-- magicka, inventory or actor stats.
-- ============================================================
local rc10TrapState={}
local rc10MagicArmorPending,rc10MagicArmorCorrected={},{}
local rc10SmithLast={}
local rc12SmithCooldownSequence=0
local rc10SmithVisualState,rc10SmithVisualSeq={},0
local rc10PotionPending={}
-- Stealth is a server-owned transition state.  The client requests only an
-- edge (enter/leave); the server applies Invisibility + Fortify Speed once and
-- removes both effects on standing/death/disconnect. The client polls actual
-- stance locally; sequence-qualified acknowledgements never replace a newer
-- crouch edge. Attacks, casts and cell changes keep the existing lease.
local rc10StealthState={}
local rc10StealthSequence={}
local rc10StealthRevision={}
local rc10StealthCell={}
local rc10StealthRenewToken={}
local rc10StealthTimer230={}
local rc10StealthSerial230=0
local RC10_STEALTH_KEY="Class_Assassin_Stealth"
local RC10_STEALTH_MAX_SEQ=2000000000
-- One-minute lease; renewal is a single server timer edge, not a polling loop.
local RC10_STEALTH_DURATION=65
local RC10_STEALTH_RENEW_SECONDS=60
local RC10_STEALTH_REASON={animation=true,action=true,leave=true,client=true}

-- RC12.13: reject NaN/infinity before range checks or health arithmetic.
local function rc13Finite(v)
    local n=tonumber(v)
    if n and n==n and n>-math.huge and n<math.huge then return n end
    return nil
end
local function rc10Lower(v) return type(v)=="string" and string.lower(v) or "" end
local function rc10PlayerAlive(pid)
    local p=Players[pid];return p and p:IsLoggedIn() and p.data and p.data.stats and (tonumber(p.data.stats.healthCurrent) or 0)>0
end
local function rc10Cell(pid)
    local ok,v=pcall(tes3mp.GetCell,pid);if ok and type(v)=="string" and v~="" then return v end
    local p=Players[pid];return p and p.data and p.data.location and p.data.location.cell or nil
end
local function rc10PlayerPos(pid)
    local ok,x,y,z=pcall(function() return tes3mp.GetPosX(pid),tes3mp.GetPosY(pid),tes3mp.GetPosZ(pid) end)
    if not ok then return nil end;return tonumber(x),tonumber(y),tonumber(z)
end
local function rc10ObjectPos(d)
    if not d then return nil end;local l=d.location or d.position or {}
    local x=tonumber(l.posX or l.x or (l.pos and l.pos[1]));local y=tonumber(l.posY or l.y or (l.pos and l.pos[2]));local z=tonumber(l.posZ or l.z or (l.pos and l.pos[3]) or 0)
    return x,y,z
end
local function rc10Dist2(x1,y1,z1,x2,y2,z2)
    x1,y1,z1=rc13Finite(x1),rc13Finite(y1),rc13Finite(z1 or 0)
    x2,y2,z2=rc13Finite(x2),rc13Finite(y2),rc13Finite(z2 or 0)
    if not x1 or not y1 or not z1 or not x2 or not y2 or not z2 then return math.huge end
    local dx,dy,dz=x1-x2,y1-y2,z1-z2;return dx*dx+dy*dy+dz*dz
end
local function rc10MagicArmorActive(pid)
    local p=Players[pid]
    local state=p and p.data and p.data.btwWeaponMastery
    if not state or (tonumber(state.magicArmorUntil) or 0)<=os.time() then return end
    local c=btwSkills.GetCurrentClassId(pid)
    if c~=(state.magicArmorClass or 5) or (c~=2 and c~=5) then return end
    local n=c==2 and 18 or 12
    local level=nodeLevel(pid,c,n)
    if level>0 then return btwSkills.Effects.catalog[c][n],level end
end
function skill205.guardRank216(pid)
    return btwSkills.GetCurrentClassId(pid)==5 and nodeLevel(pid,5,5) or 0
end
function skill205.trapFactor216(pid,uid,actor,typed,assassin)
    local rank=pid~=nil and skill205.guardRank216(pid) or 0
    if rank>0 then
        return (100-8*rank)/(typed and (100-4*rank) or 100)
    end
    if not assassin then return 1 end
    local owner=pid
    if owner==nil and actor then owner=combatPerks68.OwnedActor216(uid,actor) end
    if owner~=nil and btwSkills.GetCurrentClassId(owner)==3 then
        return (100-5*nodeLevel(owner,3,7))/100
    end
    return 1
end
local function rc10DamagePlayer(pid,damage,isTrap,trapOwner)
    local p=Players[pid];damage=rc13Finite(damage);if not p or not damage or damage<=0 then return false end
    local hp=tonumber(p.data.stats and p.data.stats.healthCurrent)
    local ok,v=pcall(tes3mp.GetHealthCurrent,pid);if ok and tonumber(v) then hp=tonumber(v) end
    hp=rc13Finite(hp);if not hp or hp<=0 then return false end
    damage=damage*(isTrap and skill205.trapFactor216(pid,nil,nil,false,trapOwner~=nil) or 1-.04*skill205.guardRank216(pid))
    local ward,rank=rc10MagicArmorActive(pid)
    if ward and ward==btwSkills.Effects.catalog[2][18] then
        local mp=math.max(0,rc13Finite(p.data.stats.magickaCurrent) or 0)
        local ratio=ward.ratioLevels[rank]/100
        local absorbed=math.min(damage,mp/ratio)
        damage=damage-absorbed
        if absorbed>0 then
            mp=math.max(0,mp-absorbed*ratio)
            p.data.stats.magickaCurrent=mp
            tes3mp.SetMagickaCurrent(pid,mp)
        end
        if mp<=0.001 then p.data.btwWeaponMastery.magicArmorUntil=nil end
    end
    local loss=math.min(hp,damage)
    p.data.stats.healthCurrent=hp-loss
    tes3mp.SetHealthCurrent(pid,hp-loss);tes3mp.SendStatsDynamic(pid)
    return true,loss
end
local function rc10DamageActor(cellDescription,uniqueIndex,damage,sourcePid)
    local cell=LoadedCells[cellDescription];local d=cell and cell.data and cell.data.objectData and cell.data.objectData[uniqueIndex];local st=d and d.stats
    damage=rc13Finite(damage)
    local previousHealth=st and rc13Finite(st.healthCurrent)
    if not previousHealth or previousHealth<=0 or not damage or damage<=0 then return false end
    st.healthCurrent=math.max(0,previousHealth-damage)
    local auth=(cell.GetAuthority and cell:GetAuthority()) or sourcePid
    if not auth or not cell.LoadActorStatsDynamic then st.healthCurrent=previousHealth;return false end
    local ok=pcall(cell.LoadActorStatsDynamic,cell,auth,cell.data.objectData,{uniqueIndex})
    if not ok then st.healthCurrent=previousHealth;return false end
    -- CoreScripts 0.8.1 LoadActorStatsDynamic sends only to its attached pid.
    -- Reuse the built packet to update every visitor, including the authority.
    tes3mp.SendActorStatsDynamic(true,false)
    if cell.data.packets and cell.data.packets.statsDynamic then tableHelper.insertValueIfMissing(cell.data.packets.statsDynamic,uniqueIndex) end
    return true,previousHealth-st.healthCurrent
end
local function rc10DamageArea(cellDescription,x,y,z,radius,damage,sourcePid,excludePid,maxTargets)
    x,y,z=rc13Finite(x),rc13Finite(y),rc13Finite(z)
    radius,damage=rc13Finite(radius),rc13Finite(damage)
    if not x or not y or not z or not radius or radius<=0 or not damage or damage<=0 then return 0 end
    if maxTargets~=nil then
        maxTargets=rc13Finite(maxTargets)
        if not maxTargets or maxTargets<1 then return 0 end
        maxTargets=math.floor(maxTargets)
    else maxTargets=math.huge end
    local r2=radius*radius
    if not rc13Finite(r2) then return 0 end
    local loaded=LoadedCells[cellDescription]
    if loaded then
        if loaded.SaveActorPositions then loaded:SaveActorPositions() end
        if loaded.SaveActorStatsDynamic then loaded:SaveActorStatsDynamic() end
    end
    -- Mixed player/NPC ordering: closest first, stable identity tie-break.
    -- Select before damaging, so pairs() order never decides capped sweep hits.
    local targets={}
    for pid,p in pairs(Players) do
        if pid~=excludePid and p:IsLoggedIn() and rc10Cell(pid)==cellDescription and rc10PlayerAlive(pid) then
            local px,py,pz=rc10PlayerPos(pid);local distance=rc10Dist2(x,y,z,px,py,pz)
            if distance<=r2 then targets[#targets+1]={pid=pid,distance=distance,key="p:"..tostring(pid)} end
        end
    end
    if loaded and loaded.data and loaded.data.objectData then
        for uid,d in pairs(loaded.data.objectData) do
            local hp=d and d.stats and rc13Finite(d.stats.healthCurrent)
            if hp and hp>0 then
                local ax,ay,az=rc10ObjectPos(d);local distance=rc10Dist2(x,y,z,ax,ay,az)
                if distance<=r2 then targets[#targets+1]={uid=uid,distance=distance,key="a:"..tostring(uid)} end
            end
        end
    end
    table.sort(targets,function(a,b)
        if a.distance==b.distance then return a.key<b.key end
        return a.distance<b.distance
    end)
    local affected=0
    for _,target in ipairs(targets) do
        if affected>=maxTargets then break end
        local ok,loss
        if target.pid~=nil then
            ok,loss=rc10DamagePlayer(target.pid,damage,true,sourcePid)
        else
            local actor=loaded.data.objectData[target.uid]
            ok,loss=rc10DamageActor(cellDescription,target.uid,damage*skill205.trapFactor216(nil,target.uid,actor,false,sourcePid~=nil),sourcePid)
        end
        if ok then
            affected=affected+1
            if loss and sourcePid~=target.pid then skill205.restoreLife(sourcePid,loss) end
        end
    end
    return affected
end


local function rc10IsHammer(pid)
    local p=Players[pid];local w=p and p.data and p.data.equipment and p.data.equipment[enumerations.equipment.CARRIED_RIGHT]
    local id=rc10Lower(w and w.refId);if id=="" then return false end
    return id:find("hammer",1,true)~=nil or id:find("mace",1,true)~=nil or id:find("maul",1,true)~=nil or id:find("club",1,true)~=nil or id:find("blunt",1,true)~=nil or id:find("bs_w_order_mace1",1,true)~=nil
end
function BTWSmithVisualDelete(token)
    local q=rc10SmithVisualState[token];rc10SmithVisualState[token]=nil
    if q and q.cell and q.uid then pcall(logicHandler.DeleteObjectForEveryone,q.cell,q.uid) end
end
_G.BTWSmithVisualDelete=BTWSmithVisualDelete
-- Portable static record for the supplied MagicHands NIF (not an OpenMW Lua
-- script). Permanent records are sent by CoreScripts during player login.
local rc12ImpactRef="btw_combat_impact_v1"
local rc12ImpactWarned=false
local function rc12ImpactWarning(reason)
    if rc12ImpactWarned then return end
    rc12ImpactWarned=true
    if tes3mp.LogMessage then tes3mp.LogMessage(enumerations.log.WARN,"[BTW AoE] "..reason) end
end
customEventHooks.registerHandler("OnServerPostInit",function(eventStatus)
    if eventStatus and eventStatus.validDefaultHandler==false then return end
    local store=RecordStores["static"]
    if not store or not store.data or not store.data.permanentRecords then rc12ImpactWarning("static record store unavailable; particle pulse disabled");return end
    store.data.permanentRecords[rc12ImpactRef]={model="tpaa\\spellvfx.nif"}
    store:Save()
end)
local function rc10SmithVisual(pid,x,y,z)
    local cell=rc10Cell(pid);if not cell then return end
    local store=RecordStores["static"]
    if not store or not store.data or not store.data.permanentRecords or not store.data.permanentRecords[rc12ImpactRef] then rc12ImpactWarning("impact record missing; run server post-init before combat");return end
    if not x then x,y,z=rc10PlayerPos(pid) end
    if not x or not y or not z then return end
    local location={posX=x,posY=y,posZ=z+24,rotX=0,rotY=0,rotZ=tonumber(tes3mp.GetRotZ(pid)) or 0}
    -- ObjectSpawn is for actors; using it for a static adds a bogus actorList
    -- entry. A visual failure must never prevent the authoritative damage.
    local ok,uid=pcall(logicHandler.CreateObjectAtLocation,cell,location,
        {refId=rc12ImpactRef,count=1,charge=-1,enchantmentCharge=-1,soul=""},"place")
    if ok and uid then
        rc10SmithVisualSeq=rc10SmithVisualSeq+1;if rc10SmithVisualSeq>2000000000 then rc10SmithVisualSeq=1 end
        rc10SmithVisualState[rc10SmithVisualSeq]={cell=cell,uid=uid}
        deferred230("BTWSmithVisualDelete",900,"i",rc10SmithVisualSeq)
    else rc12ImpactWarning("ObjectPlace failed; damage remains active")
    end
end
function BTWSmithCooldownRelease(pid,token)
    if rc10SmithLast[pid]==token then rc10SmithLast[pid]=nil end
end
_G.BTWSmithCooldownRelease=BTWSmithCooldownRelease
local function rc10SmithStunPlayer(attackerPid,targetPid)
    local level=nodeLevel(attackerPid,6,12);if level>0 and rc10IsHammer(attackerPid) and math.random(100)<=math.min(100,10*level) then addEffectToPlayer(targetPid,spellBuilders.Bluntweapon(legacyTier(level))) end
end
local function rc10SmithStunActor(attackerPid,pid,cellDescription,uniqueIndex)
    local level=nodeLevel(attackerPid,6,12);if level>0 and rc10IsHammer(attackerPid) and math.random(100)<=math.min(100,10*level) then addEffectToActor(pid,cellDescription,uniqueIndex,spellBuilders.Bluntweapon(legacyTier(level))) end
end

local function rc10RemoveSpellEffect(pid,id)
    local p=Players[pid];if not p then return end
    local spells={[id]={{displayName=id,stackingState=false,effects={}}}}
    tes3mp.ClearSpellsActiveChanges(pid);tes3mp.SetSpellsActiveChangesAction(pid,enumerations.spellbook.REMOVE)
    p:SaveSpellsActive({spellsActive=spells,action=enumerations.spellbook.REMOVE});packetBuilder.AddPlayerSpellsActive(pid,spells,enumerations.spellbook.REMOVE);tes3mp.SendSpellsActiveChanges(pid,true)
end
local function rc10StealthPublish(pid)
    -- BTWSkills owns the complete global packet.  Calling its Spellforge-only
    -- sync keeps the regular skill UI nonce untouched and sends one compact
    -- state edge to this client only.
    if btwSkills and type(btwSkills.SyncSpellforge)=="function" and Players[pid] and Players[pid]:IsLoggedIn() then
        local ok,err=pcall(btwSkills.SyncSpellforge,pid,nil,0)
        if not ok and tes3mp.LogMessage then tes3mp.LogMessage(enumerations.log.ERROR,"[Stealth] state sync failed: "..tostring(err)) end
    end
end
local function rc10StealthRevisionNext(pid)
    local n=(tonumber(rc10StealthRevision[pid]) or 0)+1
    if n>RC10_STEALTH_MAX_SEQ then n=1 end
    rc10StealthRevision[pid]=n
    return n
end
local function rc10StealthRenewTokenNext(pid)
    local runtime=rawget(_G,"BTWTimerCompat230")
    local id=rc10StealthTimer230[pid]
    if id~=nil then
        if runtime then runtime.Retire(id) elseif tes3mp.StopTimer then pcall(tes3mp.StopTimer,id) end
        rc10StealthTimer230[pid]=nil
    end
    rc10StealthSerial230=rc10StealthSerial230%RC10_STEALTH_MAX_SEQ+1
    local n=rc10StealthSerial230
    rc10StealthRenewToken[pid]=n
    return n
end
local function rc10StealthSequenceValid(pid,sequence)
    sequence=tonumber(sequence)
    if not sequence or sequence~=math.floor(sequence) or sequence<1 or sequence>RC10_STEALTH_MAX_SEQ then return false end
    local last=tonumber(rc10StealthSequence[pid]) or 0
    if sequence<=last then return false end
    rc10StealthSequence[pid]=sequence
    return true
end
local rc10StealthClear
local function rc10StealthGrant(pid)
    local p=Players[pid];if not p or not p:IsLoggedIn() or not rc10StealthState[pid] then return false end
    local level=nodeLevel(pid,8,14);local cell=rc10Cell(pid)
    if level<=0 or not rc10PlayerAlive(pid) or not cell or cell=="" or rc10StealthCell[pid]~=cell then return false end
    local speed=5*math.min(10,level)
    local spells={[RC10_STEALTH_KEY]={{displayName="Мастер скрытности",stackingState=false,effects={{id=39,magnitude=1,duration=RC10_STEALTH_DURATION,timeLeft=RC10_STEALTH_DURATION,arg=-1},{id=79,magnitude=speed,duration=RC10_STEALTH_DURATION,timeLeft=RC10_STEALTH_DURATION,arg=4}}}}}
    addEffectToPlayer(pid,spells)
    return true
end
local function rc10StealthRenew(pid,token)
    if tonumber(token)~=(tonumber(rc10StealthRenewToken[pid]) or 0) then return end
    if not rc10StealthState[pid] then return end
    if not rc10StealthGrant(pid) then rc10StealthClear(pid,"lease-expired");return end
    rc10StealthTimer230[pid]=deferred230("BTWStealthRenew",RC10_STEALTH_RENEW_SECONDS*1000,"ii",pid,rc10StealthRenewToken[pid])
end
_G.BTWStealthRenew=rc10StealthRenew
local function rc10StealthSet(pid,on,sequence,reason,internal)
    local p=Players[pid]
    if not p or not p:IsLoggedIn() then return false,"offline" end
    on=on==true or tonumber(on)==1
    sequence=tonumber(sequence)
    if not internal and not rc10StealthSequenceValid(pid,sequence) then return false,"stale" end
    local level=nodeLevel(pid,8,14)
    if on and (level<=0 or not rc10PlayerAlive(pid)) then return false,"gate" end
    local cell=rc10Cell(pid)
    if on and (not cell or cell=="") then return false,"cell" end
    if on and rc10StealthState[pid] then
        -- Idempotent request: do not refresh the effect or send another ADD.
        return true,"already-active"
    end
    if not on and not rc10StealthState[pid] then
        return true,"already-clear"
    end
    if on then
        rc10StealthState[pid]=true;rc10StealthCell[pid]=cell;rc10StealthRenewTokenNext(pid);rc10StealthRevisionNext(pid)
        if not rc10StealthGrant(pid) then rc10StealthState[pid]=nil;rc10StealthCell[pid]=nil;rc10StealthRenewTokenNext(pid);return false,"grant-failed" end
        rc10StealthTimer230[pid]=deferred230("BTWStealthRenew",RC10_STEALTH_RENEW_SECONDS*1000,"ii",pid,rc10StealthRenewToken[pid])
        rc10StealthPublish(pid)
        return true,"entered"
    end
    rc10RemoveSpellEffect(pid,RC10_STEALTH_KEY)
    rc10StealthState[pid]=nil;rc10StealthCell[pid]=nil;rc10StealthRenewTokenNext(pid);rc10StealthRevisionNext(pid)
    rc10StealthPublish(pid)
    if reason and tes3mp.LogMessage then tes3mp.LogMessage(enumerations.log.INFO,"[Stealth] cleared pid="..tostring(pid).." reason="..tostring(reason)) end
    return true,"cleared"
end
rc10StealthClear=function(pid,reason)
    local p=Players[pid]
    if not p then
        rc10StealthState[pid]=nil;rc10StealthCell[pid]=nil;rc10StealthRenewTokenNext(pid);rc10StealthRevisionNext(pid);return false
    end
    if not p:IsLoggedIn() then
        -- During TES3MP disconnect ordering the Player object can still exist
        -- after IsLoggedIn() flips false.  Try one guarded REMOVE so the
        -- active effect cannot survive in a reused in-memory object.
        if rc10StealthState[pid] then pcall(rc10RemoveSpellEffect,pid,RC10_STEALTH_KEY) end
        rc10StealthState[pid]=nil;rc10StealthCell[pid]=nil;rc10StealthRenewTokenNext(pid);rc10StealthRevisionNext(pid);return false
    end
    return rc10StealthSet(pid,false,nil,reason,true)
end
_G.BTWStealthState=function(pid)
    return rc10StealthState[pid] and 1 or 0,tonumber(rc10StealthRevision[pid]) or 0,tonumber(rc10StealthSequence[pid]) or 0
end
customCommandHooks.registerCommand("btwstealth",function(pid,cmd)
    if type(cmd)~="table" or #cmd<3 or #cmd>5 then return end
    local state=tonumber(cmd[2]);local sequence=tonumber(cmd[3]);local reason=cmd[4] or "animation"
    if state~=0 and state~=1 then return end
    if not RC10_STEALTH_REASON[reason] then reason="client" end
    local ok,result=rc10StealthSet(pid,state==1,sequence,reason)
    -- A client can optimistically enable its local postfx before the server
    -- sees the command.  Return the authoritative clear state on rejection so
    -- a stale local filter cannot remain active after a failed gate/sequence.
    if not ok then rc10StealthPublish(pid) end
    if ok and (result=="already-active" or result=="already-clear") then rc10StealthPublish(pid) end
end)
customEventHooks.registerValidator("OnPlayerDeath",function(eventStatus,pid)
    rc10StealthClear(pid,"death")
    return eventStatus
end)
customEventHooks.registerHandler("OnPlayerCellChange",function(_,pid)
    -- A cell transition is not standing up. Move the existing lease to the new
    -- cell without removing/re-adding its effect or toggling the client filter.
    local cell=rc10Cell(pid)
    if rc10StealthState[pid] and rc10PlayerAlive(pid) and nodeLevel(pid,8,14)>0 and cell and cell~="" then
        rc10StealthCell[pid]=cell
    else rc10StealthClear(pid,"cell-change") end
end)
customEventHooks.registerHandler("OnPlayerAuthentified",function(_,pid)
    -- A reused pid starts a fresh monotonic command stream and cannot inherit
    -- the previous session's invisibility state or revision.
    rc10StealthRenewTokenNext(pid)
    rc10StealthState[pid]=nil;rc10StealthSequence[pid]=nil;rc10StealthRevision[pid]=nil;rc10StealthCell[pid]=nil;rc10StealthRenewToken[pid]=nil
end)

local function rc10CastMagicArmor(pid,c,d)
    local p=Players[pid]
    if not p or btwSkills.GetCurrentClassId(pid)~=c or (tonumber(p.data.stats and p.data.stats.healthCurrent) or 0)<=0 then return false end
    p.data.btwWeaponMastery=p.data.btwWeaponMastery or {}
    local state=p.data.btwWeaponMastery
    local now=os.time()
    if (state.magicArmorReady or 0)>now and c==2 then
        tes3mp.MessageBox(pid,-1,"Магический щит: ещё "..(state.magicArmorReady-now).." с.")
        return false
    end
    local prior,oldToggle,oldClass,oldReady=state.magicArmorUntil,state.magicArmor,state.magicArmorClass,state.magicArmorReady
    state.magicArmorUntil=now+d.duration;state.magicArmor=nil;state.magicArmorClass=c
    if c==2 then state.magicArmorReady=now+d.cooldown end
    local ok,saved=pcall(p.QuicksaveToDrive,p)
    if not ok or saved==false then
        state.magicArmorUntil=prior;state.magicArmor=oldToggle;state.magicArmorClass=oldClass;state.magicArmorReady=oldReady
        tes3mp.MessageBox(pid,-1,"Не удалось применить "..d.name..".")
        return false
    end
    tes3mp.MessageBox(pid,-1,d.name..": "..(c==2 and d.duration.." с." or "20 мин."))
    return true
end
local function rc10QueueMagicArmor(pid,damage)
    if not rc10MagicArmorActive(pid) or (tonumber(damage) or 0)<=0 then return end
    local q=rc10MagicArmorPending[pid] or {damage=0}
    q.damage=q.damage+(tonumber(damage) or 0);q.expires=os.time()+2;rc10MagicArmorPending[pid]=q
end

-- The ObjectHit packet and the following PlayerStatsDynamic packet are separate in
-- TES3MP.  Modify the authoritative dynamic-stat packet itself: this prevents the
-- protected damage from being saved as real health loss and avoids the old
-- damage-then-heal race that could still kill the player.
customEventHooks.registerValidator("OnPlayerStatsDynamic",function(eventStatus,pid,packet)
    -- Crouch stealth persists through damage; the client standing edge clears it.
    local q=rc10MagicArmorPending[pid]
    local d,level=rc10MagicArmorActive(pid)
    if not d or not packet or not packet.stats then return eventStatus end
    local now=os.time()
    if q and q.expires<now then rc10MagicArmorPending[pid]=nil;q=nil end
    local p=Players[pid]
    local st=packet.stats;local mp=math.max(0,tonumber(st.magickaCurrent) or 0)
    local oldHealth=tonumber(p.data.stats and p.data.stats.healthCurrent)
    local newHealth=tonumber(st.healthCurrent)
    if not oldHealth or not newHealth or newHealth>=oldHealth then return eventStatus end
    -- Existing defender armour reacts to accepted physical hits. Mage shield
    -- also catches reported health loss from magic while its ward is active.
    local damage=oldHealth-newHealth
    if d==btwSkills.Effects.catalog[5][12] then
        damage=math.min(damage,q and q.damage or 0)
    end
    if damage<=0 then return eventStatus end
    rc10MagicArmorPending[pid]=nil
    local ratio=d.ratioLevels[level]/100
    local absorb=math.min(damage,mp/ratio);local spent=absorb*ratio
    local party=_G.BTWTeamGroupMethods or package.loaded["custom.teamGroup"]
    local healthBonus=party and party.TemporaryHealthModifier and party.TemporaryHealthModifier(p.data.spellsActive,os.time()) or 0
    local hp=math.max(0,tonumber(st.healthCurrent) or 0)
    local maxhp=math.max(hp,(tonumber(st.healthBase) or hp)+healthBonus)
    st.healthCurrent=math.min(maxhp,hp+absorb);st.magickaCurrent=math.max(0,mp-spent)
    rc10MagicArmorCorrected[pid]=true
    if st.magickaCurrent<=0.001 and p then
        p.data.btwWeaponMastery=p.data.btwWeaponMastery or {};p.data.btwWeaponMastery.magicArmorUntil=nil
        rc10MagicArmorCorrected[pid]=d.name
    end
    return eventStatus
end)
customEventHooks.registerHandler("OnPlayerStatsDynamic",function(_,pid)
    local corrected=rc10MagicArmorCorrected[pid];if not corrected then return end
    rc10MagicArmorCorrected[pid]=nil
    local p=Players[pid];if p and p:IsLoggedIn() then p:LoadStatsDynamic();if type(corrected)=="string" then tes3mp.MessageBox(pid,-1,corrected..": запас магии исчерпан.") end end
end)

local critSoundAt101={}
local function critSound101(pid)
 local now=tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart()or os.time()*1000
 if critSoundAt101[pid]and now-critSoundAt101[pid]<150 then return end
 critSoundAt101[pid]=now;tes3mp.PlaySpeech(pid,"btw_skills/critical101.wav")
end
customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid)critSoundAt101[pid]=nil end)
local smith102=require("custom.btwSmithSlam102")
local function rc11TeamModule()
    if _G.BTWTeamGroupMethods then return _G.BTWTeamGroupMethods end
    if package and package.loaded then return package.loaded["custom.teamGroup"] or package.loaded["teamGroup"] end
end
skill205.leechNodes={}
for c,group in ipairs(btwSkills.Effects.catalog) do
    for n,d in ipairs(group) do
        if d.leechHealth or d.leechMagicka then skill205.leechNodes[c]=n;break end
    end
end
function skill205.leechRank(pid)
    local c=btwSkills.GetCurrentClassId(pid)
    local n=skill205.leechNodes[c]
    return n and nodeLevel(pid,c,n) or 0,n and btwSkills.Effects.catalog[c][n]
end
function skill205.isVampire(p)
    local function hasEffect(effects)
        for _,e in pairs(effects or {}) do if tonumber(e.id or e.effectId)==133 and (tonumber(e.magnitude or e.magnitudeMin) or 0)>0 then return true end end
        return false
    end
    local store=RecordStores and RecordStores.spell
    local data=store and store.data
    for _,entry in pairs(p.data.spellbook or {}) do
        local id=type(entry)=="table" and (entry.spellId or entry.refId or entry.id) or entry
        if type(id)=="string" then
            id=id:lower()
            if id=="vampire attributes" then return true end
            local record=data and ((data.permanentRecords or {})[id] or (data.generatedRecords or {})[id])
            if record and record.subtype==1 and hasEffect(record.effects) then return true end
        end
    end
    return false
end
function skill205.restoreLife(pid,damage)
    local level,d=skill205.leechRank(pid)
    if level<=0 or damage<=0 or not rc10PlayerAlive(pid) then return end
    local amount=damage*level*(skill205.isVampire(Players[pid]) and .02 or .01)
    local effects={}
    if d.leechHealth then effects[#effects+1]={id=75,magnitude=amount,duration=1,timeLeft=1,arg=-1} end
    if d.leechMagicka then effects[#effects+1]={id=76,magnitude=amount,duration=1,timeLeft=1,arg=-1} end
    addEffectToPlayer(pid,{Class_BTWLifesteal={{displayName=d.name,stackingState=true,effects=effects}}})
end
function skill205.trapDamage(pid,damage,owner)
    if not pid then return damage end
    local factor=1+.05*nodeLevel(pid,8,10)
    local agility=math.floor(getEffectiveAttribute(Players[pid],"Agility")/100)
    factor=factor*(1+.01*agility*nodeLevel(pid,8,4))
    local rank=nodeLevel(pid,8,9)
    local stats=owner and owner.stats
    if rank>0 and stats then
        local hp,max=rc13Finite(stats.healthCurrent),rc13Finite(stats.healthBase)
        if hp and hp>0 and max then
            local party=rc11TeamModule()
            if party and party.TemporaryHealthModifier then
                max=max+party.TemporaryHealthModifier(owner.spellsActive,os.time())
            end
            if hp<.5*max then factor=factor*(1.25+2*(rank-1)/9) end
        end
    end
    return damage*factor*(1+.01*combatPerks68.SpiritBonus(pid))
end
function skill205.trapLeech(pid,damage,health)
    if pid and health and health>0 then skill205.restoreLife(pid,math.min(damage,health)) end
end
local traps96=require("custom.btwTraps96").Install({
 actorSlow=function(...) skill205.gladiatorSlow.ActorCast(...) end,
 tierLevel=smith102.TierLevel,
 authority=function(name)local c=LoadedCells[name];return c and(c.GetAuthority and c:GetAuthority()or c.authority)end,
 critical101=combatPerks68.Roll101,
 flush101=function()require("custom.btwSkillFx101").Flush()end,
 noticePlayer101=function(target,pid)require("custom.btwSkillFx101").CriticalPlayer(target,true);critSound101(pid)end,
 damagePlayer101=function(target,damage,pid,kind,token)
  local player=Players[target]
  local stats=player and player.data.stats
  local health=stats and rc13Finite(stats.healthCurrent)
  damage=skill205.trapDamage(pid,damage,player and player.data)
  if kind==1 then
   local applied,loss=rc10DamagePlayer(target,damage,true,pid)
   if applied and loss>0 then skill205.trapLeech(pid,loss,health) end
   return applied
  end
  local finalFactor=1-.04*skill205.guardRank216(target)
  damage=damage*skill205.trapFactor216(target,nil,nil,true,pid~=nil)
  addEffectToPlayer(target,{["btw_trap96_"..tostring(token)]={{displayName=kind==2 and "Огненная ловушка"or "Ядовитая ловушка",stackingState=false,effects={{id=kind==2 and 14 or 27,magnitude=damage,duration=1,timeLeft=1,arg=-1}}}}})
  skill205.trapLeech(pid,damage*finalFactor,health)
  return true
 end,
 notice101=function(cell,uid,pid)require("custom.btwSkillFx101").CriticalActor(cell,uid,true);critSound101(pid)end,
 class=btwSkills.GetCurrentClassId,level=nodeLevel,alive=rc10PlayerAlive,
 cell=rc10Cell,pos=rc10PlayerPos,objPos=rc10ObjectPos,
 unlock=btwSkills.GetWeaponUnlockState,allowOffhand=btwSkills.CanUseOffhandWeapon,
 strength=function(p)return getEffectiveAttribute(p,"Strength")end,
 damage=function(cell,uid,damage,pid,kind,token)
  local c=LoadedCells[cell]
  local object=c and c.data and c.data.objectData[uid]
  local stats=object and object.stats
  local health=stats and rc13Finite(stats.healthCurrent)
  damage=skill205.trapDamage(pid,damage,object)*skill205.trapFactor216(nil,uid,object,false,pid~=nil)
  if kind==1 then
   local applied=rc10DamageActor(cell,uid,damage,pid)
   if applied then skill205.trapLeech(pid,damage,health) end
   return applied
  end
  -- A one-second native FireDamage/Poison pulse. Do not also subtract health:
  -- the actual authority applies the typed effect and returns dynamic stats.
  local spell="btw_trap96_"..tostring(token)
  addEffectToActor(pid,cell,uid,{[spell]={{displayName=kind==2 and "Огненная ловушка" or "Ядовитая ловушка",stackingState=false,effects={{id=kind==2 and 14 or 27,magnitude=damage,duration=1,timeLeft=1,arg=-1}}}}})
  skill205.trapLeech(pid,damage,health)
  return true
 end,
})
-- Use the same reaction for player and actor hits. Only the attacker receives the burst.
function spellBuilders.CadaverHit215(owner,incoming,cell,sourcePid)
    if incoming.hit.block or (tonumber(incoming.hit.damage) or 0)<=0 or not rc10PlayerAlive(owner) then return false end
    local rank=nodeLevel(owner,3,15)
    if rank<=0 then return false end
    local conjuration=getEffectiveSkill(Players[owner],"Conjuration")
    if conjuration<500 then return false end
    local attacker,uid=incoming.hittingPid,incoming.hittingUniqueIndex
    local ax,ay,az
    if attacker~=nil then
        if attacker~=sourcePid or not rc10PlayerAlive(attacker) or traps96.Allies(owner,attacker) or rc10Cell(attacker)~=cell then return false end
        ax,ay,az=rc10PlayerPos(attacker)
    else
        local loaded=LoadedCells[cell]
        if not loaded or (sourcePid~=owner and (not loaded.GetAuthority or loaded:GetAuthority()~=sourcePid)) then return false end
        local actor=loaded.data and loaded.data.objectData and loaded.data.objectData[uid]
        if not actor or recordKey(actor.refId)~=recordKey(incoming.hittingRefId)
            or not actor.stats or (tonumber(actor.stats.healthCurrent) or 0)<=0 then return false end
        local summoner=actor.summon and actor.summon.summoner
        if summoner and summoner.playerName then
            for pid,player in pairs(Players) do
                if player.accountName==summoner.playerName and traps96.Allies(owner,pid) then return false end
            end
        end
        ax,ay,az=rc10ObjectPos(actor)
    end
    if rc10Cell(owner)~=cell or math.random(100)>conjuration/30 then return false end
    addEffectToPlayer(owner,spellBuilders.SummonExplosion(legacyTier(rank)))
    local x,y,z=rc10PlayerPos(owner)
    local d=btwSkills.Effects.catalog[3][15]
    if rc10Dist2(x,y,z,ax,ay,az)<=d.explosionRadius^2 then
        local damage=d.explosionLevels[rank]
        local applied,loss
        if attacker~=nil then applied,loss=rc10DamagePlayer(attacker,damage)
        else applied,loss=rc10DamageActor(cell,uid,damage,sourcePid) end
        if applied and loss then skill205.restoreLife(owner,loss) end
    end
    return true
end

smith102.Install({
 class=btwSkills.GetCurrentClassId,level=nodeLevel,alive=rc10PlayerAlive,
 cell=rc10Cell,pos=rc10PlayerPos,objPos=rc10ObjectPos,unlock=btwSkills.GetWeaponUnlockState,
 strength=function(p)return getEffectiveAttribute(p,"Strength")end,
 allies=function(a,b)return traps96.Allies(a,b)end,critical=combatPerks68.Roll101,
 authority=function(name)local c=LoadedCells[name];return c and(c.GetAuthority and c:GetAuthority()or c.authority)end,
})

function BTWTrapPulse(token)
    local q=rc10TrapState[token];if not q then return end;local p=Players[q.pid]
    if not p or p.accountName~=q.account then rc10TrapState[token]=nil;return end
    q.pulse=q.pulse+1;local base=math.floor(q.total/3);local rem=q.total-base*3;local damage=base+(q.pulse<=rem and 1 or 0)
    if damage>0 then rc10DamageArea(q.cell,q.x,q.y,q.z,q.radius,damage,q.pid,nil) end
    if q.pulse>=3 then
        if q.uid then pcall(logicHandler.DeleteObjectForEveryone,q.cell,q.uid) end;rc10TrapState[token]=nil
    else deferred230("BTWTrapPulse",1000,"i",token) end
end
_G.BTWTrapPulse=BTWTrapPulse

local function rc10RepairNearby(pid,level)
    local cell=rc10Cell(pid);local x,y,z=rc10PlayerPos(pid);if not cell or not x then return false,"Не удалось определить положение кузнеца." end
    local radius=200+50*level;local r2=radius*radius;local count=0
    for other,p in pairs(Players) do
        if p:IsLoggedIn() and rc10Cell(other)==cell and rc10PlayerAlive(other) then
            local ox,oy,oz=rc10PlayerPos(other)
            if rc10Dist2(x,y,z,ox,oy,oz)<=r2 then
                local refs={};for _,it in pairs(p.data.equipment or {}) do if it and it.refId and it.refId~="" then it.charge=-1;refs[rc10Lower(it.refId)]=true end end
                for _,it in ipairs(p.data.inventory or {}) do if it and refs[rc10Lower(it.refId)] then it.charge=-1 end end
                p:QuicksaveToDrive();p:LoadEquipment();p:LoadInventory();count=count+1
            end
        end
    end
    return true,"Полевой ремонт завершён. Починено игроков: "..count..". Радиус: "..radius.."."
end

local balanceSeen116={}
local function rc10RunBalance(pid,classId)
    local p=Players[pid]
    if not p or not rc10PlayerAlive(pid) then return false end
    local nodes={6,19,18,16,13,27,27,16,15}
    local n=nodes[classId]
    local gain=0
    if n and nodeLevel(pid,classId,n)>0 then
        local draw=tes3mp.GetDrawState(pid)
        local skill=0
        if draw==2 or (draw==1 and classId==2) then
            for _,school in ipairs({"Destruction","Restoration","Alteration","Illusion","Conjuration","Mysticism"}) do
                skill=math.max(skill,getEffectiveSkill(p,school))
            end
        elseif draw==1 then
            local right=p.data.equipment and p.data.equipment[enumerations.equipment.CARRIED_RIGHT]
            local kind=right and itemType("weapon",right.refId)
            if kind and kind<=11 then
                local skills={"ShortBlade","LongBlade","LongBlade","Bluntweapon","Bluntweapon","Bluntweapon",
                    "Spear","Axe","Axe","Marksman","Marksman","Marksman"}
                skill=getEffectiveSkill(p,skills[kind+1])
            end
        end
        gain=math.min(100000,math.floor(skill/(classId==2 and 3 or 2)))
    end
    local previous=balanceSeen116[pid]
    local now=os.time()
    if previous and previous.player~=p then previous=nil end
    if gain==0 and not previous and not (p.data.spellsActive or {}).Class_BTWBalance215 then return false end
    if previous and previous.class==classId and previous.gain==gain and (gain==0 or previous.refresh>now) then return gain>0 end
    local duration=gain>0 and 45 or 1
    addEffectToPlayer(pid,{Class_BTWBalance215={{displayName="Баланс боя",stackingState=false,effects={{
        id=classId==2 and 76 or 79,magnitude=gain,duration=duration,timeLeft=duration,arg=classId==2 and -1 or 0
    }}}}})
    balanceSeen116[pid]={player=p,class=classId,gain=gain,refresh=now+30}
    return gain>0
end
btwSkills.PassivesChanged116=function(pid) rc10RunBalance(pid,btwSkills.GetCurrentClassId(pid)) end
customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid)balanceSeen116[pid]=nil end)
customEventHooks.registerHandler("OnPlayerAuthentified",function(_,pid)
    local class=btwSkills.GetCurrentClassId(pid)
    local old=({[4]={"warrior",16},[5]={"guardian",13},[8]={"assassin",16},[9]={"alchemist",15}})[class]
    if old and nodeLevel(pid,class,old[2])>0 then
        logicHandler.RunConsoleCommandOnPlayer(pid,"stopscript Class_balance_"..old[1],false)
    end
    btwSkills.PassivesChanged116(pid)
end)

local function rc12CommandSkill(pid,level,d)
    local command=d and d.command
    if not command then return false end
    local ok,left=rc9Cooldown(pid,d.id,d.cooldown or 12)
    if not ok then tes3mp.MessageBox(pid,-1,"Перезарядка: "..left.." с.");return true end
    if command=="follow" or command=="hold" or command=="attack" then
        -- All summon orders share ownership/party/death validation with RMB.
        if necromancerControl and necromancerControl.LegacyOrder then
            necromancerControl.LegacyOrder(pid,command)
        else
            tes3mp.MessageBox(pid,-1,"Управление призывами недоступно: обновите серверный модуль.")
        end
        return true
    end
    if command=="blink" then
        local x,y,z=rc10PlayerPos(pid);if not x then return true end
        local rz=tonumber(tes3mp.GetRotZ(pid)) or 0;local distance=45+8*level
        tes3mp.SetPos(pid,x-math.sin(rz)*distance,y+math.cos(rz)*distance,z);tes3mp.SendPos(pid)
        tes3mp.MessageBox(pid,-1,"Рывок выполнен без кадровой рассылки координат.");return true
    end
    return false
end

local function rc10CastBookSkill(pid,classId,nodeId,level)
    local d=btwSkills.Effects.catalog[classId] and btwSkills.Effects.catalog[classId][nodeId]
    if not d or d.disabled then return false end
    if classId==6 and d.smithSlam102 then return false end
    -- Book and GUI share the validated executor and its cooldown.
    if (classId==1 and (nodeId==11 or nodeId==12)) or d.gladiatorSlow then
        local ok,msg=btwSkills.ActivateExternalSkill(pid,classId,nodeId,level,d)
        if msg then tes3mp.MessageBox(pid,-1,msg)end
        return ok
    end
    if d and d.summon75 then local ok,msg=necro75.Cast(pid,d.summon75);tes3mp.MessageBox(pid,-1,msg);return ok end
    if d.ammo215 then
        if btwSkills.GetCurrentClassId(pid)~=7 then return false end
        local ok,left=rc9Cooldown(pid,d.id,d.cooldown)
        if not ok then tes3mp.MessageBox(pid,-1,"Перезарядка: "..left.." с.");return false end
        return GiveAmmunition(pid,legacyTier(level),level)==true
    end
    if d and d.reanimate73 then local ok,msg=reanimate73.Cast(pid);tes3mp.MessageBox(pid,-1,msg);return ok end
    if rc12CommandSkill(pid,level,d) then return true end
    if (classId==5 and nodeId==12) or (classId==2 and nodeId==18) then return rc10CastMagicArmor(pid,classId,d) end
    if classId==6 and nodeId==15 then
        local ok,left=rc9Cooldown(pid,"btw_repair",30);if not ok then tes3mp.MessageBox(pid,-1,"Полевой ремонт: ещё "..left.." с.");return true end
        local ok2,msg=rc10RepairNearby(pid,level);tes3mp.MessageBox(pid,-1,msg);return ok2
    end
    if classId==8 and (nodeId==8 or nodeId==11 or nodeId==13) then
        local kind=nodeId==8 and 1 or nodeId==11 and 2 or 3
        local ok,msg=traps96.Cast(pid,kind,level);tes3mp.MessageBox(pid,-1,msg);return ok
    end
    if (classId==4 and nodeId==16) or (classId==5 and nodeId==13) or (classId==8 and nodeId==16) or (classId==9 and nodeId==15) then
        rc10RunBalance(pid,classId);tes3mp.MessageBox(pid,-1,"Баланс боя активирован.");return true
    end
    return false
end


-- ============================================================
-- RC11 SPELLBOOK / PARTY AURAS
-- Every learned node has a spellbook entry.  Only d.bookCast/d.projectile skills
-- have gameplay on cast; passive entries remain harmless informational spells.
-- ============================================================
local function rc11ValueAt(t,level,default)
    if type(t)=="table" then return tonumber(t[level]) or default end
    return tonumber(t) or default
end
local function rc11PartyNames(pid)
    local out={};local p=Players[pid];if p and p.accountName then out[rc10Lower(p.accountName)]=true end
    local m=rc11TeamModule();if m and type(m.getGroupData)=="function" then
        local ok,g=pcall(m.getGroupData,pid);if ok and type(g)=="table" then for name,present in pairs(g) do if present then out[rc10Lower(name)]=true end end end
    end
    return out
end
local function rc11NearbyPlayers(pid,radius,partyOnly,adjacentExteriors)
    local out={};local cell=rc10Cell(pid);local x,y,z=rc10PlayerPos(pid);if not cell or not x then return out end
    local r2=(tonumber(radius) or 1000)^2;local allowed=partyOnly and rc11PartyNames(pid) or nil
    local exterior=adjacentExteriors and cell:match("^%-?%d+,%s*%-?%d+$")
    for other,p in pairs(Players) do
        if rc10PlayerAlive(other) and (not allowed or allowed[rc10Lower(p.accountName)]) then
            local otherCell=rc10Cell(other)
            if otherCell==cell or (exterior and otherCell and otherCell:match("^%-?%d+,%s*%-?%d+$")) then
                local ox,oy,oz=rc10PlayerPos(other)
                if rc10Dist2(x,y,z,ox,oy,oz)<=r2 then out[#out+1]=other end
            end
        end
    end
    return out
end
skill205.gladiatorSlow = require("custom.btwGladiatorSlow").Install({
    alive = rc10PlayerAlive, class = btwSkills.GetCurrentClassId,
    cell = rc10Cell, pos = rc10PlayerPos, objectPos = rc10ObjectPos, distance2 = rc10Dist2,
    cooldown = rc9Cooldown, nearbyPlayers = rc11NearbyPlayers,
    allies = traps96.Allies, actorOwner = combatPerks68.OwnedActor216, tierLevel = smith102.TierLevel,
    grouped = function(pid)
        local own = rc10Lower(Players[pid].accountName)
        for name in pairs(rc11PartyNames(pid)) do
            if name ~= own then return true end
        end
        return false
    end
})
local function rc11AllPartyPlayers(pid)
    local allowed=rc11PartyNames(pid)
    local targets={}
    for target,p in pairs(Players) do
        if (target==pid or allowed[rc10Lower(p.accountName)]) and rc10PlayerAlive(target) then
            targets[#targets+1]=target
        end
    end
    return targets
end
-- ESM::MagicEffect::HardcodedFlags (Harmful, TES3MP 0.8.1).
local harmful205={[7]=true,[45]=true,[46]=true,[47]=true,[48]=true,[58]=true,[101]=true}
for id=14,38 do harmful205[id]=true end
for id=85,89 do harmful205[id]=true end
local function cleanseParty205(pid)
    local active=Players[pid].data.spellsActive or {}
    local retained,changed,now={},false,os.time()
    for id,instances in pairs(active) do
        for _,instance in pairs(instances) do
            local effects=instance.effects or {}
            local corprus=false
            for _,effect in pairs(effects) do if effect.id==132 then corprus=true;break end end
            local copy=tableHelper.deepCopy(instance)
            local elapsed=math.max(0,now-(tonumber(instance.startTime) or now))
            copy.effects={}
            for _,effect in pairs(effects) do
                local duration=tonumber(effect.duration) or 0
                local left=(tonumber(effect.timeLeft) or duration)-elapsed
                if not corprus and duration>0 and harmful205[effect.id] then
                    changed=true
                elseif duration<=0 or left>0 then
                    local e=tableHelper.deepCopy(effect)
                    if duration>0 then e.timeLeft=left end
                    copy.effects[#copy.effects+1]=e
                end
            end
            if #copy.effects>0 then
                retained[id]=retained[id] or {}
                retained[id][#retained[id]+1]=copy
            end
        end
    end
    if changed then
        local action=enumerations.spellbook.SET
        tes3mp.ClearSpellsActiveChanges(pid);tes3mp.SetSpellsActiveChangesAction(pid,action)
        Players[pid]:SaveSpellsActive({spellsActive=retained,action=action})
        packetBuilder.AddPlayerSpellsActive(pid,retained,action)
        tes3mp.SendSpellsActiveChanges(pid,true)
    end
end
local function rc11BuffPayload(kind,level,d)
    local mag=math.max(0,math.floor(rc11ValueAt(d.levels,level,0)+0.5));local dur=math.max(1,math.floor(tonumber(d.duration) or 1200));local e={}
    if kind=="guardian_shield" then e={{id=3,magnitude=mag,duration=dur,timeLeft=dur,arg=-1}}
    elseif kind=="warrior_regen" then e={{id=75,magnitude=mag,duration=dur,timeLeft=dur,arg=-1}}
    elseif kind=="smith_strength" then e={{id=79,magnitude=mag,duration=dur,timeLeft=dur,arg=0}}
    elseif kind=="assassin_agility" then e={{id=79,magnitude=mag,duration=dur,timeLeft=dur,arg=3}}
    elseif kind=="archer_luck" then e={{id=79,magnitude=mag,duration=dur,timeLeft=dur,arg=7}}
    elseif kind=="healer_elements" then e={{id=90,magnitude=mag,duration=dur,timeLeft=dur,arg=-1},{id=91,magnitude=mag,duration=dur,timeLeft=dur,arg=-1},{id=92,magnitude=mag,duration=dur,timeLeft=dur,arg=-1}}
    elseif kind=="healer_speed" then e={{id=79,magnitude=mag,duration=dur,timeLeft=dur,arg=4}}
    elseif kind=="healer_life" then
        e={{id=80,magnitude=mag,duration=dur,timeLeft=dur,arg=-1},
           {id=75,magnitude=d.healLevels[level],duration=1,timeLeft=1,arg=-1}}
    elseif kind=="healer_confession" then
        for _,id in ipairs({75,76,77}) do e[#e+1]={id=id,magnitude=mag,duration=dur,timeLeft=dur,arg=-1} end
    elseif kind=="healer_vigor" then
        e={{id=76,magnitude=d.magickaLevels[level],duration=1,timeLeft=1,arg=-1},
           {id=77,magnitude=mag,duration=1,timeLeft=1,arg=-1}}
    elseif kind=="healer_cleanse" then
        for _,id in ipairs({69,70,72,73}) do
            e[#e+1]={id=id,magnitude=1,duration=1,timeLeft=1,arg=-1}
        end
    elseif kind=="healer_spirit" then
        -- The combat profile carries the actual damage modifier.
        e={{id=75,magnitude=0,duration=dur,timeLeft=dur,arg=-1}}
    else return nil,0,dur end
    return e,mag,dur
end
local function rc11CastGroupBuff(pid,c,n,level,d)
    if d.allParty and (btwSkills.GetCurrentClassId(pid)~=c or not rc10PlayerAlive(pid)) then return false end
    if d.activationLevel and level<d.activationLevel then return false,"Очищение действует со II ранга." end
    local effects,mag,dur=rc11BuffPayload(d.groupBuff,level,d);if not effects then return false,"Неизвестная групповая техника." end
    local cooldown=rc11ValueAt(d.cooldownLevels,level,d.cooldown or 30)
    local ok,left=rc9Cooldown(pid,d.id,cooldown);if not ok then return false,"Перезарядка: "..left.." с." end
    if d.groupBuff=="healer_life" or d.groupBuff=="healer_confession" then
        local critical=combatPerks68.Roll101(pid)
        for _,effect in ipairs(effects) do if effect.id==75 then effect.magnitude=effect.magnitude*critical end end
    end
    local targets=d.allParty and rc11AllPartyPlayers(pid) or rc11NearbyPlayers(pid,tonumber(d.radius) or 1000,d.partyOnly==true)
    local count=0
    local spellKey="Class_RC11_"..tostring(d.groupBuff)
    for _,targetPid in ipairs(targets) do
        if d.groupBuff=="healer_cleanse" then cleanseParty205(targetPid) end
        if d.groupBuff~="healer_spirit" or combatPerks68.GrantSpirit(targetPid,mag,dur) then
            local targetEffects=d.allParty and tableHelper.deepCopy(effects) or effects
            addEffectToPlayer(targetPid,{[spellKey]={{displayName=d.name,stackingState=false,effects=targetEffects}}})
            count=count+1
        end
    end
    if d.allParty then return true,d.name.." · целей "..count end
    return true,d.name..": сила "..mag..", длительность "..math.floor(dur/60).." мин., целей "..count.."."
end
local function rc11CastLearnedSpell(pid,c,n,level)
    local d=btwSkills.Effects.catalog[c] and btwSkills.Effects.catalog[c][n];if not d then return false end
    if d.projectile then return false end -- real target spell is already resolved by the engine/projectile path
    if d.groupBuff then
        local ok,msg=rc11CastGroupBuff(pid,c,n,level,d);if msg then tes3mp.MessageBox(pid,-1,msg) end;return ok
    end
    if d.active and not d.mechanicOnly then
        local ok,msg=btwSkills.Effects.Activate(pid,c,n,btwSkills);if msg then tes3mp.MessageBox(pid,-1,msg) end;return ok
    end
    if d.mechanicOnly and (d.active or d.bookCast) then return rc10CastBookSkill(pid,c,n,level) end
    return false
end

local function rc10AddOneItem(pid,item)
    local p=Players[pid];if not p or not item or not item.refId then return end
    local copy={refId=item.refId,count=1,charge=item.charge or -1,enchantmentCharge=item.enchantmentCharge or -1,soul=item.soul or ""};p.data.inventory=p.data.inventory or {};table.insert(p.data.inventory,copy);p:QuicksaveToDrive();if p.LoadItemChanges then p:LoadItemChanges({copy},enumerations.inventory.ADD) else p:LoadInventory() end
end
--118: REMOVE also means sale/transfer. A potion refund needs the accepted
--ItemUse acknowledgement, followed by exactly one accepted matching debit.
local function samePotion118(a,b)
    return type(a)=="table" and type(b)=="table" and type(a.refId)=="string" and type(b.refId)=="string"
        and a.refId:lower()==b.refId:lower() and (a.charge or -1)==(b.charge or -1)
        and (a.enchantmentCharge or -1)==(b.enchantmentCharge or -1) and (a.soul or ""):lower()==(b.soul or ""):lower()
end
local potion205={leases=setmetatable({},{__mode="k"})}
function potion205.pending(pid,p)
    local queue=rc10PotionPending[pid] or {}
    local now=os.time()
    for i=#queue,1,-1 do
        if queue[i].player~=p or queue[i].expires<now then table.remove(queue,i) end
    end
    rc10PotionPending[pid]=queue
    return queue
end
function potion205.refund(pid,entry)
    if entry.refunded or entry.refundRank<=0 then return end
    entry.refunded=true
    local rank=math.min(entry.refundRank,nodeLevel(pid,9,16))
    if rank>0 and math.random(100)<=10*rank then
        rc10AddOneItem(pid,entry.item)
        tes3mp.MessageBox(pid,-1,"Бережливый алхимик: зелье не израсходовано.")
    end
end
-- NoMagnitude effects change duration when the strength of a potion changes.
local fixedPotion205={[0]=true,[2]=true,[39]=true,[45]=true,[46]=true,[58]=true,[60]=true,[61]=true,[62]=true,[63]=true}
for id=69,73 do fixedPotion205[id]=true end
for id=102,116 do fixedPotion205[id]=true end
for id=120,142 do if id~=135 then fixedPotion205[id]=true end end
function potion205.scaled(effects,factor,supplement)
    local result={}
    for _,e in ipairs(effects) do
        local fixed=fixedPotion205[e.id]
        local duration,timeLeft,amount=e.duration,e.timeLeft,e.magnitude
        if fixed then
            local f=supplement and (1+factor) or factor
            duration=math.max(.1,duration*f);timeLeft=math.max(.1,timeLeft*f)
            amount=math.max(1,amount)
        else
            amount=amount*factor
        end
        if amount>0 then
            result[#result+1]={id=e.id,arg=e.arg,magnitude=amount,duration=duration,timeLeft=timeLeft}
        end
    end
    return result
end
function potion205.lease(pid,p,duration)
    local party=rc11TeamModule()
    local group=party and party.getGroupData and party.getGroupData(pid)
    local key=type(group)=="table" and next(group) and group or p
    local now=os.time()
    local active=potion205.leases[key] or {}
    for i=#active,1,-1 do if active[i]<=now then table.remove(active,i) end end
    if #active>=20 then return false end
    active[#active+1]=now+duration
    potion205.leases[key]=active
    return true
end
function potion205.finish(pid,queue,index,entry)
    if not entry.debited or not entry.effects then return end
    table.remove(queue,index)
    local p=entry.player
    if btwSkills.GetCurrentClassId(pid)~=9 or not rc10PlayerAlive(pid) then return end
    potion205.refund(pid,entry)
    local catalyst=math.min(entry.catalyst,nodeLevel(pid,9,20))
    local shareRank=math.min(entry.share,nodeLevel(pid,9,9))
    local share=shareRank*.1
    local bonus=math.floor(math.max(0,getEffectiveSkill(p,"Alchemy"))/100)*catalyst*.01
    local function deliver(target,effects)
        if #effects>0 then
            addEffectToPlayer(target,{Class_BTWPotion={{displayName=entry.name,stackingState=true,effects=effects}}})
        end
    end
    local duration=60*shareRank
    if shareRank==0 or potion205.lease(pid,p,duration) then
        if bonus>0 then deliver(pid,potion205.scaled(entry.effects,bonus,true)) end
        if share>0 then
            local shared=potion205.scaled(entry.effects,share*(1+bonus),false)
            for _,e in ipairs(shared) do
                if e.duration>1 then e.duration=duration;e.timeLeft=duration end
            end
            for _,target in ipairs(rc11NearbyPlayers(pid,1000,true,true)) do
                if target~=pid then deliver(target,shared) end
            end
        end
    end
    if not entry.kind then btwSkills.NotifyConsumption(pid,entry.item.refId,"potion") end
end
function potion205.matchesRecord(definition,id,arg,magnitude,duration,used)
    if type(definition)~="table" then return true end
    for idx,rule in ipairs(definition) do
        if not used[idx] and rule.id==id and (rule.rangeType or 0)==0 then
            local skill,attribute=tonumber(rule.skill) or -1,tonumber(rule.attribute) or -1
            local expectedArg=skill>=0 and skill or attribute
            local limit=math.max(1,tonumber(rule.magnitudeMax) or 0)
            if arg==expectedArg and magnitude<=limit+.01 and duration<=math.max(1,tonumber(rule.duration) or 0)+.01 then
                used[idx]=true
                return true
            end
        end
    end
    return false
end
function potion205.receive(pid,packet)
    if not rc10PotionPending[pid] or type(packet.spellsActive)~="table" then return end
    local p=Players[pid]
    if not p or not p:IsLoggedIn() then return end
    local queue=potion205.pending(pid,p)
    for id,instances in pairs(packet.spellsActive) do
        if type(id)=="string" and type(instances)=="table" then
            for _,instance in pairs(instances) do
                local source=type(instance)=="table" and instance.caster
                if type(instance)=="table" and instance.stackingState==true and type(instance.effects)=="table"
                    and (not source or (type(source)=="table" and tonumber(source.pid)==pid and source.playerName==p.accountName)) then
                    for index,entry in ipairs(queue) do
                        if not entry.effects and recordKey(id)==recordKey(entry.item.refId) then
                            local effects,used={},{}
                            for _,e in pairs(instance.effects) do
                                if type(e)~="table" or #effects>=64 then return end
                                local effect,mag=rc13Finite(e.id),rc13Finite(e.magnitude)
                                local duration,left=rc13Finite(e.duration),rc13Finite(e.timeLeft)
                                local arg=rc13Finite(e.arg or -1)
                                if not effect or effect%1~=0 or effect<0 or effect>142 or not mag or mag<0 or not duration or duration<0
                                    or not left or left<0 or left>duration+.01 or not arg or arg%1~=0 or arg< -1 or arg>26
                                    or not potion205.matchesRecord(entry.definition,effect,arg,mag,duration,used) then return end
                                effects[#effects+1]={id=effect,magnitude=mag,duration=math.max(.1,duration),timeLeft=math.max(.1,left),arg=arg}
                            end
                            if #effects>0 then
                                entry.effects=effects
                                entry.name=type(instance.displayName)=="string" and instance.displayName or "Зелье"
                                potion205.finish(pid,queue,index,entry)
                            end
                            break
                        end
                    end
                end
            end
        end
    end
end
customEventHooks.registerHandler("OnPlayerInventory",function(status,pid,packet)
    if status and(status.validDefaultHandler==false or status.validCustomHandlers==false)then return end
    local p=Players[pid]
    if not rc10PotionPending[pid] or not p or not p:IsLoggedIn() or btwSkills.GetCurrentClassId(pid)~=9
        or not packet or packet.action~=enumerations.inventory.REMOVE or type(packet.inventory)~="table"then return end
    local item,count
    for _,row in pairs(packet.inventory)do item=row;count=(count or 0)+1 end
    if count~=1 or type(item)~="table" or item.count~=1 then return end
    local queue=potion205.pending(pid,p)
    for index,entry in ipairs(queue) do
        if not entry.debited and samePotion118(entry.item,item) then
            entry.debited=true
            if entry.kind=="potion" then potion205.refund(pid,entry) end
            if entry.share==0 and entry.catalyst==0 and entry.kind then table.remove(queue,index)
            else potion205.finish(pid,queue,index,entry) end
            break
        end
    end
end)

-- CoreScripts 0.8.1 acknowledges item use only after its validators accept it.
-- REMOVE alone also means drop/sale and must never broadcast eating/drinking.
local function rc34ConsumptionKind(refId)
    local key=string.lower(refId)
    for recordType,store in pairs(RecordStores or {}) do
        local data=store.data or {}
        local record=(data.generatedRecords or {})[key] or (data.permanentRecords or {})[key]
        if record then
            if recordType=="potion" then return "potion",record end
            return recordType=="ingredient" and "ingredient" or false
        end
    end
    -- Vanilla content IDs have no server-side dynamic record. Their stable
    -- namespaces are admitted only for an accepted use of an owned item.
    if key:match("^p_") or key:match("^potion_") then return "potion" end
    if key:match("^ingred_") or key:match("^tr_ingred_") or key:match("^t_ingfood_") then return "ingredient" end
end
customEventHooks.registerHandler("OnPlayerItemUse",function(status,pid,refId)
    if status and(status.validDefaultHandler==false or status.validCustomHandlers==false)then return end
    if type(refId)~="string" or not btwSkills.NotifyConsumption then return end
    local p=Players[pid];if not p or not p:IsLoggedIn() then return end
    local owned=false
    for _,item in ipairs(p.data.inventory or {}) do
        if type(item.refId)=="string" and string.lower(item.refId)==string.lower(refId) and (tonumber(item.count) or 0)>0 then owned=true;break end
    end
    local kind,record
    if owned then kind,record=rc34ConsumptionKind(refId) end
    if owned and kind~=false and kind~="ingredient" and btwSkills.GetCurrentClassId(pid)==9
        and tes3mp.GetUsedItemCharge and tes3mp.GetUsedItemEnchantmentCharge and tes3mp.GetUsedItemSoul then
        local refund,share,catalyst=nodeLevel(pid,9,16),nodeLevel(pid,9,9),nodeLevel(pid,9,20)
        local used={refId=refId,charge=tes3mp.GetUsedItemCharge(pid),enchantmentCharge=tes3mp.GetUsedItemEnchantmentCharge(pid),soul=tes3mp.GetUsedItemSoul(pid)}
        for _,item in pairs(p.data.inventory or {})do
            if (refund>0 or share>0 or catalyst>0) and (tonumber(item.count)or 0)>0 and samePotion118(used,item)then
                local queue=potion205.pending(pid,p)
                if #queue>=8 then table.remove(queue,1) end
                queue[#queue+1]={player=p,kind=kind,refundRank=refund,share=share,catalyst=catalyst,expires=os.time()+3,
                    definition=record and record.effects,
                    item={refId=item.refId,count=1,charge=item.charge or -1,enchantmentCharge=item.enchantmentCharge or -1,soul=item.soul or ""}}
                break
            end
        end
    end
    if kind then btwSkills.NotifyConsumption(pid,refId,kind) end
end)

local function knownSpell212(p,id)
    for _,entry in pairs(p.data.spellbook or {}) do
        local key=type(entry)=="table" and (entry.spellId or entry.id or entry.refId) or entry
        if type(key)=="string" and key:lower()==id then return true end
    end
    return false
end

customEventHooks.registerHandler("OnPlayerSpellsActive",function(status,pid,packet)
    if status and(status.validDefaultHandler==false or status.validCustomHandlers==false)then return end
    if not packet or packet.action~=enumerations.spellbook.ADD then return end
    potion205.receive(pid,packet)
    local casts=packet.btwCastValidated118 and packet.btwCastSignals118 or packet.spellsActive
    local trap=false
    for spellId in pairs(casts or {}) do
        local c,n;if type(spellId)=="string" then c,n=string.match(spellId,"^btw_cast_([1-9])_(%d+)_") end;c,n=tonumber(c),tonumber(n)
        if c and n then
            local level=nodeLevel(pid,c,n)
            local d=btwSkills.Effects.catalog[c] and btwSkills.Effects.catalog[c][n]
            if d and d.trap96 then
                if not trap and level>0 and btwSkills.GetCurrentClassId(pid)==8 and
                    type(btwSkills.GetSkillCastId)=="function" and spellId:lower()==(btwSkills.GetSkillCastId(c,n,level)or ""):lower() then
                    trap=true;rc11CastLearnedSpell(pid,c,n,level)
                end
            elseif level>0 and (not d or not (d.allParty or d.gladiatorSlow) or
                (type(btwSkills.GetSkillCastId)=="function" and spellId:lower()==(btwSkills.GetSkillCastId(c,n,level)or ""):lower())) then
                rc11CastLearnedSpell(pid,c,n,level)
            end
        end
    end
    local p=Players[pid]
    if trap or not p or not p:IsLoggedIn() or btwSkills.GetCurrentClassId(pid)~=8 then return end
    for spellId,instances in pairs(packet.spellsActive or {}) do
        local id=type(spellId)=="string" and spellId:lower();local n=id and legacyTrapNodes131[id]
        if n and knownSpell212(p,id) then
            local level=nodeLevel(pid,8,n)
            if level>0 then
                for _,instance in pairs(type(instances)=="table" and instances or {}) do
                    local caster=type(instance)=="table" and instance.caster
                    if type(caster)=="table" and tonumber(caster.pid)==pid and caster.playerName==p.accountName then
                        rc11CastLearnedSpell(pid,8,n,level);return
                    end
                end
            end
        end
    end
end)

local function rc10HandToHandSkill(p)
    local a=getEffectiveSkill(p,"HandToHand")
    local b=getEffectiveSkill(p,"Handtohand")
    local c=getEffectiveSkill(p,"handtohand")
    return math.max(a,b,c)
end
local function rc10FistHitPlayer(attackerPid,targetPid)
    local level=nodeLevel(attackerPid,1,14);if level<=0 then return end
    local p=Players[attackerPid];local right=p and p.data.equipment and p.data.equipment[enumerations.equipment.CARRIED_RIGHT];if right and right.refId and right.refId~="" then return end
    local h2h=rc10HandToHandSkill(p)+50*level
    local holy=btwSkills.Effects.catalog[1][15].onHit.levels[nodeLevel(attackerPid,1,15)] or 0
    local damage=math.max(1,math.floor(h2h*.10+.5))+holy
    local applied,loss=rc10DamagePlayer(targetPid,damage)
    if applied and loss and attackerPid~=targetPid then skill205.restoreLife(attackerPid,loss) end
end
local function rc10FistHitActor(attackerPid,pid,cellDescription,uniqueIndex)
    local level=nodeLevel(attackerPid,1,14);if level<=0 then return end
    local p=Players[attackerPid];local right=p and p.data.equipment and p.data.equipment[enumerations.equipment.CARRIED_RIGHT];if right and right.refId and right.refId~="" then return end
    local h2h=rc10HandToHandSkill(p)+50*level
    local holy=btwSkills.Effects.catalog[1][15].onHit.levels[nodeLevel(attackerPid,1,15)] or 0
    local damage=math.max(1,math.floor(h2h*.10+.5))+holy
    local applied,loss=rc10DamageActor(cellDescription,uniqueIndex,damage,pid)
    if applied and loss then skill205.restoreLife(attackerPid,loss) end
end

function skill205.actorAttacker216(cell,uid,refId)
    if type(uid)~="string" or type(refId)~="string" then return end
    local loaded=LoadedCells[cell]
    local actor=loaded and loaded.data and loaded.data.objectData[uid]
    if actor and type(actor.refId)=="string" and recordKey(actor.refId)==recordKey(refId) then return actor,loaded end
end
function skill205.counter(defender,hit,cell,pid)
    if not rc10PlayerAlive(defender) or btwSkills.GetCurrentClassId(defender)~=5 then return end
    local counter=hit.hit.block==true
    local rank=nodeLevel(defender,5,counter and 10 or 2)
    if rank<=0 then return end
    local chance=btwSkills.Effects.catalog[5][10].onHit.chanceLevels[rank]
    if not counter then
        local block=getEffectiveSkill(Players[defender],"Block")
        if block<500 then return end
        chance=block/25
    end
    local attacker=hit.hittingPid
    local actor,loaded
    if attacker~=nil then
        if pid~=attacker or attacker==defender or not rc10PlayerAlive(attacker) or traps96.Allies(defender,attacker) then return end
    else
        actor,loaded=skill205.actorAttacker216(cell,hit.hittingUniqueIndex,hit.hittingRefId)
        if not actor or not actor.stats or (tonumber(actor.stats.healthCurrent) or 0)<=0
            or (pid~=defender and (not loaded.GetAuthority or loaded:GetAuthority()~=pid)) then return end
        local owner=combatPerks68.OwnedActor216(hit.hittingUniqueIndex,actor)
        if owner and traps96.Allies(defender,owner) then return end
    end
    if math.random(100)>chance then return end
    local critical=combatPerks68.Roll101(defender)
    local effect=spellBuilders.Block(rank,counter,combatPerks68.SpiritBonus(defender),critical)
    if attacker~=nil then addEffectToPlayer(attacker,effect,defender)
    else addEffectToActor(pid,cell,hit.hittingUniqueIndex,effect,defender) end
    if critical>1 then critSound101(defender)
    elseif not counter then tes3mp.PlaySpeech(defender,"def.wav") end
end
function skill205.onHit(pid,hit,stats,target,cell,uid,leech)
    local damage=rc13Finite(hit.damage)
    if hit.block or not damage or damage<=0 or not rc10PlayerAlive(pid) then return end
    if target~=nil and (target==pid or traps96.Allies(pid,target)) then return end
    local p=Players[pid]
    local equipment=p.data.equipment or {}
    local right,left=equipment[enumerations.equipment.CARRIED_RIGHT],equipment[enumerations.equipment.CARRIED_LEFT]
    local armed=itemType("weapon",right and right.refId) or itemType("weapon",left and left.refId)
    local fatigue=stats and rc13Finite(stats.fatigueCurrent)
    if uid then
        local loaded=LoadedCells[cell]
        local actor=loaded and loaded.data and loaded.data.objectData[uid]
        local owner=combatPerks68.OwnedActor216(uid,actor)
        if owner and traps96.Allies(pid,owner) then return end
    end
    if armed or (fatigue and fatigue<=0) then
        skill205.creditHit216(pid,target,stats,damage,leech)
    end
    if not armed or btwSkills.GetCurrentClassId(pid)~=8 then return end
    local chance=nodeLevel(pid,8,19)
    if chance>0 and math.random(100)<=chance then
        -- SpellsActive carries a resolved effect. It does not invoke
        -- Spellcasting::inflict's Willpower/ResistParalysis roll.
        local paralysis={Class_BTWParalysis={{displayName="Завеса теней",stackingState=false,
            effects={{id=45,magnitude=1,duration=3,timeLeft=3,arg=-1}}}}}
        if target~=nil then addEffectToPlayer(target,paralysis)
        else addEffectToActor(pid,cell,uid,paralysis) end
    end
end
customEventHooks.registerHandler("OnObjectHit",function(eventStatus,pid,cellDescription,objects,targetPlayers)
    if eventStatus and (eventStatus.validDefaultHandler==false or eventStatus.validCustomHandlers==false) then return end
    local leech={}
    for targetPid,targetData in pairs(targetPlayers or {}) do
        if targetData.hit and targetData.hit.success then
            local attackerPid=targetData.hittingPid
            skill205.counter(targetPid,targetData,cellDescription,pid)
            if attackerPid==nil then spellBuilders.CadaverHit215(targetPid,targetData,cellDescription,pid) end
            -- Keep crouch stealth; retain all existing combat and magic armor hooks.
            rc10QueueMagicArmor(targetPid,targetData.hit.damage)
            if attackerPid and Players[attackerPid] then
                rc10SmithStunPlayer(attackerPid,targetPid);rc10FistHitPlayer(attackerPid,targetPid)
                if attackerPid==pid then
                    local stats=Players[targetPid] and Players[targetPid].data.stats
                    skill205.onHit(attackerPid,targetData.hit,stats,targetPid,cellDescription,nil,leech)
                end
            elseif attackerPid==nil and not targetData.hit.block then
                local owner=skill205.summonSource216(pid,cellDescription,targetData.hittingUniqueIndex,targetData.hittingRefId)
                if owner then
                    local stats=Players[targetPid] and Players[targetPid].data.stats
                    skill205.creditHit216(owner,targetPid,stats,rc13Finite(targetData.hit.damage),leech,targetPid==pid)
                end
            end
        end
    end
    for uniqueIndex,object in pairs(objects or {}) do
        if object.hit and object.hit.success and object.hittingPid and Players[object.hittingPid] then
            local attackerPid=object.hittingPid;rc10SmithStunActor(attackerPid,pid,cellDescription,uniqueIndex);rc10FistHitActor(attackerPid,pid,cellDescription,uniqueIndex)
            if attackerPid==pid then
                local cell=LoadedCells[cellDescription]
                local actor=cell and cell.data and cell.data.objectData[uniqueIndex]
                local stats=actor and actor.stats
                if actor then skill205.onHit(attackerPid,object.hit,stats,nil,cellDescription,uniqueIndex,leech) end
            end
        elseif object.hit and object.hit.success and not object.hit.block and object.hittingPid==nil then
            local owner=skill205.summonSource216(pid,cellDescription,object.hittingUniqueIndex,object.hittingRefId)
            if owner then
                local loaded=LoadedCells[cellDescription]
                local target=loaded.data.objectData[uniqueIndex]
                local targetOwner=combatPerks68.OwnedActor216(uniqueIndex,target)
                if not targetOwner or not traps96.Allies(owner,targetOwner) then
                    skill205.creditHit216(owner,nil,target and target.stats,rc13Finite(object.hit.damage),leech)
                end
            end
        end
    end
    for source,damage in pairs(leech) do skill205.restoreLife(source,damage) end
end)

-- Process only damage effects already accepted by the stock SpellsActive path.
-- Batch all effects of a spell/target into one restoration for the source.
skill205.healthDamageIds={[14]=true,[15]=true,[16]=true,[23]=true,[27]=true,[86]=true,[135]=true}
function skill205.creditHit216(source,target,stats,damage,leech,guarded)
    local health=stats and rc13Finite(stats.healthCurrent)
    if not damage or damage<=0 or not health or health<=0 or skill205.leechRank(source)<=0
        or (target~=nil and traps96.Allies(source,target)) then return end
    if target~=nil and not guarded then damage=damage*(1-.04*skill205.guardRank216(target)) end
    local credit=math.min(health,damage)
    if leech then leech[source]=(leech[source] or 0)+credit
    else skill205.restoreLife(source,credit) end
end
function skill205.creditEffects216(source,target,stats,spells)
    if skill205.leechRank(source)<=0 then return end
    local damage=0
    for _,instances in pairs(spells) do for _,instance in ipairs(instances) do
        for _,effect in ipairs(instance.effects or {}) do
            if skill205.healthDamageIds[effect.id] then
                damage=damage+effect.magnitude*math.max(1,effect.duration)
            end
        end
    end end
    skill205.creditHit216(source,target,stats,damage)
end
function skill205.summonSource216(pid,cell,uid,refId)
    local actor,loaded=skill205.actorAttacker216(cell,uid,refId)
    if actor and loaded.GetAuthority and loaded:GetAuthority()==pid then
        return combatPerks68.OwnedActor216(uid,actor)
    end
end
function skill205.magicSource216(cell,caster)
    if type(caster)~="table" then return end
    local pid=tonumber(caster.pid)
    if pid~=nil then
        if Players[pid] and Players[pid].accountName==caster.playerName then return pid,false end
    else
        local actor=skill205.actorAttacker216(cell,caster.uniqueIndex,caster.refId)
        local owner=combatPerks68.OwnedActor216(caster.uniqueIndex,actor)
        if owner~=nil then return owner,true end
    end
end
function skill205.canCreditSpell216(source,id,ownerCast)
    if ownerCast or knownSpell212(Players[source],id) then return true end
    local class=btwSkills.GetCurrentClassId(source)
    if id=="btw_smith102" then return class==6 and nodeLevel(source,6,13)>0 end
    if id=="btw_arrow87" then
        return (class==6 and nodeLevel(source,6,17)>0)
            or (class==8 and nodeLevel(source,8,3)>0)
            or (class==7 and (nodeLevel(source,7,11)>0 or nodeLevel(source,7,12)>0 or nodeLevel(source,7,13)>0))
    end
    -- CastSpell identifies enchanted items by RefId. Equipped weapons and
    -- ammunition can be identified even for static ESM-only records.
    local data=Players[source].data
    for slot,item in pairs(data.equipment or {}) do
        if type(item.refId)=="string" and recordKey(item.refId)==id then
            if slot==enumerations.equipment.CARRIED_RIGHT or slot==enumerations.equipment.CARRIED_LEFT
                or slot==enumerations.equipment.AMMUNITION then return true end
            break
        end
    end
    local enchanted=false
    for _,name in ipairs({"armor","clothing","weapon","book"}) do
        local store=RecordStores and RecordStores[name] and RecordStores[name].data
        local rec=store and ((store.generatedRecords or {})[id] or (store.permanentRecords or {})[id])
        local enchant=rec and (rec.enchantmentId or rec.enchantment)
        if type(enchant)=="string" and enchant~="" then enchanted=true;break end
    end
    if enchanted then
        for _,item in pairs(data.inventory or {}) do
            if type(item.refId)=="string" and recordKey(item.refId)==id and (tonumber(item.count) or 0)>0 then return true end
        end
    end
    return false
end
function skill205.spellLeech(cell,victim,stats,spells,leech)
    local health=stats and rc13Finite(stats.healthCurrent)
    if not health or health<=0 then return end
    local remaining=health
    for id,instances in pairs(spells or {}) do
        if type(id)=="string" and not id:lower():match("^class_") then
            for _,instance in pairs(instances) do
                local source,ownerCast=skill205.magicSource216(cell,instance.caster)
                if remaining>0 and source and source~=victim and rc10PlayerAlive(source)
                    and (ownerCast or rc10Cell(source)==cell) and not (victim and traps96.Allies(source,victim))
                    and skill205.leechRank(source)>0 and skill205.canCreditSpell216(source,recordKey(id),ownerCast) then
                    local damage=0
                    for _,e in pairs(instance.effects or {}) do
                        local magnitude=rc13Finite(e.magnitude)
                        local duration=rc13Finite(e.duration)
                        local time=rc13Finite(e.timeLeft)
                        if skill205.healthDamageIds[e.id] and magnitude and magnitude>0 and magnitude<=1000000
                            and duration and duration>=0 and duration<=120 and time and time>=0 and time<=duration+.1 then
                            damage=damage+magnitude*(duration==0 and 1 or time)
                        end
                    end
                    if victim~=nil then damage=damage*(1-.04*skill205.guardRank216(victim)) end
                    damage=math.min(remaining,damage)
                    if damage>0 then remaining=remaining-damage;leech[source]=(leech[source] or 0)+damage end
                end
            end
        end
    end
end
customEventHooks.registerHandler("OnPlayerSpellsActive",function(status,pid,packet)
    if status and(status.validDefaultHandler==false or status.validCustomHandlers==false) then return end
    if not packet or packet.action~=enumerations.spellbook.ADD or not rc10PlayerAlive(pid) then return end
    local leech={}
    skill205.spellLeech(rc10Cell(pid),pid,Players[pid].data.stats,packet.spellsActive,leech)
    for source,damage in pairs(leech) do skill205.restoreLife(source,damage) end
end)
customEventHooks.registerHandler("OnActorSpellsActive",function(status,pid,cellDescription,actors)
    if status and(status.validDefaultHandler==false or status.validCustomHandlers==false) then return end
    local cell=LoadedCells[cellDescription]
    if not cell or not cell.GetAuthority or cell:GetAuthority()~=pid then return end
    local leech={}
    for uid,delta in pairs(actors or {}) do
        local actor=cell.data.objectData[uid]
        if actor and delta.spellActiveChangesAction==enumerations.spellbook.ADD then
            skill205.spellLeech(cellDescription,nil,actor.stats,delta.spellsActive,leech)
        end
    end
    for source,damage in pairs(leech) do skill205.restoreLife(source,damage) end
end)

rc10Tick=function(pid)
    rc10RunBalance(pid,btwSkills.GetCurrentClassId(pid))
    if rc10MagicArmorActive(pid) then
        local p=Players[pid];local mp=tonumber(p.data.stats and p.data.stats.magickaCurrent) or 0;if mp<=0 then p.data.btwWeaponMastery.magicArmorUntil=nil;p:QuicksaveToDrive() end
    end
end

customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid)
    rc10StealthClear(pid,"disconnect")
    spellBuilders.GladiatorReady[pid]=nil
    rc10SmithLast[pid]=nil;rc10PotionPending[pid]=nil;rc10StealthState[pid]=nil;rc10StealthSequence[pid]=nil;rc10StealthRevision[pid]=nil;rc10StealthCell[pid]=nil;rc10StealthRenewToken[pid]=nil;rc10MagicArmorPending[pid]=nil;rc10MagicArmorCorrected[pid]=nil
end)

-- ============================================================
-- Skills networking is registered once by custom.btwSkills.
-- ============================================================
weaponMastery.SkillCatalog=btwSkills.Effects.catalog
weaponMastery.ActivateSkill=function(pid,c,n) return btwSkills.Effects.Activate(pid,c,n,btwSkills) end

-- RC12.13 diagnostics: server-side capability evidence only, never DLL health.
local function rc13Status()
    local missing={}
    for _,name in ipairs({"GetCell","GetPosX","GetPosY","GetPosZ","GetRotZ",
        "GetHealthCurrent","SetHealthCurrent","SendStatsDynamic","SendActorStatsDynamic",
        "CreateTimerEx","StartTimer","ReadCellActorList"}) do
        if type(tes3mp[name])~="function" then missing[#missing+1]="tes3mp."..name end
    end
    for _,name in ipairs({"CreateObjectAtLocation","DeleteObjectForEveryone"}) do
        if not logicHandler or type(logicHandler[name])~="function" then missing[#missing+1]="logicHandler."..name end
    end
    local store=RecordStores and RecordStores["static"]
    local record=store and store.data and store.data.permanentRecords and store.data.permanentRecords["btw_combat_impact_v1"]
    return "BTW RC12.13 server diagnostics\nAPI: "..(#missing==0 and "available" or table.concat(missing,", "))..
        "\nImpact record: "..(record and "present" or "MISSING")..
        "\nAoE: server Lua / client NPC authority"..
        "\nDLL load, hooks, mesh rendering, network test: NOT VERIFIED"
end
customCommandHooks.registerCommand("btwstatus",function(pid)
    if Players[pid] and Players[pid]:IsLoggedIn() then tes3mp.MessageBox(pid,-1,rc13Status()) end
end)
customEventHooks.registerHandler("OnServerPostInit",function()
    if tes3mp.LogMessage then tes3mp.LogMessage(enumerations.log.INFO,rc13Status()) end
end)

require("custom.btwSkillFx101")
return weaponMastery
