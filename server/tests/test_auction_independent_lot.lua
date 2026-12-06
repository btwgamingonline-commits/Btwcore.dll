local root=assert(arg[1])
package.path=root..'/scripts/?.lua;'..package.path
local core=require('custom.btwAuctionCore')
local configAuction=require('custom.btwAuctionConfig')
local clock=100000
os.time=function()return math.floor(clock/1000)end
local sword={refId='iron_sword',count=1,charge=-1,enchantmentCharge=-1,soul=''}
local dagger={refId='silver_dagger',count=1,charge=-1,enchantmentCharge=-1,soul=''}
local gold={refId='gold_001',count=1000,charge=-1,enchantmentCharge=-1,soul=''}
local function lot(id,item)
 return {id=id,version=1,owner='owner.json',item=item,price=100,currency=1,mode=0,status='open'}
end
local disk={
 [configAuction.blacklist]={{refId='fixture_quest'}},
 [configAuction.prefix..'1.json']={generation=1,state={schema=1,nextId=2,nextSession=0,revision=1,
  transactions={},listings={['1']=lot(1,sword),['2']=lot(2,dagger)}}},
}
jsonInterface={load=function(path)return core.copy(disk[path])end,
 quicksave=function(path,value)disk[path]=core.copy(value);return true end}
config={dataPath=root}
customEventHooks={registerHandler=function()end,registerValidator=function()end,
 makeEventStatus=function(d,c)return {validDefaultHandler=d,validCustomHandlers=c}end}
customCommandHooks={registerCommand=function()end}
enumerations={inventory={SET=0},log={ERROR=3}}
local function character(id,items)
 return {accountName=id,accountFile=id..'.json',IsLoggedIn=function()return true end,
  data={inventory=items,customVariables={}}}
end
Players={character('owner',{}),character('buyer',{gold})}
local messages,sync,packets={},{},{}
tes3mp={GetMillisecondsSinceServerStart=function()return clock end,
 ClearInventoryChanges=function(pid)packets[pid]={}end,SetInventoryChangesAction=function()end,
 SendInventoryChanges=function(pid)
  sync[pid]=sync[pid]or{};sync[pid][#sync[pid]+1]=core.copy(packets[pid])
 end,
 SendMessage=function(pid,line)messages[pid]=messages[pid]or{};table.insert(messages[pid],line)end,
 CreateTimerEx=function()return 1 end,StartTimer=function()end,
 Kick=function()error('valid inventory sync unexpectedly kicked a player')end}
packetBuilder={AddPlayerInventoryItemChange=function(pid,row)table.insert(packets[pid],row)end}
local auction=require('custom.btwAuction');auction.OnServerPostInit()
local function command(pid,...)
 messages[pid]={};auction.command(pid,{'btwauction',...});return messages[pid]
end
local function find(lines,kind)
 for _,line in ipairs(lines)do
  local sid,body=line:match('^@BA2|(%d+)|%d+|'..kind..'|([^\n]*)')
  if sid then return sid,body end
 end
end
local function token(pid)
 local sent=assert(sync[pid]);local packet=sent[#sent];return tostring(packet[#packet].charge)
end
local function ack(pid)
 for _,part in ipairs({'p','o','w','s'})do auction.syncAck(pid,{'btwauctionack',token(pid),part}) end
end
local function count(pid,ref)
 for _,it in ipairs(disk['player/'..Players[pid].accountFile].inventory)do if it.refId==ref then return it.count end end
 return 0
end

local ownerSid=assert(find(command(1,'0','1','hello2'),'B'))
assert(not find(messages[1],'V'))
auction.ready(1,{'btwauctionready','3'})
auction.ready(2,{'btwauctionready','3'})
local buyerSid=assert(find(command(2,'0','1','hello2'),'B'))
local _,offer=find(command(2,buyerSid,'2','quote','buy','1','1','0','0','0','0','0'),'Q')
local buy=assert(offer:match('^(%d+)'))
assert(find(command(2,buyerSid,'3','confirm',buy),'D'))
assert(count(2,'iron_sword')==1 and count(2,'gold_001')==900 and count(1,'gold_001')==100)
local payoutToken=token(1)
clock=clock+2100;auction.tick()
assert(#sync[1]==2 and token(1)==payoutToken,'native negotiation must upgrade the GUI fallback in place')
ack(1);ack(2);auction.tick()
assert(not auction.isSynchronizing(1) and not auction.isSynchronizing(2))

local _,returnOffer=find(command(1,ownerSid,'2','quote','cancel','2','1','0','0','0','0','0'),'Q')
local cancel=assert(returnOffer:match('^(%d+)'))
local original=command(1,ownerSid,'3','confirm',cancel)
local _,receipt=find(original,'D');local _,held=find(original,'B')
assert(receipt and held:match('|[1-9]%d*$'))
assert(count(1,'silver_dagger')==1 and count(1,'iron_sword')==0)
local reward={{refId='gold_001',count=10,charge=-1,enchantmentCharge=-1,soul=''}}
assert(not auction.ApplyEventReward(1,1,reward))
ack(1);clock=clock+2100;auction.tick()
local retry=command(1,ownerSid,'3','confirm',cancel)
local _,repeatReceipt=find(retry,'D');local _,fresh=find(retry,'B')
assert(repeatReceipt==receipt and fresh:match('|0$'),'confirmation replay must use the current inventory fence')
assert(count(1,'silver_dagger')==1 and count(1,'gold_001')==100 and token(1)~=payoutToken)
assert(auction.ApplyEventReward(1,1,reward))
local applied,already=auction.ApplyEventReward(1,1,reward)
assert(applied and already and count(1,'gold_001')==110 and count(1,'silver_dagger')==1)
print('PASS sale, independent own-lot return, v3 ACK retry, fresh confirmation replay and queued reward')
