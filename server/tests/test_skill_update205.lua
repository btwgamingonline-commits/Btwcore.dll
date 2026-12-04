-- The actual server modules, with only the engine and persistence boundaries mocked.
local root=assert(arg[1])
table.insert(package.loaders,1,function(name)
    local module=name:match("^custom%.([%w_]+)$")
    if module then return loadfile(root.."/server/"..module..".lua") end
end)
package.preload["cell.base"]=function()return {RequestContainers=function()end}end
local hooks,validators,packets,records={}, {}, {}, {}
local now=1000
os.time=function()return now end
customEventHooks={
    registerHandler=function(name,fn)
        hooks[name]=hooks[name] or {};hooks[name][#hooks[name]+1]=fn
    end,
    registerValidator=function(name,fn)
        validators[name]=validators[name] or {};validators[name][#validators[name]+1]=fn
    end,
    makeEventStatus=function(a,b)return {validDefaultHandler=a,validCustomHandlers=b}end,
}
customCommandHooks={registerCommand=function()end}
enumerations={equipment={CARRIED_RIGHT=16,CARRIED_LEFT=17},spellbook={SET=0,ADD=1,REMOVE=2},
    inventory={ADD=1,REMOVE=2},log={INFO=1,ERROR=2},variableType={LONG=1}}
jsonInterface={load=function()return {}end,save=function()return true end}
local function copy(v)
    if type(v)~="table" then return v end
    local out={};for k,e in pairs(v)do out[k]=copy(e)end;return out
end
tableHelper={deepCopy=copy,containsValue=function(t,w)for _,e in pairs(t)do if e==w then return true end end end}
logicHandler={RunConsoleCommandOnPlayer=function()end}
local record,effect
tes3mp=setmetatable({
    GetCell=function(pid)return Players[pid].cell end,
    GetPosX=function(pid)return Players[pid].x end,GetPosY=function()return 0 end,GetPosZ=function()return 0 end,
    GetHealthCurrent=function(pid)return Players[pid].data.stats.healthCurrent end,
    GetName=function(pid)return Players[pid].accountName end,
    GetSkillId=function()return 16 end,GetUsedItemCharge=function()return -1 end,
    GetUsedItemEnchantmentCharge=function()return -1 end,GetUsedItemSoul=function()return ""end,
    SetRecordId=function(id)record={effects={},id=id};effect={}end,
    SetRecordCost=function(cost)record.cost=cost end,
    SetRecordEffectId=function(id)effect.id=id end,
    SetRecordEffectDuration=function(duration)effect.duration=duration end,
    SetRecordEffectMagnitudeMin=function(magnitude)effect.magnitude=magnitude end,
    SetRecordEffectRangeType=function(range)effect.range=range end,
    AddRecordEffect=function()record.effects[#record.effects+1]=effect;effect={}end,
    AddRecord=function()records[record.id]=record end,
}, {__index=function()return function()end end})
packetBuilder={AddPlayerSpellsActive=function(pid,spells,action)
    packets[#packets+1]={pid=pid,spells=copy(spells),action=action}
end}
RecordStores={
    potion={data={permanentRecords={p_example={effects={
        {id=75,magnitudeMax=100,duration=10,rangeType=0,attribute=-1,skill=-1},
    }}}}},
    weapon={data={permanentRecords={star={subtype=11}}}},
}
LoadedCells={}
local function player(pid,name,cell,x)
    local p={pid=pid,accountName=name,cell=cell,x=x,data={stats={healthBase=300,healthCurrent=300},
        skills={Alchemy={base=300}},equipment={},inventory={},spellbook={},spellsActive={},
        btwSkills={version=2,points=11,purchases=0,revision=4}}}
    function p:IsLoggedIn()return true end
    function p:QuicksaveToDrive()return true end
    function p:LoadSpellbook()end
    function p:SaveSpellsActive(packet)
        if packet.action==0 then self.data.spellsActive={} end
        for id,spells in pairs(packet.spellsActive) do
            local list=self.data.spellsActive[id] or {}
            for _,spell in ipairs(spells) do
                local instance=copy(spell);instance.startTime=now
                list[spell.stackingState and #list+1 or 1]=instance
            end
            self.data.spellsActive[id]=list
        end
    end
    return p
end
Players={[1]=player(1,"Healer","Balmora",0),[2]=player(2,"Near","Balmora",100),
    [3]=player(3,"Far","Caldera",0),[4]=player(4,"Outsider","Balmora",50)}
local group={healer=true,near=true,far=true}
BTWTeamGroupMethods={getGroupData=function()return group end}
local skills=require("custom.btwSkills")
local effects=skills.Effects
local perks=require("custom.btwCombatPerks68")
assert(dofile(root.."/server/weaponMastery.lua"))
local function ranks(pid,c,nodes)
    local book={skills.classes[c].first}
    for n,rank in pairs(nodes)do book[#book+1]=assert(skills.GetSkillSpellId(c,n,rank))end
    Players[pid].data.spellbook=book
end
local function active(pid,id,magnitude,duration)
    return {displayName=id,stackingState=false,caster={pid=pid,playerName=Players[pid].accountName},
        effects={{id=75,magnitude=magnitude,duration=duration,timeLeft=duration,arg=-1}}}
end
local function emit(name,...)
    for _,fn in ipairs(hooks[name]or{})do fn({},...)end
end
local function book(pid,c,n,rank,upperCase)
    local canonical=skills.GetSkillCastId(c,n,rank)
    local id=upperCase and canonical:upper() or canonical
    local packet={action=1,spellsActive={[id]={active(pid,id,0,1)}}}
    local validator=assert(validators.OnPlayerSpellsActive[1])
    assert(not validator({},pid,packet))
    assert(packet.btwCastSignals118[canonical])
    emit("OnPlayerSpellsActive",pid,packet)
end
local function last(pid,id,i)
    local list=assert(Players[pid].data.spellsActive[id],id)
    return list[#list].effects[i or 1]
end
effects.SendRecords(1)
for i=1,10 do
    local a=assert(records[skills.GetSkillCastId(1,2,i)])
    local b=assert(records[skills.GetSkillCastId(1,1,i)])
    assert(a.cost==25*i and b.cost==100*i)
    assert(a.effects[1].id==80 and a.effects[1].duration==5 and a.effects[1].range==2)
    assert(a.effects[2].id==75 and a.effects[2].duration==1 and a.effects[2].range==2)
end
assert(records.btw_cast_1_2_I.effects[1].magnitude==80 and records.btw_cast_1_2_X.effects[1].magnitude==2000)
assert(records.btw_cast_1_2_I.effects[2].magnitude==50 and records.btw_cast_1_2_X.effects[2].magnitude==1000)
assert(effects.catalog[1][21].retired81 and not skills.GetSkillCastId(1,21,5))
assert(skills.GetSkillMaxLevel(1,4)==2 and skills.GetSkillMaxLevel(6,8)==5)
assert(#records.btw_skill_7_19_X.effects==4)
assert(records.btw_skill_7_17_X.effects[1].magnitude==153)
assert(records.btw_skill_7_20_X.effects[1].magnitude==17)
assert(records.btw_skill_6_3_X.effects[1].magnitude==2500 and records.btw_skill_9_8_X.effects[1].magnitude==2500)
assert(records.btw_skill_8_20_X.effects[1].magnitude==40 and #records.btw_skill_9_1_X.effects==3)
print("PASS ten First Aid/Blessing costs and heals, effective passives, caps, and retired healer weaving")

ranks(1,1,{[1]=10,[2]=10,[3]=10,[4]=1,[7]=10})
local heal=active(1,"Первая помощь",1000,1)
heal.effects[2]={id=80,magnitude=2000,duration=5,timeLeft=5,arg=-1}
local function remoteHeal(target)
    return validators.OnPlayerSpellsActive[1]({},target,{action=1,spellsActive={btw_cast_1_2_X={copy(heal)}}})
end
assert(not remoteHeal(2))
assert(remoteHeal(3).validDefaultHandler==false)
heal.effects[1].magnitude=1001
assert(remoteHeal(2).validDefaultHandler==false)

book(1,1,1,10)
for pid=1,3 do assert(last(pid,"Class_RC11_healer_life").magnitude==2000 and last(pid,"Class_RC11_healer_life",2).magnitude==1000) end
assert(not Players[4].data.spellsActive.Class_RC11_healer_life)
book(1,1,7,10,true)
assert(last(3,"Class_RC11_healer_vigor").id==76 and last(3,"Class_RC11_healer_vigor").magnitude==20000 and last(3,"Class_RC11_healer_vigor",2).magnitude==2000)
local before=#packets;book(1,1,4,1);assert(#packets==before)
ranks(1,1,{[1]=10,[3]=10,[4]=2,[7]=10})
Players[3].data.spellsActive.mixed={{displayName="mixed",startTime=now-4,stackingState=false,effects={
    {id=27,magnitude=100,duration=10,timeLeft=10,arg=-1},
    {id=3,magnitude=10,duration=10,timeLeft=10,arg=-1},
}}}
Players[3].data.spellsActive.corprus={{displayName="corprus",stackingState=false,effects={
    {id=132,magnitude=1,duration=100,timeLeft=100,arg=-1},{id=23,magnitude=10,duration=100,timeLeft=100,arg=-1},
}}}
book(1,1,4,2)
assert(#Players[3].data.spellsActive.mixed[1].effects==1 and last(3,"mixed").timeLeft==6)
assert(#Players[3].data.spellsActive.corprus[1].effects==2)
assert(last(3,"Class_RC11_healer_cleanse").id==69 and last(3,"Class_RC11_healer_cleanse",2).id==70)
book(1,1,3,10)
assert(perks.SpiritBonus(1)==50 and perks.SpiritBonus(3)==50 and perks.SpiritBonus(4)==0)
now=2199;assert(perks.SpiritBonus(3)==50)
now=2200;assert(perks.SpiritBonus(3)==0)
print("PASS whole PartyHUD group across cells, II-rank cleanse, Corprus and mixed buffs preserved, Spirit expiry")

ranks(1,9,{[9]=1,[20]=10})
Players[1].data.inventory={{refId="p_example",count=1}}
local potion=active(1,"p_example",100,10);potion.stackingState=true
local consume={action=1,spellsActive={p_example={potion}}}
local remove={action=2,inventory={{refId="p_example",count=1}}}
before=#packets
emit("OnPlayerInventory",1,remove)
emit("OnPlayerSpellsActive",1,consume)
assert(#packets==before)
emit("OnPlayerItemUse",1,"p_example")
emit("OnPlayerSpellsActive",1,consume)
assert(#packets==before)
emit("OnPlayerInventory",1,remove)
assert(math.abs(last(1,"Class_BTWPotion").magnitude-30)<.001)
assert(math.abs(last(2,"Class_BTWPotion").magnitude-13)<.001)
assert(not Players[3].data.spellsActive.Class_BTWPotion and not Players[4].data.spellsActive.Class_BTWPotion)
ranks(1,9,{[9]=10,[20]=10})
emit("OnPlayerItemUse",1,"p_example")
emit("OnPlayerInventory",1,remove)
emit("OnPlayerSpellsActive",1,consume)
assert(math.abs(last(2,"Class_BTWPotion").magnitude-130)<.001)
before=#packets;emit("OnPlayerSpellsActive",1,consume);emit("OnPlayerInventory",1,remove);assert(#packets==before)
emit("OnPlayerItemUse",1,"p_example")
emit("OnPlayerInventory",1,remove)
local forged=copy(consume);forged.spellsActive.p_example[1].effects[1].magnitude=300
emit("OnPlayerSpellsActive",1,forged)
assert(#packets==before)
Players[1].cell,Players[2].cell="-1, 0","0, 0"
emit("OnPlayerSpellsActive",1,consume)
assert(#packets==before+2 and math.abs(last(2,"Class_BTWPotion").magnitude-130)<.001)
print("PASS potion sharing 10%/100%, three Alchemy increments, both packet orders, and single confirmed use")
print("PASS potion effects bounded by the record, nearest member across an exterior cell border")

group={}
local hit=hooks.OnObjectHit[#hooks.OnObjectHit]
ranks(2,5,{[10]=10})
hit({},1,"Balmora",{},{[2]={hittingPid=1,hit={success=true,block=true,damage=0}}})
assert(last(1,"Class_counter").id==15 and last(1,"Class_counter").magnitude==100 and last(1,"Class_counter").duration==3)
ranks(1,8,{[6]=10,[7]=10,[9]=10,[10]=10,[19]=10})
assert(not skills.GetWeaponUnlockState(1).thrown)
local pairNode=skills.GetWeaponUnlockState(1).node
ranks(1,8,{[6]=10,[7]=10,[9]=10,[10]=10,[19]=10,[pairNode]=4})
assert(not skills.CanUseOffhandWeapon(skills.GetWeaponUnlockState(1),0,0))
ranks(1,8,{[6]=10,[7]=10,[9]=10,[10]=10,[19]=10,[pairNode]=5})
assert(skills.CanUseOffhandWeapon(skills.GetWeaponUnlockState(1),0,0))
assert(not skills.CanUseOffhandWeapon(skills.GetWeaponUnlockState(1),0,2))
Players[1].data.equipment[16]={refId="star"}
local random=math.random;math.random=function()return 1 end
hit({},1,"Balmora",{},{[2]={hittingPid=1,hit={success=true,block=false,damage=200}}})
math.random=random
assert(last(1,"Class_BTWLifesteal").magnitude==20 and last(2,"Class_BTWParalysis").id==45)
assert(last(2,"Class_BTWParalysis").duration==3)
print("PASS real block triggers full X counter damage, hit restores 10%, paralysis is sent as resolved effect")

-- Learn from the GUI entry point, then cast through both native book lanes.
Players[1].cell="Balmora";Players[1].cellsLoaded={"Balmora"}
LoadedCells.Balmora={description="Balmora",data={objectData={}},GetAuthority=function()return 1 end}
enumerations.ai={FOLLOW=3}
logicHandler.SetAIForActor=function()end
local summoned=0
logicHandler.CreateObjectAtLocation=function(cell,loc,obj,kind)
    assert(kind=="spawn" and cell=="Balmora")
    summoned=summoned+1
    local uid="0-"..summoned
    LoadedCells[cell].data.objectData[uid]={refId=obj.refId,location=loc}
    return uid
end
local resurrections=0
local revive=require("custom.btwReanimate73")
revive.Cast=function(pid)assert(pid==1);resurrections=resurrections+1;return true end
ranks(1,3,{[26]=1})
local points=Players[1].data.btwSkills.points
assert(skills.Request(1,"learn",1,3,1))
assert(skills.Request(1,"learn",2,3,1))
assert(skills.GetSkillLevel(1,3,1)==2 and Players[1].data.btwSkills.points==points-2)
assert(skills.GetSkillCastId(3,1,2)=="summon_necr_skelet")
assert(not skills.Request(1,"activate",3,3,1) and not skills.Request(1,"activate",4,3,26))
assert(summoned==0 and resurrections==0)

local function necroCast(id,who)
    local instance=active(who,id,0,1)
    if id=="btw_cast_3_26_I" or id=="btw_cast_5_12_I" or id=="btw_cast_2_18_X" then instance.effects[1].id=41;instance.effects[1].magnitude=1 end
    local packet={action=1,spellsActive={[id]={instance}}}
    local validator=assert(validators.OnPlayerSpellsActive[1])
    local status=validator({},1,packet)
    for _,fn in ipairs(hooks.OnPlayerSpellsActive) do fn(status or {},1,packet) end
    return status
end
assert(necroCast("summon_necr_skelet",2).validDefaultHandler==false)
assert(necroCast("summon_necr_archer",1).validDefaultHandler==false)
assert(not necroCast("summon_necr_skelet",1) and summoned==2)
assert(not necroCast("summon_necr_skelet",1) and summoned==2) -- original cooldown
assert(not necroCast("btw_cast_3_26_I",1) and resurrections==1)
print("PASS necromancer GUI learns two ranks, four native summon IDs route only valid book casts, reanimate book dispatch")

local effects=skills.Effects
local catalogue=effects.catalog
assert(catalogue[4][9].durationLevels[10]==1200 and catalogue[5][18].durationLevels[1]==1200)
assert(catalogue[4][9].cooldown==60 and catalogue[5][18].cooldown==60)
assert(catalogue[5][20].effects[1].effect==67 and catalogue[5][20].effects[1].levels[10]==100)
assert(catalogue[5][20].durationLevels[1]==6 and catalogue[5][20].durationLevels[10]==30 and catalogue[5][20].cooldown==60)
assert(catalogue[2][19].battleBalance215 and catalogue[2][19].maxLevel==1 and catalogue[2][20].projectile)
    for i,e in ipairs(catalogue[2][20].projectileEffects) do
        assert(e.effect==27+i and e.magnitudeLevels[1]==25 and e.magnitudeLevels[10]==250)
    end
assert(catalogue[2][20].areaLevels[1]==5 and catalogue[2][20].areaLevels[10]==5)
assert(catalogue[4][17].levels[10]==300 and catalogue[5][14].levels[10]==6000 and catalogue[5][18].levels[10]==4000)
assert(not catalogue[6][2].active and catalogue[6][2].strengthDamage215 and catalogue[4][27].strengthDamage215)
assert(catalogue[2][6].maxLevel==2 and catalogue[2][6].refundExcessRanks)
assert(catalogue[5][6].levels[10]==200 and catalogue[5][8].levels[10]==200
    and catalogue[5][15].levels[10]==200 and catalogue[6][5].levels[10]==200)
assert(not skills.GetSkillCastId(2,19,1) and skills.GetSkillCastId(2,20,10))
assert(catalogue[6][1].maxLevel==10 and catalogue[6][1].damagePercentTenths[10]==500)
assert(catalogue[5][12].bookOnly and catalogue[5][12].duration==1200)
ranks(1,5,{[12]=1})
local cast=skills.GetSkillCastId(5,12,1)
assert(not skills.Request(1,"activate",5,5,12))
assert(not necroCast(cast,1) and Players[1].data.btwWeaponMastery.magicArmorUntil==now+1200)
print("PASS passive battle balance and exposure, 20-minute life buffs, fixed absorption, book-only 20-minute Magic Armor, ten smith ranks")

Players[1].cell,Players[2].cell="Balmora","Balmora"
Players[2].data.stats.healthCurrent=200
Players[1].data.equipment[16]={refId="star"}
for c,group in ipairs(catalogue) do
    local n
    for i,d in ipairs(group) do if d.leechHealth or d.leechMagicka then n=i end end
    assert(n)
    ranks(1,c,{[n]=5})
    for vampire=0,1 do
        if vampire==1 then table.insert(Players[1].data.spellbook,"vampire attributes") end
        local before=#packets
        hit({},1,"Balmora",{},{[2]={hittingPid=1,hit={success=true,block=false,damage=100}}})
        assert(#packets==before+1)
        local fx=packets[#packets].spells.Class_BTWLifesteal[1].effects
        assert(#fx==(c==5 and 2 or 1))
        assert(fx[1].id==(c==2 and 76 or 75))
        if c==5 then assert(fx[2].id==76 and fx[2].magnitude==fx[1].magnitude) end
        assert(math.abs(fx[1].magnitude-5*(vampire+1))<.001)
    end
end
ranks(1,3,{})
table.insert(Players[1].data.spellbook,"btw_skill_3_16_X")
assert(skills.GetSkillLevel(1,3,16)==0)
ranks(1,2,{[18]=10})
local shield=skills.GetSkillCastId(2,18,10)
local stats=Players[1].data.stats
stats.healthCurrent,stats.magickaCurrent=200,40
assert(not necroCast(shield,1))
assert(Players[1].data.btwWeaponMastery.magicArmorUntil==now+1200)
local ward=validators.OnPlayerStatsDynamic[#validators.OnPlayerStatsDynamic]
local changed={stats={healthCurrent=100,healthBase=200,magickaCurrent=40}}
ward({},1,changed)
assert(changed.stats.healthCurrent==150 and changed.stats.magickaCurrent==0)
assert(Players[1].data.btwWeaponMastery.magicArmorUntil==nil)
print("PASS resource leech by class, vampire multiplier, retired necromancer ID, mage mana ward")

local mageLeech
for n,d in ipairs(catalogue[2]) do if d.leechMagicka then mageLeech=n end end
assert(mageLeech)
ranks(1,2,{[mageLeech]=5})
table.insert(Players[1].data.spellbook,"fixture_fire")
local fire=active(1,"fixture_fire",50,2)
fire.effects[1].id=14
local before=#packets
emit("OnPlayerSpellsActive",2,{action=1,spellsActive={fixture_fire={fire}}})
assert(#packets==before+1 and last(1,"Class_BTWLifesteal").id==76 and last(1,"Class_BTWLifesteal").magnitude==5)
local actorCell=LoadedCells.Balmora
actorCell.GetAuthority=function()return 2 end
actorCell.data.objectData["0-999"]={refId="guard",stats={healthCurrent=150}}
emit("OnActorSpellsActive",2,"Balmora",{["0-999"]={spellActiveChangesAction=1,spellsActive={fixture_fire={fire}}}})
assert(#packets==before+2 and last(1,"Class_BTWLifesteal").magnitude==5)
print("PASS mage restoration from accepted PvP/PvE damaging spell effects")

local healthI=assert(records[skills.GetSkillCastId(1,18,1)]).effects[1]
local healthX=assert(records[skills.GetSkillCastId(1,18,10)]).effects[1]
assert(healthI.duration==1 and healthI.magnitude==30)
assert(healthX.duration==10 and healthX.magnitude==20)
local defense=assert(records[skills.GetSkillCastId(1,16,10)]).effects
assert(#defense==4 and defense[1].id==36 and defense[4].magnitude==500 and defense[4].id==21)
local fear=assert(records[skills.GetSkillCastId(1,26,10)]).effects
assert(fear[2].id==53 and fear[3].id==54 and fear[3].magnitude==200)
local oldRoll=perks.Roll101
perks.Roll101=function()return 2.5 end
ranks(1,1,{[10]=10,[24]=10,[25]=10})
group={healer=true,near=true,far=true}
book(1,1,10,10)
assert(last(2,"Class_RC11_healer_confession").magnitude==300
    and last(2,"Class_RC11_healer_confession").duration==1200
    and last(2,"Class_RC11_healer_confession",2).magnitude==120
    and last(2,"Class_RC11_healer_confession",3).magnitude==120)
perks.Roll101=oldRoll
assert(catalogue[1][1].cooldownLevels[10]==10 and catalogue[1][7].cooldownLevels[1]==28)
assert(catalogue[3][5].summonMagnitude215[10]==20000 and catalogue[3][8].summonMagnitude215[10]==3000)

ranks(1,3,{[15]=10})
Players[1].cell="Balmora"
Players[1].data.stats.healthCurrent=300
Players[1].data.skills.Conjuration={base=600}
local hostile={refId="hostile",stats={healthCurrent=1500},location={posX=75,posY=20,posZ=0}}
LoadedCells.Balmora={GetAuthority=function()return 2 end,LoadActorStatsDynamic=function()end,
    data={objectData={["1-500"]=hostile}}}
local actorHit={hittingRefId="hostile",hittingUniqueIndex="1-500",hit={success=true,damage=20,block=false}}
local originalRandom=math.random
math.random=function()return 1 end
hit({},4,"Balmora",{},{[1]=actorHit})
assert(hostile.stats.healthCurrent==1500)
actorHit.hit.block=true
hit({},2,"Balmora",{},{[1]=actorHit})
assert(hostile.stats.healthCurrent==1500)
actorHit.hit.block=false
hit({},2,"Balmora",{},{[1]=actorHit})
assert(hostile.stats.healthCurrent==500 and last(1,"Class_Summon_Explosion").id==107)
math.random=originalRandom
print("PASS Cadaver actor hit uses a verified source, rejects a block and applies rank-X explosion once")
assert(catalogue[6][9].enchantCost215 and catalogue[8][4].agilityDamage215)
print("PASS healer curses, exact durations, CONFESSION crit, armour drains, cooldowns and new progression metadata")

local state=2
tes3mp.GetDrawState=function()return state end
ranks(1,2,{[19]=1})
Players[1].data.skills.Restoration={base=600}
skills.PassivesChanged116(1)
assert(last(1,"Class_BTWBalance215").id==76 and last(1,"Class_BTWBalance215").magnitude==200)
state=1;skills.PassivesChanged116(1)
assert(last(1,"Class_BTWBalance215").id==76 and last(1,"Class_BTWBalance215").magnitude==200)
state=0;skills.PassivesChanged116(1)
assert(last(1,"Class_BTWBalance215").magnitude==0)
ranks(1,7,{[27]=1});state=1
Players[1].data.equipment[16]={refId="star"}
Players[1].data.skills.Marksman={base=500}
skills.PassivesChanged116(1)
assert(last(1,"Class_BTWBalance215").id==79 and last(1,"Class_BTWBalance215").magnitude==250)
print("PASS server battle balance uses stock draw state and removes its bonus on holster")


local policy=require("custom.btwQuestDropPolicy78")
local arrowNames={"silver","glass","daedric","elements"}
local arrowValues={}
tes3mp.SetRecordValue=function(value)arrowValues[record.id]=value end
enumerations.equipment.AMMUNITION=18
Players[1].LoadInventory=function()end
for i,rank in ipairs({1,3,5,10}) do
    now=now+6
    ranks(1,7,{[15]=rank})
    Players[1].data.equipment[16]={refId="long bow"}
    local id=skills.GetSkillCastId(7,15,rank)
    local marker=active(1,id,1,1);marker.effects[1].id=41
    local packet={action=1,spellsActive={[id]={marker}}}
    assert(not validators.OnPlayerSpellsActive[1]({},1,packet))
    emit("OnPlayerSpellsActive",1,packet)
    local ref="btw_ammo215_"..arrowNames[i]
    assert(Players[1].data.equipment[18].refId==ref and arrowValues[ref]==0 and policy.IsQuestItem(ref))
    local count=0
    for _,item in ipairs(Players[1].data.inventory) do if item.refId:match("^btw_ammo215_") then count=count+item.count end end
    assert(count==25)
end
local enchant=records.btw_ammo215_enchant.effects
assert(enchant[1].id==14 and enchant[2].id==15 and enchant[3].id==16)
print("PASS book ammo thresholds, zero price, one kit and three enchantment effects")

now=now+900
group={healer=true,near=true,far=true}
ranks(1,9,{[9]=10})
Players[1].cell,Players[2].cell="Balmora","Balmora"
Players[1].data.inventory={{refId="p_example",count=1}}
for i=1,21 do
    local n=#packets
    emit("OnPlayerItemUse",1,"p_example")
    emit("OnPlayerInventory",1,remove)
    emit("OnPlayerSpellsActive",1,consume)
    assert(#packets==n+(i<=20 and 1 or 0),i)
end
assert(last(2,"Class_BTWPotion").duration==600)
now=now+600
local n=#packets
emit("OnPlayerItemUse",1,"p_example")
emit("OnPlayerInventory",1,remove)
emit("OnPlayerSpellsActive",1,consume)
assert(#packets==n+1)
print("PASS 20 shared potion doses per group, expiration and 600-second duration")

-- Exercise the actual registered server damage callbacks, retaining the native
-- application boundary for effects and the authoritative loss for direct hits.
local traps216=require("custom.btwTraps96")
local damageRoutes216
for i=1,100 do
    local key,value=debug.getupvalue(traps216.Poll,i)
    if key=="H" then damageRoutes216=value;break end
    if not key then break end
end
assert(damageRoutes216)
group={}
Players[1].cell,Players[2].cell="Balmora","Balmora"
local guardLife=assert((function()
    for n,d in ipairs(catalogue[5]) do if d.leechHealth then return n end end
end)())
local guardChance,guardPower
for n,d in ipairs(catalogue[5]) do
    if d.criticalChance then guardChance=n end
    if d.criticalPower then guardPower=n end
end
ranks(1,8,{[6]=10});ranks(2,5,{[5]=10})
Players[2].data.stats.healthCurrent=300
assert(damageRoutes216.damagePlayer101(2,100,1,1,1210))
assert(math.abs(Players[2].data.stats.healthCurrent-280)<.0001)
assert(math.abs(last(1,"Class_BTWLifesteal").magnitude-2)<.0001)
assert(damageRoutes216.damagePlayer101(2,100,1,2,1211))
assert(math.abs(last(2,"btw_trap96_1211").magnitude*.6-20)<.0001)
assert(math.abs(last(1,"Class_BTWLifesteal").magnitude-2)<.0001)
ranks(2,3,{[7]=10})
Players[2].data.stats.healthCurrent=300
assert(damageRoutes216.damagePlayer101(2,100,1,1,1212))
assert(Players[2].data.stats.healthCurrent==250)
assert(damageRoutes216.damagePlayer101(2,100,nil,1,1213))
assert(Players[2].data.stats.healthCurrent==150)
local minion={refId="minion",stats={healthCurrent=500},summon={summoner={pid=2}}}
LoadedCells.Balmora.data.objectData["0-789"]=minion
Players[2].summons={["0-789"]="minion"}
assert(damageRoutes216.damage("Balmora","0-789",100,1,1,1214))
assert(minion.stats.healthCurrent==450)
Players[2].summons={}
print("PASS physical and typed traps use exact guardian mitigation; assassin traps protect necromancer and the registered servant")

ranks(2,5,{[2]=10,[10]=10,[17]=10,[guardChance]=10,[guardPower]=10,[guardLife]=10})
Players[2].data.skills.Block={base=2500}
Players[1].data.stats.healthCurrent=2000
local savedRandom=math.random
math.random=function(lo,hi)if hi then return 0 end;return 1 end
hit({},1,"Balmora",{},{[2]={hittingPid=1,hit={success=true,block=true,damage=0}}})
assert(last(1,"Class_counter").magnitude==450)
assert(last(2,"Class_BTWLifesteal",1).magnitude==135 and last(2,"Class_BTWLifesteal",2).magnitude==135)
hit({},1,"Balmora",{},{[2]={hittingPid=1,hit={success=true,block=false,damage=10}}})
assert(last(1,"Class_block_shield").magnitude==225)
assert(last(2,"Class_BTWLifesteal").magnitude==67.5)
math.random=savedRandom
local shield=catalogue[5][17]
assert(shield.duration==10 and #shield.effects==3)
for i,e in ipairs(shield.effects) do assert(e.effect==i+3 and e.levels[1]==50 and e.levels[10]==500) end
assert(catalogue[2][20].cooldown==0 and not catalogue[2][20].cooldownLevels)
assert(catalogue[5][19].effects[1].levels[10]==300 and catalogue[5][19].effects[2].effect==99
    and catalogue[5][19].effects[2].levels[10]==10)
for _,e in ipairs(catalogue[6][18].effects) do assert(e.effect~=93) end
for _,d in ipairs(catalogue[9]) do
    if d.name=="Эликсир сопротивления" then assert(d.passiveOnly211 and not d.active and #d.effects==4) end
end

ranks(1,8,{[6]=10})
Players[1].data.equipment[16]={refId="star"}
Players[2].data.stats.healthCurrent=2000
local enchant=active(1,"star",50,2);enchant.effects[1].id=14
emit("OnPlayerSpellsActive",2,{action=1,spellsActive={star={enchant}}})
assert(last(1,"Class_BTWLifesteal").magnitude==10)
print("PASS both shield reactions roll learned criticals and leech; exact elemental shields, passive ranks, no exposure cooldown and enchanted-item leech")

ranks(1,7,{[15]=3})
local archer=Players[1]
Players={[1]=archer}
local failedSave=true
local grants={}
function archer:QuicksaveToDrive() return not failedSave end
function archer:LoadSpellbook() error("a tier grant must not reload the spellbook") end
tes3mp.ClearSpellbookChanges=function(pid) assert(pid==1) end
tes3mp.SetSpellbookChangesAction=function(pid,mode) assert(pid==1 and mode==enumerations.spellbook.ADD) end
tes3mp.AddSpell=function(pid,id) assert(pid==1);grants[#grants+1]=id end
local bookPackets=0
tes3mp.SendSpellbookChanges=function(pid) assert(pid==1);bookPackets=bookPackets+1 end
WeaponMasteryPoll()
assert(#grants==0 and not tableHelper.containsValue(archer.data.spellbook,"arrow_tier_2"))
failedSave=false
for _=1,10 do WeaponMasteryPoll() end
assert(#grants==1 and grants[1]=="arrow_tier_2" and bookPackets==1)
assert(tableHelper.containsValue(archer.data.spellbook,"arrow_tier_2"))
print("PASS WeaponMastery publishes one archer rank delta after saving it, without replaying the book")
