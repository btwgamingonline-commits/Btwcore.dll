local root=arg[1]
local handlers,commands={},{}
customEventHooks={registerHandler=function(n,f)handlers[n]=f end}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
local writes,containers,equipment,requests=0,0,0,0
local failSave=false
jsonInterface={quicksave=function(path,data)if path=='cell/test.json'then writes=writes+1;return not failSave end;assert(path=='recordstore/weapon.json');return true end}
tes3mp={GetCell=function()return 'test'end}
local function player(name)return{accountName=name,summons={},cellsLoaded={'test'},IsLoggedIn=function()return true end}end
Players={[1]=player('owner'),[2]=player('authority'),[3]=player('other')}
local cell={description='test',entryFile='test.json',data={objectData={},packets={}},GetAuthority=function()return 2 end,
 LoadContainers=function(_,pid,objects,uids)assert(pid>=1 and pid<=3 and objects[uids[1]]);containers=containers+1 end,
 LoadActorEquipment=function(_,pid,objects,uids)assert(pid==2 and objects[uids[1]].equipment);equipment=equipment+1 end,
 RequestContainers=function()requests=requests+1 end}
LoadedCells={test=cell}
local serial=0
RecordStores={weapon={recordstoreFile='weapon.json',data={generatedRecords={}},GenerateRecordId=function()serial=serial+1;return '$weapon_'..serial end,LoadGeneratedRecords=function(_,pid,records,ids)assert(records[ids[1]])end}}
local level=5
local m=dofile(root..'/server/btwSummonEquipment81.lua').Install(function(pid)return pid==1 and 3 or 0 end,function()return level end)
local function obj(uid,count)
 local weapon={refId='iron_longsword',count=count or 5,charge=61,enchantmentCharge=12.5,soul=''}
 local o={refId='summoned_warrior',deathState=0,stats={healthCurrent=100},inventory={weapon,{refId='iron_shield',count=1}},equipment={[16]={refId=weapon.refId,count=1,charge=61,enchantmentCharge=12.5,soul=''},[17]={refId='iron_shield',count=1}},summon={summoner={playerName='owner'}}}
 cell.data.objectData[uid]=o;Players[1].summons[uid]=o.refId;return o
end
local function hex(s)return(s:gsub('.',function(c)return string.format('%02x',c:byte())end))end
local function report(pid,uid,id,kind)local r,p=uid:match('(%d+)%-(%d+)');return m.Report(pid,{'btwnecrogear81',r,p,tostring(kind or 1),hex(id or'iron_longsword')})end
obj('0-42')
assert(not report(1,'0-42')) -- only this cell's actual native authority
assert(not report(2,'0-42','drawn_fake'))
assert(not report(2,'0-42','iron_longsword',9)) -- launcher
level=4;assert(not report(2,'0-42'));level=5
assert(report(2,'0-42'))
local o=cell.data.objectData['0-42'];assert(o.inventory[1].count==5 and o.inventory[3].count==1 and o.inventory[3].refId:find('_btw_necro_left81',1,true)and o.btwDual81.owner=='owner')
assert(o.equipment[16].count==1 and o.equipment[17].count==1 and o.equipment[17].charge==61 and o.equipment[17].enchantmentCharge==12.5)
assert(writes==1 and equipment==1 and containers==3)
for i=1,1000 do m.Poll(1)end
assert(writes==1 and equipment==1 and containers==3) -- idle does no writes/packets
for i=1,30 do report(2,'0-42')end;assert(cell.data.objectData['0-42'].inventory[1].count==5 and writes==1)
o.equipment[17].charge=1;o.inventory[3].charge=1 -- durability changes must not prevent cleanup
level=0;m.Poll(1);o=cell.data.objectData['0-42']
assert(o.inventory[1].count==5 and o.inventory[3]==nil and o.equipment[17].refId=='iron_shield'and not o.btwDual81)
level=5;obj('0-43');handlers.OnPlayerDisconnect(nil,2);failSave=true;local beforeFailure=writes;local beforePackets=equipment
assert(report(2,'0-43')==false or not cell.data.objectData['0-43'].btwDual81)
assert(cell.data.objectData['0-43'].inventory[1].count==5 and not cell.data.objectData['0-43'].btwDual81 and writes==beforeFailure+1 and equipment==beforePackets)
failSave=false
-- Fresh authority session resets rate accounting; a foreign summon index
-- cannot acquire another owner's equipment grant.
handlers.OnPlayerDisconnect(nil,2)
Players[3].summons['0-43']='summoned_warrior';assert(not report(2,'0-43'));Players[3].summons['0-43']=nil
assert(report(2,'0-43'));o=cell.data.objectData['0-43'];assert(o.inventory[1].count==5)
o.deathState=1;handlers.OnActorDeath();o=cell.data.objectData['0-43'];assert(not o.btwDual81 and o.inventory[1].count==5)
obj('0-44');cell.data.objectData['0-44'].inventory=nil;m.Poll(1);m.Poll(1);assert(requests==1)
assert(not m.Report(2,{'btwnecrogear81','0','44','1','00'}))
handlers.OnPlayerDisconnect(nil,2)
print('PASS summon equipment81: authority/owner/level validation, exact one copy, native container/equipment broadcast, 1000 idle polls, rollback, revoke/death cleanup, bounded request/retry')
