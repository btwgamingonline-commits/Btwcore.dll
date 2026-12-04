-- TES3MP 0.8.1 / Lua 5.1. Replace the old TradeHouse registration, do not run both.
local core=require('custom.btwAuctionCore')
local cfg=require('custom.btwAuctionConfig')
local A={};local market;local generation=0;local clients={};local cache={};local rate={}
-- Every balance/item delta creates a durable, account-bound sync fence. It is
-- deliberately independent of the auction GUI session and survives reconnects.
local guards={};local capable={};local timerId;local ticking=false;local lastMillis=0;local millisEpoch=0
local function milliseconds()
 local raw=tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart()or os.time()*1000
 if raw<lastMillis and lastMillis-raw>2147483648 then millisEpoch=millisEpoch+4294967296 end
 lastMillis=raw;return millisEpoch+raw
end
local function hex(s)return (tostring(s or''):gsub('.',function(c)return string.format('%02x',string.byte(c))end))end
local function load(path)local ok,v=pcall(jsonInterface.load,path);if ok then return v end end
local function same(a,b)
 if type(a)~=type(b)then return false end
 if type(a)=='number'then
  if a==b then return true end
  -- JSON's decimal float formatting may differ below a float32 ULP. Keep
  -- integral counters exact; never loosen item counts, prices or receipts.
  if a%1==0 and b%1==0 then return false end
  return a==a and b==b and math.abs(a-b)<=1.e-11*math.max(1,math.abs(a),math.abs(b))
 end
 if type(a)~='table'then return a==b end
 local function get(t,k)local v=t[k];if v~=nil then return v end;if type(k)=='number'then return t[tostring(k)]elseif type(k)=='string'and tonumber(k)then return t[tonumber(k)]end end
 for k,v in pairs(a)do if not same(v,get(b,k))then return false end end;for k in pairs(b)do if get(a,k)==nil then return false end end;return true
end
local function saveFile(path,value)
 local writer=jsonInterface.quicksave or jsonInterface.save
 local ok,res=pcall(writer,path,value);if not ok or res==false then return false end
 return same(value,load(path))
end
local function log(s)tes3mp.LogMessage(enumerations.log.WARN,'[BTWAuction] '..s)end
local function player(pid)local p=Players[pid];return p and p:IsLoggedIn()and p end
local function owner(pid)local p=player(pid);return p and p.accountFile end
local function pidFor(name)for pid in pairs(Players)do if owner(pid)==name then return pid end end end
local function syncSeconds(pid)
 local name=owner(pid);local p=player(pid);if not name or not p then return 0 end
 local g=guards[name]
 if not g then
  local saved=p.data.customVariables and p.data.customVariables.btwAuctionSync
  if type(saved)=='table'and core.integer(saved.token,1,2147483647)then
   g={token=saved.token,untilMs=milliseconds()+math.max(0,(saved.untilWall or os.time())-os.time())*1000,ackP=false,ackO=false,ackW=false,ackS=false,lastPush=-1000000};guards[name]=g
  end
 end
 if not g then return 0 end
 return math.max(1,math.ceil(math.max(0,g.untilMs-milliseconds())/1000))
end
local function synchronizing(pid)
 if syncSeconds(pid)>0 then return true end
 local name=owner(pid)
 -- An intent may have been persisted before pin/apply could begin. It owns
 -- the escrow item even without an inventory SET fence yet.
 return name~=nil and market~=nil and market.busy~=nil and market:busy(name)or false
end
local function guardedLoadInventory(pid,p,token)
 -- The generation is INSIDE the same reliable inventory SET packet. Chat and
 -- inventory use different channels in TES3MP; a chat ACK is insufficient.
 tes3mp.ClearInventoryChanges(pid)
 tes3mp.SetInventoryChangesAction(pid,enumerations.inventory.SET)
 for _,it in pairs(p.data.inventory or{})do if it.count and it.count>0 then packetBuilder.AddPlayerInventoryItemChange(pid,it)end end
 packetBuilder.AddPlayerInventoryItemChange(pid,{refId='__btwauction_sync_v2',count=0,charge=token,enchantmentCharge=-1,soul=''})
 tes3mp.SendInventoryChanges(pid)
end
local function pushSync(pid,force)
 local p=player(pid);local name=owner(pid);local g=name and guards[name]
 if not p or not g or not capable[pid]then return end
 local now=milliseconds();if not force and now-g.lastPush<2000 then return end
 g.lastPush=now;guardedLoadInventory(pid,p,g.token);if p.LoadEquipment then p:LoadEquipment()end
end
local function beginSync(p,cv)
 local token=(cv.btwAuctionSyncToken or 0)+1
 assert(core.integer(token,1,2147483647),'auction sync token exhausted')
 cv.btwAuctionSyncToken=token
 cv.btwAuctionSync={token=token,untilWall=os.time()+(cfg.syncSeconds or 2)+1}
 guards[p.accountFile]={token=token,untilMs=milliseconds()+(cfg.syncSeconds or 2)*1000,ackP=false,ackO=false,ackW=false,ackS=false,lastPush=-1000000}
end
local function notify(name,key,text)
 local pid=pidFor(name);local p=pid and player(pid);if not p then return false end
 local cv=core.copy(p.data.customVariables or{});local seen=cv.btwAuctionNotices or{}
 if seen[key]then return true end
 -- Chat has no delivery receipt. Save a separate durable notice receipt after
 -- enqueueing; a crash at this boundary can repeat text, never a money delta.
 tes3mp.SendMessage(pid,'[Аукцион] '..text..'\n',false)
 seen[key]=true;cv.btwAuctionNotices=seen
 local old=p.data.customVariables;p.data.customVariables=cv
 if not saveFile('player/'..p.accountFile,p.data)then p.data.customVariables=old;tes3mp.Kick(pid);return false end
 return true
end
local function isEquipped(p,v)
 for _,e in pairs(p.data.equipment or{})do if e.refId and core.same(e,v)then return true end end return false
end
local function inventory(pid)
 local p=player(pid);if not p then return nil end
 local out={};for _,v in pairs(p.data.inventory or{})do local it=core.item(v);if it then it.equipped=isEquipped(p,v);it.bound=v.bound==true;out[#out+1]=it end end;return out
end
local escrowCell={description='BTWAuction_EscrowRecords'}
local function generated(ref)return logicHandler and logicHandler.IsGeneratedRecord and logicHandler.IsGeneratedRecord(ref)end
local function recordStore(ref)return generated(ref)and logicHandler.GetRecordStoreByRecordId(ref)or nil end
local function linkedToEscrow(store,ref)
 local link=store.data.recordLinks[ref];for _,v in pairs(link and link.cells or{})do if v==escrowCell.description then return true end end;return false
end
local function pin(it)
 if not generated(it.refId)then return true end
 local r=recordStore(it.refId)
 if not r or not r.data.generatedRecords[it.refId]or not r.recordstoreFile then return false end
 if linkedToEscrow(r,it.refId)then return true end
 r:AddLinkToCell(it.refId,escrowCell)
 return saveFile('recordstore/'..r.recordstoreFile,r.data)
end
local function releasePin(it)
 local r=recordStore(it.refId);if not r or not linkedToEscrow(r,it.refId)then return end
 for _,lot in pairs(market.state.listings)do if lot.item.refId==it.refId and(lot.status=='open'or lot.status=='processing')then return end end
 for _,tx in pairs(market.state.transactions)do if tx.item.refId==it.refId and tx.status~='done'then return end end
 r:RemoveLinkToCell(it.refId,escrowCell)
 saveFile('recordstore/'..r.recordstoreFile,r.data)
end
local function sendRecord(pid,ref)
 local r=recordStore(ref);if r then r:LoadGeneratedRecords(pid,r.data.generatedRecords,{ref})end
end
local function apply(name,receipt,deltas)
 local pid=pidFor(name);local p=pid and player(pid);if not p or not capable[pid]then return false end
 if type(p.accountFile)~='string'or p.accountFile:find('[/\\%z]')then return false end
 local custom=p.data.customVariables or{};local receipts=custom.btwAuctionReceipts or{}
 if receipts[receipt]then return true end
 local inv=core.copy(p.data.inventory or{})
 for _,d in ipairs(deltas)do
  if d.count<0 then
   local left=-d.count
   for k,v in pairs(inv)do if core.same(v,d.item)and not isEquipped(p,v)then local take=math.min(v.count,left);v.count=v.count-take;left=left-take;if v.count==0 then inv[k]=nil end;if left==0 then break end end end
   if left~=0 then return false end
  end
 end
 local compact={};for _,v in pairs(inv)do if v.count and v.count>0 then compact[#compact+1]=v end end;inv=compact
 for _,d in ipairs(deltas)do if d.count>0 then
  local found
  for _,v in ipairs(inv)do if core.same(v,d.item)then if v.count+d.count>2147483647 then return false end;v.count=v.count+d.count;found=true;break end end
  if not found then local v=core.copy(d.item);v.count=d.count;inv[#inv+1]=v end
 end end
 local cv=core.copy(custom);cv.btwAuctionReceipts=core.copy(receipts);cv.btwAuctionReceipts[receipt]=true;beginSync(p,cv)
 local oldInv,oldCv=p.data.inventory,p.data.customVariables;p.data.inventory,p.data.customVariables=inv,cv
 -- Maintain CoreScripts generated-record ownership and send enchantment
 -- dependencies before inventory changes. Escrow pins protect zero-inventory
 -- records from garbage collection while they are listed.
 for _,d in ipairs(deltas)do local r=recordStore(d.item.refId);if r then
  if d.count>0 then p:AddLinkToRecord(r.storeType,d.item.refId);sendRecord(pid,d.item.refId)
  else local present=false;for _,v in pairs(inv)do if v.refId==d.item.refId then present=true;break end end;if not present then p:RemoveLinkToRecord(r.storeType,d.item.refId)end end
 end end
 local path='player/'..p.accountFile
 local ok=saveFile(path,p.data)
 if not ok then
  p.data.inventory,p.data.customVariables=oldInv,oldCv
  log('Player write uncertain; disconnecting '..name..' before further inventory activity')
  tes3mp.Kick(pid);return false
 end
 -- Ordinary CoreScripts inventory synchronization; no optimistic client edits.
 pushSync(pid,true);return true
end
local function limit(pid)
 local p=player(pid);local best=0;local values={2,3,4,5,6,7,8,8,10,11}
 for _,spell in pairs(p and p.data.spellbook or{})do for i,v in ipairs(values)do if spell=='trade_tier_'..i then best=math.max(best,v)end end end
 return 1+best
end
local function validState(v)return type(v)=='table'and core.integer(v.generation,1,2147483647)and type(v.state)=='table'and v.state.schema==1 and type(v.state.transactions)=='table'and type(v.state.listings)=='table'end
local function stateLoad()
 local journal=load('.btwauction-migration-plan.json')
 if type(journal)=='table'and not journal.complete then error('Incomplete legacy migration; resume migrate_legacy.py --apply with server stopped')end
 local best;for i=0,1 do local v=load(cfg.prefix..i..'.json');if validState(v)and(not best or v.generation>best.generation)then best=v end end
 if best then generation=best.generation;return best.state end
 -- A corrupt existing file is an error, never an empty market.
 for i=0,1 do local p=io.open(tes3mp.GetModDir()..'/'..cfg.prefix..i..'.json','rb');if p then p:close();error('No valid auction checkpoint; restore backup')end end
 for _,file in ipairs({'HdvList.json','HdvInv.json','ItemPrices.json'})do
  local v=load('custom/MarketPlace/'..file);if type(v)=='table'and next(v)then error('Legacy auction data found. Stop server and run migrate_legacy.py first')end
 end
 return nil
end
local function persist(state)
 local g=generation+1;local value={generation=g,state=state}
 if not saveFile(cfg.prefix..(g%2)..'.json',value)then return false end;generation=g;return true
end
local function canUse(pid)
 local p=player(pid);return p and(cfg.allowedCell==''or tes3mp.GetCell(pid)==cfg.allowedCell)
end
local function emit(pid,req,kind,...)
 local x=market and market.sessions[pid];local fields={'@BA2',x and x.nonce or 0,req,kind,...}
 for i=1,#fields do local v=fields[i];if type(v)=='number'and v%1~=0 then fields[i]=string.format('%.9f',v):gsub(',','.')else fields[i]=tostring(v)end end
 local line=table.concat(fields,'|');if #line>1800 then error('wire row too long')end
 tes3mp.SendMessage(pid,line..'\n',false)
 if cache[pid]and cache[pid].req==req then cache[pid].lines[#cache[pid].lines+1]=line end
end
local function err(pid,req,text)emit(pid,req,'E',hex(text))end
local function snapshot(pid,req,mp,ip)
 local v=market:snapshot(pid,mp,ip)
 for _,lot in ipairs(v.market)do sendRecord(pid,lot.item.refId)end
 for _,entry in ipairs(v.inventory)do sendRecord(pid,entry.item.refId)end
 emit(pid,req,'B',v.revision,v.marketPage,v.inventoryPage,v.marketTotal,v.inventoryTotal,#v.market,#v.inventory,v.balances[1],v.balances[2],v.balances[3],v.balances[4],v.balances[5],syncSeconds(pid))
 for i,l in ipairs(v.market)do local t=l.item;emit(pid,req,'M',i,l.id,l.version,t.count,l.price,l.currency,hex(l.owner),hex(t.refId),t.charge,t.enchantmentCharge,hex(t.soul),l.mine and 1 or 0,l.busy and 1 or 0,l.mode or 0,l.endsIn or 0,l.hasBid and 1 or 0,l.myBid and 1 or 0,(l.mode==1 and l.minBid)or 0,l.bidCount or 0)end
 for i,l in ipairs(v.inventory)do local t=l.item;emit(pid,req,'I',i,l.slot,t.count,hex(t.refId),t.charge,t.enchantmentCharge,hex(t.soul),l.blocked and 1 or 0)end
 emit(pid,req,'Z');clients[pid]={mp=v.marketPage,ip=v.inventoryPage}
end
local function reset(pid)if market then market:close(pid)end;clients[pid]=nil;cache[pid]=nil;rate[pid]=nil end
function A.OnServerPostInit()
 assert(core.integer(cfg.syncSeconds or 2,1,30),'Invalid syncSeconds (1..30)')
 assert(core.integer(cfg.tickMilliseconds or 1000,100,10000),'Invalid tickMilliseconds (100..10000)')
 assert(type(cfg.currencies)=='table'and #cfg.currencies==5,'Client protocol requires five configured currencies')
 assert(packetBuilder and packetBuilder.AddPlayerInventoryItemChange and tes3mp.ClearInventoryChanges and tes3mp.SetInventoryChangesAction and tes3mp.SendInventoryChanges,'Native inventory sync packet API unavailable')
 local q=load(cfg.blacklist);assert(type(q)=='table'and #q>0,'Quest blacklist missing/corrupt: auction disabled')
 local blocked={__btwauction_sync_v2=true};for _,v in ipairs(q)do assert(type(v.refId)=='string'and #v.refId>0);blocked[v.refId:lower()]=true end
 market=core.new({save=persist,apply=apply,inventory=inventory,now=os.time,name=owner,limit=limit,pin=pin,release=releasePin,notify=notify,canMutate=function(name)local pid=pidFor(name);return pid~=nil and capable[pid]and syncSeconds(pid)==0 end},stateLoad(),blocked,cfg)
 for _,lot in pairs(market.state.listings)do if lot.status=='open'or lot.status=='processing'then assert(pin(lot.item),'Cannot retain generated escrow record')end end
 for _,tx in pairs(market.state.transactions)do if tx.status~='done'then assert(pin(tx.item),'Cannot retain pending generated item')end end
 for _,r in pairs(RecordStores or{})do for ref in pairs(r.data.recordLinks or{})do if linkedToEscrow(r,ref)then releasePin({refId=ref})end end end
 assert(tes3mp.CreateTimerEx and tes3mp.StartTimer,'TES3MP timer API unavailable')
 if timerId and tes3mp.StopTimer then tes3mp.StopTimer(timerId)end
 timerId=tes3mp.CreateTimerEx('BTWAuction_Tick_v2',cfg.tickMilliseconds or 1000,'');tes3mp.StartTimer(timerId)
 A.tick()
 log('Ready; '..#q..' forbidden quest refIds; '..#cfg.currencies..' currencies')
end
function A.command(pid,cmd)
 if not market or market.frozen or type(cmd)~='table'or #cmd>12 then return end
 for _,v in ipairs(cmd)do if type(v)~='string'or #v>48 then return end end
 local now=os.time();local r=rate[pid];if not r or r.time~=now then r={time=now,n=0};rate[pid]=r end;r.n=r.n+1;if r.n>12 then return end
 local nonce,req,op=tonumber(cmd[2]),tonumber(cmd[3]),cmd[4]
 if not core.integer(nonce,0,2147483647)or not core.integer(req,1,2147483647)then return end
 if not canUse(pid)then err(pid,req,'Торговля доступна только в Торговом доме');return end
 local existing=market.sessions[pid]
 local signature=table.concat(cmd,' ')
 local c=cache[pid]
 if c and c.req==req and c.signature==signature and(op~='hello2'or existing)then for _,line in ipairs(c.lines)do tes3mp.SendMessage(pid,line..'\n',false)end;return end
 if op=='hello'then tes3mp.SendMessage(pid,'Обновите BTWAuction до версии 0.2: сервер использует протокол торгов по времени.\n',false);return end
 if c and c.req==req and c.signature~=signature then tes3mp.SendMessage(pid,'@BA2|'..(existing and existing.nonce or 0)..'|'..req..'|E|'..hex('Номер запроса уже использован для другого действия')..'\n',false);return end
 if op~='hello2'and(not existing or existing.nonce~=nonce)then return end
 if c and existing and op~='hello2'and req<c.req then return end
 cache[pid]={req=req,signature=signature,lines={}}
 local ok,e=pcall(function()
  if op=='hello2'then A.ready(pid,{'btwauctionready','2'});local x,msg=market:open(pid);if not x then error(msg)end;snapshot(pid,req,0,0)
  elseif op=='page'then snapshot(pid,req,tonumber(cmd[5]),tonumber(cmd[6]))
  elseif op=='quote'then
   if syncSeconds(pid)>0 or(market.busy and market:busy(owner(pid)))then err(pid,req,'Синхронизация инвентаря; дождитесь подтверждения клиента');return end
   local q,msg=market:quote(pid,cmd[5],tonumber(cmd[6]),tonumber(cmd[7]),tonumber(cmd[8]),tonumber(cmd[9]),tonumber(cmd[10]),tonumber(cmd[11]),tonumber(cmd[12]))
   if not q then err(pid,req,msg);return end
   emit(pid,req,'Q',q.token,q.op,q.listing or 0,q.version or 0,q.item.count,q.price,q.currency,math.max(0,q.expires-os.time()),hex(q.item.refId),q.mode or 0,q.duration or 0,q.debit or 0)
   if q.listing then for other in pairs(clients)do if other~=pid then emit(other,0,'R',market.state.revision)end end end
  elseif op=='confirm'then
   if syncSeconds(pid)>0 then err(pid,req,'Синхронизация инвентаря; дождитесь подтверждения клиента');return end
   local tx,msg=market:confirm(pid,tonumber(cmd[5]));if not tx then err(pid,req,msg);return end
   emit(pid,req,'D',hex(tx.id));local v=clients[pid]or{mp=0,ip=0};snapshot(pid,req,v.mp,v.ip)
   -- Other viewers learn immediately that a lot was sold. Their requests and
   -- selected quote still need server-side validation; a display is not a lock.
   for other in pairs(clients)do if other~=pid then emit(other,0,'R',market.state.revision)end end
  elseif op=='cancel'then market:cancelQuote(pid,tonumber(cmd[5]));emit(pid,req,'D','')
  elseif op=='close'then reset(pid)
  end
 end)
 if not ok then log(tostring(e));err(pid,req,'Операция остановлена. Обновите список; при ошибке хранения сообщите администратору.')end
end
function A.open(pid)
 if not market then return end
 -- The client receives a signal; it opens its own GUI and requests a session.
 tes3mp.SendMessage(pid,'@BA2|0|0|O\n',false)
end
function A.OnPlayerAuthentified(_,pid)
 reset(pid);capable[pid]=nil
 -- Recovery waits for the native v2 client handshake, even when the GUI is
 -- closed. Never send an unknown sentinel to an older unmodified client.
end
function A.OnPlayerDisconnect(_,pid)reset(pid);capable[pid]=nil end
function A.OnPlayerCellChange(_,pid)if not canUse(pid)then reset(pid);tes3mp.SendMessage(pid,'@BA2|0|0|X\n',false)end end
function A.ready(pid,cmd)
 if not market or type(cmd)~='table'or #cmd~=2 or cmd[2]~='2'or not player(pid)then return end
 tes3mp.SendMessage(pid,'@BA2|0|0|V|2\n',false)
 if capable[pid]then return end;capable[pid]=true
 local p=player(pid);syncSeconds(pid)
 if guards[p.accountFile]then
  -- Renew after reconnect so the former connection's late ACK cannot release
  -- this connection's fence. Save the token before emitting the packet.
  local old=p.data.customVariables;local cv=core.copy(old or{});beginSync(p,cv);p.data.customVariables=cv
  if not saveFile('player/'..p.accountFile,p.data)then p.data.customVariables=old;tes3mp.Kick(pid);return end
  pushSync(pid,true)
 end
 local ok,e=pcall(function()market:recover(owner(pid));if market.tick then market:tick()end end)
 if not ok then log(tostring(e))end
end
function A.syncAck(pid,cmd)
 if not capable[pid]or type(cmd)~='table'or #cmd~=3 or(cmd[3]~='p'and cmd[3]~='o'and cmd[3]~='w'and cmd[3]~='s')then return end
 local token=tonumber(cmd[2]);local name=owner(pid);local g=name and guards[name]
 if g and core.integer(token,1,2147483647)and token==g.token then if cmd[3]=='p'then g.ackP=true elseif cmd[3]=='o'then g.ackO=true elseif cmd[3]=='w'then g.ackW=true else g.ackS=true end end
end
function A.tick()
 if ticking or not market or market.frozen then return end;ticking=true
 local ok,e=pcall(function()
  local before=market.state.revision
  if market.tick then market:tick()end
  for name,g in pairs(guards)do
   local pid=pidFor(name);local p=pid and player(pid)
   if p then
    if g.ackP and g.ackO and g.ackW and g.ackS and milliseconds()>=g.untilMs then
     local old=p.data.customVariables;local cv=core.copy(old or{});cv.btwAuctionSync=nil;p.data.customVariables=cv
     if not saveFile('player/'..p.accountFile,p.data)then p.data.customVariables=old;tes3mp.Kick(pid)
     else guards[name]=nil;if clients[pid]then emit(pid,0,'R',market.state.revision)end end
    else pushSync(pid,false)end
   end
  end
  if before~=market.state.revision then for pid in pairs(clients)do if player(pid)then emit(pid,0,'R',market.state.revision)end end end
 end)
 ticking=false;if not ok then log(tostring(e))end
end
_G.BTWAuction_Tick_v2=function()
 A.tick();if timerId and market and not market.frozen then tes3mp.StartTimer(timerId)end
end
local function guardEvent(eventStatus,pid,packet)
 if type(packet)=='table'then for _,it in pairs(packet.inventory or{})do if type(it.refId)=='string'and it.refId:lower()=='__btwauction_sync_v2'then return customEventHooks.makeEventStatus(false,false)end end end
 if synchronizing(pid)then pushSync(pid,false);return customEventHooks.makeEventStatus(false,false)end
 return eventStatus
end
for _,event in ipairs({'OnPlayerInventory','OnPlayerEquipment','OnContainer','OnObjectPlace','OnObjectSpawn','OnObjectDelete','OnObjectActivate','OnPlayerItemUse','OnRecordDynamic'})do
 customEventHooks.registerValidator(event,guardEvent)
end
-- Other server scripts should consult this before directly changing auction
-- participants' inventory; validators cannot guard arbitrary third-party code.
function A.isSynchronizing(pid)return synchronizing(pid)end
customEventHooks.registerValidator('OnGUIAction',function(eventStatus,pid)
 if synchronizing(pid)then pushSync(pid,false);return customEventHooks.makeEventStatus(false,false)end
 local p=player(pid);local target=p and p.confiscationTargetName
 if target and logicHandler and logicHandler.GetPlayerByName then
  local other=logicHandler.GetPlayerByName(target)
  if other then
   local otherPid=other.pid or pidFor(other.accountFile)
   if otherPid and synchronizing(otherPid)then return customEventHooks.makeEventStatus(false,false)end
  end
 end
 return eventStatus
end)
customEventHooks.registerHandler('OnServerPostInit',A.OnServerPostInit)
customEventHooks.registerHandler('OnPlayerAuthentified',A.OnPlayerAuthentified)
customEventHooks.registerHandler('OnPlayerDisconnect',A.OnPlayerDisconnect)
customEventHooks.registerHandler('OnPlayerCellChange',A.OnPlayerCellChange)
customEventHooks.registerValidator('OnObjectPlace',function(eventStatus,pid,cell)
 if synchronizing(pid)then return customEventHooks.makeEventStatus(false,false)end
 for _,name in ipairs(cfg.disallowedDropCells or{})do if type(cell)=='string'and cell:find(name,1,true)then
  tes3mp.SendMessage(pid,'В этой локации нельзя выкладывать предметы.\n',false)
  return customEventHooks.makeEventStatus(false,false)
 end end
 return eventStatus
end)
customCommandHooks.registerCommand('btwauction',A.command)
customCommandHooks.registerCommand('btwauctionack',A.syncAck)
customCommandHooks.registerCommand('btwauctionready',A.ready)
customCommandHooks.registerCommand('trade',A.open)
return A
