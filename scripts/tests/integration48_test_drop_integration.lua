-- Run the new module with the unmodified CoreScripts 0.8.1 hooks + the shipped inventoryGuard, preserving
-- validator registration order. The server base is not bundled in this package.
-- texlua tests/test_drop_integration.lua scripts/custom/btwDropConfirm.lua <installed-server>/scripts
local modulePath,basePath=assert(arg[1]),assert(arg[2])
local fixturePath=assert(arg[0]):gsub("test_drop_integration.lua$","test_drop_authority.lua")
local original=arg
arg={modulePath,"--fixture"}
local fresh=dofile(fixturePath)
arg=original
unpack=unpack or table.unpack
local function setup()
    local e=fresh()
    BTWDropConfirm=nil;BTWInventoryAuthority=nil
    customEventHooks=dofile(basePath.."/customEventHooks.lua")
    dofile(modulePath:gsub("btwDropConfirm.lua$", "btwSecurityGate.lua"))
    local function deep(t)
        if type(t)~="table"then return t end
        local out={};for key,value in pairs(t)do out[key]=deep(value)end;return out
    end
    tableHelper={getCount=function(t)local n=0;for _ in pairs(t or {})do n=n+1 end;return n end,
        deepCopy=deep,containsValue=function(t,wanted)for _,value in pairs(t or {})do if value==wanted then return true end end;return false end}
    logicHandler.GetChatName=function()return "Tester" end
    tes3mp.GetCell=function()return "Balmora"end
    package.loaded["custom.btwDropConfirm"]=nil
    package.preload["custom.btwDropConfirm"]=function()return dofile(modulePath)end
    e.authority=dofile(modulePath:gsub("btwDropConfirm.lua$", "btwInventoryDrop.lua"))
    e.authority.Config.maxViolationsBeforeKick=99
    package.loaded["custom.inventoryGuard"]=e.authority
    e.module=dofile(modulePath)
    -- Execute the actual BasePlayer LoadEquipment/SaveEquipment methods,
    -- avoiding a mock that accidentally preserves equipment during SET.
    local file=assert(io.open(basePath.."/player/base.lua","r"))
    local source=file:read("*all");file:close()
    local methods=assert(source:match("(function BasePlayer:LoadEquipment%(%).-)function BasePlayer:CleanInventory"))
    BasePlayer={};assert((loadstring or load)(methods))()
    e.player.LoadEquipment=BasePlayer.LoadEquipment;e.player.SaveEquipment=BasePlayer.SaveEquipment
    e.player.previousEquipment={};e.equipmentWire={}
    config.bannedEquipmentItems={}
    inventoryHelper=dofile(basePath.."/inventoryHelper.lua")
    tes3mp.GetEquipmentSize=function()return 19 end
    tes3mp.EquipItem=function(_,slot,refId,count,charge,enchantmentCharge)
        e.equipmentWire[slot]={refId=refId,count=count,charge=charge,enchantmentCharge=enchantmentCharge}
    end
    tes3mp.UnequipItem=function(_,slot)e.equipmentWire[slot]=nil end
    tes3mp.SendEquipment=function()e.events[#e.events+1]="equipment"end
    customEventHooks.triggerHandlers("OnServerPostInit",{validDefaultHandler=true,validCustomHandlers=true},{})
    return e
end
local function incoming(event, ...)
    local args={...}
    local status=customEventHooks.triggerValidators(event,args)
    if event=="OnPlayerEquipment"and status.validDefaultHandler then
        Players[args[1]]:SaveEquipment(args[2])
    end
    customEventHooks.triggerHandlers(event,status,args)
    return status
end
local function item(n, changes)
    local row={refId="iron_ingot",count=n,charge=-1,enchantmentCharge=-1,soul=""}
    for key,value in pairs(changes or {})do row[key]=value end;return row
end

local e=setup()
local handlerRan=false
customEventHooks.registerHandler("OnObjectPlace",function(s)if s.validCustomHandlers then handlerRan=true end end)
local status=incoming("OnObjectPlace",1,"Balmora",{["0-999"]={refId="iron_ingot",count=99,droppedByPlayer=false}})
assert(not status.validDefaultHandler and not handlerRan and e.authority.config.mode == "drop-only",
    "actual registered authority or handlers bypassed drop ownership")
print("PASS integrated ObjectPlace default deny and handler suppression")

e=setup()
status=incoming("OnPlayerInventory",1,{action=0,inventory={item(5,{soul="golden saint"})}})
assert(not status.validDefaultHandler and not status.validDefaultHandler and e.player.data.inventory[1].soul=="",
    "metadata-poison SET survived actual earlier authority validator")
print("PASS integrated earlier Authority SET plan cannot poison inventory")

e=setup()
status=incoming("OnPlayerInventory",1,{action=1,inventory={item(9999)}})
assert(status.validDefaultHandler and e.player.data.inventory[1].count==5,
    "normal ADD was blocked by a whole-inventory credit scanner")
print("PASS normal quest/trade ADD follows CoreScripts without automatic inventory punishment")

e=setup()
status=incoming("OnPlayerSendMessage",1,"/btwodrop 0 1 99999 -1 bf800000 aXJvbl9pbmdvdA -")
assert(not status.validDefaultHandler and e.module.pending[1] and e.player.data.inventory[1].count==5)
status=incoming("OnPlayerInventory",1,{action=2,inventory={item(5)}})
assert(not status.validDefaultHandler and not status.validDefaultHandler and e.player.data.inventory[1].count==5)
local request=e.module.pending[1]
incoming("OnPlayerSendMessage",1,"/btwodropready 1 "..request.nonce)
assert(e.module.pending[1].phase=="confirm")
status=incoming("OnGUIAction",1,request.confirmGui,"0")
assert(not status.validDefaultHandler and #e.player.data.inventory==0 and e.broadcasts==1)
assert(e.authority.config.mode == "drop-only","old deferred-drop path unexpectedly activated")
print("PASS integrated request/early REMOVE/ready/Yes produces one authoritative object")

e=setup()
e.player.data.inventory={item(1),item(1,{refId="shield"})}
e.player.data.equipment={[16]=item(1),[17]=item(1,{refId="shield"})}
assert(e:request())
assert(e.equipmentWire[16].refId=="iron_ingot"and e.equipmentWire[17].refId=="shield")
local waiting=e.module.pending[1];e.module.Gui(1,waiting.waitGui,"0")
assert(e.equipmentWire[16].refId=="iron_ingot"and e.equipmentWire[17].refId=="shield")
assert(e:request(2));e:ready();e:yes()
assert(e.equipmentWire[16]==nil and e.equipmentWire[17].refId=="shield")
assert(e.db["player/Tester.json"].equipment[16]==nil and #e.player.data.inventory==1)
print("PASS actual BasePlayer equipment restore survives Request/Cancel and cannot recreate dropped gear")

e=setup()
e.player.data.inventory={item(1,{charge=10}),item(1000,{charge=20}),item(1000,{refId="arrow"})}
e.player.data.equipment={[16]=item(1,{charge=10})}
e.player.previousEquipment={[16]=item(1,{charge=10})}
status=incoming("OnPlayerEquipment",1,{equipment={[16]=item(1000,{charge=10})}})
assert(not status.validDefaultHandler and e.player.data.inventory[1].count==1)
status=incoming("OnPlayerEquipment",1,{equipment={[16]=item(1000,{refId="arrow"})}})
assert(not status.validDefaultHandler and e.player.data.inventory[1].count==1)
assert(e.player.data.inventory[2].count==1000 and e.player.data.equipment[16].refId=="arrow")
print("PASS actual registration pipeline rejects cross-variant count inflation and bypasses unsafe SaveEquipment")

e=setup()
e.player.data.inventory={item(1,{charge=100,enchantmentCharge=50}),item(1,{refId="shield"})}
e.player.data.equipment={[16]=item(1,{charge=100,enchantmentCharge=50}),[17]=item(1,{refId="shield"})}
for _,condition in ipairs({{99,40},{100,40},{100,60}})do
    status=incoming("OnPlayerEquipment",1,{equipment={[16]=item(1,{charge=condition[1],enchantmentCharge=condition[2]})}})
    local updated;for _,row in pairs(e.player.data.inventory)do if row.refId=="iron_ingot"then updated=row end end
    assert(not status.validDefaultHandler and updated.count==1)
    assert(updated.charge==condition[1]and updated.enchantmentCharge==condition[2])
end
assert(e:request(1,1,item(1,{charge=100,enchantmentCharge=60})))
assert(e.equipmentWire[16].charge==100 and e.equipmentWire[16].enchantmentCharge==60)
e.module.Gui(1,e.module.pending[1].waitGui,"0")
print("PASS actual Authority and BasePlayer pipeline preserves wear repair and recharge through resync")

e=setup()
e.player.data.inventory={item(2,{charge=20,enchantmentCharge=5}),item(3,{charge=80,enchantmentCharge=30})}
status=incoming("OnPlayerInventory",1,{action=0,inventory={item(1,{charge=100,enchantmentCharge=50}),item(4,{charge=90,enchantmentCharge=40})}})
assert(not status.validDefaultHandler and #e.player.data.inventory==2)
local total=0;for _,row in pairs(e.player.data.inventory)do total=total+row.count;assert(row.charge>=90)end
assert(total==5 and e.db["player/Tester.json"].inventory)
print("PASS actual earlier Authority SET plan cannot overwrite condition-only repair and recharge")

e=setup()
e.player.data.inventory={item(1),item(1,{refId="shield"})}
e.player.data.equipment={[16]=item(1),[17]=item(1,{refId="shield"})}
status=incoming("OnPlayerInventory",1,{action=1,inventory={item(999999)}})
assert(status.validDefaultHandler and not e.player.loads)
e.authority.Resync(1,true);assert(e.player.loads==1)
assert(e.equipmentWire[16].refId=="iron_ingot"and e.equipmentWire[17].refId=="shield")
local n=#e.events;local loads=e.player.loads
assert(e.authority.Resync(1,false)==false and #e.events==n and e.player.loads==loads)
e.now=1500
status=incoming("OnPlayerInventory",1,{action=0,inventory={item(999999)}})
assert(not status.validDefaultHandler and e.player.loads==loads+1)
assert(e.equipmentWire[16].refId=="iron_ingot"and e.equipmentWire[17].refId=="shield")
assert(e.player.data.inventory[1].count==1 and e.player.data.inventory[2].count==1)
print("PASS ordinary ADD remains permitted; explicit resync and forged SET preserve equipment/cooldown")
print("PASS all 9 CoreScripts 0.8.1 + RC48 integration tests")
