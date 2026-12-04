-- Real Lua modules, synthetic accounts and in-memory persistence only.
local root=assert(arg[1])
unpack=unpack or table.unpack
package.path=root..'/scripts/?.lua;'..package.path
customEventHooks=dofile(root..'/scripts/customEventHooks.lua')
require('custom.btwSecurityGate')
local commands={}
customCommandHooks={registerCommand=function(name,fn)commands[name]=fn end}
local core=require('custom.btwAuctionCore')
local now=1900000000
os.time=function()return now end
local store={['custom/quests_items.json']={{refId='fixture_quest'}}}
jsonInterface={load=function(path)return core.copy(store[path])end,quicksave=function(path,value)store[path]=core.copy(value);return true end}
config={dataPath=root..'/tests/fixture-does-not-exist'}
enumerations={inventory={SET=0},log={ERROR=3}}
local function noop()end
local packets,building,kicks,notices,dialogs,speeches={},{},{},{},{},{}
local function message(pid,s)notices[#notices+1]={pid=pid,text=s}end
tes3mp={
 GetMillisecondsSinceServerStart=function()return (now-1900000000)*1000 end,
 ClearInventoryChanges=function(pid)building[pid]={}end,
 SetInventoryChangesAction=noop,
 SendInventoryChanges=function(pid)packets[pid]=packets[pid]or{};table.insert(packets[pid],core.copy(building[pid]))end,
 Kick=function(pid)kicks[pid]=(kicks[pid]or 0)+1 end,
 SendMessage=message,LogMessage=noop,
 PlaySpeech=function(pid,path)assert(path=='btw_gift/confirm.wav');speeches[pid]=(speeches[pid]or 0)+1 end,
 MessageBox=function(pid,id,s)message(pid,s)end,
 CustomMessageBox=function(pid,id,text,buttons)dialogs[pid]={id=id,text=text,buttons=buttons}end,
 InputDialog=function(pid,id,text,buttons)dialogs[pid]={id=id,text=text,buttons=buttons}end,
 ListBox=noop,CreateTimer=function()return 1 end,CreateTimerEx=function()return 2 end,
 StartTimer=noop,GetCell=function()return 'Fixture' end
}
packetBuilder={AddPlayerInventoryItemChange=function(pid,row)table.insert(building[pid],core.copy(row))end}
Players={}
local function player(pid,name,inv)
 local p={accountFile=name,accountName=name,data=store['player/'..name]and core.copy(store['player/'..name])or{inventory=inv or{},customVariables={}},IsLoggedIn=function()return true end}
 Players[pid]=p;return p
end
local function delta(ref,n)return {item={refId=ref,charge=-1,enchantmentCharge=-1,soul=''},count=n}end
local function count(pid,ref)
 local n=0;for _,it in pairs(Players[pid].data.inventory)do if it.refId==ref then n=n+it.count end end;return n
end
local function ready(pid,v)commands.btwauctionready(pid,{'btwauctionready',tostring(v)})end
local function acknowledge(pid)
 local g=assert(Players[pid].data.customVariables.btwAuctionSync)
 for _,phase in ipairs({'p','o','w','s'})do commands.btwauctionack(pid,{'btwauctionack',tostring(g.token),phase})end
end
local function tick(seconds)now=now+seconds;BTWAuction.tick()end
local function fireGui(pid,id,data)
 dialogs[pid]=nil
 local args={pid,id,tostring(data)}
 customEventHooks.triggerHandlers('OnGUIAction',customEventHooks.triggerValidators('OnGUIAction',args),args)
end
-- A historical handler that suppressed GUI callbacks it did not own.
customEventHooks.registerHandler('OnGUIAction',function()return customEventHooks.makeEventStatus(false,false)end)
local A=require('custom.btwAuction')
local B=require('custom.btwBoosty86')
customEventHooks.triggerHandlers('OnServerPostInit',customEventHooks.makeEventStatus(true,true),{})
A.InstallFirstValidators();A.InstallFirstValidators()
assert(#customEventHooks.validators.OnPlayerInventory==1)

player(1,'legacy.json');ready(1,2)
local stableReceipt='fixture-1'
assert(A.ApplyBoosty86(1,stableReceipt,{delta('fixture_item',2)}))
assert(A.ApplyBoosty86(1,stableReceipt,{delta('fixture_item',2)}))
assert(count(1,'fixture_item')==2 and #packets[1]==1)
for _=1,8 do tick(2)end
assert(#packets[1]==1 and kicks[1]==1)
assert(store['player/legacy.json'].customVariables.btwAuctionReceipts['boosty86|'..stableReceipt])
A.OnPlayerDisconnect(nil,1);Players[1]=nil

local p=player(2,'modern.json');ready(2,3)
assert(A.ApplyBoosty86(2,'fixture-2',{delta('fixture_item',3)}))
assert(not A.ApplyBoosty86(2,'fixture-3',{delta('fixture_item',1)}))
tick(2)
assert(#packets[2]==2 and packets[2][1][1].count==3 and packets[2][2][1].count==3)
acknowledge(2);tick(2)
assert(not A.isSynchronizing(2) and #packets[2]==2)
assert(A.ApplyBoosty86(2,'fixture-3',{delta('fixture_item',1)}))
local token=p.data.customVariables.btwAuctionSync.token
commands.btwauctionack(2,{'btwauctionack',tostring(token),'f'})
tick(1);tick(20)
assert(#packets[2]==3 and kicks[2]==1 and count(2,'fixture_item')==4)
A.OnPlayerDisconnect(nil,2);player(2,'modern.json');ready(2,3)
assert(Players[2].data.customVariables.btwAuctionSync.token>token)
assert(A.ApplyBoosty86(2,'fixture-3',{delta('fixture_item',1)}))
acknowledge(2);tick(2)
assert(count(2,'fixture_item')==4 and not A.isSynchronizing(2))
A.OnPlayerDisconnect(nil,2);Players[2]=nil
player(5,'bounded.json');ready(5,3)
assert(A.ApplyBoosty86(5,'fixture-bounded',{delta('fixture_item',1)}))
for _=1,8 do tick(2)end
assert(#packets[5]==4 and kicks[5]==1 and count(5,'fixture_item')==1)
A.OnPlayerDisconnect(nil,5);player(5,'bounded.json');ready(5,3);acknowledge(5);tick(2)
assert(count(5,'fixture_item')==1 and not A.isSynchronizing(5))
A.OnPlayerDisconnect(nil,5);Players[5]=nil
print('PASS bounded legacy/modern delivery, immutable receipts, recovery and guard registration')

local FILE='custom/btw_boosty86/requests.json'
local REPLY='custom/btw_boosty86/responses.json'
local function pending(action)
 for _,r in ipairs(store[FILE].requests)do if r.action==action then return r end end
 error('request missing: '..action)
end
local function response(r,extra,grants)
 local v={id=r.id,character=r.character,action=r.action,ok=true,state='linked',characters={{character=r.character,name='Fixture'}},target=r.character}
 for k,value in pairs(extra or {})do v[k]=value end
 store[REPLY]={schema=86,updated=now,responses={v},grants=grants or{}}
 B.Tick()
end
local function heartbeat(grants)
 store[REPLY]={schema=86,updated=now,responses={},grants=grants or{}};B.Tick()
end
player(3,'shop.json');ready(3,3);heartbeat()
commands.btwshop(3,{'btwshop',string.rep('a',64)})
response(pending('status'))
assert(dialogs[3] and dialogs[3].id==25180)
fireGui(3,25180,0);assert(dialogs[3] and dialogs[3].id==25183)
local denySelection=true
customEventHooks.registerValidator('OnGUIAction',function(status,pid,id)
 if denySelection and pid==3 and tonumber(id)==25183 then
  local blocked=customEventHooks.makeEventStatus(false,false);blocked.btwSecurityBlocked=true;return blocked
 end
end)
fireGui(3,25183,0)
for _,r in ipairs(store[FILE].requests)do assert(r.action~='select')end
denySelection=false
fireGui(3,25183,0)
local select=pending('select');assert(select.target=='shop.json')
local grant={id='fixture-payment',character='shop.json',count=2,refId='gift_01'}
response(select,nil,{grant})
assert(dialogs[3] and dialogs[3].text:find('Получатель сохранён:',1,true))
assert(count(3,'gift')==2 and count(3,'gift_01')==0)
heartbeat({grant});assert(count(3,'gift')==2 and #packets[3]==1)
assert(pending('ack').payment=='fixture-payment')
acknowledge(3);tick(2)
fireGui(3,25180,2);assert(dialogs[3].id==25184)
fireGui(3,25184,0);assert(count(3,'gift')==1)
local function openedNotices()
 local n=0;for _,m in ipairs(notices)do if m.text:find('Коробка Gift №',1,true)then n=n+1 end end;return n
end
assert(openedNotices()==1)
assert(speeches[3]==1)
for _,ref in ipairs({'gold_001','clas_pieces','w_wave_orb','arm_orb','aaa_nerevar_fallen_39_2'})do assert(count(3,ref)>=10 and count(3,ref)<=14)end
fireGui(3,25184,0);assert(count(3,'gift')==1 and openedNotices()==1)
acknowledge(3);tick(2)
commands.btwshop(3,{'btwshop',string.rep('b',64)})
response(pending('status'))
fireGui(3,25180,0);fireGui(3,25183,0)
now=now+26;heartbeat()
commands.btwshop(3,{'btwshop',string.rep('c',64)})
response(pending('status'));assert(dialogs[3].id==25180)

player(4,'variant.json',{{refId='gift',charge=17,enchantmentCharge=9.25,soul='',count=2}})
package.loaded['custom.oblivion']={GetSession=function()return {verifiedAt=now,coreVersion=0x0003066A}end}
ready(4,3)
local state=customEventHooks.triggerValidators('OnPlayerItemUse',{4,'gift'})
assert(state.validDefaultHandler==false and dialogs[4].id==25184)
fireGui(4,25184,0)
assert(count(4,'gift')==1 and Players[4].data.inventory[1].charge==17)
assert(openedNotices()==2 and not speeches[4])
print('PASS Boosty dialog routing, recipient status, canonical and legacy gift handling, exact stack, one sound notice, timeout/reopen')
