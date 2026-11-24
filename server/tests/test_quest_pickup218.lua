-- Run the real CoreScripts object dispatcher and cell state code. Only the
-- native network and disk boundaries are fixtures.
local root=assert(arg[1])
local stock=root..'/source/quest/source/reference/CoreScripts/scripts/'
table.insert(package.loaders,1,function(name)
 local module=name:match('^custom%.([%w_]+)$')
 if module then return loadfile(root..'/server/'..module..'.lua')end
end)
local savedArg=arg
arg={root..'/server/btwDropConfirm.lua','--fixture'}
local fresh=dofile(root..'/server/tests/integration48_test_drop_authority.lua')
arg=savedArg
local env=fresh()
local player=env.player
local cell,uid,id='-2, -9','2481058-0','ring_keley'
local otherUid,otherId='2481059-0','ordinary'
local clientStates,inventoryPackets,diagnostics={},0,{}
local function noop()end
local function entries(t)
 local result={}
 for k in pairs(t)do result[#result+1]=k end
 return result
end
tableHelper={
 getArrayFromIndexes=entries,
 isEmpty=function(t)return next(t)==nil end,
 getIndexByValue=function(t,v)for k,item in pairs(t)do if item==v then return tostring(k)end end end,
 containsValue=function(t,v)for _,item in pairs(t)do if item==v then return true end end;return false end,
}
function tableHelper.insertValueIfMissing(t,v)
 if not tableHelper.containsValue(t,v)then t[#t+1]=v end
end
string.split=function(s)local out={};for part in s:gmatch('[^-]+')do out[#out+1]=part end;return out end
for _,module in ipairs({'patterns','commandHandler','contentFixer','inventoryHelper'})do
 package.preload[module]=function()return{}end
end
package.preload.tableHelper=function()return tableHelper end
package.preload.packetBuilder=function()
 return {
  AddObjectState=function(index,object)clientStates[index]=object.state end,
  AddPlayerInventoryItemChange=function(pid,item)
   assert(pid==1 and item.refId==id and item.count==1);inventoryPackets=inventoryPackets+1
  end,
 }
end
class=function()return{}end
local base=dofile(stock..'cell/base.lua')
local cellSaves=0
local worldCell=setmetatable({
 description=cell,unusableContainerUniqueIndexes={},
 data={objectData={
  [uid]={refId=id,state=false,count=0},
  [otherUid]={refId=otherId,state=false,count=0},
 },packets={state={uid,otherUid},delete={}}},
 QuicksaveToDrive=function()cellSaves=cellSaves+1 end,
},{__index=base})
LoadedCells={[cell]=worldCell}
-- Keep the actual LoadInitialCellData/LoadObjectStates and skip unrelated
-- packet families that have no rows in this fixture.
for _,name in ipairs({'EnsurePacketValidity','LoadObjectsPlaced','LoadObjectsSpawned','LoadObjectsLocked',
 'LoadObjectTrapsTriggered','LoadObjectsScaled','LoadObjectsMiscellaneous','LoadDoorStates',
 'LoadClientScriptLocals','LoadContainers','LoadActorCellChanges','LoadActorDeath','LoadActorEquipment',
 'LoadActorSpellsActive','LoadActorAI'})do worldCell[name]=noop end
worldCell.LoadObjectsDeleted=function(_,_,_,rows)assert(#rows==0,'protected source still has a Delete packet')end

config.disallowedActivateRefIds={}
config.cellPacketTypes={}
config.disallowedStateRefIds={}
config.disallowedDeleteRefIds={}
enumerations.log.INFO=0
enumerations.packetOrigin={CLIENT_GAMEPLAY=0,CLIENT_SCRIPT_LOCAL=3}
customEventHooks=dofile(root..'/source/vendor/tes3mp_0_8_1/rc48_security/customEventHooks.lua')
require('custom.btwSecurityGate')
eventHandler=dofile(stock..'eventHandler.lua')
eventHandler.InitializeDefaultValidators()
eventHandler.InitializeDefaultHandlers()
dofile(root..'/source/vendor/npc_sales90/packetReader.lua')

local json=dofile(root..'/source/quest/source/tests/vendor/dkjson.lua')
jsonInterface.load=function(path)
 if path=='custom/btwquest_pickups/a2.json'then
  local file=assert(io.open(root..'/server_install/data/'..path,'rb'))
  local parsed=assert(json.decode(file:read('*a')));file:close();return parsed
 end
 return env.db[path]
end
local quest=require('custom.btwQuest')
local pickups=quest.pickups
local source=assert(pickups.find(cell,uid,id))
assert(source.scripted and not source.activateScript)
local x,y,z=unpack(source.pos)
player.data.inventory,player.data.equipment={},{}
player.data.journal,player.data.topics={},{}
player.data.location={cell=cell,posX=x,posY=y,posZ=z,rotX=0,rotZ=0}
local incoming,origin
logicHandler.GetChatName=function()return 'Tester'end
logicHandler.IsPacketFromConsole=function()return false end
logicHandler.IsPacketFromClientScript=function(o)return o==3 end
logicHandler.DeleteObjectForPlayer=function(_,_,index)error('state-spam deleted '..index)end
tes3mp.LogAppend=function(_,message)
 if message:find('BTWQuest: ring_keley',1,true)then diagnostics[#diagnostics+1]=message end
end
tes3mp.ReadReceivedObjectList=noop
tes3mp.GetObjectListSize=function()return #incoming end
tes3mp.GetObjectListOrigin=function()return origin end
tes3mp.GetObjectListClientScript=function()return 'testScript'end
tes3mp.GetObjectRefNum=function(i)return incoming[i+1].ref end
tes3mp.GetObjectMpNum=function()return 0 end
tes3mp.GetObjectRefId=function(i)return incoming[i+1].id end
tes3mp.GetObjectState=function(i)return incoming[i+1].state end
tes3mp.IsObjectPlayer=function()return false end
tes3mp.DoesObjectHavePlayerActivating=function()return true end
tes3mp.GetObjectActivatingPid=function()return 1 end
tes3mp.GetCell=function()return cell end
tes3mp.GetPosX=function()return x end
tes3mp.GetPosY=function()return y end
tes3mp.GetPosZ=function()return z end
tes3mp.ClearObjectList=noop
tes3mp.SetObjectListPid=noop
tes3mp.SetObjectListCell=noop
tes3mp.SendObjectState=noop
tes3mp.SendObjectActivate=function()error('echo would activate the shared ring')end
tes3mp.ClearInventoryChanges=noop
tes3mp.SetInventoryChangesAction=function(_,action)assert(action==enumerations.inventory.ADD)end
tes3mp.SendInventoryChanges=function(pid)assert(pid==1)end
tes3mp.SendMessage=function()error('unexpected player chat')end

local function dispatch(packet,packetOrigin,...)
 incoming={...};origin=packetOrigin
 eventHandler['On'..packet](1,cell)
end
local ring={ref=2481058,id=id,state=false}
local other={ref=2481059,id=otherId,state=false}
pickups.wrapCellClass(base)
quest.targets100.wrapEvents()
worldCell:LoadInitialCellData(1)
assert(clientStates[uid]==true and worldCell.data.objectData[uid].count==nil,'saved ring state was not repaired')
assert(clientStates[otherUid]==false and worldCell.data.objectData[otherUid].count==0 and cellSaves==1)
worldCell:LoadInitialCellData(1)
assert(cellSaves==1)
for _=1,6 do dispatch('ObjectState',3,ring)end
dispatch('ObjectState',0,ring)
assert(not player.stateSpam and worldCell.data.objectData[uid].state==true)
dispatch('ObjectState',3,ring,other)
assert(player.stateSpam and not player.stateSpam[uid] and player.stateSpam[otherUid]==0 and clientStates[otherUid]==false)
dispatch('ObjectDelete',3,ring)
assert(#worldCell.data.packets.delete==0)
print('PASS saved ring restored at cell load; stock state-spam cannot delete it; unrelated scripted state is applied')

config.disallowedActivateRefIds={id}
dispatch('ObjectActivate',0,ring)
assert(#player.data.inventory==0 and diagnostics[1]:find('earlier activation validator',1,true))
config.disallowedActivateRefIds={}
local getPosX=tes3mp.GetPosX
tes3mp.GetPosX=function()return x+1100 end
dispatch('ObjectActivate',0,ring)
tes3mp.GetPosX=getPosX
assert(#player.data.inventory==0 and diagnostics[2]:find('position',1,true))
dispatch('ObjectActivate',0,ring)
assert(player.data.inventory[1].refId==id and player.data.inventory[1].count==1 and inventoryPackets==1
 and diagnostics[3]:find('saved and sent',1,true))
local resync=env.module.Resync
env.module.Resync=function()return true end
dispatch('ObjectActivate',0,ring)
env.module.Resync=resync
assert(player.data.inventory[1].count==1 and inventoryPackets==1 and env.writes==1)
assert(env:request(1,1,player.data.inventory[1]))
env:ready();env:yes()
assert(#player.data.inventory==0 and env.broadcasts==0 and env.writes==2)
dispatch('ObjectActivate',0,ring)
assert(player.data.inventory[1].count==1 and inventoryPackets==2 and env.writes==3)
print('PASS stock ObjectActivate path honors server config, prevents duplicates, and grants the ring again after confirmed destruction')
