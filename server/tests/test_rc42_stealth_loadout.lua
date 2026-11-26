-- Run the actual complete server module with network/persistence boundaries mocked.
local source=assert(arg[1]);local handlers,validators,commands={},{},{}
local root=assert(source:match("^(.*)/server/weaponMastery%.lua$"))
package.path=root.."/source/quest/source/tests/vendor/?.lua;"..package.path
table.insert(package.loaders or package.searchers,1,function(name)
 if package.preload[name] then return package.preload[name] end
 local module=name:match("^custom%.([%w_]+)$")
 if module then return loadfile(root.."/server/"..module..".lua") end
end)
package.preload["cell.base"]=function()return {RequestContainers=function()end}end
local function register(t,name,fn)t[name]=t[name] or {};table.insert(t[name],fn)end
customEventHooks={registerHandler=function(n,f)register(handlers,n,f)end,registerValidator=function(n,f)register(validators,n,f)end,
 makeEventStatus=function(default,custom)return {validDefaultHandler=default,validCustomHandlers=custom}end}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
enumerations={equipment={CARRIED_RIGHT=16,CARRIED_LEFT=17},spellbook={ADD=1,REMOVE=2},log={INFO=1,ERROR=2},inventory={ADD=1,REMOVE=2}}
local class,shieldRank=8,0
local level,cell,adds,removes,syncs,timers,equipmentLoads,saves=1,'Balmora',0,0,0,{},0,0
local unlock={twoHand=true,meleeMode=2,thrown=true}
local file=assert(io.open(root..'/server/btwSkills.lua','rb'))
local skillSource=file:read('*a');file:close()
local allowPair=assert(loadstring(skillSource:match('(local handedness.-\nend)'):gsub('function M%.CanUseOffhandWeapon','return function')))()
local skill={Effects={catalog={}},GetSkillLevel=function(pid,c,n)return c==8 and n==14 and level or (c==5 and n==11 and shieldRank or 0) end,
 GetCurrentClassId=function()return class end,
 GetWeaponUnlockState=function()return unlock end,
 CanUseOffhandWeapon=allowPair,
 SyncSpellforge=function()syncs=syncs+1 end}
package.preload['custom.btwSkills']=function()return skill end
jsonInterface={load=function(path)
 if path:find('shortsword',1,true)then return {dagger=true}end
 if path:find('thrown_refs',1,true)then return {stock_knife=true}end
 if path=='custom/WeaponType/merged_types.json'then
  return {master='Morrowind.esm',crc32={'0xe51a367f'},weapon={rare_claymore=2,
   ['iron longsword']=1,['iron shortsword']=0,['steel war axe']=7,['iron mace']=3},shield={rare_shield=true},
   light={torch=true,light_com_lantern_01=true}}
 end
 if path=='requiredDataFiles.json'then return {{['Morrowind.esm']={'0xE51A367F'}},{['addon.esp']={'0x00000001'}}}end
 return {}
end}
config={enforceDataFiles=true}
local records={sword={type=1},dagger={type=0},greatsword={subtype=2},staff={type=4},bow={type=9},crossbow={type=10},knife={subtype=11}}
RecordStores={weapon={data={permanentRecords=records,generatedRecords={
 throw_child={baseId='Knife'},great_child={baseId='greatsword'},
 flat_sword={baseId='greatsword',subtype=1},cycle={baseId='cycle'}}}},
 armor={data={permanentRecords={shield={type=8}},generatedRecords={
  hard_child={baseId='HARD_test',subtype=8},hard_grandchild={baseId='hard_child'},
  shield_cycle={baseId='shield_cycle',subtype=8}}}},
 light={data={permanentRecords={permanent_lantern={}},generatedRecords={generated_lantern={baseId='torch'}}}}}
local p={data={stats={healthCurrent=100},equipment={},inventory={{refId='shield',count=1,charge=90}},location={cell=cell}}}
function p:IsLoggedIn()return true end
function p:SaveSpellsActive(packet)
 if packet.action==1 then adds=adds+1 else removes=removes+1 end
end
function p:LoadEquipment()equipmentLoads=equipmentLoads+1 end
function p:QuicksaveToDrive()saves=saves+1 end
Players={[0]=p}
LoadedCells={}
packetBuilder={AddPlayerSpellsActive=function()end}
tes3mp={GetCell=function()return cell end,GetName=function()return "Test Player" end,ClearSpellsActiveChanges=function()end,SetSpellsActiveChangesAction=function()end,
 SendSpellsActiveChanges=function()end,LogMessage=function()end,MessageBox=function()end,
 ClearClientGlobals=function()end,AddClientGlobalInteger=function()end,SendClientScriptGlobal=function()end,
 CreateTimerEx=function(name,delay,spec,pid,token)timers[#timers+1]={name=name,delay=delay,pid=pid,token=token};return #timers end,
 StartTimer=function()end,RestartTimer=function()end}
local mastery=assert(dofile(source));assert(commands.btwstealth)
for _,start in ipairs(handlers.OnServerPostInit)do
 for i=1,24 do
  local k=debug.getupvalue(start,i)
  if k=='mergedWeapons'then start();break end
  if not k then break end
 end
end
local function state()local on,rev,seq=BTWStealthState(0);return on,rev,seq end
local function command(on,seq)commands.btwstealth(0,{'btwstealth',tostring(on),tostring(seq)})end
command(1,1);assert(state()==1 and adds==1 and removes==0 and syncs==1)
local _,rev,seq=state();assert(rev==1 and seq==1)
command(1,2);assert(adds==1 and removes==0 and syncs==2) -- idempotent ack, no VFX restart
local _,_,seq2=state();assert(seq2==2)
command(0,1);assert(state()==1 and removes==0) -- delayed command is rejected
-- Execute the actual revised damage, hit and skill-cast callbacks while crouched.
local beforeDamage=removes
local hit=handlers.OnObjectHit[#handlers.OnObjectHit]
hit({},0,cell,{}, {[0]={hit={success=true,damage=5}}})
local damage=validators.OnPlayerStatsDynamic[#validators.OnPlayerStatsDynamic]
damage({},0,{stats={healthCurrent=50}})
local cast=handlers.OnPlayerSpellsActive[#handlers.OnPlayerSpellsActive]
cast({},0,{action=1,spellsActive={btw_cast_8_1_dummy={}}})
assert(state()==1 and removes==beforeDamage)
cell='Seyda Neen' 
for _,f in ipairs(handlers.OnPlayerCellChange)do f({},0)end
assert(state()==1 and removes==0 and adds==1) -- same lease, no flicker on cell boundary
local renew=timers[#timers];assert(renew.name=='BTWStealthRenew' and renew.delay==60000)
BTWStealthRenew(0,renew.token);assert(state()==1 and adds==2)
command(0,3);assert(state()==0 and removes==1)
local total=adds;BTWStealthRenew(0,renew.token);assert(adds==total) -- old timer invalidated
command(1,4);assert(state()==1)
for _,f in ipairs(validators.OnPlayerDeath)do f({},0)end
assert(state()==0 and removes==2)
level=0;command(1,5);assert(state()==0) -- server class/node gate
-- Locate the existing production policy closure; no test-only exports added.
local function find(fn,wanted,seen)
 seen=seen or {};if seen[fn]then return end;seen[fn]=true
 for i=1,100 do local n,v=debug.getupvalue(fn,i);if not n then break end
  if n==wanted then return v end
  if type(v)=='function' then local got=find(v,wanted,seen);if got then return got end end
 end
end
local enforce=assert(find(WeaponMasteryPoll,'rc12EnforceLeftHandGate'))
local notices=0
tes3mp.MessageBox=function()notices=notices+1 end
for _,name in ipairs({'OnObjectPlace','OnObjectDelete'})do
 local guard
 for _,validator in ipairs(validators[name])do
  if find(validator,'isSpecialItem')then guard=validator;break end
 end
 assert(guard,name)
 local allowed={validDefaultHandler=true}
 for _,id in ipairs({'ring_keley','misc_com_bottle_09','potion_local_brew_01'})do
  assert(guard(allowed,0,cell,{{refId=id}})==allowed,id)
 end
 for _,id in ipairs({'00 arrow cruel flame','dire flame bolt','o_marksman_magic_1','BTW_AMMO215_SILVER','trap_physical_9','trap_poison_3'})do
  assert(guard(allowed,0,cell,{{refId=id}}).validDefaultHandler==false,id)
 end
end
assert(notices==12)
print('PASS WeaponMastery: ordinary and quest items reach other validators; class ammo and traps stay protected')
local function pair(right,left,valid)
 p.data.equipment={[16]={refId=right},[17]={refId=left}}
 local inventory=p.data.inventory;local before=equipmentLoads
 enforce(0);assert((p.data.equipment[17]~=nil)==valid,right..'+'..left)
 assert(p.data.inventory==inventory and inventory[1].count==1 and inventory[1].charge==90)
 assert(equipmentLoads==before+(valid and 0 or 1))
end
pair('sword','shield',true);pair('dagger','shield',true)
pair('greatsword','shield',false);pair('staff','shield',false)
pair('bow','sword',false);pair('crossbow','shield',false);pair('sword','bow',false)
pair('bow','torch',false);pair('crossbow','Light_Com_Lantern_01',false)
pair('bow','permanent_lantern',false);pair('crossbow','generated_lantern',false)
pair('sword','torch',false);pair('dagger','light_com_lantern_01',false)
pair('empty','torch',true);pair('knife','torch',false);pair('staff','torch',false)
pair('sword','hArD_test',false)
pair('sword','hard_child',false);pair('sword','hard_grandchild',false)
class=5;pair('sword','HARD_test',false)
pair('sword','hard_child',false);pair('sword','hard_grandchild',false)
shieldRank=1;pair('sword','HARD_test',true)
pair('sword','hard_child',true);pair('sword','hard_grandchild',true)
pair('bow','HARD_test',false);pair('crossbow','hard_grandchild',false)
pair('greatsword','hard_child',false);pair('sword','shield_cycle',true)
class=8;shieldRank=0
pair('greatsword','greatsword',true);pair('knife','knife',true)
pair('flat_sword','shield',true);pair('great_child','shield',false)
pair('throw_child','shield',false);pair('stock_knife','shield',false)
unlock.twoHand=false;unlock.meleeMode=0
pair('knife','throw_child',true);pair('Knife','stock_knife',true)
pair('great_child','sword',false);pair('greatsword','flat_sword',false)
unlock.twoHand=true;unlock.meleeMode=2;unlock.thrown=false
pair('great_child','sword',true);pair('knife','throw_child',false);pair('sword','stock_knife',false)
pair('knife','cycle',true);pair('sword','unknown_esm',true)
unlock.meleeMode=1
pair('sword','dagger',true);pair('dagger','sword',true)
for _,r in ipairs({'Iron Longsword','iron shortsword','steel war axe','iron mace'})do
 for _,l in ipairs({'Iron Longsword','iron shortsword','steel war axe','iron mace'})do pair(r,l,true) end
 pair(r,'rare_claymore',false)
end
pair('sword','staff',false);pair('greatsword','dagger',false)
pair('greatsword','great_child',false);pair('RARE_CLAYMORE','sword',false)
pair('sword','rare_claymore',false);pair('staff','rare_shield',false)
local beforeLoads=equipmentLoads
for _,right in ipairs({'sword','dagger','greatsword','crossbow'})do
 p.data.equipment={[16]={refId=right}}
 WeaponMasteryPoll()
 assert(p.data.equipment[16].refId==right and equipmentLoads==beforeLoads)
end
arg={root..'/server/btwDropConfirm.lua','--fixture'}
local drop=dofile(root..'/server/tests/integration48_test_drop_authority.lua')()
enumerations.equipment={CARRIED_RIGHT=16,CARRIED_LEFT=17}
package.loaded['custom.weaponMastery']=mastery
local player=drop.player
local sword={refId='sword',count=1,charge=99,enchantmentCharge=-1,soul=''}
local dagger={refId='dagger',count=1,charge=-1,enchantmentCharge=-1,soul=''}
local great={refId='greatsword',count=1,charge=-1,enchantmentCharge=-1,soul=''}
player.data.inventory={sword,dagger,great};drop.clientInventory={sword,dagger,great};player.data.equipment={[16]=sword}
local function equip(eq)
 return drop.module.GuardEquipmentSave118(player,{equipment=eq})
end
assert(not equip({[17]=great}) and not player.data.equipment[17] and not player.loads)
assert(not equip({[17]=dagger}) and player.data.equipment[17].refId=='dagger' and not player.loads)
assert(not equip({[16]=great}) and player.data.equipment[16].refId=='sword' and #player.data.inventory==3)
assert(not equip({[16]=great,[17]={refId=''}}) and not player.data.equipment[17] and player.data.equipment[16].refId=='greatsword')
unlock.meleeMode=2
assert(not equip({[17]=dagger}) and player.data.equipment[17].refId=='dagger' and #player.data.inventory==3)
local torch={refId='torch',count=1,charge=-1,enchantmentCharge=-1,soul=''}
local bow={refId='bow',count=1,charge=100,enchantmentCharge=-1,soul=''}
player.data.inventory={sword,torch,bow};drop.clientInventory=player.data.inventory
player.data.equipment={[16]=sword,[17]=torch}
assert(not equip({[16]=bow}) and player.data.equipment[16].refId=='bow' and not player.data.equipment[17])
assert(not equip({[16]=sword,[17]=torch}) and player.data.equipment[16].refId=='sword' and not player.data.equipment[17])
assert(not equip({[17]=torch}) and not player.data.equipment[17] and #player.data.inventory==3)
assert(player.data.inventory[2].refId=='torch' and player.data.inventory[2].count==1)
print('PASS RC42 actual server stealth command/ack/lease/death/cell lifecycle and equipment rules without inventory loss')
print('PASS light whitelist and dynamic records, bows/crossbows, both equip orders, native switch has no server delay')
