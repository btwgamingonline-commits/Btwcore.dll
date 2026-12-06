local root=assert(arg[1])
local catalog=dofile(root.."/server/btwSkillCatalog.lua")
package.loaded["custom.btwSkillCatalog"]=catalog
package.loaded["custom.btwSecondaryAttackWhitelist"]={}
local effects=dofile(root.."/server/btwSkillEffects.lua")
package.loaded["custom.btwSkillEffects"]=effects
customEventHooks=dofile(root.."/source/vendor/tes3mp_0_8_1/rc48_security/customEventHooks.lua")
customCommandHooks={registerCommand=function()end}
enumerations={spellbook={SET=0,ADD=1,REMOVE=2},inventory={REMOVE=2},variableType={LONG=1}}
jsonInterface={load=function()return {} end,save=function()return true end}
local now=10000
os.time=function()return now end
local live,defined,outgoing,globals={}, {}, {}, {}
local recordId,recordType,recordBatch,packet,action
local currentObjects,liveObjects,dynamicObjects
local delayedRecords
local function installRecords(records)
    for id,t in pairs(records)do
        defined[id]=t
        if currentObjects then
            dynamicObjects[id]=dynamicObjects[id] or {}
            currentObjects[id]=dynamicObjects[id]
        end
    end
end
local prepared,globalPackets=0,0
local originalPrepare=effects.Prepare
function effects.Prepare(...)prepared=prepared+1;return originalPrepare(...)end
local static={o_novice_war_i=1,o_novice_war_ii=1,
    ["знак.Лев"]=1,["знак.Лев_0"]=1,["знак.Лев_IV"]=1,["знак.Лев_V"]=1,
    ["созвездия.лев_5"]=1,["знак.Луна_II"]=1,magicka_ability=1,haste=0,torchspell=0}
local function itemId(entry)return type(entry)=="table" and entry.spellId or entry end
local function reply(mode,ids)
    if mode==0 then
        for id in pairs(live)do
            if defined[id]==0 then
                -- CoreScripts sends SET first. The native SET loop cannot remove
                -- the original pointer once lookup returns its dynamic override.
                assert(not liveObjects or liveObjects[id]==currentObjects[id],"SET cannot remove shadowed spell: "..id)
                live[id]=nil
                if liveObjects then liveObjects[id]=nil end
            end
        end
    end
    for _,entry in ipairs(ids)do
        local id=itemId(entry):lower()
        if mode==2 then
            -- TES3MP Spells::remove uses Store::find, which throws on an
            -- unavailable record and interrupts processing its batch.
            assert(defined[id]~=nil,"REMOVE targeted a record missing on this client: "..id)
            live[id]=nil
            if liveObjects then liveObjects[id]=nil end
        elseif defined[id]~=nil then
            live[id]=true
            if liveObjects and not liveObjects[id] then liveObjects[id]=currentObjects[id] end
        end
    end
    outgoing[#outgoing+1]={mode=mode,ids=ids}
end
tes3mp=setmetatable({
    ClearRecords=function()recordBatch={}end,SetRecordId=function(id)recordId=id:lower()end,
    SetRecordSubtype=function(t)recordType=t end,AddRecord=function()recordBatch[recordId]=recordType end,
    SendRecordDynamic=function()
        if delayedRecords then for id,t in pairs(recordBatch)do delayedRecords[id]=t end
        else installRecords(recordBatch) end
    end,
    ClearSpellbookChanges=function()packet={}end,
    SetSpellbookChangesAction=function(_,value)action=value end,
    AddSpell=function(_,id)packet[#packet+1]=id end,
    SendSpellbookChanges=function()reply(action,packet)end,
    AddClientGlobalInteger=function(name,value)globals[name]=value end,
    SendClientScriptGlobal=function()globalPackets=globalPackets+1 end,
}, {__index=function()return function()end end})
local skills=dofile(root.."/server/btwSkills.lua")
local function makePlayer(book)
    local p={data={spellbook=book,inventory={},stats={level=8},
        btwSkills={version=2,points=30,purchases=0,revision=1}}}
    function p:IsLoggedIn()return true end
    function p:LoadSpellbook()reply(0,self.data.spellbook)end
    function p:QuicksaveToDrive()return not self.failSave end
    return p
end
local status=customEventHooks.makeEventStatus(true,true)
local function event(name,...)customEventHooks.triggerHandlers(name,status,{...})end
local function login(book,quick,selected)
    event("OnPlayerDisconnect",1)
    live,defined,outgoing={}, {}, {}
    for id,t in pairs(static)do defined[id]=t end
    local p=makePlayer(book);Players={[1]=p}
    p.data.quickKeys=quick
    if selected then p.data.miscellaneous={selectedSpell=selected} end
    p:LoadSpellbook()  -- stock load before the add-on sends dynamic definitions
    event("OnPlayerFinishLogin",1)
    return p
end
local function run(actionName,nonce,c,n)
    now=now+1
    return skills.Request(1,actionName,nonce,c,n)
end
local function rankId(rank)return skills.GetSkillSpellId(4,11,rank):lower()end
local function owns(p,wanted)
    for _,entry in pairs(p.data.spellbook)do
        if itemId(entry):lower()==wanted:lower()then return true end
    end
    return false
end
local function onlyLiveRank(rank)
    for i=1,10 do assert((live[rankId(i)]==true)==(i==rank),"wrong live rank "..i)end
end

local archer=login({skills.classes[7].first,"haste"})
assert(skills.SyncSpellforge(1) and globals.btw_sf_projectiles==1)
assert(run("learn",1,7,9) and skills.GetSkillLevel(1,7,9)==1)
assert(skills.GetSkillLevel(1,7,21)==0 and not skills.GetWeaponUnlockState(1).twoHand)
assert(globals.btw_sf_enabled==1 and globals.btw_sf_projectiles==2 and globals.btw_sf_maxprojectiles==2)
login(archer.data.spellbook)
assert(skills.SyncSpellforge(1) and globals.btw_sf_projectiles==2)
print("PASS archer volley rank I and relog without any two-hand mastery")

local p=login({skills.classes[4].first,rankId(9),"magicka_ability","haste"})
assert(defined[rankId(1)]==nil and defined[rankId(9)]==1)
onlyLiveRank(9)
local initialCalls,initialPackets=prepared,#outgoing
assert(run("sync",1,0,0) and run("sync",2,0,0))
assert(prepared==initialCalls and #outgoing==initialPackets)
assert(run("learn",3,4,11));onlyLiveRank(10)
assert(outgoing[#outgoing-1].mode==2 and #outgoing[#outgoing-1].ids==2)
assert(outgoing[#outgoing-1].ids[1]:lower()==rankId(9))
assert(outgoing[#outgoing-1].ids[2]:lower()=="btw_cast_4_11_ix")
assert(not live.btw_cast_4_11_ix and live.btw_cast_4_11_x)
assert(live.magicka_ability and live.haste and skills.GetPassiveBonus116(1,83,5)==500)
for _,resource in ipairs(skills.resources)do
    p.data.inventory[#p.data.inventory+1]={refId=resource.id,count=resource.resetCost}
end
assert(run("reset",4,0,0));onlyLiveRank(0)
assert(live.magicka_ability and live.haste and live.o_novice_war_i and skills.GetPassiveBonus116(1,83,5)==0)
assert(run("learn",5,4,11));onlyLiveRank(1)
p.failSave=true
initialPackets=#outgoing
run("learn",6,4,11)
assert(#outgoing==initialPackets and skills.GetSkillLevel(1,4,11)==1)
onlyLiveRank(1)
p.failSave=false
for i=2,10 do
    if i==3 then live[rankId(1)]=true end -- a previously published stale rank
    assert(run("learn",i+6,4,11))
    onlyLiveRank(i)
    assert(skills.GetPassiveBonus116(1,83,5)==50*i)
end
print("PASS IX -> X after relog, only installed REMOVE IDs, clean reset, live I -> X and save rollback")

-- The real CoreScripts lifecycle calls validators, then SaveSpellbook, then handlers.
local function receive(action,incoming)
    local packet={action=action,spellbook=incoming}
    local gate=customEventHooks.triggerValidators("OnPlayerSpellbook",{1,packet})
    if gate.validDefaultHandler then
        if action==0 then p.data.spellbook={}end
        for _,id in ipairs(packet.spellbook)do
            if action==2 then
                for i=#p.data.spellbook,1,-1 do
                    if itemId(p.data.spellbook[i]):lower()==id:lower()then table.remove(p.data.spellbook,i)end
                end
            elseif not owns(p,id)then p.data.spellbook[#p.data.spellbook+1]=id end
        end
    end
    customEventHooks.triggerHandlers("OnPlayerSpellbook",gate,{1,packet})
    return gate
end
p=login({"знак.Лев_0","знак.Лев","знак.Лев_IV","созвездия.лев_5","знак.Луна_II","haste"})
assert(owns(p,"созвездия.лев_5") and owns(p,"знак.Луна_II") and owns(p,"haste"))
assert(not owns(p,"знак.Лев_0") and not owns(p,"знак.Лев") and not owns(p,"знак.Лев_IV"))
assert(globals.btw_sk_g4==5)
assert(receive(0,{"haste"}).validDefaultHandler) -- empty of all native abilities
assert(owns(p,"созвездия.лев_5") and owns(p,"знак.Луна_II") and globals.btw_sk_g4==5)
initialPackets=#outgoing
local globalBefore=globalPackets
assert(receive(1,{"знак.Лев_0"}).validDefaultHandler)
assert(not owns(p,"знак.Лев_0") and globals.btw_sk_g4==5 and #outgoing==initialPackets)
assert(receive(2,{"знак.Лев_0"}).validDefaultHandler and owns(p,"созвездия.лев_5"))
assert(receive(1,{"torchspell"}).validDefaultHandler and owns(p,"torchspell"))
assert(globalPackets==globalBefore)
assert(not receive(1,{rankId(10)}).validDefaultHandler and not owns(p,rankId(10)))
print("PASS world-sign aliases and rank zero, foreign sign preserved, stock ST_Spell SET keeps V, no replay of duplicate books")

local function reducedRank(c,n,maximum,oldRank,refund,extra)
    local book={skills.classes[c].first,"btw_skill_"..c.."_"..n.."_"..oldRank,"haste"}
    if extra then book[#book+1]=extra end
    local player=login(book)
    local capped=skills.GetSkillSpellId(c,n,maximum)
    assert(owns(player,capped) and live[capped:lower()] and live.haste)
    assert(player.data.btwSkills.points==30+refund)
    event("OnPlayerFinishLogin",1)
    assert(player.data.btwSkills.points==30+refund)
    return player
end
p=reducedRank(1,4,2,"X",13,"btw_skill_1_21_V")
assert(not owns(p,"btw_skill_1_4_X") and not owns(p,"btw_skill_1_21_V"))
p=reducedRank(6,8,5,"X",5)
assert(not owns(p,"btw_skill_6_8_X"))
p=login({skills.classes[6].first,"btw_skill_6_1_X","haste"})
assert(owns(p,"btw_skill_6_1_X") and p.data.btwSkills.points==30 and live.haste)
event("OnPlayerFinishLogin",1)
assert(owns(p,"btw_skill_6_1_X") and p.data.btwSkills.points==30)
print("PASS capped skills and healer weaving refund old ranks once, unrelated ability preserved")

for n=15,17 do
    local rankI=skills.GetSkillSpellId(2,n,1)
    local rankX=skills.GetSkillSpellId(2,n,10)
    local staleCast="btw_cast_2_"..n.."_X"
    p=login({skills.classes[2].first,rankI,"haste"})
    assert(live[rankI:lower()])
    for rank=2,10 do
        local previous=skills.GetSkillSpellId(2,n,rank-1)
        local learned=skills.GetSkillSpellId(2,n,rank)
        assert(run("learn",rank,2,n) and skills.GetSkillLevel(1,2,n)==rank)
        assert(live[learned:lower()] and not live[previous:lower()] and not owns(p,previous))
    end
    assert(p.data.btwSkills.points==21 and live.haste)
    run("learn",11,2,n)
    assert(p.data.btwSkills.points==21 and skills.GetSkillLevel(1,2,n)==10)
    p=login({skills.classes[2].first,rankX,rankI,staleCast,"haste"})
    assert(owns(p,rankX) and live[rankX:lower()] and not owns(p,rankI) and not owns(p,staleCast))
    assert(p.data.btwSkills.points==30)
    initialPackets=#outgoing
    assert(run("sync",1,0,0) and run("sync",2,0,0))
    assert(#outgoing==initialPackets and skills.GetSkillLevel(1,2,n)==10 and p.data.btwSkills.points==30)
end
print("PASS all three masteries learn to X, replace old ranks, survive relog and don't replay the book")

local originalFirst={"O_healPower_I","O_mage_baff","O_s_blood_SPEED","O_novice_war_I","O_novice_Def",
    "O_novice_smith","O_novice_arrow_I","O_novice_thief","O_Tod"}
for c,def in ipairs(skills.classes) do
    local first,ninth,tenth=originalFirst[c],def.stem.."_IX",def.stem.."_X"
    assert(def.first==first)
    local subtype=c%2==0 and 1 or 5 -- exercise both native constant abilities and powers
    static[first:lower()]=subtype;static[ninth:lower()]=subtype;static[tenth:lower()]=subtype
    local stale=effects.MasteryPassiveId(c,4)
    p=login({first,ninth,{spellId=stale},stale,"haste"})
    assert(owns(p,ninth) and live[ninth:lower()] and not live[first:lower()])
    assert(not owns(p,stale) and defined[stale:lower()]==nil and live.haste)
    assert(not receive(1,{effects.MasteryPassiveId(c,10)}).validDefaultHandler)
    assert(skills.GetPassiveBonus116(1,83,15)==0 and skills.GetPassiveBonus116(1,117,-1)==0)
    assert(run("mastery",1,c,0))
    assert(owns(p,tenth) and live[tenth:lower()] and not owns(p,ninth) and not live[ninth:lower()])
    assert(outgoing[#outgoing-1].mode==2 and #outgoing[#outgoing-1].ids==1)
    assert(outgoing[#outgoing-1].ids[1]:lower()==ninth:lower())
    p=login(p.data.spellbook)
    assert(live[tenth:lower()] and not live[ninth:lower()] and live.haste)
end
static.o_s_blood_speed_ii=5
p=login({skills.classes[3].first,"haste","btw_cast_3_4_I",skills.GetSkillSpellId(3,4,1)})
assert(not owns(p,"btw_cast_3_4_I") and not skills.GetSkillCastId(3,4,1))
local first=skills.classes[3].first
local second=skills.classes[3].stem.."_II"
assert(owns(p,first) and live[first:lower()])
p.failSave=true
initialPackets=#outgoing
run("mastery",1,3,0)
assert(owns(p,first) and not owns(p,second) and #outgoing==initialPackets)
assert(p.data.btwSkills.points==30 and p.data.btwSkills.revision==1)
p.failSave=false
assert(run("mastery",2,3,0))
assert(owns(p,second) and live[second:lower()] and not live[first:lower()])
for _,resource in ipairs(skills.resources)do p.data.inventory[#p.data.inventory+1]={refId=resource.id,count=resource.resetCost}end
assert(run("reset",3,0,0))
assert(owns(p,first) and live[first:lower()] and not live[second:lower()] and live.haste)
p=login({"haste",effects.MasteryPassiveId(3,1)})
assert(run("mastery",1,3,0))
assert(owns(p,first) and live[first:lower()] and live.haste and #p.data.spellbook==2)
print("PASS nine original masteries, 206 cleanup, static REMOVE before X, relog, save rollback and reset to I")

-- A changed addon can still supply a rank with the same ID as Spellforge.
-- Test both arrival orders across the player and world-state packet channels.
local trap3="btw_cast_8_8_iii"
local function relogTrap(delayed)
    event("OnPlayerDisconnect",1)
    live,defined,outgoing={}, {}, {}
    currentObjects,liveObjects,dynamicObjects={}, {}, {}
    for id,t in pairs(static)do defined[id]=t;currentObjects[id]={} end
    defined[trap3]=0;currentObjects[trap3]={}
    local account=makePlayer({skills.classes[8].first,skills.GetSkillSpellId(8,8,3),trap3,"haste"})
    account.pid=1;account.hasAccount=true
    account.data.quickKeys={[2]={keyType=1,itemId="BTW_CAST_8_8_II"},[8]={keyType=0,itemId="haste"}}
    account.data.miscellaneous={selectedSpell="btw_cast_8_8_II"}
    function account:LoadQuickKeys()
        assert(owns(self,self.data.quickKeys[2].itemId))
        assert(live[self.data.quickKeys[2].itemId:lower()])
        self.quickSends=(self.quickSends or 0)+1
    end
    function account:LoadSelectedSpell()
        assert(live[self.data.miscellaneous.selectedSpell:lower()])
        self.selectionSends=(self.selectionSends or 0)+1
    end
    Players={[1]=account}
    function account:FinishLogin()
        self:LoadSpellbook()
        if delayedRecords then installRecords(delayedRecords);delayedRecords=nil end
        event("OnPlayerFinishLogin",1)
        event("OnPlayerAuthentified",1)
    end
    delayedRecords=delayed and {} or nil
    event("OnPlayerConnect",1)
    account:FinishLogin()
    assert(defined[trap3]==0 and live[trap3] and live.haste)
    assert(skills.GetSkillLevel(1,8,8)==3 and account.data.btwSkills.points==30)
    assert(#outgoing==2 and outgoing[1].mode==0 and outgoing[2].mode==1)
    -- The server fixture models the legacy native client. The matching native
    -- regression lives in tests/test_spellbook_runtime.c.
    assert((liveObjects[trap3]~=currentObjects[trap3])==delayed)
    assert(account.data.quickKeys[2].itemId:lower()==trap3 and account.data.quickKeys[8].itemId=="haste")
    assert(account.data.miscellaneous.selectedSpell:lower()==trap3)
    assert(account.quickSends==1 and account.selectionSends==1)
    return account
end
local account=relogTrap(false)
account.failSave=true
assert(not run("learn",1,8,8))
assert(account.data.quickKeys[2].itemId:lower()==trap3 and account.quickSends==1)
assert(account.data.miscellaneous.selectedSpell:lower()==trap3 and account.selectionSends==1)
account.failSave=false
assert(run("learn",2,8,8))
assert(not live[trap3] and live.btw_cast_8_8_iv and live.haste)
assert(outgoing[3].mode==2 and outgoing[4].mode==1)
assert(account.data.quickKeys[2].itemId:lower()=="btw_cast_8_8_iv" and account.quickSends==2)
assert(account.data.miscellaneous.selectedSpell:lower()=="btw_cast_8_8_iv" and account.selectionSends==2)
relogTrap(true)
print("PASS relog with overlapping static and dynamic spell IDs and delayed definitions, quick keys and selection follow rank, save rollback")

p=login({skills.classes[8].first,skills.GetSkillSpellId(8,8,3),trap3,"haste"},{
    [1]={keyType=1,itemId="btw_skill_8_8_III"},[2]={keyType="1",itemId="thief_trap_1"},
    [3]={keyType=1,itemId="btw_cast_8_8_X"},[4]={keyType=1,itemId="thief_trap_2"},
    [5]={keyType=2,itemId="thief_trap_1"},[6]={keyType=1,itemId="haste"},
},"btw_skill_8_8_III")
for i=1,3 do assert(p.data.quickKeys[i].itemId:lower()==trap3) end
assert(p.data.quickKeys[4].itemId=="thief_trap_2" and p.data.quickKeys[5].itemId=="thief_trap_1")
assert(p.data.quickKeys[6].itemId=="haste" and p.data.miscellaneous.selectedSpell:lower()==trap3)
local reanimate=assert(skills.GetSkillCastId(3,26,1))
p=login({skills.classes[3].first,skills.GetSkillSpellId(3,26,1)},
    {[1]={keyType=1,itemId="btw_cast_3_26"}})
assert(p.data.quickKeys[1].itemId:lower()==reanimate:lower() and owns(p,reanimate))
print("PASS legacy trap and resurrection slots follow the owned active cast without changing other bindings")

local activeMarker=assert(skills.GetSkillSpellId(1,1,2))
local activeCast=assert(skills.GetSkillCastId(1,1,2))
local passiveMarker
for node,d in ipairs(effects.catalog[1]) do
    if not d.active and not d.projectile and not d.bookCast then
        passiveMarker=skills.GetSkillSpellId(1,node,1)
        if passiveMarker then break end
    end
end
assert(passiveMarker)
p=login({skills.classes[1].first,activeMarker,passiveMarker},{
    [1]={keyType=1,itemId=activeMarker},[2]={keyType=1,itemId=passiveMarker},
},activeMarker)
assert(p.data.quickKeys[1].itemId==activeCast and p.data.miscellaneous.selectedSpell==activeCast and owns(p,activeCast))
assert(p.data.quickKeys[2].itemId==passiveMarker)
print("PASS old active markers use the learned cast while passive entries retain their identity")

-- BrutalCombat is an optional server-wide feature, not a learned node.
-- Exercise real SyncSpellforge/login for ALL classes and a new session.
local function brutalFlags225(expectedEpoch, expectedMarker, expectedChallenge)
    assert(globals.btw_sf_brutalepoch225==expectedEpoch)
    assert(globals.btw_sf_brutalmarker225==nil and globals.btw_sf_brutalchallenge225==nil)
    if expectedEpoch>0 then
        assert(globals.btw_sf_oblivion==expectedMarker and globals.btw_sf_oblivionchallenge==expectedChallenge)
    end
end
-- Current release intentionally keeps the authenticated legacy 225+ mode;
-- exercise the disabled state explicitly rather than assuming an old default.
assert(skills.config.brutalCombat225==true)
assert(skills.config.nativeCombat227==false and skills.config.nativeMovement227==false and skills.config.nativeCorpse230==false)
assert(skills.config.nativeLiving231==false and skills.config.nativeClinch231==false and skills.config.nativeFinisher231==false)
skills.config.brutalCombat225=false
assert(skills.SetOblivionSession(1,111,222));brutalFlags225(0,0,0)
local previousOblivion225=package.loaded["custom.oblivion"]
local verified225
package.loaded["custom.oblivion"]={GetSession=function(pid)return pid==1 and verified225 or nil end}
skills.config.brutalCombat225=true
local previousEpoch=0
for class=1,9 do
    p=login({skills.classes[class].first,"haste"})
    assert(globals.btw_sk_current==class)
    brutalFlags225(0,0,0) -- new login has not passed the session gate
    local recordsBefore,packetsBefore=#outgoing,globalPackets
    local epoch=globals.btw_sf_consumeEpoch
    assert(epoch>0 and epoch~=previousEpoch);previousEpoch=epoch
    assert(skills.SetOblivionSession(1,1000+class,20000+class))
    brutalFlags225(0,0,0) -- an issued challenge alone is not verification
    verified225={id=1000+class,challenge=20000+class,verifiedAt=1,coreVersion=0x00030668}
    assert(skills.SyncSpellforge(1));brutalFlags225(0,0,0) -- old core cannot enable it
    verified225.coreVersion=0x00030669
    recordsBefore,packetsBefore=#outgoing,globalPackets
    assert(skills.SyncSpellforge(1))
    brutalFlags225(epoch,1000+class,20000+class)
    assert(#outgoing==recordsBefore and globalPackets==packetsBefore+1)
    assert(skills.SyncSpellforge(1));brutalFlags225(epoch,1000+class,20000+class)
    assert(globals.btw_sk_current==class and owns(p,skills.classes[class].first) and owns(p,"haste"))
    -- Each new flag is dependent on the existing authenticated native grant,
    -- and enabling any one does not silently enable the other mechanics.
    skills.config.nativeCombat227=true
    skills.config.nativeLiving231=true
    verified225.coreVersion=0x0003066B
    assert(skills.SyncSpellforge(1));assert(globals.btw_sf_livingepoch231==epoch and globals.btw_sf_clinchepoch231==0 and globals.btw_sf_finishepoch231==0)
    skills.config.nativeLiving231=false;skills.config.nativeClinch231=true
    assert(skills.SyncSpellforge(1));assert(globals.btw_sf_livingepoch231==0 and globals.btw_sf_clinchepoch231==epoch and globals.btw_sf_finishepoch231==0)
    skills.config.nativeClinch231=false;skills.config.nativeFinisher231=true
    assert(skills.SyncSpellforge(1));assert(globals.btw_sf_livingepoch231==0 and globals.btw_sf_clinchepoch231==0 and globals.btw_sf_finishepoch231==epoch)
    skills.config.nativeLiving231=true;skills.config.nativeClinch231=true
    verified225.rejected=true
    assert(skills.SyncSpellforge(1));assert(globals.btw_sf_livingepoch231==0 and globals.btw_sf_clinchepoch231==0 and globals.btw_sf_finishepoch231==0)
    verified225.rejected=nil;skills.config.nativeCombat227=false
    skills.config.nativeLiving231=false;skills.config.nativeClinch231=false;skills.config.nativeFinisher231=false
    verified225.rejected=true;assert(skills.SyncSpellforge(1));brutalFlags225(0,0,0)
    verified225.rejected=nil
    verified225.challenge=999;assert(skills.SyncSpellforge(1));brutalFlags225(0,0,0)
    verified225.challenge=20000+class
    skills.config.brutalCombat225=false
    assert(skills.SyncSpellforge(1));brutalFlags225(0,0,0)
    skills.config.brutalCombat225=true
end
skills.ClearOblivionSession99(1);assert(skills.SyncSpellforge(1));brutalFlags225(0,0,0)
skills.config.brutalCombat225=false
package.loaded["custom.oblivion"]=previousOblivion225
print("PASS BrutalCombat opt-in: nine classes, verified new-core session, single flag, relog, disable, no added record or packet")
