-- Integration fixture: real CoreScripts dispatcher, OnContainer, SaveContainers
-- and SaveInventory. Only engine I/O and framework utility dependencies stubbed.
local root = assert(arg[1]); unpack = unpack or table.unpack
local function read(path) local f=assert(io.open(root..'/'..path,'rb'));local s=f:read('*a');f:close();return s end
local function chunk(s) return assert((loadstring or load)(s))() end
function class() return {} end
function string:ciEqual(s) return self:lower()==s:lower() end
local function copy(t) if type(t)~='table'then return t end;local r={};for k,v in pairs(t)do r[k]=copy(v)end;return r end
tableHelper = {
    containsValue=function(t,v)for _,x in pairs(t or{})do if x==v then return true end end;return false end,
    getCount=function(t)local n=0;for _ in pairs(t)do n=n+1 end;return n end,
    getIndexByValue=function(t,v)for k,x in pairs(t)do if x==v then return k end end;return '?' end,
    removeValue=function(t,v)for k,x in pairs(t)do if x==v then table.remove(t,k);return end end end,
    cleanNils=function(t)local a={};for _,v in pairs(t)do a[#a+1]=v end;for k in pairs(t)do t[k]=nil end;for i,v in ipairs(a)do t[i]=v end end,
    insertValueIfMissing=function(t,v)for _,x in pairs(t)do if x==v then return end end;t[#t+1]=v end,
    concatenateArrayValues=function(t,_,sep)return table.concat(t,sep)end,
}
for _,n in ipairs({'patterns','contentFixer','packetBuilder','config','stateHelper'})do package.loaded[n]={}end
package.loaded.tableHelper=tableHelper
inventoryHelper=dofile(root..'/source/vendor/tes3mp_0_8_1/rc48_security/inventoryHelper.lua');package.loaded.inventoryHelper=inventoryHelper
customEventHooks=dofile(root..'/source/vendor/npc_sales90/customEventHooks.lua')
enumerations=dofile(root..'/source/vendor/npc_sales90/enumerations.lua')
local BaseCell=dofile(root..'/source/vendor/npc_sales90/baseCell.lua')
BasePlayer={}
local playerSource=read('source/vendor/tes3mp_0_8_1/rc48_security/player/base.lua')
chunk(assert(playerSource:match('(function BasePlayer:SaveInventory%(playerPacket%).-\nend)\n')))
eventHandler={}
local eventSource=read('source/vendor/npc_sales90/eventHandler.lua')
chunk(assert(eventSource:match('(eventHandler.OnContainer = function.-)\neventHandler.OnVideoPlay =')))
config={allowOnContainerForUnloadedCells=false}
logicHandler={IsPacketFromConsole=function()return false end,DoesPacketOriginRequireLoadedCell=function()return true end,
    IsGeneratedRecord=function()return false end,GetChatName=function()return 'tester'end}
local packet={rows={},action=1,origin=0,sub=0};local sends,saves,restores,kicks=0,0,0,0
local clientStock, disk
local function row(i)return packet.rows[i+1]end
local function item(i,j)return row(i).items[j+1]end
tes3mp={ReadReceivedObjectList=function()end,CopyReceivedObjectListToStore=function()end,LogAppend=function()end,LogMessage=function()end,
    GetObjectListAction=function()return packet.action end,GetObjectListOrigin=function()return packet.origin end,
    GetObjectListContainerSubAction=function()return packet.sub end,GetObjectListSize=function()return #packet.rows end,
    GetObjectRefNum=function(i)return row(i).ref end,GetObjectMpNum=function(i)return row(i).mp or 0 end,
    GetObjectRefId=function(i)return row(i).id end,GetContainerChangesSize=function(i)return #row(i).items end,
    GetContainerItemRefId=function(i,j)return item(i,j).refId end,GetContainerItemCount=function(i,j)return item(i,j).count end,
    GetContainerItemCharge=function(i,j)return item(i,j).charge end,GetContainerItemEnchantmentCharge=function(i,j)return item(i,j).enchantmentCharge end,
    GetContainerItemSoul=function(i,j)return item(i,j).soul end,GetContainerItemActionCount=function(i,j)return item(i,j).actionCount or 0 end,
    SetContainerItemActionCountByIndex=function(i,j,n)item(i,j).actionCount=n end,
    Kick=function()kicks=kicks+1 end,SendMessage=function()end,
    SendContainer=function()
        sends=sends+1
        for _,r in ipairs(packet.rows)do
            if r.ref==3 then
                for _,it in ipairs(r.items)do
                    if packet.action==1 then inventoryHelper.addItem(clientStock,it.refId,it.count,it.charge,it.enchantmentCharge,it.soul)
                    elseif packet.action==2 then inventoryHelper.removeExactItem(clientStock,it.refId,it.actionCount,it.charge,it.enchantmentCharge,it.soul)end
                end
            end
        end
    end}
local function stack(id,n)return {refId=id,count=n,charge=-1,enchantmentCharge=-1,soul=''}end
local function makePlayer()
    return setmetatable({data={location={cell='A'},inventory={stack('iron_sword',5)}},IsLoggedIn=function()return true end,
        LoadInventory=function()restores=restores+1 end,LoadEquipment=function()end,QuicksaveToDrive=function(self)self.saved=copy(self.data)end}, {__index=BasePlayer})
end
local cell=setmetatable({description='A',data={objectData={
    ['1-0']={refId='box_home',inventory={}},['2-0']={refId='ordinary_chest',inventory={}},
    ['3-0']={refId='merchant',inventory={stack('iron_sword',9),stack('food',5)}}},packets={actorList={'3-0'},container={'1-0','2-0','3-0'}},loadState={}},
    unusableContainerUniqueIndexes={},QuicksaveToDrive=function(self)saves=saves+1;disk=copy(self.data)end,
    LoadContainers=function()restores=restores+1 end},{__index=BaseCell})
LoadedCells={A=cell};Players={[1]=makePlayer()};clientStock=copy(cell.data.objectData['3-0'].inventory)
local policy=dofile(root..'/server/btwContainerPolicy78.lua')
-- Simulate preceding first validators installed by Drop/Auction. Their deny
-- must remain terminal even though real hooks drop nonstandard status fields.
local fenced=false
local function fence()if fenced then local s=customEventHooks.makeEventStatus(false,false);s.btwSecurityBlocked=true;return s end end
customEventHooks.registerValidator('OnContainer',fence)
local M=dofile(root..'/server/btwNpcSalePurge90.lua')
M.InstallLast();M.InstallLast()
local callbacks=customEventHooks.validators.OnContainer
assert(#callbacks==3 and callbacks[1]==policy.Validate and callbacks[3]==M.Validate)
local function count(inv,id)local n=0;for _,v in pairs(inv)do if v.refId==id then n=n+v.count end end;return n end
local function setPacket(ref,id,n,action,origin,sub)
    packet={rows={{ref=ref,id=id,items={stack('iron_sword',n or 3)}}},action=action or 1,origin=origin or 0,sub=sub or 0}
    if packet.action==2 then packet.rows[1].items[1].actionCount=n end
end
local function dialogue(choice,uid,id,pid,status)
    customEventHooks.triggerHandlers('OnObjectDialogueChoice',status or {validDefaultHandler=true,validCustomHandlers=true},
        {pid or 1,'A',{[uid or '3-0']={refId=id or 'merchant',dialogueChoiceType=choice or 3}}, {}})
end
local function valid()return customEventHooks.triggerValidators('OnContainer',{1,'A', {}}).validDefaultHandler end
local function source(action,it)Players[1]:SaveInventory({action=action,inventory={it}})end

-- A failed/cancelled haggle emits no merchant ADD: no queued item purge exists.
dialogue();assert(count(clientStock,'iron_sword')==9 and saves==0)
-- Successful native commit sends merchant ADD then player REMOVE/payment.
setPacket(3,'MERCHANT',3);eventHandler.OnContainer(1,'A')
assert(sends==0 and saves==0 and count(cell.data.objectData['3-0'].inventory,'iron_sword')==9)
assert(count(clientStock,'iron_sword')==9 and count(clientStock,'food')==5)
source(2,stack('iron_sword',3));source(1,stack('gold_001',100))
assert(count(Players[1].data.inventory,'iron_sword')==2 and count(Players[1].saved.inventory,'gold_001')==100)
-- Replayed sale ADD is still a sink and cannot debit the source twice.
eventHandler.OnContainer(1,'A');assert(saves==0 and count(Players[1].data.inventory,'iron_sword')==2)
-- A normal purchase from old NPC stock is REMOVE and remains synchronized.
setPacket(3,'merchant',2,2);eventHandler.OnContainer(1,'A');source(1,stack('iron_sword',2))
assert(count(cell.data.objectData['3-0'].inventory,'iron_sword')==7 and count(clientStock,'iron_sword')==7)
assert(count(Players[1].data.inventory,'iron_sword')==4 and sends==1 and saves==1)
-- Save/reopen/reload/disconnect has no sold objects to resurrect.
customEventHooks.triggerHandlers('OnPlayerDisconnect',{validDefaultHandler=true},{1})
cell.data=copy(disk);clientStock=copy(cell.data.objectData['3-0'].inventory)
assert(count(clientStock,'iron_sword')==7 and count(clientStock,'food')==5)
-- Ordinary box deposit remains allowed; nonbox deposit remains denied.
setPacket(1,'box_home',1);eventHandler.OnContainer(1,'A');assert(count(cell.data.objectData['1-0'].inventory,'iron_sword')==1)
local before=saves;setPacket(2,'ordinary_chest',1);eventHandler.OnContainer(1,'A');assert(saves==before and restores>0)
-- Mixed merchant/box native list must not partially sneak through SaveContainers.
dialogue();setPacket(3,'merchant',2);packet.rows[2]={ref=1,id='box_home',items={stack('iron_sword',1)}}
assert(not valid());eventHandler.OnContainer(1,'A');assert(saves==before)
-- Companion gifts/nonbarter sharing remain normal actor inventory changes.
dialogue(2);setPacket(3,'merchant',1);assert(valid());eventHandler.OnContainer(1,'A');assert(saves==before+1)
-- Script changes and reply snapshots are not mistaken for sales.
dialogue();setPacket(3,'merchant',1,1,1);assert(valid());eventHandler.OnContainer(1,'A')
setPacket(3,'merchant',1,1,0,4);assert(valid())
-- Security denied packets cannot be revived or bind a fresh dialog session.
setPacket(3,'merchant',1);fenced=true;assert(not valid());fenced=false;assert(not valid())
dialogue(2,nil,nil,nil,{validDefaultHandler=false});assert(not valid())
-- Authenticated PID binds the actual player object, not the claimed data.
Players[2]=makePlayer();dialogue(3,nil,nil,2);M.Clear(nil,1);assert(valid())
dialogue();Players[1]=makePlayer();assert(valid(),'reused PID must not inherit barter session')
dialogue();Players[1].data.location.cell='B';assert(valid());Players[1].data.location.cell='A'
for _,event in ipairs({'OnPlayerCellChange','OnPlayerDeath','OnPlayerDisconnect','OnPlayerAuthentified'})do
    dialogue();assert(not valid());customEventHooks.triggerHandlers(event,{validDefaultHandler=true},{1});assert(valid(),event)
end
dialogue();customEventHooks.triggerHandlers('OnObjectActivate',{validDefaultHandler=true},{1});assert(valid())
dialogue(3,'3-0','spoof');assert(valid());dialogue(3,'1-0','box_home');assert(valid())
dialogue();packet.rows[1].id='spoof';assert(not valid(),'existing container guard denies spoofed actor identity')
assert(M.Validate({validDefaultHandler=true},1,'A')==nil,'wrong actor identity is not consumed as a sale')
setPacket(3,'merchant',1);dialogue();Players[1].IsLoggedIn=function()return false end;assert(valid());Players[1]=makePlayer()
assert(M.Validate(nil,nil,nil)==nil and M.OnDialogue({},nil,nil,nil)==nil)
dialogue();packet.rows[1].ref=nil;assert(M.Validate({validDefaultHandler=true},1,'A').validDefaultHandler==false)
assert(kicks==0)
print('PASS NPC sale purge90: real CoreScripts OnContainer/SaveContainers/SaveInventory/dispatcher; sale ADD never persists/broadcasts/client-adds; source debit/payment, old stock/buys/box/companion/scripts retained; mixed/deny/session/PID/nil/disconnect/reload safe')
