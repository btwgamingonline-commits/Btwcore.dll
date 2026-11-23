local root=assert(arg[1]);package.path=root..'/server/scripts/?.lua;'..package.path
local h,v={},{};customEventHooks={registerHandler=function(n,f)h[n]=f end,registerValidator=function(n,f)v[n]=f end,makeEventStatus=function(a,b)return{validDefaultHandler=a,validCustomHandlers=b}end}
local profile=require('custom.btwQuestPolicyProfile');local iid
for i,id in ipairs(profile.itemIds)do if id:lower()=='misc_skull_llevule'then iid=i end end;assert(iid)
local skull='misc_skull_llevule';local cell='Test Cell';local x=0;local reads=0
local source={cell=cell,owner=skull,kind=0,pos={0,0,0},meta={charge=25,enchantmentCharge=1.5,soul='Golden Saint'},items={[tostring(iid)]=3}}
local owner={cell=cell,owner='test_container',kind=1,pos={0,0,0},items={[tostring(iid)]=2}}
jsonInterface={load=function(path)reads=reads+1;return{['376620-0']={source},['42-0']={owner}}end}
Players={};for pid=1,2 do Players[pid]={data={inventory={},customVariables={}},IsLoggedIn=function()return true end}end
LoadedCells={[cell]={data={objectData={['42-0']={refId='test_container',inventory={{refId=skull,count=2}}}}}}}
local incoming={{refId=skull,count=99,actionCount=99}}
enumerations={container={REMOVE=2},containerSub={DRAG=1,TAKE_ALL=3},packetOrigin={CLIENT_GAMEPLAY=0}}
tes3mp={GetCell=function()return cell end,GetPosX=function()return x end,GetPosY=function()return 0 end,GetPosZ=function()return 0 end,
 GetObjectListAction=function()return 2 end,GetObjectListContainerSubAction=function()return 1 end,GetObjectListOrigin=function()return 0 end,
 GetObjectListSize=function()return 1 end,GetObjectRefNum=function()return 42 end,GetObjectMpNum=function()return 0 end,GetObjectRefId=function()return 'test_container'end,
 GetContainerItemCharge=function()return -1 end,GetContainerItemEnchantmentCharge=function()return -1 end,GetContainerItemSoul=function()return ''end,
 GetContainerChangesSize=function()return #incoming end,GetContainerItemRefId=function(oi,ii)return incoming[ii+1].refId end,
 GetContainerItemActionCount=function(oi,ii)return incoming[ii+1].actionCount end}
local commits,allowSave=0,true
BTWQuest={mergedMaster=false,commitInventoryChange=function(pid,inv,claims)if not allowSave then return false end;commits=commits+1;Players[pid].data.inventory=inv;Players[pid].data.customVariables.btwQuestClaims=claims;return true end}
local m=require('custom.btwQuestPickups')
local function activate(pid,uid)return m.activate({},pid,cell,{[uid or'376620-0']={refId=skull,activatingPid=pid}},{})end
assert(activate(1).validDefaultHandler==false and commits==1 and Players[1].data.inventory[1].count==1);assert(Players[1].data.inventory[1].charge==25 and Players[1].data.inventory[1].enchantmentCharge==1.5 and Players[1].data.inventory[1].soul=='Golden Saint')
assert(activate(1).validDefaultHandler==false and commits==1)
assert(activate(2).validDefaultHandler==false and commits==2 and Players[2].data.inventory[1].count==1)
assert(activate(2,'376620-500').validDefaultHandler==false and commits==2)
assert(activate(2,'1-0').validDefaultHandler==false and commits==2)
Players[1].data.inventory={} -- a lost item can be recovered; audit claim is not a lifetime veto
assert(activate(1).validDefaultHandler==false and commits==3 and Players[1].data.inventory[1].count==1)
Players[1].data.inventory={}
x=20000;assert(m.container({},1,cell,{}).validDefaultHandler==false and commits==3);x=0
allowSave=false;assert(m.container({},1,cell,{}).validDefaultHandler==false and commits==3);allowSave=true
assert(m.container({},1,cell,{}).validDefaultHandler==false and commits==4 and Players[1].data.inventory[1].count==1)
assert(LoadedCells[cell].data.objectData['42-0'].inventory[1].count==2)
assert(m.container({},1,cell,{}).validDefaultHandler==false and commits==4)
-- Mixed TAKE ALL: ordinary item goes through stock code; quest actionCount=0
incoming={{refId=skull,count=2,actionCount=2},{refId='gold_001',count=5,actionCount=5}}
assert(not m.container({},1,cell,{}));local store={};local copied=0
local oldGet=tes3mp.GetContainerItemActionCount;local oldCopy=function()copied=copied+1;store[0]=incoming[1].actionCount;store[1]=incoming[2].actionCount end
tes3mp.CopyReceivedObjectListToStore=oldCopy;tes3mp.SetContainerItemActionCountByIndex=function(oi,ii,n)store[ii]=n end
local base={SaveContainers=function(self,pid)tes3mp.CopyReceivedObjectListToStore();assert(tes3mp.GetContainerItemActionCount(0,0)==0);assert(tes3mp.GetContainerItemActionCount(0,1)==5);assert(store[0]==0 and store[1]==5)end}
m.wrapCellClass(base);base.SaveContainers({description=cell},1);assert(copied==1 and tes3mp.GetContainerItemActionCount==oldGet and tes3mp.CopyReceivedObjectListToStore==oldCopy)
-- Same restoration guarantee when original handler throws.
assert(not m.container({},1,cell,{}));m.wrapped=false;base={SaveContainers=function()error('fixture failure')end};m.wrapCellClass(base);assert(not pcall(base.SaveContainers,{description=cell},1));assert(tes3mp.GetContainerItemActionCount==oldGet and tes3mp.CopyReceivedObjectListToStore==oldCopy)
local objects={['376620-0']={refId=skull}};assert(m.delete({},1,cell,objects).validDefaultHandler==false and objects['376620-0'])
local data=LoadedCells[cell].data
data.objectData['0-19']={refId=skull,count=1,location={posX=0,posY=0,posZ=0}}
local dynamic={['0-19']={refId=skull,state=false}}
assert(m.delete({},1,cell,dynamic).validDefaultHandler==false)
assert(m.rejectDisabled({},1,cell,dynamic).validDefaultHandler==false)
data.objectData['0-19'].droppedByPlayer=true
assert(m.delete({},1,cell,dynamic)==nil and m.rejectDisabled({},1,cell,dynamic)==nil)
data.objectData['0-19']=nil
-- Repair an old static deletion even when the original object ledger row was lost.
data.packets={delete={'376620-0','42-0'}}
local loaded=LoadedCells[cell];loaded.description=cell
m.restoreActivatedSource(loaded,'376620-0',skull,1)
assert(#data.packets.delete==1 and data.packets.delete[1]=='42-0' and data.objectData['42-0'].inventory[1].count==2)
assert(reads<=4) -- lazy shard cache rather than rereading per click
assert(m.delete({},1,cell,{['1-0']={refId=skull}}).validDefaultHandler==false)
assert(m.rejectDisabled({},1,cell,{['1-0']={refId=skull,state=false}}).validDefaultHandler==false)
assert(not m.activate({},1,cell,{['12-0']={refId='misc_soulgem_grand',activatingPid=1}},{}))
-- Initial sync repairs exhausted exact ESM stock without touching ordinary stock.
local repairs=0
data.objectData['42-0'].inventory={{refId='gold_001',count=7,charge=-1}}
data.packets.container={'42-0'}
loaded.QuicksaveToDrive=function()repairs=repairs+1 end
local oldBase={SaveContainers=function()end,LoadInitialCellData=function(self)
 assert(#self.data.objectData['42-0'].inventory==2)
 assert(self.data.objectData['42-0'].inventory[2].refId:lower()==skull)
 assert(self.data.objectData['42-0'].inventory[2].count==2)
 assert(self.data.objectData['42-0'].inventory[1].count==7)
end}
m.wrapped=false;m.wrapCellClass(oldBase)
oldBase.LoadInitialCellData(loaded,1);oldBase.LoadInitialCellData(loaded,2)
assert(repairs==1)
print('PASS personal pickup: two players, repeat/after-drop, static identity, distance, failed save, capped count, container source retained, mixed packet masking and exception restoration')
-- Execute the UNMODIFIED pinned CoreScripts SaveContainers implementation.
local f=assert(io.open(root..'/source/reference/CoreScripts/scripts/cell/base.lua','rb'));local source=f:read('*a');f:close()
local body=assert(source:match('(function BaseCell:SaveContainers%(pid%).-\nend)\n\nfunction BaseCell:SaveActorsByPacketType'))
local actual=assert(loadstring('local BaseCell={}\n'..body..'\nreturn BaseCell'))()
tableHelper={insertValueIfMissing=function(t,v)for _,x in pairs(t)do if x==v then return end end;t[#t+1]=v end,cleanNils=function()end}
local function find(inv,id)for i,x in pairs(inv)do if x.refId==id then return i end end end
inventoryHelper={containsItem=function(inv,id)return find(inv,id)~=nil end,getItemIndex=find}
logicHandler={GetChatName=function()return 'Fixture'end,IsGeneratedRecord=function()return false end}
enumerations.log={INFO=1,VERBOSE=2,WARN=3};enumerations.containerSub.REPLY_TO_REQUEST=4;enumerations.packetOrigin.CLIENT_SCRIPT_LOCAL=3;enumerations.packetOrigin.CLIENT_SCRIPT_GLOBAL=4;enumerations.packetOrigin.CLIENT_DIALOGUE=2
local saved=0;tes3mp.ReadReceivedObjectList=function()end;tes3mp.LogMessage=function()end;tes3mp.LogAppend=function()end
tes3mp.GetContainerItemCount=function(oi,ii)return incoming[ii+1].count end
tes3mp.GetContainerItemCharge=function()return -1 end;tes3mp.GetContainerItemEnchantmentCharge=function()return -1 end;tes3mp.GetContainerItemSoul=function()return ''end
tes3mp.SendContainer=function(others,skip)assert(others==true and skip==false and store[0]==0 and store[1]==5)end
local instance={description=cell,data={objectData={['42-0']={refId='test_container',inventory={{refId=skull,count=2},{refId='gold_001',count=10}}}},packets={container={}}},InitializeObjectData=function()end,QuicksaveToDrive=function()saved=saved+1 end}
assert(not m.container({},1,cell,{}));m.wrapped=false;m.wrapCellClass(actual);actual.SaveContainers(instance,1)
assert(instance.data.objectData['42-0'].inventory[1].count==2 and instance.data.objectData['42-0'].inventory[2].count==5 and saved==1)
assert(tes3mp.GetContainerItemActionCount==oldGet and tes3mp.CopyReceivedObjectListToStore==oldCopy)
print('PASS unmodified TES3MP CoreScripts 0.8.1 SaveContainers: quest source retained, ordinary item removed, server echo masked')
