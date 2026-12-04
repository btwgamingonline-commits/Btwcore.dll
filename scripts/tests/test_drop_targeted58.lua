-- Uses actual CoreScripts hook registry and real drop transaction. Only the
-- network transport/store is a fixture; packet payloads are asserted exactly.
local root=assert(arg[1]);unpack=unpack or table.unpack
table.insert(package.searchers or package.loaders,1,function(n)
 if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end
end)
local original=arg;arg={root..'/server/btwDropConfirm.lua','--fixture'}
local fresh=dofile(root..'/server/tests/integration48_test_drop_authority.lua');arg=original
local e=fresh();local p=e.player
local other={refId='unrelated_quest_item',count=12345,charge=-1,enchantmentCharge=-1,soul=''}
local variant={refId='iron_ingot',count=3,charge=12,enchantmentCharge=-1,soul=''}
p.data.inventory[2]=other;p.data.inventory[3]=variant
e.clientInventory={{refId='iron_ingot',count=56,charge=-1,enchantmentCharge=-1,soul=''},other,variant}
local changes,action,packets={},0,{}
tes3mp.ClearInventoryChanges=function(pid)assert(pid==1);changes={}end
tes3mp.SetInventoryChangesAction=function(pid,a)action=a end
tes3mp.AddItemChange=function(pid,refId,count,charge,enchantmentCharge,soul)
 assert(pid==1 and refId=='iron_ingot','unrelated refId transmitted')
 changes[#changes+1]={refId=refId,count=count,charge=charge,enchantmentCharge=enchantmentCharge,soul=soul}
end
tes3mp.SendInventoryChanges=function(pid)
 packets[#packets+1]={action=action,items=changes}
 if action==2 then
  for i=#e.clientInventory,1,-1 do if e.clientInventory[i].refId=='iron_ingot'then table.remove(e.clientInventory,i)end end
 elseif action==1 then for _,item in ipairs(changes)do e.clientInventory[#e.clientInventory+1]=item end
 else error('full inventory SET during targeted drop')end
end
assert(e:request(1,56));local request=e.module.pending[1]
assert(request.available==5 and request.quantity==5 and request.phase=='waiting')
assert(#packets==2 and packets[1].action==2 and packets[1].items[1].count==2147483647)
assert(packets[2].action==1 and #packets[2].items==2)
assert(p.data.inventory[1].count==5 and p.data.inventory[2]==other and p.data.inventory[3]==variant)
assert(e.clientInventory[1]==other and other.count==12345 and #e.clientInventory==3)
assert(not e.module.Gui(1,request.confirmGui,'0'))
assert(e.module.Ready(1,request.sequence,request.nonce))
-- Unrelated normal inventory event never initiates any packet correction.
local before=#packets
e.module._test.inventory({validDefaultHandler=true,validCustomHandlers=true},1,{action=1,inventory={{refId='quest_reward',count=7}}})
assert(#packets==before)
-- A concurrent legitimate count change invalidates old ready/confirmation.
p.data.inventory[1].count=4;e.now=2000
assert(e.module.Status(1,request.sequence));assert(request.phase=='waiting'and request.available==4 and request.quantity==4)
assert(e.module.Ready(1,request.sequence,request.nonce))
assert(e.module.Gui(1,request.confirmGui,'0'))
local world=0;for _,item in pairs(e.cell.data.objectData)do world=world+item.count end
assert(world==4 and p.data.inventory[1].refId==other.refId and p.data.inventory[1].count==12345 and p.data.inventory[2].charge==12)
assert(other.count==12345 and p.data.inventory[2].count==3)
print('PASS selected-refId-only REMOVE/ADD: forged56 to real5, all server variants restored, unrelated12345 untouched, no inventory SET, live count change to4, confirmed debit/world exactly4')
-- Prove legacy callbacks are detached even when an existing server boot list
-- requires an old module before CoreIntegration.
BTWDropConfirm=nil;BTWInventoryAuthority=nil
package.loaded['custom.inventoryGuard']=nil;package.loaded['custom.btwInventoryDrop']=nil;package.loaded['custom.btwDropConfirm']=nil
customEventHooks=dofile(root..'/source/vendor/tes3mp_0_8_1/rc48_security/customEventHooks.lua')
local kicks=0
local old=assert(load('return function() error("obsolete inventory kick reached") end','@scripts/custom/inventoryGuard.lua'))()
local good=function()return nil end
customEventHooks.registerValidator('OnPlayerInventory',old);customEventHooks.registerValidator('OnPlayerInventory',good)
customEventHooks.registerHandler('OnPlayerAuthentified',old)
local authority=require('custom.btwInventoryDrop')
assert(authority.config.mode=='drop-only')
for _,rows in pairs(customEventHooks.validators)do for _,callback in ipairs(rows)do assert(callback~=old)end end
for _,rows in pairs(customEventHooks.handlers)do for _,callback in ipairs(rows)do assert(callback~=old)end end
local found=false;for _,callback in ipairs(customEventHooks.validators.OnPlayerInventory)do found=found or callback==good end
customEventHooks.triggerHandlers('OnServerPostInit',customEventHooks.makeEventStatus(true,true),{})
assert(found and io.open(root..'/server/inventoryGuard.lua')==nil and io.open(root..'/server/BTWInventoryAuthority.lua')==nil)
print('PASS old inventory punishment callbacks removed by exact owned source filename; other modules retained; live guard has no kick/ban implementation')
