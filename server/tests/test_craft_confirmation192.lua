-- Run from the project root with Lua 5.1 or LuaJIT.
local json=dofile("source/quest/source/tests/vendor/dkjson.lua")
local function read(path)
    local file=assert(io.open("server/data/"..path,"rb"))
    local bytes=file:read("*all")
    file:close()
    return assert(json.decode(bytes))
end
local sends, handlers, now, applied = {}, {}, 1000, 0
local catalogAvailable,errors=true,{}
local catalog=read("custom/BTWCraftCatalog186.json")
local actualMaster=catalog.masters.E51A367F.items
catalog.masters["83DB79E8"].items["steel broadsword"][6]=true
-- Illustrate a catalogue augmented from the authoritative master by the indexer.
actualMaster["steel broadsword"][6]=true
actualMaster["fixture_scroll"]={50,"book",-1,false,0,true}
actualMaster["fixture_potion"]={50,"potion",-1,false,0,true}
local blocked=read("custom/quests_items.json")
local station={products={fixture={recipe={["STEEL SHORTSWORD"]={need=1}}}}}
local expectedRef,expectedSpheres,expectedGold
local character={data={equipment={}},IsLoggedIn=function()return true end}
Players={[1]=character}
config={enforceDataFiles=true}
clientDataFiles={"Morrowind.esm"}
jsonInterface={load=function(path)
    if path=="requiredDataFiles.json" then return {{["Morrowind.esm"]={"0xE51A367F"}}} end
    if path=="custom/BTWCraftCatalog186.json" then return catalogAvailable and catalog or nil end
    if path=="custom/quests_items.json" then return blocked end
    if path=="custom/Craft.json" then return {stations={forge=station}} end
    if path=="custom/itemNamesLookup.json" then return {} end
    error("Unexpected read "..path)
end}
local records={}
logicHandler={GetRecordStoreByRecordId=function(id)return records[id]end}
enumerations={log={ERROR=2,INFO=0}}
tes3mp={
    GetMillisecondsSinceServerStart=function()return now end,
    SendMessage=function(pid,line,others)assert(pid==1 and not others);sends[#sends+1]=line end,
    LogMessage=function(level,message)if level==2 then errors[#errors+1]=message end end,
}
customEventHooks={registerHandler=function(event,fn)handlers[event]=fn end}
customCommandHooks={registerCommand=function()end}
package.loaded["custom.btwAuctionCore"]=dofile("server/btwAuctionCore.lua")
local trade=dofile("server/btwAuctionConfig.lua")
package.loaded["custom.btwAuctionConfig"]=trade
package.loaded["custom.btwQuestPolicyProfile"]=dofile("server/btwQuestPolicyProfile.lua")
package.loaded["custom.btwQuestDropPolicy78"]=dofile("server/btwQuestDropPolicy78.lua")
package.loaded["custom.btwDropConfirm"]={pending={}}
package.loaded["custom.btwAuction"]={
    CraftReady186=function()return true end,
    isSynchronizing=function()return false end,
    ApplyCraft186=function(pid,deltas)
        assert(pid==1 and #deltas==6)
        for i=1,5 do
            assert(deltas[i].count==-(i==5 and expectedGold or expectedSpheres))
        end
        assert(deltas[6].item.refId==expectedRef and deltas[6].count==1)
        applied=applied+1;return true
    end,
}
local craft=dofile("server/btwCraft186.lua")
handlers.OnServerPostInit()
package.loaded["custom.btwCraft186"]=craft
package.loaded["custom.playerKillCount.main"]={}
tableHelper={getCount=function(t)local count=0;for _ in pairs(t) do count=count+1 end;return count end}
dofile("server/Craft.lua")
handlers.OnServerPostInit()

local function command(...)
    now=now+1000
    sends={}
    craft.command(1,{"btwcraft",...})
    return sends
end
local function nonceOf(lines,tab,exchangeCount)
    local nonce,each,rows=lines[1]:match("|B|"..tab.."|0|%d+|(%d+)|(%d+)|(%d+)")
    assert(nonce and tonumber(each)==exchangeCount and #lines==tonumber(rows)+2)
    return nonce,tonumber(rows)
end
local function fromhex(text)
    return (text:gsub("..",function(part)return string.char(tonumber(part,16))end))
end
local function readRecipe(lines)
    local ref,value,spheres,gold=lines[2]:match("|I|1|([0-9a-f]+)|1|%-1|%-1%.%d+||(%d+)|(%d+)|(%d+)")
    expectedRef=fromhex(assert(ref))
    expectedSpheres,expectedGold=tonumber(spheres),tonumber(gold)
    local pricedSpheres,pricedGold=craft.cost(tonumber(value))
    assert(expectedSpheres==pricedSpheres and expectedGold==pricedGold)
    assert(actualMaster[expectedRef][5]>0 and expectedSpheres<=100 and expectedGold<=10000000)
end

assert(command("ready")[1]=="@BC1|0|V\n")
character.data.inventory="recipe browsing must not walk inventory"
local page=command(1,"page",2,0)
local nonce,rows=nonceOf(page,2,0);assert(rows==14)
readRecipe(page)
character.data.inventory={}
for _,currency in ipairs(trade.currencies)do
    local count=currency.id=="gold_001" and expectedGold or expectedSpheres
    character.data.inventory[#character.data.inventory+1]={refId=currency.id,count=count}
end
local drop=package.loaded["custom.btwDropConfirm"]
drop.pending[1]={}
assert(command(2,"act",2,nonce,1)[1]:find("|E|",1,true) and applied==0)
drop.pending[1]=nil
nonce=nonceOf(command(3,"page",2,0),2,0)
local rng=math.random;math.random=function(first,last)assert(first==1 and last==2);return 1 end
assert(command(4,"act",2,nonce,1)[1]:find("|D|",1,true) and applied==1)
assert(command(4,"act",2,nonce,1)[1]:find("|E|",1,true) and applied==1)
math.random=rng
character.data.inventory={
    {refId="GOLD_001",count=expectedGold},{refId="aaa_nerevar_fallen_life_2",count=42},
    {refId=blocked[1].refId,count=1},{refId="Steel Shortsword",count=1},
}
local breakdown=command(5,"page",1,0)
local exchangeNonce,freeRows=nonceOf(breakdown,1,42)
assert(freeRows==0)
local adapter=package.loaded["custom.btwAuction"]
adapter.ApplyCraft186=function(pid,deltas)
    assert(pid==1 and #deltas==2 and deltas[1].count==-40 and deltas[2].count==1)
    assert(deltas[1].item.refId=="aaa_nerevar_fallen_life_2" and deltas[2].item.refId=="aaa_nerevar_fallen_39_2")
    applied=applied+1;return true
end
assert(command(6,"act",1,exchangeNonce,0)[1]:find("|D|",1,true) and applied==2)

-- Use the real catalog's blocked categories, including unflagged master keys.
local function inInventory(ids)
    character.data.inventory={}
    for _,id in ipairs(ids) do character.data.inventory[#character.data.inventory+1]={refId=id,count=1} end
end
local function listed(lines,expected)
    local actual={}
    for _,line in ipairs(lines)do
        local ref=line:match("|I|%d+|([0-9a-f]+)|")
        if ref then actual[#actual+1]=fromhex(ref):lower() end
    end
    assert(#actual==#expected,table.concat(actual,","))
    for i,ref in ipairs(expected)do assert(actual[i]==ref,actual[i]) end
end

local disallowed={"CLAS_PIECES","w_wave_orb","arm_orb","sk_quiver"}
local counts={lights=0,projectiles=0,flaggedKeys=0,legacyKeys=0,ammoPacks=0,spheres=0,coins=0}
for id,row in pairs(actualMaster) do
    local category
    if id:sub(1,#"aaa_nerevar_fallen_")=="aaa_nerevar_fallen_" then category="spheres"
    elseif id:sub(1,5)=="gold_" then category="coins"
    elseif row[2]=="light" then category="lights"
    elseif row[2]=="weapon" and row[3]>=11 then category="projectiles"
    elseif row[2]=="miscellaneous" and row[4] then category="flaggedKeys"
    elseif row[2]=="miscellaneous" and (id:find("%f[%w]key%f[^%a]") or id:find("%f[%w]keyring%f[^%a]")) then category="legacyKeys"
    elseif row[2]=="miscellaneous" and id:match("^ab_w_.*arrow%d+x$") then category="ammoPacks" end
    if category then counts[category]=counts[category]+1;disallowed[#disallowed+1]=id end
end
assert(counts.lights>3500 and counts.projectiles>700 and counts.flaggedKeys>1500 and counts.legacyKeys>=120)
assert(counts.spheres==119 and counts.coins==8 and counts.ammoPacks==18)
inInventory(disallowed)
local none=command(7,"page",1,0)
assert(#none==2 and none[1]:find("|B|1|0|0|",1,true))
print(("PASS %d master items excluded, including %d projectile records, %d arrow packs and %d legacy keys")
    :format(#disallowed,counts.projectiles,counts.ammoPacks,counts.legacyKeys))

local function record(id,category,data,generated)
    local key=generated and "generatedRecords" or "permanentRecords"
    records[id]={storeType=category,data={[key]={[id]=data}}}
end
record("fixture_root","miscellaneous",{baseId="key_temple_01"})
record("fixture_derived","miscellaneous",{baseId="FIXTURE_ROOT"},true)
record("fixture_key","miscellaneous",{keyState=1},true)
record("fixture_lamp","light",{flags=2,value=30},true)
record("fixture_arrow","weapon",{subtype=12,value=60})
record("fixture_missing_base","miscellaneous",{baseId="missing"},true)
record("misc_clothbolt_01","miscellaneous",{baseId="fixture_cycle"})
record("fixture_cycle","miscellaneous",{baseId="misc_clothbolt_01"},true)
record("misc_clothbolt_02","miscellaneous",{baseId="key_temple_01"})
record("fixture_legacy_base","miscellaneous",{baseId="misc_clothbolt_02"},true)
record("fixture_station_material","weapon",{baseId="steel shortsword"})
record("fixture_sword","weapon",{baseId="steel broadsword"},true)
record("fixture_enchantment","enchantment",{effects={{id=14,magnitude=1}}},true)
record("fixture_missing_enchantment","weapon",{baseId="steel club",enchantmentId="missing"},true)
assert(not craft.CanDisassemble("fixture_missing_enchantment"))
record("steel broadsword","weapon",{value=45,subtype=0})
assert(not craft.CanDisassemble("steel broadsword"))
records["steel broadsword"]=nil
record("fixture_unenchanted","weapon",{baseId="steel broadsword",enchantmentId=""},true)
record("fixture_enchanted","weapon",{baseId="steel club",enchantmentId="fixture_enchantment"},true)
record("fixture_generated_scroll","book",{baseId="fixture_scroll",enchantmentId="fixture_enchantment"},true)
assert(not craft.CanDisassemble("steel club") and craft.CanDisassemble("STEEL BROADSWORD"))
assert(craft.CanDisassemble("fixture_enchanted") and not craft.CanDisassemble("fixture_unenchanted"))
assert(not craft.CanDisassemble("fixture_scroll") and not craft.CanDisassemble("fixture_generated_scroll"))
local fixture={"fixture_derived","fixture_key","fixture_lamp","fixture_arrow","fixture_missing_base",
    "misc_clothbolt_01","fixture_legacy_base","fixture_station_material","fixture_sword","misc_clothbolt_03",
    "fixture_enchanted","fixture_unenchanted","fixture_scroll","fixture_generated_scroll","fixture_potion","steel club"}
inInventory(fixture)
local allowed=command(8,"page",1,0)
listed(allowed,{"fixture_enchanted","fixture_sword"})
local staleNonce=nonceOf(allowed,1,0)
record("steel broadsword","weapon",{enchantmentId=""})
assert(command(9,"act",1,staleNonce,2)[1]:find("|E|",1,true) and applied==2)

records["steel broadsword"]=nil
inInventory({"steel broadsword"})
local materialNonce=nonceOf(command(10,"page",1,0),1,0)
station.products.fixture.recipe["Steel BroadSword"]={need=1}
handlers.OnServerPostInit()
assert(command(11,"act",1,materialNonce,1)[1]:find("|E|",1,true) and applied==2)
listed(command(12,"page",1,0),{})

station.products.fixture.recipe["Steel BroadSword"]=nil
handlers.OnServerPostInit()
local ordinaryNonce=nonceOf(command(13,"page",1,0),1,0)
adapter.ApplyCraft186=function(pid,deltas)
    assert(pid==1 and #deltas==2 and deltas[1].item.refId=="steel broadsword" and deltas[1].count==-1)
    assert(deltas[2].count>=1)
    applied=applied+1;return true
end
assert(command(14,"act",1,ordinaryNonce,1)[1]:find("|D|",1,true) and applied==3)
assert(command(15,"act",1,ordinaryNonce,1)[1]:find("|E|",1,true) and applied==3)
print("PASS live station recipe protection, permanent/generated ancestry, stale selections and one confirmed debit")
print("PASS creation costs, inventory synchronization fence and exchange of 40 spheres")

-- Production auction adapter, with saves and TES3MP packets recorded in memory.
local bootCraft=handlers.OnServerPostInit
local inventoryCore=package.loaded["custom.btwAuctionCore"]
local files,savedPackets,currentPacket={}, {}, nil
local loadFixture=jsonInterface.load
jsonInterface.load=function(path)
    if path==trade.blacklist then return loadFixture(path) end
    return inventoryCore.copy(files[path])
end
jsonInterface.save=function(path,value) files[path]=inventoryCore.copy(value);return true end
config.dataPath="/nonexistent/btw-craft-test"
enumerations.inventory={SET=0}
customEventHooks.registerValidator=function()end
tes3mp.LogMessage=function()end
tes3mp.CreateTimerEx=function()return 0 end
tes3mp.StartTimer=function(id)assert(id==0)end
tes3mp.ClearInventoryChanges=function(pid)assert(pid==1);currentPacket={} end
tes3mp.SetInventoryChangesAction=function(pid,action)assert(pid==1 and action==0)end
tes3mp.SendInventoryChanges=function(pid)assert(pid==1);savedPackets[#savedPackets+1]=currentPacket end
packetBuilder={AddPlayerInventoryItemChange=function(pid,item)
    assert(pid==1);currentPacket[#currentPacket+1]=inventoryCore.copy(item)
end}
package.loaded["custom.btwAuctionDiagnostics92"]=dofile("server/btwAuctionDiagnostics92.lua")
local actualAdapter=dofile("server/btwAuction.lua")
package.loaded["custom.btwAuction"]=actualAdapter
character.accountFile="CraftFixture.json"
character.data.inventory={
    {refId="steel broadsword",count=3,bound=true},
    {refId="steel broadsword",count=1},
    {refId="gold_001",count=5,bound=true},
}
actualAdapter.OnServerPostInit()
assert(not actualAdapter.CraftReady186(1))
local normalLoad=jsonInterface.load
jsonInterface.load=function(path)
    if path=="custom/BTWCraftCatalog186.json" or path=="requiredDataFiles.json" then return loadFixture(path) end
    return normalLoad(path)
end
clientDataFiles={}
-- Run the current craft startup hook with actual data before the master list callback.
bootCraft()
now=now+1000
craft.command(1,{"btwcraft","ready"})
assert(actualAdapter.CraftReady186(1))
jsonInterface.load=normalLoad
assert(not actualAdapter.ApplyCraft186(1,{{item={refId="steel broadsword"},count=-2}}))
assert(#savedPackets==0 and not files["player/CraftFixture.json"])
local liveNonce,liveRows=nonceOf(command(16,"page",1,0),1,0)
assert(liveRows==1)
math.random=function(first,last)
    if first==1 and last==10000 then return 1000 end
    assert(first==10 and last==50);return 20
end
assert(command(17,"act",1,liveNonce,1)[1]:find("|D|",1,true))
math.random=rng
local amounts={}
for _,item in ipairs(character.data.inventory) do
    amounts[item.refId..(item.bound and " bound" or " free")]=item.count
end
assert(amounts["steel broadsword bound"]==3 and not amounts["steel broadsword free"])
assert(amounts["gold_001 bound"]==5 and amounts["gold_001 free"]==20)
assert(#savedPackets==1 and files["player/CraftFixture.json"].customVariables.btwCraftReceipt186==1)
assert(command(18,"act",1,liveNonce,1)[1]:find("|E|",1,true) and #savedPackets==1)
print("PASS production save and sync adapter spends the free copy and preserves identical bound stacks")


catalogAvailable=false;now=now+11000
jsonInterface.load=function(path)
    if path=="custom/BTWCraftCatalog186.json" or path=="requiredDataFiles.json" then return loadFixture(path) end
    return normalLoad(path)
end
tes3mp.LogMessage=function(level,message)if level==2 then errors[#errors+1]=message end end
local retryCraft=dofile("server/btwCraft186.lua")
handlers.OnServerPostInit()
assert(#errors==1 and errors[1]:find("BTWCraftCatalog186.json",1,true))
retryCraft.command(1,{"btwcraft","ready"})
sends={};retryCraft.open(1,2);assert(sends[1]=="@BC1|0|O|2\n")
sends={};retryCraft.command(1,{"btwcraft","1","page","2","0"})
assert(#sends==1 and sends[1]:find("@BC1|1|E|",1,true))
catalogAvailable=true;now=now+11000
clientDataFiles={"Morrowind.esm","Morrowind.esm"}
sends={};retryCraft.command(1,{"btwcraft","2","page","2","0"})
assert(#sends==16 and sends[1]:find("@BC1|2|B|2|0|",1,true))
print("PASS craft error is finite and the original catalogue loads after data becomes available")

-- CoreScripts merges each hook's return value into the event status.
-- Check both outcomes with the real dispatcher, including the reported load order.
local hooksPath="source/vendor/tes3mp_0_8_1/rc48_security/customEventHooks.lua"
local master={["Morrowind.esm"]={"0x83DB79E8"}}
local pinnedAddon={["Addon.esp"]={"0xDEADBEEF"}}
local otherData={["Other.esm"]={"0x00001234"}}
local function entries(flag, value)
    return {
        ["steel broadsword"]={18,"weapon",0,false,0,false},
        ["addon blade"]={value,"weapon",0,false,0,flag},
        ["stable ring"]={80,"clothing",-1,false,0,true},
        ["addon scroll"]={500,"book",-1,false,0,true},
        ["addon arrow"]={500,"weapon",12,false,0,true},
    }
end
catalog.loadOrders={
    ["morrowind.esm=83DB79E8|other.esm=00001234|addon.esp=DEADBEEF"]={
        items=entries(true,40),enchantments={plugin_enchantment=true}},
    ["morrowind.esm=83DB79E8|other.esm=00001234|addon.esp=FFFFFFFF"]={
        items=entries(false,30),enchantments={plugin_enchantment=true}},
}
record("fixture_plugin_rune","armor",{value=34,enchantmentId="PLUGIN_ENCHANTMENT"},true)
local cases={
    {name="master-only",required={master},requested={"Morrowind.esm"},blade=true},
    {name="addon-empty-crc",required={master,{["addon.esp"]={}}},requested={"Morrowind.esm","addon.esp"}},
    {name="addon-new-crc",required={{["ADDON.ESP"]={"0xDEADBEEF"}},master},
        requested={"Morrowind.esm","Addon.esp","ADDON.ESP"}},
    {name="addon-in-client-list",required={master},requested={"Morrowind.esm","addon.esp"}},
    {name="addon-override-known-checksum",
        required={{["morrowind.esm"]={"0x83DB79E8"},["addon.esp"]={"0xFFFFFFFF"}}},
        requested={"morrowind.esm","addon.esp"}},
    {name="unsupported-master",required={{["Morrowind.esm"]={"0x00000001"}},{["addon.esp"]={}}},
        requested={"Morrowind.esm","addon.esp"},errorText="CRC 0x00000001"},
    {name="missing-master",required={{["addon.esp"]={}}},requested={"addon.esp"},
        errorText="отсутствует CRC Morrowind.esm"},
    {name="other-required-plugin",required={master,{["another.esp"]={}}},requested={}},
    {name="other-requested-plugin",required={master,{["addon.esp"]={}}},
        requested={"Morrowind.esm","addon.esp","another.esp"}},
    {name="indexed-plugins",required={master,otherData,pinnedAddon},
        requested={"Morrowind.esm","other.esm","addon.esp"},ring=true,pluginBlade=true},
    {name="indexed-before-client-list",required={master,otherData,pinnedAddon},
        requested={},ring=true,pluginBlade=true},
    {name="changed-load-order",required={master,pinnedAddon,otherData},requested={}},
    {name="multiple-indexed-versions",
        required={master,otherData,{["Addon.esp"]={"0xDEADBEEF","0xFFFFFFFF"}}},requested={},ring=true},
    {name="missing-version",
        required={master,otherData,{["addon.esp"]={"0xDEADBEEF","0x11111111"}}},requested={}},
    {name="unknown-extra-in-client-list",required={master,otherData,pinnedAddon},
        requested={"Morrowind.esm","Other.esm","Addon.esp","external.esm"}},
}
for _,case in ipairs(cases) do
    customEventHooks=dofile(hooksPath)
    clientDataFiles=case.requested
    jsonInterface.load=function(path)
        if path=="requiredDataFiles.json" then return case.required end
        return loadFixture(path)
    end
    errors={};now=now+11000
    local instance=dofile("server/btwCraft186.lua")
    local nextHook=false
    customEventHooks.registerHandler("OnServerPostInit",function(status)
        assert(status.validDefaultHandler==true and status.validCustomHandlers==true)
        nextHook=true
    end)
    local start=customEventHooks.triggerValidators("OnServerPostInit",{})
    customEventHooks.triggerHandlers("OnServerPostInit",start,{})
    assert(nextHook,case.name)
    if case.errorText then
        assert(#errors==1 and errors[1]:find(case.errorText,1,true),case.name)
    else
        assert(#errors==0,case.name)
    end

    sends={};instance.command(1,{"btwcraft","ready"})
    sends={};instance.command(1,{"btwcraft","1","page","2","0"})
    if case.errorText then
        assert(#sends==1 and sends[1]:find("@BC1|1|E|",1,true),case.name)
    else
        assert(#sends==16 and sends[1]:find("@BC1|1|B|2|0|",1,true),case.name)
        assert(instance.CanDisassemble("steel broadsword")==not not case.blade,case.name)
        assert(instance.CanDisassemble("addon blade")==not not case.pluginBlade,case.name)
        assert(instance.CanDisassemble("stable ring")==not not case.ring,case.name)
        assert(instance.CanDisassemble("fixture_plugin_rune")==not not case.ring,case.name)
        assert(not instance.CanDisassemble("addon scroll") and not instance.CanDisassemble("addon arrow"),case.name)
    end
end
customEventHooks=dofile(hooksPath)
dofile("server/btwCraft186.lua")
local preserved=false
customEventHooks.registerHandler("OnServerPostInit",function(status)
    preserved=status.validDefaultHandler==false and status.validCustomHandlers==false
end)
customEventHooks.triggerHandlers("OnServerPostInit",customEventHooks.makeEventStatus(false,false),{})
assert(preserved)
print("PASS additional ESM/ESP compatibility, indexed load order and checksum variants, strict disassembly and preserved startup status")
