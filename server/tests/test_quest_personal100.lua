local root=assert(arg[1]);local H,V={},{}
table.insert(package.loaders,1,function(name)
 local module=name:match('^custom%.([%w_]+)$')
 if module then
  return loadfile(root..'/scripts/custom/'..module..'.lua') or loadfile(root..'/server/'..module..'.lua')
 end
end)
customEventHooks={registerHandler=function(n,f)H[n]=H[n]or{};table.insert(H[n],f)end,
 registerValidator=function(n,f)V[n]=V[n]or{};table.insert(V[n],f)end,
 makeEventStatus=function(a,b)return {validDefaultHandler=a,validCustomHandlers=b}end}
local now,canSave,commits=1000,true,0;local shards,disk={},{operations={}}
local function cp(v)if type(v)~='table'then return v end;local r={};for k,x in pairs(v)do r[k]=cp(x)end;return r end
jsonInterface={load=function(path)if path:find('btwquest_pickups')then return shards end;return cp(disk[path])end,
 quicksave=function(path,data)if not canSave then return false end;disk[path]=cp(data);commits=commits+1;return true end}
enumerations={journal={ENTRY=0,INDEX=1},variableType={LONG=1},inventory={ADD=1},container={REMOVE=2},containerSub={DRAG=1,TAKE_ALL=3},packetOrigin={CLIENT_GAMEPLAY=0}}
Players={};for pid=1,2 do Players[pid]={pid=pid,accountFile='P'..pid..'.json',data={journal={},inventory={},customVariables={}},
 IsLoggedIn=function()return true end,LoadInventory=function()end}end
WorldInstance={coreVariables={currentMpNum=100}}
local cell,x,y,z='Personal Test',0,0,0;LoadedCells={[cell]={description=cell,data={objectData={},packets={delete={}}}}}
local list,temporary,wire,globals={}, {}, {}, {}
tes3mp={GetMillisecondsSinceServerStart=function()return now end,GetCell=function()return cell end,
 GetPosX=function()return x end,GetPosY=function()return y end,GetPosZ=function()return z end,
 ClearObjectList=function()list={};temporary={}end,SetObjectListPid=function(v)list.pid=v end,SetObjectListCell=function(v)list.cell=v end,
 SetCurrentMpNum=function(n)assert(n==WorldInstance.coreVariables.currentMpNum)end,
 AddObject=function()list[#list+1]=cp(temporary);temporary={}end,
 ClearClientGlobals=function()globals={}end,AddClientGlobalInteger=function(k,v)globals[k]=v end,
 SendClientScriptGlobal=function(pid,others,skip)assert(not others and not skip);wire[#wire+1]={kind='globals',pid=pid,values=cp(globals)}end,
 ClearInventoryChanges=function()end,SetInventoryChangesAction=function(_,n)assert(n==1)end,SendInventoryChanges=function()end,
 GetObjectListSize=function()return 0 end,LogAppend=function()end,LogMessage=function()end}
for _,n in ipairs({'RefId','RefNum','MpNum','Count','Charge','EnchantmentCharge','Soul','SummonState','ActivatingPid','State'})do
 tes3mp['SetObject'..n]=function(v)temporary[n]=v end
end
tes3mp.SetObjectPosition=function(a,b,c)temporary.position={a,b,c}end
tes3mp.SetObjectRotation=function(a,b,c)temporary.rotation={a,b,c}end
for _,n in ipairs({'Place','Spawn','Delete','State','Activate'})do tes3mp['SendObject'..n]=function(others,skip)
 assert(others==false and skip==false);wire[#wire+1]={kind=n,list=cp(list)}
end end
packetBuilder={AddPlayerInventoryItemChange=function()end}
BTWQuest={}
local t=require('custom.btwQuestTargets100');BTWQuest.targets100=t
local m=require('custom.btwQuestPickups');BTWQuest.pickups=m
local profile=require('custom.btwQuestProfile');local policy=require('custom.btwQuestPolicyProfile');local catalog=require('custom.btwQuestTargetsProfile100')
local items=require('custom.btwQuestItems');local iid
for i,id in ipairs(policy.itemIds)do if id:lower()=='misc_skull_llevule'then iid=i end end;assert(iid)
local function prepare(pid,r)
 local s={[r[1]]=r[2]}
 for _,c in ipairs(r[4])do
  if s[c[1]]==nil then s[c[1]]=c[3]+((c[2]==1 or c[2]==2)and 1 or c[2]==4 and -1 or 0)end
 end
 local journal={};for q,index in pairs(s)do journal[#journal+1]={quest=profile.quests[q].id,index=index,type=1}end
 Players[pid].data.journal=journal
end
local r=catalog.itemRules[tostring(iid)][1];prepare(1,r);prepare(2,r)
local skull=policy.itemIds[iid]
local source={cell=cell,owner=skull,kind=0,pos={0,0,0},items={[tostring(iid)]=3},meta={charge=25,enchantmentCharge=1.5,soul='Golden Saint'}}
shards['376620-0']={source};shards['376621-0']={cp(source)}
BTWQuest.commitInventoryChange=function(pid,inv,claims)
 if not canSave then return false end
 local p=Players[pid];p.data.inventory=inv;p.data.customVariables.btwQuestClaims=claims;return true
end
local function activate(pid,uid,id)return m.activate({},pid,cell,{[uid or'376620-0']={refId=id or skull,activatingPid=pid}},{})end
assert(activate(1).validDefaultHandler==false and Players[1].data.inventory[1].count==1)
assert(Players[1].data.inventory[1].charge==25 and Players[1].data.inventory[1].enchantmentCharge==1.5)
activate(1,'376621-0');assert(#Players[1].data.inventory==1 and Players[1].data.inventory[1].count==1)
activate(2);assert(Players[2].data.inventory[1].count==1 and source.items[tostring(iid)]==3)
Players[1].data.inventory={};activate(1);assert(Players[1].data.inventory[1].count==1) -- loss recovery, not a lifetime claim
Players[1].data.inventory={};canSave=false;activate(1);assert(#Players[1].data.inventory==0);canSave=true
x=5000;activate(1);assert(#Players[1].data.inventory==0);x=0
print('PASS unique item: inventory-wide cap across sources/variants, two players, retained source, reacquire, failed save and distance')
local qi,qr
for id,rules in pairs(catalog.itemRules)do
 if items.isQuestItem(policy.itemIds[tonumber(id)])then
  for _,v in ipairs(rules)do if v[3]==5 then qi=tonumber(id);qr=v;break end end
 end
 if qi then break end
end
assert(qi);prepare(1,qr);Players[1].data.inventory={}
shards['400001-0']={{cell=cell,owner=policy.itemIds[qi],kind=0,pos={0,0,0},items={[tostring(qi)]=99}}}
activate(1,'400001-0',policy.itemIds[qi]);assert(Players[1].data.inventory[1].count==5)
activate(1,'400001-0',policy.itemIds[qi]);assert(Players[1].data.inventory[1].count==5)
print('PASS quantitative hand-in requirements preserved and inventory capped to actual active need')
prepare(1,r);Players[1].data.inventory={};now=now+1000
assert(not t.ensure(1,'I',iid,123));now=now+1000
assert(t.ensure(1,'I',iid,376620));local s=t.sessions[1];local uid=next(s.objects);local o=s.objects[uid]
assert(o.id==skull and o.pos[1]==0 and s.size==1 and not o.hidden and LoadedCells[cell].data.objectData[uid]==nil)
for _,packet in ipairs(wire)do assert(packet.kind~='State','quest source was hidden')end
local high=WorldInstance.coreVariables.currentMpNum;now=now+1000
assert(t.ensure(1,'I',iid,376620)and s.size==1 and WorldInstance.coreVariables.currentMpNum==high)
assert(t.itemSource(1,cell,uid,skull).personal100 and not t.itemSource(2,cell,uid,skull))
activate(1,uid);assert(Players[1].data.inventory[1].count==1)
Players[2].data.inventory={};activate(2,uid);assert(#Players[2].data.inventory==0)
local objects={[uid]={refId=skull},['keep-0']={refId='ordinary'}}
assert(not t.filter({},2,cell,objects)and objects[uid]==nil and objects['keep-0'])
assert(t.filter({},2,cell,{[uid]={refId=skull}}).validDefaultHandler==false)
t.clear(1,nil,true);assert(not next(t.live)and not t.sessions[1])
-- Invalid/mismatched stages, nonfinite/distant coordinates never allocate an mpNum.
Players[1].data.journal={};now=now+1000;assert(not t.ensure(1,'I',iid,376620));assert(WorldInstance.coreVariables.currentMpNum==high)
prepare(1,r);x=0/0;now=now+1000;assert(not t.ensure(1,'I',iid,376620));x=0
canSave=false;now=now+1000;assert(not t.ensure(1,'I',iid,376620));canSave=true
print('PASS personal source: exact identity/metadata, reliable targeted packets, owner isolation, no shared persistence, replay bound and mpNum reservation failure')
local ai,a
for i,v in ipairs(catalog.actors)do if #v.rules>0 and v.uid then ai=i;a=v;break end end;assert(ai)
cell=a.cell;x,y,z=unpack(a.pos);LoadedCells[cell]={description=cell,data={objectData={},packets={delete={}},loadState={hasFullActorList=true}}}
prepare(1,a.rules[1]);now=now+1000
assert(not t.ensure(1,'N',ai,0),'stale list is not proof that an ESM actor is missing')
LoadedCells[cell].data.packets.delete={a.uid}
now=now+1000;assert(t.ensure(1,'N',ai,0));s=t.sessions[1];uid=next(s.objects);o=s.objects[uid]
assert(o.id==a.id and o.kind=='N'and not t.itemSource(1,cell,uid,a.id))
tes3mp.ReadReceivedObjectList=function()end;tes3mp.GetObjectListSize=function()return 1 end
tes3mp.GetObjectRefNum=function()return 0 end;tes3mp.GetObjectMpNum=function()return tonumber(uid:match('^0%-(%d+)$'))end
tes3mp.GetObjectListOrigin=function()return enumerations.packetOrigin.CLIENT_GAMEPLAY end
tes3mp.IsObjectPlayer=function()return false end
tes3mp.DoesObjectHavePlayerActivating=function()return false end

-- Execute stock activation validation before the actual custom validator.
string.split=function(s)local r={};for v in s:gmatch('[^-]+')do r[#r+1]=v end;return r end
tableHelper={containsValue=function(t,v)for _,x in pairs(t or{})do if x==v then return true end end;return false end}
config={disallowedActivateRefIds={}};logicHandler={GetChatName=function()return 'test'end};enumerations.log={INFO=1}
local stockFile=assert(io.open(root..'/source/quest/source/reference/CoreScripts/scripts/eventHandler.lua','rb'))
local stock=stockFile:read('*a');stockFile:close()
local validator=assert(stock:match('customEventHooks%.registerValidator%("OnObjectActivate",%s*(function.-)\n    end%)'))
local activation=assert(loadstring('return '..validator..'\nend'))();local mounted=false
eventHandler={OnGenericObjectEvent=function(pid,c,packet)
 local objects={[uid]={refId=a.id,uniqueIndex=uid,activatingPid=pid}}
 local status=activation({},pid,c,objects,{})or{validDefaultHandler=true}
 if status.validDefaultHandler then mounted=true;return t.activate(status,pid,c,objects,{})end
 return status
end}
t.wrapEvents();assert(eventHandler.OnGenericObjectEvent(1,cell,'ObjectActivate').validDefaultHandler==false and mounted)
assert(LoadedCells[cell].data.objectData[uid]==nil)
mounted=false;assert(eventHandler.OnGenericObjectEvent(2,cell,'ObjectActivate').validDefaultHandler==false and not mounted)
-- A throwing handler must also remove the scoped mount.
MOUNT_ORIGINAL100=eventHandler.OnGenericObjectEvent
t.wrapped=false;eventHandler.OnGenericObjectEvent=function()error('fixture')end;t.wrapEvents()
assert(not pcall(eventHandler.OnGenericObjectEvent,1,cell,'ObjectActivate')and LoadedCells[cell].data.objectData[uid]==nil)
LoadedCells[cell].data.objectData[a.uid]={refId=a.id}
LoadedCells[cell].data.packets.delete={}
for _,handler in ipairs(H.OnActorList)do handler({},1,cell,{[a.uid]={refId=a.id}})end
assert(s.size==0 and not next(t.live),'original NPC retires its private replacement')
Players[1].data.journal={};t.refresh(1);assert(s.size==0 and not next(t.live))
print('PASS personal NPC: active-stage talk, stock 0.8.1 unknown-mpNum validator, scoped mount, foreign player denial, exception cleanup and quest completion cleanup')
prepare(1,r);cell=source.cell;x,y,z=0,0,0
for cycle=1,1000 do
 Players[1].data.inventory={};now=now+1000;assert(t.ensure(1,'I',iid,376620));assert(t.sessions[1].size==1)
 t.clear(1,nil,true);assert(not next(t.live)and not t.sessions[1])
 wire={} -- network boundary consumes packets, not retained by production
end
assert(tes3mp.CreateTimer==nil and WorldInstance.coreVariables.currentMpNum==high+1001)
for _,fn in ipairs(H.OnPlayerAuthentified)do fn({},1)end
assert(t.sessions[1].size==0 and wire[#wire].values.btw_qt100_count==0)
t.clear(1,nil,false)
print('PASS 1000 enter/recover/unload cycles; bounded sessions and leases; no native timers')

-- A full destruction clears a lease whose native delete never arrived.
Players[1].data.inventory={};cell=source.cell;prepare(1,r)
local scripted=cp(source);scripted.activateScript=true
local corrected=0
BTWDropConfirm={Resync=function(pid,force,selector)
 assert(pid==1 and force and selector.refId==skull)
 corrected=corrected+1;return true
end}
assert(t.activateScripted(1,cell,'376620-0',scripted,iid))
local first=assert(next(t.sessions[1].objects))
Players[1].data.inventory={{refId=skull,count=1}};t.inventoryDestroyed(1,skull)
assert(t.live[first]) -- one or more units are still owned
Players[1].data.inventory={};t.inventoryDestroyed(1,skull)
assert(not t.live[first]and wire[#wire].kind=='Delete')
assert(t.activateScripted(1,cell,'376620-0',scripted,iid)) -- identical server time
local second=assert(next(t.sessions[1].objects))
assert(second~=first and corrected==2 and wire[#wire].kind=='Activate' and wire[#wire].list.pid==1)
t.clear(1,nil,false);BTWDropConfirm=nil
print('PASS scripted source: complete destruction clears a stale lease and permits a fresh personal activation immediately')
