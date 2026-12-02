-- Run after the shared server fixture with arg[1] = source/quest.
local root=assert(arg[1]);package.path=root..'/server/scripts/?.lua;'..package.path
local file=assert(io.open(root..'/source/tests/test_server.lua','rb'))
local fixture=assert(file:read('*a'):match('^(.-)local M=require%("custom.btwQuest"%)'));file:close()
assert(loadstring(fixture..[=[
config.enforceDataFiles=true
-- A new master checksum and an additional plugin must keep deliveries enabled.
clientDataFiles={'Morrowind.esm','addon.esp','other.esp'}
local fromDisk=jsonInterface.load
jsonInterface.load=function(path)
 if path=='requiredDataFiles.json'then
  return {{['Morrowind.esm']={'0x12345678'}},{['addon.esp']={'0x87654321'}},{['other.esp']={}}}
 end
 return fromDisk(path)
end
enumerations.packetOrigin={CLIENT_GAMEPLAY=0}
enumerations.log={WARN=2}
local origin=0
tes3mp.GetObjectListOrigin=function()return origin end
tes3mp.LogAppend=function()end
local messages,journal,repairs={}, {}, {}
tes3mp.SendMessage=function(pid,s,all)assert(not all);messages[#messages+1]={pid,s}end
local outbound
tes3mp.ClearJournalChanges=function()outbound={}end
tes3mp.AddJournalEntryWithTimestamp=function(pid,q,n,who,days)
 assert(who=='player'and days==9);outbound[#outbound+1]={pid,q,n}
end
tes3mp.SendJournalChanges=function(pid,shared,skip)
 assert(not shared and not skip)
 for _,v in ipairs(outbound)do assert(v[1]==pid);journal[#journal+1]=v end
end
Player.LoadClientScriptVariables=function(self)self.loadedGlobals=cp(self.data.clientVariables.globals)end
p.pid=1;setmetatable(p,{__index=Player})
local failSync=false
BTWDropConfirm={pending={},questBusy90={},resyncBusy90={},
 SanitizeEquipment=function(_,equipment)return cp(equipment)end,RetryQuestCorrection=function()return true end,
 Resync=function(pid,force,item)
  if failSync then return false end
  assert(force);repairs[#repairs+1]={pid,item.refId};return true
 end}
local M=require('custom.btwQuest');assert(M.install()and M.mergedMaster and M.transportAvailable)
local handlers=assert(validators.OnObjectActivate)
local callback=handlers[#handlers];assert(callback==M.alternatives.activateDelivery)
local valid={validDefaultHandler=true}
local cell='Balmora, Guild of Mages'
local x,y,z=-632.5576782226562,4.179666519165039,34.905181884765625
tes3mp.GetPosX=function()return x end;tes3mp.GetPosY=function()return y end;tes3mp.GetPosZ=function()return z end
tes3mp.GetCell=function()return cell end
local data={objectData={},packets={delete={}}};LoadedCells=setmetatable({},{__index=function()return{data=data}end})
local function item(i,n)return{refId=i,count=n,charge=-1,enchantmentCharge=-1,soul=''}end
local function stage(i,n)return{quest=i,index=n,type=enumerations.journal.ENTRY,actorRefId='player'}end
local function run(pid,uid,id,args)
 return callback(valid,pid,cell,args or{[uid]={activatingPid=pid,refId=id}},{})
end
local q,g,b='mg_sabotage','misc_fakesoulgem','de_p_desk_01_galbedir'
p.data.inventory={item(g,2),item('gold_001',789)}
p.data.clientVariables={globals={btwcp_fakegem={intValue=1},rent={intValue=3}}}
p:LoadClientScriptVariables()
assert(p.loadedGlobals.btwcp_fakegem==nil and p.loadedGlobals.rent.intValue==3)
assert(calls[#calls].values.btwcp_fakegem.intValue==-1 and not calls[#calls].others)
received={BtwCP_FakeGem={intValue=1},rent={intValue=4}};eventHandler.OnClientScriptGlobal(1)
assert(p.savedGlobals.BtwCP_FakeGem==nil and p.savedGlobals.rent.intValue==4)
received={}
assert(run(1,'390613-0',b)==nil) -- unstarted
p.data.journal={stage(q,10)}
assert(run(1,'390614-0',b)==nil and run(1,'390613-0','other_desk')==nil)
origin=3;assert(run(1,'390613-0',b)==nil);origin=0
assert(run(1,'390613-0',b,{['390613-0']={activatingPid=2,refId=b}})==nil)
assert(run(1,'390613-0',b,{['390613-0']={activatingPid=1,refId=b},['22-0']={activatingPid=1,refId='second'}})==nil)
x=x-1000;assert(run(1,'390613-0',b)==nil);x=x+1000
data.packets.delete={'390613-0'};assert(run(1,'390613-0',b)==nil);data.packets.delete={}
local stored={refId=b,inventory={item('misc_soulgem_grand',3)}};data.objectData['390613-0']=stored
local before=p.data.inventory
canSave=false;assert(run(1,'390613-0',b).validDefaultHandler==false)
assert(#p.data.journal==1 and p.data.inventory==before and #repairs==0)
canSave=true;allowJournal=false
assert(run(1,'390613-0',b).validDefaultHandler==false and p.data.inventory==before)
allowJournal=true
failSync=true;assert(run(1,'390613-0',b).validDefaultHandler==false)
assert(disk['player/One.json'].journal[2].index==20 and p.data.inventory[1].count==1)
assert(#journal==0 and #repairs==0 and journalEffects==1)
failSync=false;assert(run(1,'390613-0',b)==nil)
assert(journal[1][1]==1 and journal[1][2]==q and journal[1][3]==20 and #repairs==1 and journalEffects==1)
assert(run(1,'390613-0',b)==nil and p.data.inventory[1].count==1 and p.data.inventory[2].count==789)
assert(data.objectData['390613-0']==stored and stored.inventory[1].count==3)
local p2={pid=2,accountFile='Two.json', IsLoggedIn=p.IsLoggedIn,data={journal={stage(q,10)},inventory={item(g,1)},equipment={}}}
Players[2]=p2
assert(run(2,'390613-0',b).validDefaultHandler==false and #p2.data.inventory==0)
assert(journal[2][1]==2 and journal[2][3]==20 and disk['player/One.json'].inventory[1].count==1)
print('PASS actual Quest validator: exact desk; independent players; original MG_Sabotage entry 20; atomic debit; failed-save rollback and packet retry; no world mutation')
local function use(c,a,yy,zz,uid,id,j,inventory)
 cell,x,y,z=c,a,yy,zz;p.data.journal=j;p.data.inventory=inventory
 return function()return run(1,uid,id)end
end
local weights='tr_m7_eec_narsis3'
local fake,real={},{}
for i=1,4 do fake[i]=item('tr_m7_eec_fakeweight_0'..i,1);real[i]=item('t_de_weight_0'..i,1)end
local open=use('Narsis, Hlaalu Council Company Warehouse',-444.65,827.2,-30.29,'1778729-0','tr_m7_eec_q3chest',{stage(weights,10)},fake)
assert(open()==nil and #p.data.inventory==4)
for _,v in ipairs(real)do fake[#fake+1]=v end
assert(open().validDefaultHandler==false and #p.data.inventory==4 and #p.data.journal==1)
assert(calls[#calls].values.tr_m7_eec_narsis3_weightsplace.intValue==1)
assert(open()==nil and #p.data.inventory==4)
p.data=cp(disk['player/One.json']);p:LoadClientScriptVariables()
assert(calls[#calls].values.tr_m7_eec_narsis3_weightsplace.intValue==1 and open()==nil)
local bone='eb_bone';local boneItem='misc_dwarfbone_unique'
open=use('Vivec, Jeanne: Trader',779.18,150.31,-234.2,'338697-0','com_chest_02_jeanne_u',{stage(bone,20)},{item(boneItem,1)})
assert(open().validDefaultHandler==false and p.data.journal[2].index==40 and #p.data.inventory==0)
assert(calls[#calls].values.btwcp_bone.intValue==2)
table.insert(p.data.journal,stage(bone,80))
assert(open().validDefaultHandler==false and p.data.journal[4].index==100 and p.data.inventory[1].refId==boneItem)
assert(open()==nil and #p.data.inventory==1 and calls[#calls].values.btwcp_bone.intValue==0)
print('PASS weights keep the reporting stage and real items after relog; bone return grants one item and native entry 100')
local drinks='tr_m1_wil_drink'
open=use("Nethre-Pulu, Miners' Shack",3671.04,4317.20,14610.14,'921203-0','tr_m1_q_drinkschest',
 {stage(drinks,20)},{item('t_imp_drink_winewolfsbl_01',3),item('potion_local_brew_01',4)})
assert(open().validDefaultHandler==false and p.data.inventory[1].refId=='potion_local_brew_01'and p.data.inventory[1].count==2)
assert(p.data.journal[2].index==30 and calls[#calls].values.btwcp_drinks.intValue==1)
print('PASS mixed wine requirement debits exactly five and restores the correct dialogue flag')
local function upvalue(fn,needed)
 for i=1,64 do local n,v=debug.getupvalue(fn,i);if n==needed then return v end end
 error('missing fixture source '..needed)
end
local placements=upvalue(callback,'placements');local selected=0
for uid,rules in pairs(upvalue(callback,'routes'))do
 for _,rule in ipairs(rules)do
  local where=placements[uid];cell,x,y,z=where[1],where[3],where[4],where[5];data.objectData={}
  local before={stage(rule.quest,rule.first)}
  if rule.restore then table.insert(before,1,stage(rule.quest,40))end
  p.data={journal=before,inventory={},equipment={},customVariables={}}
  for id,n in pairs(rule.pay or{})do p.data.inventory[#p.data.inventory+1]=item(id,n+1)end
  for id,n in pairs(rule.keep or{})do p.data.inventory[#p.data.inventory+1]=item(id,n)end
  if rule.drinks then p.data.inventory[#p.data.inventory+1]=item('t_imp_drink_winewolfsbl_01',5)end
  local journalBefore=#journal
  assert(run(1,uid,where[2]).validDefaultHandler==false,rule.id)
  local counts={};for _,v in ipairs(p.data.inventory)do counts[v.refId]=v.count end
  for id in pairs(rule.pay or{})do assert(counts[id]==1,rule.id..' quantity')end
  for id,n in pairs(rule.keep or{})do assert(counts[id]==n,rule.id..' original item')end
  if rule.restore then assert(counts[rule.restore]==1)end
  if rule.drinks then assert(not counts.t_imp_drink_winewolfsbl_01)end
  if rule.next then assert(#journal==journalBefore+1 and journal[#journal][3]==rule.next,rule.id..' journal')
  else assert(#journal==journalBefore,rule.id..' report retained')end
  assert(run(1,uid,where[2])==nil and not next(data.objectData),rule.id..' repeated or persistent')
  selected=selected+1
 end
end
assert(selected==30)
print('PASS all 30 combinations of exact placement and action, item counts, follow-up stage, retry and untouched cell')
]=], 'real-deposit-test'))()
