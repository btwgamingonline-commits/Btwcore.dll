local root=assert(arg[1])
local hooks,validators,records,nextRecords,record,effect,activePackets,globals={},{},{},{},nil,nil,{},{}
local now=1000
os.time=function()return now end
customEventHooks={
    registerHandler=function(name,fn)
        hooks[name]=hooks[name] or {};table.insert(hooks[name],fn)
    end,
    registerValidator=function(name,fn)validators[name]=fn end,
    makeEventStatus=function(ok,custom)return {validDefaultHandler=ok,validCustomHandlers=custom}end,
}
local commands={}
customCommandHooks={registerCommand=function(name,fn)commands[name]=fn end}
enumerations={spellbook={SET=0,ADD=1,REMOVE=2},inventory={REMOVE=2},variableType={LONG=1}}
jsonInterface={load=function()return {}end,save=function()return true end}
tes3mp=setmetatable({
    GetCell=function()return "Balmora" end,
    GetName=function(pid)return Players[pid].accountName end,
    ClearRecords=function()nextRecords={}end,
    SetRecordId=function(id)record={id=id,effects={}};effect={}end,
    SetRecordName=function(name)record.name=name end,
    SetRecordSubtype=function(subtype)record.subtype=subtype end,
    SetRecordCost=function(cost)record.cost=cost end,
    SetRecordEffectId=function(id)effect.id=id end,
    SetRecordEffectSkill=function(id)effect.skill=id end,
    SetRecordEffectAttribute=function(id)effect.arg=id end,
    SetRecordEffectDuration=function(seconds)effect.duration=seconds end,
    SetRecordEffectRangeType=function(range)effect.range=range end,
    SetRecordEffectMagnitudeMin=function(n)effect.magnitude=n end,
    SetRecordEffectMagnitudeMax=function(n)effect.maximum=n end,
    SetRecordEffectArea=function(area)effect.area=area end,
    AddRecordEffect=function()record.effects[#record.effects+1]=effect;effect={}end,
    AddRecord=function()nextRecords[record.id]=record end,
    SendRecordDynamic=function()
        local count=0
        for id,r in pairs(nextRecords)do records[id]=r;count=count+1 end
        assert(count<=1000)
    end,
    AddClientGlobalInteger=function(name,value)globals[name]=value end,
}, {__index=function()return function()end end})
packetBuilder={AddPlayerSpellsActive=function(pid,spells,action)
    activePackets[#activePackets+1]={pid=pid,spells=spells,action=action}
end}
local function player(name)
    local p={accountName=name,data={inventory={},stats={healthCurrent=300},spellsActive={},
        spellbook={},btwSkills={version=2,points=11,purchases=0,revision=4}}}
    function p:IsLoggedIn()return true end
    function p:QuicksaveToDrive()return not self.failSave end
    function p:LoadSpellbook()end
    function p:SaveSpellsActive(packet)
        for id,instances in pairs(packet.spellsActive)do
            instances[1].startTime=now
            self.data.spellsActive[id]=instances
        end
    end
    return p
end
local caster,target=player("Mage"),player("Target")
Players={[1]=caster,[2]=target}
local catalog=dofile(root.."/server/btwSkillCatalog.lua")
package.loaded["custom.btwSkillCatalog"]=catalog
package.loaded["custom.btwSecondaryAttackWhitelist"]={}
local effects=dofile(root.."/server/btwSkillEffects.lua")
package.loaded["custom.btwSkillEffects"]=effects
local skills=dofile(root.."/server/btwSkills.lua")
local perks=dofile(root.."/server/btwCombatPerks68.lua")
package.loaded["custom.btwCombatPerks68"]=perks
perks.Install(skills.GetCurrentClassId,skills.GetSkillLevel)
local function setRanks(p,c,ranks)
    local spellbook={skills.classes[c].first}
    for n,rank in pairs(ranks)do spellbook[#spellbook+1]=assert(skills.GetSkillSpellId(c,n,rank))end
    p.data.spellbook=spellbook
end
local function loadedEffect(c,n,rank,i)
    return assert(records[skills.GetSkillSpellId(c,n,rank)]).effects[i or 1]
end
effects.SendRecords(1)
local area={2,3,4,5,6,7,8,9,10,12}
for _,spec in ipairs({{11,28,14},{12,29,16},{13,30,15}})do
    local n,weakness,damage=unpack(spec)
    for rank=1,10 do
        local r=records[skills.GetSkillCastId(2,n,rank)]
        assert(r.subtype==0 and r.cost==30 and #r.effects==2 and not r.name:match("яд"))
        assert(r.effects[1].id==weakness and r.effects[1].magnitude==25*rank)
        assert(r.effects[2].id==damage and r.effects[2].magnitude==50*rank)
        for _,e in ipairs(r.effects)do
            assert(e.magnitude==e.maximum and e.duration==3 and e.range==2 and e.area==area[rank] and e.arg==-1)
        end
    end
end
local poison=records[skills.GetSkillCastId(9,17,10)].effects
assert(#poison==3 and poison[2].id==35 and poison[3].id==27 and poison[3].magnitude==500)
print("PASS 30 elemental rank records: IDs, durations, areas, raw damage and Alchemist poison")

local chance,power
for n,d in ipairs(catalog[2])do
    if d.criticalChance then chance=n end
    if d.criticalPower then power=n end
end
local function damageEffect(id,magnitude)
    return {id=id,magnitude=magnitude,duration=3,timeLeft=3,arg=-1}
end
local function hit(node,rank,applied,source)
    local id=skills.GetSkillCastId(2,node,rank)
    local packet={action=1,spellsActive={[id]={{caster={pid=1,playerName=source or caster.accountName},
        displayName=id,stackingState=false,effects=applied}}}}
    local result=validators.OnPlayerSpellsActive(nil,2,packet)
    return (not result or result.validDefaultHandler) and packet.spellsActive[id]~=nil
end
for _,spec in ipairs({{11,28,14,15,1},{12,29,16,16,2},{13,30,15,17,4}})do
    local n,weakness,damage,mastery,mask=unpack(spec)
    for rank=1,10 do
        local bonus=0.20+0.05*(rank-1)
        setRanks(caster,2,{[n]=10,[mastery]=rank})
        perks.Refresh(1)
        assert(globals.btw_mage134==mask and globals.btw_mage_ranks224==rank*16^(mastery-15))
        local maximum=500*(1+bonus)
        assert(hit(n,10,{damageEffect(damage,maximum)}))
        assert(not hit(n,10,{damageEffect(damage,maximum+2)}))
    end
    setRanks(caster,2,{[n]=10,[mastery]=1,[chance]=10,[power]=10})
    perks.Refresh(1);assert(globals.btw_mage134==mask)
    assert(hit(n,10,{damageEffect(weakness,250),damageEffect(damage,500*1.2*3.5*4.5)}))
    assert(hit(n,10,{damageEffect(weakness,100),damageEffect(damage,500*1.2*2)}))
    assert(not hit(n,10,{damageEffect(weakness,251),damageEffect(damage,100)}))
    assert(not hit(n,10,{damageEffect(weakness,250),damageEffect(damage,28400)}))
    assert(not hit(n,10,{damageEffect(weakness,250),damageEffect(27,500)}))
    assert(not hit(n,10,{damageEffect(damage,100)}, "Different player"))
    assert(not hit(n,9,{damageEffect(damage,100)}))
    setRanks(caster,2,{[n]=10})
    perks.Refresh(1);assert(globals.btw_mage134==0 and globals.btw_mage_ranks224==0)
    assert(hit(n,10,{damageEffect(weakness,250),damageEffect(damage,1750)}))
    assert(not hit(n,10,{damageEffect(damage,600)}))
end
setRanks(caster,2,{[11]=1,[15]=1})
target.data.character={race="High Elf",birthsign="The Apprentice"}
target.data.spellsActive={combat={{startTime=now-1,effects={damageEffect(28,75),damageEffect(31,20)}}}}
-- Native race/birthsign plus an earlier vulnerability, with partial resistance to this hit's weakness.
assert(hit(11,1,{damageEffect(28,54),damageEffect(14,60*(1+(50+75+54)/100))}))
assert(not hit(11,1,{damageEffect(28,56),damageEffect(14,60)}))
now=now+4
assert(not hit(11,1,{damageEffect(28,25),damageEffect(14,130)}))
target.data.character.birthsign="The Lord"
assert(hit(11,1,{damageEffect(28,35),damageEffect(14,60*2.85)}))
assert(not hit(11,1,{damageEffect(28,35),damageEffect(14,60*2.86)}))
print("PASS native PvP magnitude validation: actual applied weakness, previous effects and expiry, mastery, critical, caster and rank")

local function binding(hand)
    local name="btw_sf_hand"..hand
    local out=""
    for i=1,math.ceil(globals[name.."len"]/3)do
        local bits=globals[name..i]
        out=out..string.char(bits%256,math.floor(bits/256)%256,math.floor(bits/65536)%256)
    end
    return out:sub(1,globals[name.."len"])
end
caster.data.stats.level=5
setRanks(caster,2,{[11]=1,[13]=1,[14]=5})
local fireI,shockI=skills.GetSkillCastId(2,11,1),skills.GetSkillCastId(2,13,1)
caster.data.spellbook[#caster.data.spellbook+1]=fireI
caster.data.spellbook[#caster.data.spellbook+1]=shockI
caster.data.spellbook[#caster.data.spellbook+1]=skills.GetSkillCastId(2,11,2) -- stale rank
caster.data.spellbook[#caster.data.spellbook+1]=skills.GetSkillCastId(5,18,1) -- activation carrier
skills.SyncSpellforge(1,nil,0)
assert(globals.btw_sf_handcount==2)
local function selectHand(action,nonce,index)
    local token=globals.btw_sf_handtoken
    assert(commands.btwspellforge(1,{"btwspellforge",action,tostring(nonce),tostring(index),tostring(token)}))
end
selectHand("handright",1,1);selectHand("handleft",2,2)
assert(binding("right")==fireI and binding("left")==shockI)
setRanks(caster,2,{[11]=2,[13]=1,[14]=5})
local fireII=skills.GetSkillCastId(2,11,2)
caster.data.spellbook[#caster.data.spellbook+1]=fireII
caster.data.spellbook[#caster.data.spellbook+1]=shockI
skills.SyncSpellforge(1,nil,0)
assert(binding("right")==fireII and binding("left")==shockI)
setRanks(caster,2,{[14]=5})
skills.SyncSpellforge(1,nil,0)
assert(binding("right")=="" and binding("left")=="")
print("PASS both hand assignments use learned elemental records and follow rank upgrades")

for rank=1,10 do
    for node,id in pairs({[8]=90,[10]=92,[18]=97,[20]=91})do
        local e=loadedEffect(4,node,rank)
        assert(e.id==id and e.magnitude==rank*20 and e.range==0 and not catalog[4][node].command)
    end
    assert(loadedEffect(4,1,rank).magnitude==rank*35)
    for i,id in ipairs({5,3,7})do
        local e=loadedEffect(5,1,rank,i)
        assert(e.id==79 and e.arg==id and e.magnitude==30*rank)
    end
    for _,pair in ipairs({{4,19},{5,9},{6,20}})do
        local e=loadedEffect(pair[1],pair[2],rank)
        assert(e.id==93 and e.magnitude==4*rank)
    end
end
for _,row in ipairs({{4,2},{5,7},{6,19}})do
    local d=catalog[row[1]][row[2]]
    assert(d.meleeTempo and d.name=="Темп воина" and not d.active and not d.command)
end
assert(catalog[4][23].meleeForge)
setRanks(caster,5,{[1]=5})
for _,attribute in ipairs({5,3,7})do assert(skills.GetPassiveBonus116(1,79,attribute)==150)end
for _,e in ipairs(records.btw_boss83_10.effects)do
    if e.id==90 or e.id==91 or e.id==92 or e.id==93 then assert(e.magnitude==50)end
    if e.id==79 and (e.arg==0 or e.arg==5) then assert(e.magnitude==(e.arg==0 and 30 or 40))end
    assert(e.id~=97 and not(e.id==79 and (e.arg==3 or e.arg==7)))
end
print("PASS player passive records and cache, unchanged boss aggregation, preserved Клинок размаха")

local function activate(c,n,rank,wantMagnitude,wantDuration)
    local id=skills.GetSkillCastId(c,n,rank)
    assert(effects.Activate(1,c,n,skills))
    local packet=activePackets[#activePackets]
    local instances=packet.spells[id]
    local e=instances[1].effects[1]
    assert(packet.action==1 and not instances[1].stackingState and #instances[1].effects==1)
    assert(e.id==80 and e.magnitude==wantMagnitude and e.duration==wantDuration and e.timeLeft==wantDuration)
    assert(caster.data.btwSkillCooldowns.lifeBoost==now+60)
end
setRanks(caster,4,{[9]=1})
caster.failSave=true;assert(not effects.Activate(1,4,9,skills));caster.failSave=false
assert(not caster.data.btwSkillCooldowns.lifeBoost)
activate(4,9,1,100,1200)
setRanks(caster,5,{[18]=10})
now=now+59;assert(not effects.Activate(1,5,18,skills))
now=now+1;activate(5,18,10,4000,1200)
setRanks(caster,4,{[9]=10})
assert(not effects.Activate(1,4,9,skills))
now=now+60;activate(4,9,10,2000,1200)
print("PASS Fortify Health magnitude and duration, persistence failure, shared 60-second cooldown")

local function instance(id,mag)
    return {{displayName="Earlier effect",startTime=now,stackingState=false,effects={damageEffect(id,mag)}}}
end
setRanks(caster,4,{[18]=7,[8]=8,[20]=3})
local oldPoison=skills.GetSkillCastId(2,11,4)
local newFrost=skills.GetSkillCastId(2,12,5)
local oldDash=skills.GetSkillCastId(4,18,7)
local oldShield=skills.GetSkillCastId(5,18,6)
local legitimatePoison=skills.GetSkillCastId(9,17,4)
local saved={ [oldPoison]=instance(27,200),[oldDash]=instance(9,25),[oldShield]=instance(3,20),
    [newFrost]=instance(16,250),[legitimatePoison]=instance(27,200),potion=instance(80,55)}
caster.data.spellsActive=saved
local function login()
    for _,hook in ipairs(hooks.OnPlayerFinishLogin)do hook(nil,1)end
end
caster.failSave=true
local before=#activePackets
login();assert(caster.data.spellsActive==saved and #activePackets==before)
caster.failSave=false
login()
local a=caster.data.spellsActive
local removal=activePackets[#activePackets]
assert(a[newFrost] and a[legitimatePoison] and a.potion and not a[oldPoison] and not a[oldDash] and not a[oldShield])
assert(removal.action==2 and removal.spells[oldPoison] and removal.spells[oldDash] and removal.spells[oldShield])
assert(skills.GetSkillLevel(1,4,18)==7 and skills.GetSkillLevel(1,4,8)==8 and skills.GetSkillLevel(1,4,20)==3)
assert(caster.data.btwSkills.points==11)
before=#activePackets;login();assert(#activePackets==before)
print("PASS login transition removes replaced active effects once and preserves ranks, points and genuine poison")
