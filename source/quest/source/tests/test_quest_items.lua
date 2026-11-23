local root=assert(arg[1]);package.path=root..'/server/scripts/?.lua;'..package.path
local h,v={},{};customEventHooks={registerHandler=function(n,f)h[n]=f end,registerValidator=function(n,f)v[n]=f end,makeEventStatus=function(a,b)return{validDefaultHandler=a,validCustomHandlers=b}end}
local syncs=0;Players={[1]={data={inventory={{refId='MISC_SKULL_LLEVULE',count=1},{refId='misc_skull_llevule',count=2},{refId='not_quest',count=99}}},LoadInventory=function()syncs=syncs+1 end}}
local m=require('custom.btwQuestItems');assert(require('custom.questsItems')==m)
assert(m.isQuestItem('MISC_SKULL_LLEVULE')and not m.isQuestItem(nil)and not m.isQuestItem(123))
assert(m.getValue('misc_skull_llevule')==0 and m.getValue('not_quest')==nil)
h.OnPlayerAuthentified({},1);assert(m.getCount(1,'misc_skull_llevule')==3)
local policy=require('custom.btwQuestPolicyProfile');local iid
for i,id in ipairs(policy.itemIds)do if id:lower()=='misc_skull_llevule'then iid=i end end;assert(iid)
local inv,n=m.planDestroy(1,iid,2,'702:-1:bf800000:');assert(n==2 and #inv==2 and inv[1].count==1 and inv[2].count==99)
assert(#Players[1].data.inventory==3 and Players[1].data.inventory[1].count==1)
inv,n=m.planDestroy(1,iid,2147483647,'702:-1:bf800000:');assert(n==3 and #inv==1)
inv,n=m.planDestroy(1,iid,1,'702:50:bf800000:');assert(n==0)
assert(not m.planDestroy(1,iid,0,'702:-1:bf800000:'))
assert(not m.planDestroy(1,iid,1,'702:-1:7fc00000:'))
assert(not m.planDestroy(1,iid,1,'703:-1:bf800000:'))
assert(not m.planDestroy(1,iid,1,'702:-1:bf800000:0a'))
Players[1].data.inventory={{refId='misc_skull_llevule',count=4,charge=25,enchantmentCharge=1.5,soul='Golden Saint'}}
inv,n=m.planDestroy(1,iid,2,'702:25:3fc00000:476f6c64656e205361696e74');assert(n==2 and inv[1].count==2)
inv,n=m.planDestroy(1,iid,2,'702:25:3fc00000:726174');assert(n==0)
local objects={a={refId='misc_skull_llevule'}};assert(v.OnObjectPlace({},1,'Cell',objects).validDefaultHandler==false and next(objects)==nil and syncs==1)
assert(Players[1].data.inventory[1].count==4) -- raw place must not debit twice
objects={a={refId='misc_skull_llevule'},b={refId='not_quest'}};assert(not v.OnObjectPlace({},1,'Cell',objects)and not objects.a and objects.b)
Players[1].data.inventory={{refId='misc_skull_llevule',count=-10},{refId='misc_skull_llevule',count=0/0},{refId='misc_skull_llevule',count=1.5}}
m.refresh(1);assert(m.getCount(1,'misc_skull_llevule')==0);h.OnPlayerDisconnect({},1);assert(not m.refresh(999))
local added={};local actions={};local sent=0
packetBuilder={AddPlayerInventoryItemChange=function(pid,item)added[#added+1]=item end}
enumerations={inventory={ADD=1}};tes3mp={ClearInventoryChanges=function()added={}end,SetInventoryChangesAction=function(pid,n)actions[#actions+1]=n end,SendInventoryChanges=function()sent=sent+1 end}
m.publishAdd(1,{{refId='misc_skull_llevule',count=1,charge=-1,enchantmentCharge=-1,soul=''}})
assert(sent==1 and #added==1 and added[1].count==1 and actions[1]==1 and syncs==2)
print('PASS Lua drops: zero price, pure bounded stack plan, charge/enchant/soul, invalid count/NaN/version, mixed place packet, no double debit')
