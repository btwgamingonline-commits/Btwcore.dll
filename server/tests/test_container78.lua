local root=assert(arg[1]);unpack=unpack or table.unpack
table.insert(package.searchers or package.loaders,1,function(n)
 if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end
end)
local validators={};customEventHooks={validators={OnContainer=validators},registerValidator=function(n,f)validators[#validators+1]=f end,
 registerHandler=function()end,makeEventStatus=function(a,b)return{validDefaultHandler=a,validCustomHandlers=b}end}
enumerations={container={SET=0,ADD=1,REMOVE=2},packetOrigin={CLIENT_GAMEPLAY=0,CLIENT_SCRIPT_LOCAL=1},containerSub={DRAG=1,TAKE_ALL=2}}
local cell={data={objectData={['1-0']={refId='box_home',inventory={}},['2-0']={refId='chest_ordinary',inventory={}},['3-0']={refId='merchant',inventory={}},['4-0']={refId='BOX_123',inventory={}}},packets={actorList={'3-0'}}}}
LoadedCells={A=cell};local inventory,restores,messages=5,0,0
Players={[1]={data={inventory={{refId='iron',count=5}}},IsLoggedIn=function()return true end,
 LoadInventory=function()restores=restores+1 end,LoadEquipment=function()end}}
cell.LoadContainers=function()end
local rows={{uid=1,id='box_home'}};local action,origin,sub=1,0,1
tes3mp={GetObjectListAction=function()return action end,GetObjectListOrigin=function()return origin end,
 GetObjectListSize=function()return #rows end,GetObjectRefNum=function(i)return rows[i+1].uid end,GetObjectMpNum=function()return 0 end,
 GetObjectRefId=function(i)return rows[i+1].id end,SendMessage=function()messages=messages+1 end,
 GetObjectListContainerSubAction=function()return sub end}
local M=dofile(root..'/server/btwContainerPolicy78.lua');local valid={validDefaultHandler=true}
local function run()return M.Validate(valid,1,'A',{})end
assert(M.IsBox('box_')and M.IsBox('BOX_X')and not M.IsBox('box')and not M.IsBox('xbox_')and not M.IsBox(' box_'))
assert(run()==nil and restores==0)
rows={{uid=4,id='BOX_123'}};assert(run()==nil)
rows={{uid=2,id='chest_ordinary'}};assert(run().btwSecurityBlocked and restores==1)
rows={{uid=2,id='box_spoof'}};assert(run().btwSecurityBlocked)
rows={{uid=9,id='box_unknown'}};assert(run().btwSecurityBlocked)
rows={{uid=1,id='box_home'},{uid=2,id='chest_ordinary'}};assert(run().btwSecurityBlocked)
rows={{uid=3,id='merchant'}};assert(run()==nil,'barter is not a container deposit')
rows={{uid=2,id='chest_ordinary'}};action=0;assert(run()==nil);action=2;assert(run()==nil);action=1;origin=1;assert(run()==nil)
assert(Players[1].data.inventory[1].count==5 and next(cell.data.objectData['2-0'].inventory)==nil)
-- Reinstalling priority never duplicates our callback.
M.InstallFirst();M.InstallFirst();assert(#validators==1 and validators[1]==M.Validate)
-- Real Quest pickup path must not create personal copies of player-stashed
-- quest items. It passes storage boxes to CoreScripts shared REMOVE semantics.
local pickups=require('custom.btwQuestPickups');origin=0;action=2
rows={{uid=1,id='box_home'}};assert(pickups.container(valid,1,'A',{})==nil)
rows={{uid=1,id='box_home'},{uid=2,id='chest_ordinary'}};assert(pickups.container(valid,1,'A',{}).validDefaultHandler==false)
local policy=require('custom.btwQuestDropPolicy78')
assert(not policy.CanAuction('MISC_SKULL_LLEVULE')and policy.CanAuction('iron'))
logicHandler={IsGeneratedRecord=function(id)return id=='$dynamic_quest'end,GetRecordStoreByRecordId=function()return{data={generatedRecords={['$dynamic_quest']={baseId='misc_skull_llevule'}}}}end}
assert(not policy.CanAuction('$dynamic_quest'))
print('PASS container78: actual ADD validator, ledger identity, box prefix/case, all-or-nothing mixed packets, native-origin scope, barter/take/reply preserved, no item debit, singleton priority and no private box-loot duplication')
