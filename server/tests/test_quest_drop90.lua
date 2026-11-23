-- Real production drop callbacks; storage/network fixtures only. No quest GUI.
local root=assert(arg[1]);unpack=unpack or table.unpack
local oldarg=arg;arg={root..'/server/btwDropConfirm.lua','--fixture'}
local fresh=dofile(root..'/server/tests/integration48_test_drop_authority.lua');arg=oldarg
local function deep(t)if type(t)~='table'then return t end;local r={};for k,v in pairs(t)do r[k]=deep(v)end;return r end
local chosen={refId='misc_skull_llevule',charge=-1,enchantmentCharge=-1,soul=''}
local function setup()
 local e=fresh();local p=e.player
 p.data.inventory={{refId=chosen.refId,count=5,charge=-1,enchantmentCharge=-1,soul=''}}
 p.data.equipment={[16]=deep(p.data.inventory[1])}
 p.data.customVariables.btwQuestClaims={source=1}
 -- Fail if the quest full-account/claim traversal is ever reintroduced.
 package.loaded['custom.btwQuestStore']={saveAccount=function()error('no full-account comparison on quest drop')end}
 return e,p
end
local function assertNoWorld(e)
 assert(e.broadcasts==0 and not next(e.cell.data.objectData) and WorldInstance.coreVariables.currentMpNum==0)
 assert(#e.boxes==0 and e.module.pending[1]==nil)
end
local e,p=setup()
p.data.inventory[2]={refId=chosen.refId,count=3,charge=7,enchantmentCharge=-1,soul=''}
p.data.inventory[3]={refId='iron_ingot',count=19,charge=-1,enchantmentCharge=-1,soul=''}
assert(e:request(1,56,chosen));assertNoWorld(e)
assert(#p.data.inventory==2 and p.data.inventory[1].count==3 and p.data.inventory[2].count==19)
assert(p.data.equipment[16]==nil and p.data.customVariables.btwQuestClaims.source==1)
assert(e.writes==1 and e.globals.btw_ob_dropdone==1 and e.globals.btw_ob_dropseq==0 and e.globals.btw_ob_dropready==0)
for _,v in ipairs(e.events)do assert(v~='box:Да;Нет')end
assert(not e:request(1,56,chosen) and e.writes==1)
assert(e.db['player/Tester.json'].inventory[1].count==3)
print('PASS quest immediate forged56/real5 exact-variant debit, one save, no GUI/count handshake/world/duplicate')
e,p=setup();assert(e:request(1,2,chosen));assert(p.data.inventory[1].count==3 and p.data.equipment[16].count==3)
p.data=deep(e.db['player/Tester.json']);assert(p.data.inventory[1].count==3);assertNoWorld(e)
print('PASS partial quest deletion preserves remainder/equipment and current-account claims')
e,p=setup();e.failPath='player/Tester.json';assert(not e:request(1,2,chosen))
assert(p.data.inventory[1].count==5 and p.data.equipment[16].count==5 and not e.module.questBusy90[1]);assertNoWorld(e)
e.failPath=nil;assert(e:request(2,2,chosen));assert(p.data.inventory[1].count==3 and e.writes==2)
print('PASS failed save retains item, closes hidden request, next sequence retries')
e,p=setup();local writer=jsonInterface.quicksave;local reentries=0
jsonInterface.quicksave=function(path,data)
 reentries=reentries+1;assert(reentries==1,'recursive writer hang')
 assert(not e:request(2,2,chosen),'quest writer reentered')
 assert(not e.module.Resync(1,true,chosen))
 for _,name in ipairs({'inventory','equipment','place'})do
  local status=e.module._test[name]({validDefaultHandler=true},1,{action=0,inventory=deep(p.data.inventory),equipment=deep(p.data.equipment)})
  assert(status.btwSecurityBlocked)
 end
 return writer(path,data)
end
assert(e:request(1,56,chosen) and e.writes==1 and reentries==1 and #p.data.inventory==0);assertNoWorld(e)
print('PASS synchronous storage/inventory/equipment/place reentry bounded, no recursive save/resync')
e,p=setup();local loads=0
p.LoadInventory=function(self)
 loads=loads+1;assert(loads==1,'recursive LoadInventory hang')
 assert(not e.module.Resync(1,true))
 assert(e.module._test.inventory({validDefaultHandler=true},1,{action=0,inventory=deep(self.data.inventory)}).btwSecurityBlocked)
end
assert(e:request(1,2,chosen));assert(loads==1 and not e.module.resyncBusy90[1]);assertNoWorld(e)
print('PASS synchronous LoadInventory echo bounded and correction latch cleared')
e,p=setup();local writer2=jsonInterface.quicksave;local oldp=p
jsonInterface.quicksave=function(path,data)
 local r=writer2(path,data)
 for _,fn in ipairs(customEventHooks.handlers.OnPlayerDisconnect)do fn({},1)end
 local replacement=deep(p);replacement.accountName='Replacement';Players[1]=replacement
 return r
end
assert(e:request(1,2,chosen));assert(e.writes==1 and oldp.data.inventory[1].count==3 and e.db['player/Tester.json'].inventory[1].count==3)
assert(e.globals.btw_ob_dropdone==nil and e.module.sessions[1]==nil);assertNoWorld(e)
print('PASS disconnect/PID reuse during save preserves debit without stale-session globals')
e,p=setup();local function generated(id)return type(id)=='string'and id:sub(1,1)=='$'end
logicHandler.IsGeneratedRecord=generated
local records={['$quest']={baseId='$base'},['$base']={baseId=chosen.refId},['$normal']={baseId='iron_ingot'},['$cycle']={baseId='$cycle'}}
logicHandler.GetRecordStoreByRecordId=function()return{data={generatedRecords=records}}end
local policy=require('custom.btwQuestDropPolicy78')
assert(policy.IsQuestItem('$quest')and not policy.IsQuestItem('$normal')and not policy.IsQuestItem('$cycle'))
p.data.inventory[1].refId='$quest';p.data.equipment={};local generatedChosen=deep(chosen);generatedChosen.refId='$quest'
assert(e:request(1,56,generatedChosen));assert(#p.data.inventory==0);assertNoWorld(e)
e,p=setup();logicHandler.IsGeneratedRecord=generated;logicHandler.GetRecordStoreByRecordId=function()return{data={generatedRecords=records}}end
p.data.inventory[1].refId='$normal';p.data.equipment={};generatedChosen.refId='$normal'
assert(e:request(1,2,generatedChosen) and e.module.pending[1] and e.module.pending[1].phase=='waiting')
assert(e.writes==0 and p.data.inventory[1].count==5 and e.globals.btw_ob_dropkind==0)
print('PASS generated base-chain quest classification bounded8; ordinary generated still GUI/ACK')
e,p=setup();p.loggedIn=false
assert(not e:request(1,2,chosen) and not e.module.Request(nil,0,1,2,chosen))
p.loggedIn=true;assert(not e.module.Request(1,0,1,2,nil));assert(e.writes==0)
p.data.inventory={false,{refId='unrelated_bad',count='bad'},deep(chosen)};p.data.inventory[3].count=5;p.data.equipment={}
assert(e:request(2,2,chosen));assert(p.data.inventory[1]==false and p.data.inventory[2].count=='bad'and p.data.inventory[3].count==3)
print('PASS nil/not-login/malformed rejected; unrelated malformed rows preserved')
e=fresh();assert(e:request(1,2));local pending=e.module.pending[1]
assert(not e.module.Gui(1,pending.confirmGui,'0')and e.player.data.inventory[1].count==5)
e:ready();e:yes();assert(e.player.data.inventory[1].count==3 and e.broadcasts==1)
assert(e.cell.data.objectData['0-1'].count==2)
print('PASS ordinary confirmed drop still exact2 world items after Ready+Yes')
