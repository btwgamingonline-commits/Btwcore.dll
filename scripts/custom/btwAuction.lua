-- RC92 diagnostics loads before core/config/policy so require failures carry a traceback.
local diag=require('custom.btwAuctionDiagnostics92')
return diag.load(function()
local nativeHooks=customEventHooks
local customEventHooks=setmetatable({
 registerHandler=function(event,fn)return nativeHooks.registerHandler(event,diag.protect(event,fn,'handler'))end,
 registerValidator=function(event,fn)return nativeHooks.registerValidator(event,diag.protect(event,fn,'validator'))end
},{__index=nativeHooks})
local nativeCommands=customCommandHooks
local customCommandHooks=setmetatable({registerCommand=function(name,fn)return nativeCommands.registerCommand(name,diag.protect(name,fn,'command'))end},{__index=nativeCommands})
-- TES3MP 0.8.1 / Lua 5.1. Replace the old TradeHouse registration, do not run both.
local core=require('custom.btwAuctionCore')
local cfg=require('custom.btwAuctionConfig')
local A={};local market;local generation=0;local clients={};local cache={};local rate={}
local accountPids,playerAccounts,readyLast,openLast,applyBudget={},{},{},{},{}
local policyOK,questPolicy=pcall(require,'custom.btwQuestDropPolicy78')
local function terminal()local s=customEventHooks.makeEventStatus(false,false);s.btwSecurityBlocked=true;return s end
-- Every balance/item delta creates a durable, account-bound sync fence. It is
-- deliberately independent of the auction GUI session and survives reconnects.
local guards={};local capable={};local syncProtocol={};local timerId;local ticking=false;local lastMillis=0;local millisEpoch=0
local SYNC_ATTEMPTS=4
local SYNC_TIMEOUT_MS=12000
local MAX_RECOVERY_SESSIONS=2
local function milliseconds()
 local raw=tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart()or os.time()*1000
 if raw<lastMillis and lastMillis-raw>2147483648 then millisEpoch=millisEpoch+4294967296 end
 lastMillis=raw;return millisEpoch+raw
end
local function hex(s)return (tostring(s or''):gsub('.',function(c)return string.format('%02x',string.byte(c))end))end
local function load(path)local ok,v=xpcall(function()return jsonInterface.load(path)end,diag.trace);if ok then return v end;diag.log('ERROR','storage.read',v)end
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
 local ok,res=xpcall(function()return writer(path,value)end,diag.trace);if not ok or res==false then diag.log('ERROR','storage.write',res==false and 'writer returned false'or res);return false end
 local verified=same(value,load(path));if not verified then diag.log('ERROR','storage.verify','saved value did not match readback')end;return verified
end
local function log(s)diag.log('ERROR','operation.failed',s)end
local function syncLog(pid,text)
 if tes3mp.LogMessage then pcall(tes3mp.LogMessage,enumerations.log.ERROR,'[Auction226] pid='..tostring(pid)..' '..text)end
end
local function player(pid)
 local p=type(Players)=='table'and Players[pid]
 if type(p)~='table'or type(p.data)~='table'or type(p.IsLoggedIn)~='function'then return nil end
 local ok,yes=pcall(p.IsLoggedIn,p);return ok and yes and p or nil
end
local function owner(pid)local p=player(pid);return p and p.accountFile end
local function remember(pid)local n=owner(pid);if n then accountPids[n]=pid;playerAccounts[pid]=n end;return n end
local function pidFor(name)
 local pid=accountPids[name];if pid~=nil and owner(pid)==name then return pid end
 -- Capability/open records the account once; offline payouts must not scan
 -- all connected players for every retained transaction on each timer tick.
 accountPids[name]=nil;return nil
end
local function dropPending(pid)local d=package.loaded['custom.btwDropConfirm'];return d and d.pending and d.pending[pid]~=nil end
local function syncSeconds(pid)
 local name=owner(pid);local p=player(pid);if not name or not p then return 0 end
 local g=guards[name]
 if not g then
  local saved=p.data.customVariables and p.data.customVariables.btwAuctionSync
  if type(saved)=='table'and core.integer(saved.token,1,2147483647)then
   -- A saved fence is only delivered after a fresh capability handshake.
   g={token=saved.token,targets=type(saved.targets)=="table" and saved.targets or {},untilMs=milliseconds(),ackP=false,ackO=false,ackW=false,ackS=false,attempts=0,lastPush=-1000000,waitingLogin=true};guards[name]=g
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
-- Auction SET is a transport envelope only. The Core applies exact,
-- absolute counts for these identities; ordinary TES3MP SET is unchanged.
local function guardedLoadInventory(pid,g)
 tes3mp.ClearInventoryChanges(pid)
 tes3mp.SetInventoryChangesAction(pid,enumerations.inventory.SET)
 for _,target in ipairs(g.targets)do
  packetBuilder.AddPlayerInventoryItemChange(pid,core.copy(target))
 end
 packetBuilder.AddPlayerInventoryItemChange(pid,{refId='__btwauction_sync_v3',count=0,charge=g.token,enchantmentCharge=-1,soul=''})
 tes3mp.SendInventoryChanges(pid)
end
local function acknowledged(g)return g.ackP and g.ackO and g.ackW and g.ackS end
local function pushSync(pid,force)
 local p=player(pid);local name=owner(pid);local g=name and guards[name]
 if not p or not g or not capable[pid]or g.waitingLogin or g.failed or acknowledged(g)then return end
 local now=milliseconds();if not force and now-g.lastPush<2000 then return end
 if now>=g.deadline then return end
 -- Legacy clients cannot distinguish a verified token from an uncertain
 -- native write. Send once; recover by login, never replay a legacy SET.
 local limit=syncProtocol[pid]==3 and SYNC_ATTEMPTS or 1
 if g.attempts>=limit then return end
 g.lastPush=now;g.attempts=g.attempts+1
 local ok,err=xpcall(function()guardedLoadInventory(pid,g)end,diag.trace)
 if not ok then g.failed=true;syncLog(pid,'Inventory delivery failed; receipt retained.')end
end
local function beginSync(p,cv,deltas,inv,recovering)
 local token=(cv.btwAuctionSyncToken or 0)+1
 assert(core.integer(token,1,2147483647),'auction sync token exhausted')
 local old=cv.btwAuctionSync
 local targets=type(old)=='table' and type(old.targets)=='table' and core.copy(old.targets) or {}
 for _,d in ipairs(deltas or {})do if d.count~=0 then
  local seen=false;for _,item in ipairs(targets)do if core.same(item,d.item)then seen=true;break end end
  if not seen then if #targets>=128 then return false end;targets[#targets+1]=core.copy(d.item)end
 end end
 -- Freeze absolute post-commit counts; retries must carry the same snapshot.
 if type(inv)~='table'then return false end
 for _,it in pairs(inv)do if type(it)~='table'or type(it.refId)~='string'or not core.integer(it.count,0,2147483647)then return false end end
 for _,target in ipairs(targets)do
  if type(target)~='table'or type(target.refId)~='string'then return false end
  target.count=0
  for _,it in pairs(inv or {})do if core.same(it,target)then
   if it.count>2147483647-target.count then return false end
   target.count=target.count+it.count
  end end
 end
 local recoveryCount=recovering and (tonumber(type(old)=='table'and old.recoveryCount)or 0)+1 or 0
 cv.btwAuctionSyncToken=token
 cv.btwAuctionSync={token=token,targets=targets,recoveryCount=recoveryCount,untilWall=os.time()+(cfg.syncSeconds or 2)+1}
 local now=milliseconds();local hold=(cfg.syncSeconds or 2)*1000
 return {token=token,targets=targets,untilMs=now+hold,deadline=now+math.max(SYNC_TIMEOUT_MS,hold+4000),ackP=false,ackO=false,ackW=false,ackS=false,attempts=0,lastPush=-1000000}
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
-- Generated TES3MP records have an authoritative store type. Base ESM types
-- are unavailable to Lua, so only those need bounded native cosmetic hints.
local function recordCategory90(ref)
 local store=recordStore(ref);local record=store and store.data and store.data.generatedRecords and store.data.generatedRecords[ref]
 if type(record)~='table'then return nil end
 local kind=type(store.storeType)=='string'and store.storeType:lower()or''
 local base=kind=='weapon'and 1 or(kind=='armor'or kind=='clothing')and 2 or kind=='potion'and 4 or 8
 if base==1 or base==2 or kind=='book'then
  local enchant=record.enchantmentId or record.enchantment
  if type(enchant)=='string'and enchant~=''then return base==8 and 4 or base+4 end
  -- An inherited enchantment can only be resolved by the client's actual ESM.
  if record.baseId and record.baseId~=''then return nil end
 end
 return base
end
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
 for _,row in pairs(market.state.legacyStock or{})do if row.item.refId==it.refId then return end end
 r:RemoveLinkToCell(it.refId,escrowCell)
 saveFile('recordstore/'..r.recordstoreFile,r.data)
end
local function sendRecord(pid,ref)
 local r=recordStore(ref);if r then r:LoadGeneratedRecords(pid,r.data.generatedRecords,{ref})end
end
local function apply(name,receipt,deltas,craftSequence,serviceGrant,eventSerial)
 local pid=pidFor(name);local p=pid and player(pid);if not p then return false end
 local native=capable[pid]==true
 -- Server-authorized rewards can use stock synchronization even
 -- before the auction GUI capability arrives. Trades still require v3.
 if not native and (not serviceGrant or type(p.LoadInventory)~='function' or type(p.LoadEquipment)~='function')then return false end
 if type(p.accountFile)~='string'or p.accountFile:find('[/\\%z]')then return false end
 local custom=p.data.customVariables or{};local receipts=custom.btwAuctionReceipts or{}
 if not craftSequence and not eventSerial and receipts[receipt]then return true end
 if dropPending(pid)or syncSeconds(pid)>0 then return false end
 local bucket=math.floor(milliseconds()/1000);local budget=applyBudget[name]
 if not budget or budget.bucket~=bucket then budget={bucket=bucket,n=0};applyBudget[name]=budget end
 if budget.n>=8 then return false end
 if type(p.data.inventory)~='table'or type(deltas)~='table'then return false end
 local inv=core.copy(p.data.inventory)
 -- Malformed/unavailable data defers the durable intent instead of throwing
 -- or deleting unrelated rows. A reconnect can safely resume it.
 for _,v in pairs(inv)do
  if type(v)~='table'or type(v.refId)~='string'or not core.integer(v.count,0,2147483647)then return false end
 end
 for _,d in ipairs(deltas)do
  if type(d)~='table'or not core.integer(d.count,-2147483647,2147483647)or type(d.item)~='table'or type(d.item.refId)~='string'then return false end
 end
 for _,d in ipairs(deltas)do
  if d.count<0 then
   local left=-d.count
   for k,v in pairs(inv)do
    if (not craftSequence or not v.bound) and core.same(v,d.item) and not isEquipped(p,v) then
     local take=math.min(v.count,left)
     v.count=v.count-take;left=left-take
     if v.count==0 then inv[k]=nil end
     if left==0 then break end
    end
   end
   if left~=0 then return false end
  end
 end
 local compact={};for _,v in pairs(inv)do if v.count and v.count>0 then compact[#compact+1]=v end end;inv=compact
 for _,d in ipairs(deltas)do if d.count>0 then
  local found
  for _,v in ipairs(inv)do
   if (not craftSequence or not v.bound) and core.same(v,d.item) then
    if v.count+d.count>2147483647 then return false end
    v.count=v.count+d.count;found=true;break
   end
  end
  if not found then local v=core.copy(d.item);v.count=d.count;inv[#inv+1]=v end
 end end
 budget.n=budget.n+1
 local cv=core.copy(custom)
 if craftSequence then cv.btwCraftReceipt186=craftSequence
 elseif eventSerial then cv.btwEventRewardSerial=eventSerial
 else cv.btwAuctionReceipts=core.copy(receipts);cv.btwAuctionReceipts[receipt]=true end
 local guard=native and beginSync(p,cv,deltas,inv,false)
 if native and not guard then return false end
 local oldInv,oldCv,oldEq=p.data.inventory,p.data.customVariables,p.data.equipment
 if not native and oldEq then
  local drop=package.loaded['custom.btwDropConfirm']or _G.BTWDropConfirm
  if not drop or type(drop.SanitizeEquipment)~='function'then return false end
  p.data.equipment=drop.SanitizeEquipment(inv,oldEq)
 end
 p.data.inventory,p.data.customVariables=inv,cv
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
  p.data.inventory,p.data.customVariables,p.data.equipment=oldInv,oldCv,oldEq
  syncLog(pid,'Player write uncertain; inventory delivery suppressed.')
  tes3mp.Kick(pid);return false
 end
 -- Publish the fence only after the authoritative receipt and counts are saved.
 if native then
  guards[name]=guard
  pushSync(pid,true)
 else
  -- A failed send does not void the saved receipt or make the grant repeat.
  local sent,err=pcall(function()
   if p:LoadInventory()==false or p:LoadEquipment()==false then error('stock inventory delivery failed')end
  end)
  if not sent then syncLog(pid,'Server grant saved; client will reload inventory on login.');tes3mp.Kick(pid)end
 end
 return true
end
local function limit(pid)
 local p=player(pid);local best=0;local values={2,3,4,5,6,7,8,8,10,11}
 for _,entry in pairs(p and p.data.spellbook or{})do
  local id=type(entry)=='table' and (entry.spellId or entry.refId) or entry
  if type(id)=='string' then
   local suffix=id:lower():match('^trade_tier_([1-9]%d?)$')
   local v=suffix and values[tonumber(suffix)];if v then best=math.max(best,v)end
  end
 end
 return 1+best
end
local function validState(v)return type(v)=='table'and core.integer(v.generation,1,2147483647)and type(v.state)=='table'and v.state.schema==1 and type(v.state.transactions)=='table'and type(v.state.listings)=='table'end
local function stateLoad()
 local journal=load('custom/MarketPlace/btwauction-migration-plan.json')or load('.btwauction-migration-plan.json')
 if type(journal)=='table'and not journal.complete then error('Incomplete legacy migration; resume migrate_legacy.py --apply with server stopped')end
 local best;for i=0,1 do local v=load(cfg.prefix..i..'.json');if validState(v)and(not best or v.generation>best.generation)then best=v end end
 if best then generation=best.generation;return best.state end
 -- A corrupt existing file is an error, never an empty market.
 for i=0,1 do local p=io.open((config and config.dataPath or tes3mp.GetModDir())..'/'..cfg.prefix..i..'.json','rb');if p then p:close();error('No valid auction checkpoint; restore backup')end end
 for _,file in ipairs({'HdvList.json','HdvInv.json','ItemPrices.json'})do
  local v=load('custom/MarketPlace/'..file);if type(v)=='table'and next(v)then error('Legacy auction data found. Stop server and run migrate_legacy.py first')end
 end
 return nil
end
local function persist(state)
 local g=generation+1;local value={generation=g,state=state}
 if not saveFile(cfg.prefix..(g%2)..'.json',value)then return false end;generation=g;return true
end
local function legacyAllowed81(pid)
 return player(pid) and tes3mp.GetCell(pid)==(cfg.legacyCell or 'Balmora, Dralasa Nithryon: Pawnbroker')
end
local function canUse(pid)
 return player(pid) -- RC81: native GUI trading has no location restriction.
end
local function emit(pid,req,kind,...)
 local x=market and market.sessions[pid];local fields={'@BA2',x and x.nonce or 0,req,kind,...}
 for i=1,#fields do local v=fields[i];if type(v)=='number'and v%1~=0 then fields[i]=string.format('%.9f',v):gsub(',','.')else fields[i]=tostring(v)end end
 local line=table.concat(fields,'|');if #line>1800 then error('wire row too long')end
 tes3mp.SendMessage(pid,line..'\n',false)
 if cache[pid]and cache[pid].req==req then cache[pid].lines[#cache[pid].lines+1]=line end
end
local function err(pid,req,text)emit(pid,req,'E',hex(text))end
local function costs116(row)
 local c=row.costs or{[row.currency]=row.price};return c[1]or c['1']or 0,c[2]or c['2']or 0,c[3]or c['3']or 0,c[4]or c['4']or 0,c[5]or c['5']or 0
end
local function snapshot(pid,req,mp,ip,category)
 category=category or(clients[pid]and clients[pid].category)or 0
 local v=market:snapshot(pid,mp,ip,category)
 for _,lot in ipairs(v.market)do sendRecord(pid,lot.item.refId)end
 for _,entry in ipairs(v.inventory)do sendRecord(pid,entry.item.refId)end
 emit(pid,req,'B',v.revision,v.marketPage,v.inventoryPage,v.marketTotal,v.inventoryTotal,#v.market,#v.inventory,v.balances[1],v.balances[2],v.balances[3],v.balances[4],v.balances[5],syncSeconds(pid))
 for i,l in ipairs(v.market)do local t=l.item;emit(pid,req,'M',i,l.id,l.version,t.count,l.price,l.currency,hex(l.owner),hex(t.refId),t.charge,t.enchantmentCharge,hex(t.soul),l.mine and 1 or 0,l.busy and 1 or 0,l.mode or 0,l.endsIn or 0,l.hasBid and 1 or 0,l.myBid and 1 or 0,(l.mode==1 and l.minBid)or 0,l.bidCount or 0,costs116(l))end
 for i,l in ipairs(v.inventory)do local t=l.item;emit(pid,req,'I',i,l.slot,t.count,hex(t.refId),t.charge,t.enchantmentCharge,hex(t.soul),l.blocked and 1 or 0)end
 emit(pid,req,'Z');emit(pid,req,'F',90);clients[pid]={mp=v.marketPage,ip=v.inventoryPage,category=v.category}
 local c=cache[pid]
 if c and c.req==req then c.snapshot=clients[pid] end
end
local function reset(pid)
 local before=market and market.state.revision
 if market then market:close(pid)end;clients[pid]=nil;cache[pid]=nil
 if market and before~=market.state.revision then for other in pairs(clients)do emit(other,0,'R',market.state.revision)end end
end
local function forget(pid)
 local name=playerAccounts[pid]or owner(pid)
 if name and(accountPids[name]==nil or accountPids[name]==pid)then accountPids[name]=nil;guards[name]=nil;applyBudget[name]=nil end
 playerAccounts[pid]=nil;capable[pid]=nil;syncProtocol[pid]=nil;rate[pid]=nil;readyLast[pid]=nil;openLast[pid]=nil
end
function A.OnServerPostInit()
 diag.log('INFO','startup.begin','loading market state')
 assert(core.integer(cfg.syncSeconds or 2,1,30),'Invalid syncSeconds (1..30)')
 assert(core.integer(cfg.tickMilliseconds or 1000,100,10000),'Invalid tickMilliseconds (100..10000)')
 assert(type(cfg.currencies)=='table'and #cfg.currencies==5,'Client protocol requires five configured currencies')
 assert(packetBuilder and packetBuilder.AddPlayerInventoryItemChange and tes3mp.ClearInventoryChanges and tes3mp.SetInventoryChangesAction and tes3mp.SendInventoryChanges,'Native inventory sync packet API unavailable')
 local q=load(cfg.blacklist);assert(type(q)=='table'and #q>0,'Quest blacklist missing/corrupt: auction disabled')
 local blocked={__btwauction_sync_v3=true};for _,v in ipairs(q)do assert(type(v.refId)=='string'and #v.refId>0);blocked[v.refId:lower()]=true end
 market=core.new({save=persist,apply=apply,inventory=inventory,now=os.time,name=owner,legacyAllowed=legacyAllowed81,limit=limit,pin=pin,release=releasePin,notify=notify,category=recordCategory90,isBlocked=function(ref)return policyOK and questPolicy.IsQuestItem(ref)or false end,canMutate=function(name)local pid=pidFor(name);return pid~=nil and capable[pid]and not dropPending(pid)and syncSeconds(pid)==0 end},stateLoad(),blocked,cfg)
 for _,lot in pairs(market.state.listings)do if lot.status=='open'or lot.status=='processing'then assert(pin(lot.item),'Cannot retain generated escrow record')end end
 for _,tx in pairs(market.state.transactions)do if tx.status~='done'then assert(pin(tx.item),'Cannot retain pending generated item')end end
 for _,row in pairs(market.state.legacyStock or{})do assert(pin(row.item),'Cannot retain legacy stock record')end
 for _,r in pairs(RecordStores or{})do for ref in pairs(r.data.recordLinks or{})do if linkedToEscrow(r,ref)then releasePin({refId=ref})end end end
 assert(tes3mp.CreateTimerEx and tes3mp.StartTimer,'TES3MP timer API unavailable')
 if type(timerId)~='number' or timerId<0 then
  timerId=tes3mp.CreateTimerEx('BTWAuction_Tick_v2',cfg.tickMilliseconds or 1000,'')
 end
 assert(type(timerId)=='number'and timerId>=0,'Auction timer allocation failed');tes3mp.StartTimer(timerId)
 A.tick()
 diag.log('INFO','startup.ready',#q..' forbidden quest refIds; '..#cfg.currencies..' currencies')
end
function A.command(pid,cmd)
 if not remember(pid)then return end
 if not market or market.frozen then err(pid,tonumber(type(cmd)=='table'and cmd[3])or 0,'Аукцион не готов: проверьте data/custom/btwAuction.log');return end
 if type(cmd)~='table'or #cmd>18 then return end
 for _,v in ipairs(cmd)do if type(v)~='string'or #v>48 then return end end
 local now=os.time();local r=rate[pid];if not r or r.time~=now then r={time=now,n=0};rate[pid]=r end;r.n=r.n+1;if r.n>12 then return end
 local nonce,req,op=tonumber(cmd[2]),tonumber(cmd[3]),cmd[4]
 diag.log('INFO','request.begin',diag.context(pid,req,op))
 if not core.integer(nonce,0,2147483647)or not core.integer(req,1,2147483647)then return end
 if not canUse(pid)then err(pid,req,'Не выполнен вход на сервер');return end
 local existing=market.sessions[pid]
 local signature=table.concat(cmd,' ')
 local c=cache[pid]
 if c and c.req==req and c.signature==signature and(op~='hello2'or existing)then
  if c.snapshot then
   -- A cached confirmation belongs to one transaction. Its old inventory
   -- view may predate an ACK or a seller payout for another lot.
   local v=c.snapshot;c.lines={}
   local ok,e=xpcall(function()
    if c.done then emit(pid,req,'D',c.done)end
    snapshot(pid,req,v.mp,v.ip,v.category)
   end,diag.trace)
   if not ok then diag.log('ERROR','replay.snapshot',tostring(e));err(pid,req,'Не удалось обновить состояние аукциона.')end
  else for _,line in ipairs(c.lines)do tes3mp.SendMessage(pid,line..'\n',false)end end
  return
 end
 if op=='hello'then tes3mp.SendMessage(pid,'Обновите BTWAuction до версии 0.2: сервер использует протокол торгов по времени.\n',false);return end
 if c and c.req==req and c.signature~=signature then tes3mp.SendMessage(pid,'@BA2|'..(existing and existing.nonce or 0)..'|'..req..'|E|'..hex('Номер запроса уже использован для другого действия')..'\n',false);return end
 if op~='hello2'and(not existing or existing.nonce~=nonce)then return end
 if c and existing and op~='hello2'and req<c.req then return end
 cache[pid]={req=req,signature=signature,lines={}}
 local ok,e=xpcall(function()
  if op=='hello2'then A.ready(pid,{'btwauctionready','2'},true);local x,msg=market:open(pid);if not x then error(msg)end;snapshot(pid,req,0,0)
  elseif op=='page'then snapshot(pid,req,tonumber(cmd[5]),tonumber(cmd[6]),tonumber(cmd[7]))
  elseif op=='index'then
   local v,msg=market:categoryIndex(pid,tonumber(cmd[5])or 0);if not v then err(pid,req,msg);return end
   emit(pid,req,'T',v.after,#v.rows)
   for i,row in ipairs(v.rows)do emit(pid,req,'K',i,row.id,row.version,hex(row.refId),row.category)end
   emit(pid,req,'Y')
  elseif op=='classify'then
   if #cmd<5 or #cmd>12 then err(pid,req,'Неверная категория');return end
   local hints={};for i=5,#cmd do local id,version,c=cmd[i]:match('^(%d+),(%d+),(%d+)$')
    if not id then err(pid,req,'Неверная категория');return end
    hints[#hints+1]={id=tonumber(id),version=tonumber(version),category=tonumber(c)}
   end
   local ok,msg=market:categoryHints(pid,hints);if not ok then err(pid,req,msg);return end;emit(pid,req,'U')
  elseif op=='quote'then
   if syncSeconds(pid)>0 or(market.busy and market:busy(owner(pid)))then err(pid,req,'Синхронизация инвентаря; дождитесь подтверждения клиента');return end
   local basket
   if #cmd>13 then
    if #cmd~=18 or cmd[5]~='sell'then err(pid,req,'Неверный формат составной цены');return end
    basket={};for i=1,5 do basket[i]=tonumber(cmd[13+i]);if not core.integer(basket[i],0,1000000000)then err(pid,req,'Неверная сумма');return end end
   end
   local q,msg=market:quote(pid,cmd[5],tonumber(cmd[6]),tonumber(cmd[7]),tonumber(cmd[8]),tonumber(cmd[9]),tonumber(cmd[10]),tonumber(cmd[11]),tonumber(cmd[12]),tonumber(cmd[13]),basket)
   if not q then diag.log('INFO','quote.denied',diag.context(pid,req,op)..' '..tostring(msg));err(pid,req,msg);return end
   diag.log('INFO','quote.ready',diag.context(pid,req,op)..' token='..q.token)
   emit(pid,req,'Q',q.token,q.op,q.listing or 0,q.version or 0,q.item.count,q.price,q.currency,math.max(0,q.expires-os.time()),hex(q.item.refId),q.mode or 0,q.duration or 0,q.debit or 0,costs116(q))
   if q.listing then for other in pairs(clients)do if other~=pid then emit(other,0,'R',market.state.revision)end end end
  elseif op=='confirm'then
   if syncSeconds(pid)>0 then err(pid,req,'Синхронизация инвентаря; дождитесь подтверждения клиента');return end
   local tx,msg=market:confirm(pid,tonumber(cmd[5]));if not tx then diag.log('INFO','confirm.denied',diag.context(pid,req,op)..' '..tostring(msg));err(pid,req,msg);return end
   diag.log('INFO','confirm.saved',diag.context(pid,req,op)..' tx='..tostring(tx.id))
   local receipt=hex(tx.id);cache[pid].done=receipt;emit(pid,req,'D',receipt)
   local v=clients[pid]or{mp=0,ip=0};snapshot(pid,req,v.mp,v.ip)
   -- Other viewers learn immediately that a lot was sold. Their requests and
   -- selected quote still need server-side validation; a display is not a lock.
   for other in pairs(clients)do if other~=pid then emit(other,0,'R',market.state.revision)end end
  elseif op=='cancel'then market:cancelQuote(pid,tonumber(cmd[5]));emit(pid,req,'D','');for other in pairs(clients)do if other~=pid then emit(other,0,'R',market.state.revision)end end
  elseif op=='close'then reset(pid)
  end
 end,diag.trace)
 if not ok then diag.log('ERROR','request.failed',diag.context(pid,req,op)..' '..tostring(e));err(pid,req,'Операция остановлена. Обновите список; при ошибке хранения сообщите администратору.')end
end
function A.open(pid)
 diag.log('INFO','open',diag.context(pid,0,'GUI'))
 if not remember(pid)then return end
 local now=milliseconds();if openLast[pid]and now-openLast[pid]<1000 then return end;openLast[pid]=now
 -- The client receives a signal; it opens its own GUI and requests a session.
 tes3mp.SendMessage(pid,'@BA2|0|0|O\n',false)
end
function A.OnPlayerAuthentified(_,pid)
 forget(pid);reset(pid)
 -- Recovery waits for the native v2 client handshake, even when the GUI is
 -- closed. Never send an unknown sentinel to an older unmodified client.
end
function A.OnPlayerDisconnect(_,pid)reset(pid);forget(pid)end
function A.OnPlayerCellChange(_,pid)if not canUse(pid)then reset(pid);tes3mp.SendMessage(pid,'@BA2|0|0|X\n',false)end end
function A.ready(pid,cmd,guiFallback)
 if not market or type(cmd)~='table'or #cmd~=2 or(cmd[2]~='2'and cmd[2]~='3')or not player(pid)then return end
 remember(pid);local now=milliseconds()
 if guiFallback~=true and (not readyLast[pid]or now-readyLast[pid]>=1000)then tes3mp.SendMessage(pid,'@BA2|0|0|V|2\n',false);readyLast[pid]=now end
 local protocol=tonumber(cmd[2])
 if capable[pid]then
  -- The GUI can open before the native handshake. Upgrade in place so an
  -- already issued guard can retry without allocating another token.
  syncProtocol[pid]=math.max(syncProtocol[pid] or 2,protocol)
  return
 end
 capable[pid]=true;syncProtocol[pid]=protocol
 local p=player(pid);syncSeconds(pid)
 if guards[p.accountFile]then
  -- Renew after reconnect so the former connection's late ACK cannot release
  -- this connection's fence. Save the token before emitting the packet.
  local old=p.data.customVariables;local cv=core.copy(old or{})
  local saved=cv.btwAuctionSync
  if type(saved)=='table'and (tonumber(saved.recoveryCount)or 0)>=MAX_RECOVERY_SESSIONS then
   guards[p.accountFile].failed=true;guards[p.accountFile].kicked=true
   syncLog(pid,'Inventory recovery limit reached; administrator review required.')
   tes3mp.SendMessage(pid,'[Аукцион] Требуется проверка сохранённого инвентаря администратором. Покупки не списываются повторно.\n',false)
   tes3mp.Kick(pid);return
  end
  local guard=beginSync(p,cv,nil,p.data.inventory,true)
  if not guard then tes3mp.Kick(pid);return end
  p.data.customVariables=cv
  if not saveFile('player/'..p.accountFile,p.data)then p.data.customVariables=old;tes3mp.Kick(pid);return end
  guards[p.accountFile]=guard
  pushSync(pid,true)
 end
 local ok,e=xpcall(function()market:recover(owner(pid));if market.tick then market:tick()end end,diag.trace)
 if not ok then log(tostring(e))end
end
function A.syncAck(pid,cmd)
 if not capable[pid]or type(cmd)~='table'or #cmd~=3 or(cmd[3]~='p'and cmd[3]~='o'and cmd[3]~='w'and cmd[3]~='s'and cmd[3]~='f')then return end
 local token=tonumber(cmd[2]);local name=owner(pid);local g=name and guards[name]
 if g and not g.waitingLogin and not g.failed and g.attempts>0 and core.integer(token,1,2147483647)and token==g.token then
  if cmd[3]=='f'then if syncProtocol[pid]==3 then g.failed=true end
  elseif cmd[3]=='p'then g.ackP=true elseif cmd[3]=='o'then g.ackO=true elseif cmd[3]=='w'then g.ackW=true else g.ackS=true end
 end
end
function A.tick()
 if ticking or not market then return end;ticking=true
 local ok,e=xpcall(function()
  local before=market.state.revision
  if not market.frozen and market.tick then
   local recovered,err=xpcall(function()market:tick()end,diag.trace);if not recovered then log(tostring(err))end
  end
  for name,g in pairs(guards)do
   local pid=pidFor(name);local p=pid and player(pid)
   if p then
    if not g.failed and acknowledged(g)and milliseconds()>=g.untilMs then
     local old=p.data.customVariables;local cv=core.copy(old or{});cv.btwAuctionSync=nil;p.data.customVariables=cv
     if not saveFile('player/'..p.accountFile,p.data)then p.data.customVariables=old;g.failed=true
     else guards[name]=nil;if clients[pid]then emit(pid,0,'R',market.state.revision)end end
    elseif not g.waitingLogin and (g.failed or(not acknowledged(g)and milliseconds()>=g.deadline))then
     if not g.kicked then
      g.failed=true;g.kicked=true
      syncLog(pid,'Inventory synchronization stopped; saved receipt retained.')
      tes3mp.SendMessage(pid,'[Аукцион] Синхронизация остановлена. Перезайдите для загрузки сохранённого инвентаря.\n',false)
      tes3mp.Kick(pid)
     end
    else pushSync(pid,false)end
   else guards[name]=nil;accountPids[name]=nil;applyBudget[name]=nil end
  end
  if before~=market.state.revision then for pid in pairs(clients)do if player(pid)then emit(pid,0,'R',market.state.revision)end end end
 end,diag.trace)
 ticking=false;if not ok then log(tostring(e))end
end
_G.BTWAuction_Tick_v2=function()
 diag.protect('timer.tick',A.tick,'handler')();if timerId and market then tes3mp.StartTimer(timerId)end
end
local function guardEvent(eventStatus,pid,packet)
 if eventStatus and eventStatus.btwSecurityBlocked then return eventStatus end
 if type(packet)=='table'then for _,it in pairs(packet.inventory or{})do if type(it.refId)=='string'and it.refId:lower()=='__btwauction_sync_v3'then return terminal()end end end
 if synchronizing(pid)then pushSync(pid,false);return terminal()end
 return eventStatus
end
local guardedEvents={'OnPlayerInventory','OnPlayerEquipment','OnContainer','OnObjectPlace','OnObjectSpawn','OnObjectDelete','OnObjectActivate','OnPlayerItemUse','OnRecordDynamic'}
-- Other server scripts should consult this before directly changing auction
-- participants' inventory; validators cannot guard arbitrary third-party code.
function A.isSynchronizing(pid)return synchronizing(pid)end
function A.CraftStorageReady186()return market~=nil and not market.frozen end
function A.CraftReady186(pid)return A.CraftStorageReady186() and capable[pid]==true and player(pid)~=nil end
function A.ApplyCraft186(pid,deltas)
 if not A.CraftReady186(pid)or synchronizing(pid)or type(deltas)~='table'or #deltas<1 or #deltas>128 then return false end
 local p=player(pid);local cv=p.data.customVariables or{}
 local sequence=cv.btwCraftReceipt186 or 0
 if not core.integer(sequence,0,2147483646)then return false end
 return apply(remember(pid),nil,deltas,sequence+1)
end
function A.ApplyEventReward(pid,serial,changes)
 local name=remember(pid);local p=name and player(pid)
 if not p or not core.integer(serial,1,9007199254740990)or type(changes)~='table'or #changes<1 or #changes>16 then return false end
 local cv=p.data.customVariables or {}
 if serial<=math.max(tonumber(cv.btwEventRewardSerial)or 0,tonumber(p.data.btwWorldBossAwardSerial97)or 0) then return true,true end
 if synchronizing(pid) then return false end
 local deltas={}
 for _,item in ipairs(changes)do
  if type(item)~='table'or not core.integer(item.count,1,2147483647)then return false end
  local identity=core.item(item)
  if not identity then return false end
  deltas[#deltas+1]={item=identity,count=item.count}
 end
 return apply(name,nil,deltas,nil,true,serial),false
end
-- RC86: reuse the existing durable receipt + native inventory SET/ACK fence.
-- The target is always the authenticated PID, never a supplied character name.
function A.ApplyBoosty86(pid,receipt,deltas)
 if type(receipt)~='string'or #receipt<1 or #receipt>180 or type(deltas)~='table'or #deltas>6 then return false end
 local name=remember(pid);if not name then return false end
 local p=player(pid);local key='boosty86|'..receipt
 local receipts=p.data.customVariables and p.data.customVariables.btwAuctionReceipts or{}
 if receipts[key]then return true end
 if synchronizing(pid)then return false end
 return apply(name,key,deltas,nil,true)
end

local function guiGuard(eventStatus,pid,id)
 if synchronizing(pid)then
  pushSync(pid,false)
  local boosty=package.loaded['custom.btwBoosty86']
  -- Boosty owns these dialogs. Inventory changes still go through ApplyBoosty86.
  if boosty and boosty.IsGui and boosty.IsGui(id)then return eventStatus end
  return terminal()
 end
 local p=player(pid);local target=p and p.confiscationTargetName
 if target and logicHandler and logicHandler.GetPlayerByName then
  local other=logicHandler.GetPlayerByName(target)
  if other then
   local otherPid=other.pid or pidFor(other.accountFile)
   if otherPid and synchronizing(otherPid)then return terminal()end
  end
 end
 return eventStatus
end
local inventoryGuard=diag.protect('auction inventory guard',guardEvent,'validator')
local dialogGuard=diag.protect('auction GUI guard',guiGuard,'validator')
function A.InstallFirstValidators()
 local function first(event,fn)
  local rows=nativeHooks.validators and nativeHooks.validators[event]
  if type(rows)=='table'then for i=#rows,1,-1 do if rows[i]==fn then table.remove(rows,i)end end;table.insert(rows,1,fn)
  else nativeHooks.registerValidator(event,fn)end
 end
 for _,event in ipairs(guardedEvents)do first(event,inventoryGuard)end
 first('OnGUIAction',dialogGuard)
end
A.InstallFirstValidators()
customEventHooks.registerHandler('OnServerPostInit',A.InstallFirstValidators)
_G.BTWAuction=A
customEventHooks.registerHandler('OnServerPostInit',A.OnServerPostInit)
customEventHooks.registerHandler('OnPlayerAuthentified',A.OnPlayerAuthentified)
customEventHooks.registerHandler('OnPlayerDisconnect',A.OnPlayerDisconnect)
customEventHooks.registerHandler('OnPlayerCellChange',A.OnPlayerCellChange)
customEventHooks.registerValidator('OnObjectPlace',function(eventStatus,pid,cell)
 if synchronizing(pid)then return terminal()end
 for _,name in ipairs(cfg.disallowedDropCells or{})do if type(cell)=='string'and cell:find(name,1,true)then
  tes3mp.SendMessage(pid,'В этой локации нельзя выкладывать предметы.\n',false)
  return terminal()
 end end
 return eventStatus
end)
-- Only old belongings are exposed here, scoped to the authenticated account.
-- No prices, sellers, trading or client-supplied owner/refId enter this menu.
local legacyMenus81={}
function A.legacyOpen81(pid)
 if not market or market.frozen or not player(pid)then return end
 local now=milliseconds();if openLast[pid]and now-openLast[pid]<1000 then return end;openLast[pid]=now
 if not legacyAllowed81(pid)then tes3mp.SendMessage(pid,'Старые вещи можно получить у Драласы в Балморе.\n',false);return end
 if not capable[pid]or synchronizing(pid)or dropPending(pid)then tes3mp.SendMessage(pid,'Ожидайте синхронизации инвентаря.\n',false);return end
 local rows=market:legacyStock(pid);local labels={}
 for i=1,math.min(#rows,14)do
  local it=rows[i].item;sendRecord(pid,it.refId)
  labels[i]=it.refId:gsub('[\r\n;]',' ')..' ×'..it.count
 end
 if #labels==0 then tes3mp.MessageBox(pid,-1,'Ваших старых вещей на складе нет.');legacyMenus81[pid]=nil;return end
 legacyMenus81[pid]={owner=owner(pid),player=player(pid),rows=rows,untilTime=os.time()+60}
 tes3mp.ListBox(pid,9281,'Ваши старые вещи — получение без торговли',table.concat(labels,'\n'))
end
customEventHooks.registerHandler('OnGUIAction',function(status,pid,id,data)
 if status and(status.validDefaultHandler==false or status.btwSecurityBlocked)then return end
 if id~=9281 and id~=9282 then return end
 local m=legacyMenus81[pid]
 if not m or m.player~=player(pid)or m.owner~=owner(pid)or m.untilTime<os.time()or not legacyAllowed81(pid)then legacyMenus81[pid]=nil;return end
 if synchronizing(pid)or dropPending(pid)then return end
 local n=tonumber(data)
 if id==9281 then
  if not core.integer(n,0,13)or not m.rows[n+1]then legacyMenus81[pid]=nil;return end
  m.selected=m.rows[n+1].id
  tes3mp.CustomMessageBox(pid,9282,'Забрать выбранную собственную вещь в инвентарь?','Забрать;Отмена')
 else
  legacyMenus81[pid]=nil;if n~=0 or not m.selected then return end
  local ok,tx,msg=pcall(market.claimLegacy,market,pid,m.selected)
  tes3mp.MessageBox(pid,-1,ok and(tx and 'Вещь выдана. Ожидайте синхронизации перед следующим получением.'or msg)or 'Выдача ожидает восстановления. Повторите позже.')
 end
end)
customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)legacyMenus81[pid]=nil end)
customEventHooks.registerHandler('OnPlayerAuthentified',function(_,pid)legacyMenus81[pid]=nil end)
customEventHooks.registerHandler('OnPlayerCellChange',function(_,pid)legacyMenus81[pid]=nil end)
customCommandHooks.registerCommand('tradeold',A.legacyOpen81)
customCommandHooks.registerCommand('btwauction',A.command)
customCommandHooks.registerCommand('btwauctionack',A.syncAck)
customCommandHooks.registerCommand('btwauctionready',A.ready)
customCommandHooks.registerCommand('trade',A.open)
return A

end)
