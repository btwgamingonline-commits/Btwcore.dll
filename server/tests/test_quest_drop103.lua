-- Both real modules, one GUI transaction; only TES3MP network/storage mocked.
local root=assert(arg[1]);unpack=unpack or table.unpack
table.insert(package.searchers or package.loaders,1,function(n)
 if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end
end)
local savedArg=arg;arg={root..'/server/btwDropConfirm.lua','--fixture'}
local fresh=dofile(root..'/server/tests/integration48_test_drop_authority.lua');arg=savedArg
local function deep(t)if type(t)~='table'then return t end;local r={};for k,v in pairs(t)do r[k]=deep(v)end;return r end
local function setup()
 local e=fresh();local p=e.player
 local json=dofile(root..'/source/quest/source/tests/vendor/dkjson.lua')
 local writer=jsonInterface.quicksave
 jsonInterface.quicksave=function(name,data)
  -- Exercise actual JSON encoding, not table-copy semantics, for checkpoints.
  if name=='player/Tester.json'then
   local encoded=assert(json.encode(data));data=assert(json.decode(encoded))
  end
  return writer(name,data)
 end
 jsonInterface.load=function(name)return deep(e.db[name])end
 -- Reuse actual Quest modules; refresh only their session for the new player.
 local q=require('custom.btwQuest')
 q.sessions[1]={owner=p,ready=true}
 p.data.journal={};p.data.topics={}
 p.data.customVariables.btwQuestTransport={generation=1,profile=q.profile.digest,streams={}}
 p.data.customVariables.btwQuestClaims={source=1}
 p.data.inventory={{refId='misc_skull_llevule',count=5,charge=-1,enchantmentCharge=-1,soul=''}}
 p.data.equipment={[16]=deep(p.data.inventory[1])}
 e.quest=q
 return e,p
end
local function assertNoChat(e)
 for _,event in ipairs(e.events)do assert(event:sub(1,8)~='message:',event)end
end
local selected={refId='misc_skull_llevule',charge=-1,enchantmentCharge=-1,soul=''}
local e,p=setup()
assert(e:request(1,56,selected));local request=e.module.pending[1]
assert(request.quantity==5 and request.phase=='waiting'and e.globals.btw_ob_dropready==0)
assert(not e.module.Gui(1,request.confirmGui,'0')and p.data.inventory[1].count==5)
assert(e.module.Gui(1,request.waitGui,'0')and p.data.inventory[1].count==5 and e.writes==0)
print('PASS quest GUI waits for count; cancel never destroys a copy')
assert(e:request(2,56,selected));local before=deep(p.data);e:ready();local confirmed=e:yes()
assert(#p.data.inventory==0 and p.data.equipment[16]==nil and e.broadcasts==0 and not next(e.cell.data.objectData))
assert(e.globals.btw_ob_dropdone==2 and e.module.pending[1]==nil and not e.module.Gui(1,confirmed.confirmGui,'0'))
assert(WorldInstance.coreVariables.currentMpNum==0 and p.data.customVariables.btwQuestClaims.source==1)
local current=e.db['player/Tester.json']
assert(current and #current.inventory==0 and next(current.equipment)==nil)
assert(require('custom.btwQuestStore').restore==nil)
p.data=deep(current);assert(#p.data.inventory==0 and p.data.equipment[16]==nil)
assertNoChat(e)
print('PASS forged56/real5 destroys5 once after confirmation; current account inventory/equipment/claims persist without backups')
e,p=setup();assert(e:request(1,2,selected));e:ready()
e.failPath='player/Tester.json';e:yes()
assert(p.data.inventory[1].count==5 and p.data.equipment[16].count==5 and e.module.pending[1])
e.failPath=nil;e:yes()
assert(p.data.inventory[1].count==3 and e.broadcasts==0 and e.module.pending[1]==nil)
p.data=deep(e.db['player/Tester.json'])
p.data.equipment[16]=p.data.equipment['16'];p.data.equipment['16']=nil
assert(require('custom.btwQuestStore').restore==nil)
assert(p.data.inventory[1].count==3 and p.data.equipment[16].count==3 and p.data.equipment['16']==nil)
assertNoChat(e)
print('PASS failed current-account save retains all5; retry destroys only confirmed2')
e,p=setup();e.quest.sessions[1].ready=false
assert(e:request(1,2,selected));assert(e.globals.btw_ob_dropkind==1);e:ready();e:yes()
assert(p.data.inventory[1].count==3 and e.module.pending[1]==nil and e.broadcasts==0)
print('PASS Quest journal readiness no longer blocks an independently confirmed deletion')
e,p=setup();_G.BTWQuest=nil;p.data.customVariables.btwQuestTransport=nil
assert(e:request(1,56,selected));assert(e.globals.btw_ob_dropkind==1);e:ready();e:yes()
assert(#p.data.inventory==0 and e.broadcasts==0 and WorldInstance.coreVariables.currentMpNum==0)
print('PASS Quest module/transport absent: real5 requested56 deletes5 once with no world object')
e,p=setup();assert(e:request(1,2,selected));e:ready();e.failSendInventory=true
local last=e:yes();assert(p.data.inventory[1].count==3 and e.module.pending[1]==nil)
assert(e.clientInventory[1].count==5 and e.globals.btw_ob_dropdone~=last.sequence)
assert(not e.module.Status(1,last.sequence)and e.writes==1)
e.failSendInventory=false;assert(e.module.Status(1,last.sequence))
assert(e.clientInventory[1].count==3 and e.globals.btw_ob_dropdone==last.sequence)
assert(p.data.inventory[1].count==3 and e.broadcasts==0 and e.writes==1)
assertNoChat(e)
print('PASS lost postcommit inventory correction is retried before done, without a second debit')

-- Use the actual Fargoth-ring placement shard and quest inventory commit.
e,p=setup();BTWQuest=e.quest;BTWQuest.mergedMaster=true
local ring={refId='ring_keley',charge=-1,enchantmentCharge=-1,soul=''}
local uid,cell='2481058-0','-2, -9'
local file=assert(io.open(root..'/server_install/data/custom/btwquest_pickups/'..string.format('%02x',2481058%256)..'.json','rb'))
local shard=assert(dofile(root..'/source/quest/source/tests/vendor/dkjson.lua').decode(file:read('*a')));file:close()
local load=jsonInterface.load
jsonInterface.load=function(path)if path:find('btwquest_pickups/',1,true)then return shard end;return load(path)end
local m=BTWQuest.pickups;local source=assert(m.find(cell,uid,ring.refId))
local x,y,z=unpack(source.pos)
enumerations.packetOrigin={CLIENT_GAMEPLAY=0}
tes3mp.GetCell=function()return cell end;tes3mp.GetObjectListOrigin=function()return 0 end
tes3mp.GetPosX=function()return x end;tes3mp.GetPosY=function()return y end;tes3mp.GetPosZ=function()return z end
e.cell.description=cell;LoadedCells[cell]=e.cell;e.cell.data.packets.delete={}
p.data.inventory,p.data.equipment={},{};p.data.location={cell=cell,posX=x,posY=y,posZ=z,rotX=0,rotZ=0}
Players[2]={accountName='Other',accountFile='Other.json',pid=2,
 IsLoggedIn=function()return true end,LoadInventory=function()end,data={inventory={},customVariables={},equipment={}}}
local function pick(actor)return m.activate({},actor,cell,{[uid]={refId=ring.refId,activatingPid=actor}},{}).validDefaultHandler==false end
assert(pick(1)and pick(2)and e.clientInventory[1].refId==ring.refId and #Players[2].data.inventory==1)
assert(e:request(1,1,ring));e:ready();e.failSendInventory=true;e:yes()
assert(#p.data.inventory==0 and #e.clientInventory==1 and #Players[2].data.inventory==1)
e.failSendInventory=false
assert(pick(1)and #p.data.inventory==1 and e.clientInventory[1].count==1)
assert(not next(e.cell.data.objectData)and #e.cell.data.packets.delete==0 and e.broadcasts==0)

assert(pick(1)and p.data.inventory[1].count==1 and #Players[2].data.inventory==1)
assert(e:request(2,1,ring));e:ready();e:yes()
e.cell.data.packets.delete={uid}
e.cell.data.objectData[uid]={refId=ring.refId,count=0}
m.restoreActivatedSource(e.cell,uid,ring.refId,1)
assert(#e.cell.data.packets.delete==0)
assert(pick(1)and p.data.inventory[1].count==1 and e.clientInventory[1].count==1)
assertNoChat(e)
print('PASS real ring source: two accounts, confirmed destruction, immediate reacquisition in the same session, no world mutation')
-- Ordinary items keep the complete pre-existing world-drop implementation.
e=fresh();assert(e:request(1,2));e:ready();e:yes()
assert(e.player.data.inventory[1].count==3 and e.broadcasts==1)
print('PASS ordinary confirmed drop still creates exactly2 real world items')

-- A late count change after Ready revokes the user's earlier approval.
e,p=setup();assert(e:request(1,56,selected));local r=e:ready();local nonce=r.nonce
p.data.inventory[1].count=4
assert(e.module.Gui(1,r.confirmGui,'0'))
assert(r.phase=='waiting'and r.nonce~=nonce and not r.authorized and r.quantity==4)
assert(p.data.inventory[1].count==4 and e.writes==0)
e.module.Status(1,r.sequence);assert(e.writes==0 and r.phase=='waiting')
e:ready();assert(p.data.inventory[1].count==4 and e.writes==0);e:yes()
assert(#p.data.inventory==0 and e.writes==1 and e.broadcasts==0)
print('PASS changed count after Ready requires fresh nonce, applied count and a new explicit Confirm')

-- Server-side persistence can reenter callbacks. A latch covers the save and
-- its inventory correction; no nested debit/recursive resync is permitted.
e,p=setup();assert(e:request(1,2,selected));e:ready()
local writer=jsonInterface.quicksave;local entries=0
jsonInterface.quicksave=function(path,data)
 entries=entries+1;assert(entries==1,'recursive quest save')
 assert(not e:request(2,2,selected));assert(not e.module.Resync(1,true,selected))
 for _,name in ipairs({'inventory','equipment','place'})do
  local s=e.module._test[name]({validDefaultHandler=true},1,{action=0,inventory=deep(p.data.inventory),equipment=deep(p.data.equipment)})
  assert(s.btwSecurityBlocked)
 end
 return writer(path,data)
end
e:yes();assert(entries==1 and p.data.inventory[1].count==3 and e.broadcasts==0)
assert(not e.module.questBusy90[1]and not e.module.resyncBusy90[1])
print('PASS confirmed quest save cannot recursively debit, rewrite inventory or place objects')

-- Only the selected refId is corrected, with every SERVER-owned condition
-- variant restored. Do not invoke a whole-inventory SET or edit other items.
e,p=setup();p.data.inventory[2]={refId=selected.refId,count=3,charge=7,enchantmentCharge=-1,soul=''}
local other={refId='iron_ingot',count=19,charge=-1,enchantmentCharge=-1,soul=''};p.data.inventory[3]=other
local action,changes,packets=0,{},{}
tes3mp.ClearInventoryChanges=function()changes={}end
tes3mp.SetInventoryChangesAction=function(_,a)action=a end
tes3mp.AddItemChange=function(_,id,count,charge,enchant,soul)
 assert(id==selected.refId,'unrelated item corrected')
 changes[#changes+1]={refId=id,count=count,charge=charge,enchantmentCharge=enchant,soul=soul}
end
tes3mp.SendInventoryChanges=function()packets[#packets+1]={action=action,items=changes}end
p.LoadInventory=function()error('full inventory rebuild on quest drop')end
p.LoadEquipment=function()end
assert(e:request(1,56,selected));assert(#packets==2 and packets[1].action==2 and #packets[2].items==2)
assert(e.writes==0 and p.data.inventory[1].count==5);e:ready();e:yes()
assert(e.writes==1 and e.broadcasts==0 and #packets==4 and #packets[4].items==1)
assert(p.data.inventory[1].charge==7 and p.data.inventory[1].count==3 and p.data.inventory[2].count==19)
assert(p.data.customVariables.btwQuestClaims.source==1 and next(e.cell.data.objectData)==nil)
print('PASS quest count56/real5, only selected identity corrected; other condition variant and unrelated19 preserved')

e,p=setup();local writer2=jsonInterface.quicksave;local oldPlayer=p
assert(e:request(1,2,selected));e:ready()
jsonInterface.quicksave=function(path,data)
 local ok=writer2(path,data)
 for _,fn in ipairs(customEventHooks.handlers.OnPlayerDisconnect)do fn({},1)end
 local replacement=deep(p);replacement.accountName='Replacement';Players[1]=replacement
 return ok
end
e:yes();assert(oldPlayer.data.inventory[1].count==3 and e.db['player/Tester.json'].inventory[1].count==3)
assert(e.globals.btw_ob_dropdone~=1 and e.module.sessions[1]==nil and e.module.pending[1]==nil)
print('PASS disconnect/PID reuse during confirmed save sends no stale-session inventory or globals')

-- Generated records inherit classification from their canonical base, with a
-- bounded walk. Neither a generated ID nor a request alone can bypass the GUI.
e,p=setup()
local records={['$q']={baseId='$base'},['$base']={baseId=selected.refId},['$cycle']={baseId='$cycle'}}
logicHandler.IsGeneratedRecord=function(id)return id:sub(1,1)=='$'end
logicHandler.GetRecordStoreByRecordId=function()return{data={generatedRecords=records}}end
local policy=require('custom.btwQuestDropPolicy78');assert(policy.IsQuestItem('$q')and not policy.IsQuestItem('$cycle'))
p.data.inventory[1].refId='$q';p.data.equipment={};local gen=deep(selected);gen.refId='$q'
assert(e:request(1,56,gen));assert(e.writes==0 and e.globals.btw_ob_dropkind==1)
assert(not e.module.Gui(1,e.module.pending[1].confirmGui,'0'));e:ready();e:yes()
assert(#p.data.inventory==0 and e.writes==1 and e.broadcasts==0)
print('PASS generated quest base chain still requires synchronization and explicit confirmation')

-- No Quest journal D message may remove inventory outside Core's modal.
e,p=setup();local q=e.quest
q.sessions[1]={owner=p,ready=true,nonce=9,ack=0,stamp=0,rate=0,stream=string.rep('a',32),key={1,2,3,4}}
local payload='702:-1:bf800000:';local hex=payload:gsub('.',function(c)return string.format('%02x',c:byte())end)
assert(q.command(1,'/btwquest event 9 1 D 1 56 '..hex..' '..q.profile.digest))
assert(e.writes==0 and p.data.inventory[1].count==5 and p.data.equipment[16].count==5)
assert(q.sessions[1].ack==1 and e.module.pending[1]==nil)
q.command(1,'/btwquest event 9 1 D 1 56 '..hex..' '..q.profile.digest)
assert(e.writes==0 and p.data.inventory[1].count==5)
assertNoChat(e)
print('PASS obsolete Quest D transport is ACKed without debit, full-account save, inventory SET or replay')

e,p=setup()
for i=1,1000 do
 p.data.inventory={{refId=selected.refId,count=5,charge=-1,enchantmentCharge=-1,soul=''}};p.data.equipment={}
 assert(e:request(i,2,selected));e:ready();e:yes()
 assert(p.data.inventory[1].count==3 and not e.module.pending[1]and not e.module.questBusy90[1])
end
assert(e.writes==1000 and e.broadcasts==0 and WorldInstance.coreVariables.currentMpNum==0)
assert(p.data.customVariables.btwQuestClaims.source==1 and not p.data.customVariables.btwOblivionDrop)
print('PASS 1000 confirmed quest deletions: one save each, no object index/receipt/claim growth or duplicate debit')

local configureTransport
for i=1,32 do
 local name,value=debug.getupvalue(q.install,i)
 if name=='configureQuestTransport'then configureTransport=value;break end
 if not name then break end
end
assert(configureTransport)
config.enforceDataFiles=true
clientDataFiles={'Morrowind.esm','Addon.ESP'}
local masterCRC, addonCRC='0xE51A367F','0x12345678'
jsonInterface.load=function(path)
 assert(path=='requiredDataFiles.json')
 return {{['Morrowind.esm']={masterCRC}},{['addon.esp']={addonCRC}}}
end
configureTransport();assert(q.mergedMaster and q.transportAvailable)
addonCRC='0xF1F2F3F4'
configureTransport();assert(q.mergedMaster and q.transportAvailable)
masterCRC='0x00000000'
configureTransport();assert(q.mergedMaster and q.transportAvailable)
masterCRC='0x83DB79E8'
clientDataFiles[3]='unknown.esp'
configureTransport();assert(q.mergedMaster and q.transportAvailable)
clientDataFiles={'other.esp'};configureTransport();assert(not q.mergedMaster and not q.transportAvailable)
clientDataFiles={'Morrowind.esm','BTWQuestControl.esp'};configureTransport();assert(not q.mergedMaster and q.transportAvailable)
print('PASS 223 quest transport: new CRCs and additional plugins keep the merged delivery path; separate legacy quest plugin selects its own path')
