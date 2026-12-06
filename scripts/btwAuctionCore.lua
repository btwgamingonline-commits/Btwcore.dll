-- Pure Lua 5.1 auction domain. env.save must durably persist the ENTIRE state;
-- env.apply saves an inventory delta AND its receipt in one player document.
local M={}
local function copy(x) if type(x)~='table'then return x end local y={} for k,v in pairs(x)do y[k]=copy(v)end return y end
local function integer(x,lo,hi)return type(x)=='number'and x==x and x%1==0 and x>=lo and x<=hi end
local function norm(x)return type(x)=='string'and x:lower()or''end
local function item(x)
 if type(x)~='table'or type(x.refId)~='string'or #x.refId<1 or #x.refId>160 then return nil end
 local v={refId=x.refId,count=x.count,charge=x.charge or -1,enchantmentCharge=x.enchantmentCharge or -1,soul=(x.soul==nil or x.soul==-1)and''or x.soul}
 if not integer(v.count,1,2147483647)or not integer(v.charge,-1,1000000000)or type(v.enchantmentCharge)~='number'or type(v.soul)~='string'or #v.soul>160 then return nil end
 if v.charge~=v.charge or v.enchantmentCharge~=v.enchantmentCharge or math.abs(v.charge)>1000000000 or math.abs(v.enchantmentCharge)>1000000000 then return nil end
 return v
end
local function closeNumber(a,b)
 if a==b then return true end
 return type(a)=='number'and type(b)=='number'and a==a and b==b and math.abs(a-b)<=1.e-11*math.max(1,math.abs(a),math.abs(b))
end
local function same(a,b)return norm(a.refId)==norm(b.refId)and(a.charge or -1)==(b.charge or -1)and closeNumber(a.enchantmentCharge or -1,b.enchantmentCharge or -1)and((a.soul==nil or a.soul==-1)and''or a.soul)==((b.soul==nil or b.soul==-1)and''or b.soul)end
M.copy=copy;M.item=item;M.same=same;M.integer=integer

-- All calls run on the server event thread. A transaction is journaled before
-- player deltas; env.apply atomically stores inventory AND its receipt. A false
-- apply is unresolved (including uncertain I/O), never permission to discard it.
function M.new(env,state,blocked,cfg)
 assert(env.save and env.apply and env.inventory and env.now and env.name)
 cfg=cfg or{}
 local self={state=state or{schema=1,nextId=0,nextSession=0,revision=1,listings={},transactions={}},
  sessions={},locks={},quotes={},blocked=blocked or{},env=env,cfg=cfg,frozen=false}
 local s=self.state
 assert(s.schema==1 and type(s.listings)=='table'and type(s.transactions)=='table','bad auction state')
 s.legacyStock=s.legacyStock or {} -- isolated old stock; never public listings
 local function save()
  if self.frozen then error('storage frozen')end
  if not env.save(copy(s))then self.frozen=true;error('auction persistence failure')end
 end
 local function session(pid)
  local x=self.sessions[pid]
  if not x or env.name(pid)~=x.owner then error('no session')end
  return x
 end
 local function denied(ref)return self.blocked[norm(ref)]==true or(env.isBlocked and env.isBlocked(ref)==true)end
 local function currency(id)return integer(id,1,#cfg.currencies)and cfg.currencies[id]or nil end
 local function coin(id)return {refId=assert(currency(id)).id,charge=-1,enchantmentCharge=-1,soul=''}end
 local function prices(row)
  if row.costs then return row.costs end
  return {[row.currency]=row.price}
 end
 local function costsValid(v)
  if type(v)~='table'then return nil end
  local result,n={},0
  for key,amount in pairs(v)do
   local id=tonumber(key)
   if not currency(id)or not integer(amount,0,1000000000)then return nil end
   if amount>0 then result[id]=amount;n=n+1 end
  end
  return n>0 and result or nil,n
 end
 local function moneyDeltas(row,sign)
  local out={};local costs=prices(row)
  for id=1,#cfg.currencies do local amount=costs[id]or costs[tostring(id)]or 0
   if amount>0 then out[#out+1]={item=coin(id),count=sign*amount}end
  end
  return out
 end
 local function hasFunds(inv,row)
  local funds={};for _,v in pairs(inv)do if type(v)=='table'and not v.equipped and not v.bound and integer(v.count,0,2147483647)then
   for id=1,#cfg.currencies do if same(v,coin(id))then funds[id]=(funds[id]or 0)+v.count end end
  end end
  for id,amount in pairs(prices(row))do if (funds[tonumber(id)]or 0)<amount then return false end end
  return true
 end

 local function revision()s.revision=s.revision+1 end
 local function inc()
  s.nextId=s.nextId+1;assert(s.nextId<2147483647,'id space exhausted');return s.nextId
 end
 local function release(q)
  if q.listing and self.locks[q.listing]==q.token then self.locks[q.listing]=nil;revision()end
  self.quotes[q.token]=nil
 end
 local function expire()
  for _,q in pairs(copy(self.quotes))do if q.expires<=env.now()then release(q)end end
 end
 local function releaseLot(id)
  for _,q in pairs(copy(self.quotes))do if q.listing==id then release(q)end end
 end
 local function before(a,b)
  if(a.sequence or 0)~=(b.sequence or 0)then return(a.sequence or 0)<(b.sequence or 0)end
  if(a.time or 0)~=(b.time or 0)then return(a.time or 0)<(b.time or 0)end
  return a.id<b.id
 end
 -- Runtime indexes exclude settled history. JSON checkpoints retain history
 -- for receipts/recovery, but each one-second tick visits only live work.
 local active,liveLots={},{}
 local orderDirty=true;local orderCache={}
 local function hasEffects(tx)
  if tx.status=='aborted'then return false end
  if tx.status~='done'then return true end
  if(tx.op=='buy'or tx.op=='settle')and not tx.paid then return true end
  if tx.refundOwner and not tx.refunded then return true end
  if env.notify then
   if tx.refunded and not tx.refundNotified then return true end
   if tx.op=='settle'and(not tx.winnerNotified or(tx.paid and not tx.sellerNotified))then return true end
   if tx.op=='buy'and tx.notice119 and(not tx.buyerNotified119 or(tx.paid and not tx.sellerNotified119))then return true end
   if tx.expired and tx.op=='cancel'and not tx.returnNotified then return true end
  end
  return false
 end
 local function track(tx)
  local needed=hasEffects(tx)
  if needed and not active[tx.id]then active[tx.id]=tx;orderDirty=true
  elseif not needed and active[tx.id]then active[tx.id]=nil;orderDirty=true end
 end
 for _,tx in pairs(s.transactions)do track(tx)end
 for _,lot in pairs(s.listings)do if lot.status=='open'or lot.status=='processing'then liveLots[lot.id]=lot end end
 local function ordered()
  if orderDirty then
   orderCache={};for _,tx in pairs(active)do orderCache[#orderCache+1]=tx end
   table.sort(orderCache,before);orderDirty=false
  end
  return orderCache
 end
 local function nextBid(lot)
  if not lot.bidder then return lot.startPrice or lot.price end
  local step=math.max(cfg.bidStepMinimum or 1,math.ceil(lot.price*(cfg.bidStepPercent or 5)/100))
  return lot.price+step
 end
 local function notify(tx,field,who,text)
  if not tx[field]and env.notify and env.notify(who,tx.id..':'..field,text)then tx[field]=true;save()end
 end
 -- Deferred credits are independent from the primary transaction. Their own
 -- receipts handle restart between the player save and the checkpoint save.
 local function effects(tx)
  if tx.status~='done'then return end
  if(tx.op=='buy'or tx.op=='settle')and not tx.paid then
   if env.apply(tx.seller,tx.id..':payout',moneyDeltas(tx,1))then
    tx.paid=true;save()
   end
  end
  if tx.refundOwner and not tx.refunded then
   if env.apply(tx.refundOwner,tx.id..':refund',{{item=coin(tx.currency),count=tx.refundPrice}})then
    tx.refunded=true;save()
   end
  end
  if tx.refunded then
   local label=currency(tx.currency).name or currency(tx.currency).id
   notify(tx,'refundNotified',tx.refundOwner,
    'Аукцион: '..(tx.invalidated and'торги по лоту №'..tx.listing..' отменены.'or'вашу ставку на лот №'..tx.listing..' перебили.')..' Возвращено '..tx.refundPrice..' '..label..'.')
  end
  if tx.op=='buy'and tx.notice119 then
   notify(tx,'buyerNotified119',tx.owner,'Аукцион: покупка лота №'..tx.listing..' завершена. Предмет выдан в инвентарь.')
   if tx.paid then notify(tx,'sellerNotified119',tx.seller,'Аукцион: лот №'..tx.listing..' продан. Оплата зачислена в инвентарь.')end
  elseif tx.op=='settle'then
   notify(tx,'winnerNotified',tx.owner,'Аукцион: вы выиграли лот №'..tx.listing..'. Предмет выдан в инвентарь.')
   if tx.paid then notify(tx,'sellerNotified',tx.seller,'Аукцион: лот №'..tx.listing..' продан. Оплата зачислена в инвентарь.')end
  elseif tx.expired and tx.op=='cancel'then
   notify(tx,'returnNotified',tx.owner,'Аукцион: торги по лоту №'..tx.listing..(tx.invalidated and' отменены.'or' завершены без ставок.')..' Предмет возвращён.')
  end
  track(tx)
 end
 local function run(tx)
  if self.frozen then error('storage frozen')end
  if tx.status=='done'then return true end
  if tx.status=='aborted'then return false end
  -- Also guard direct replay and expiry calls, not only ordered recovery loops.
  for _,earlier in pairs(active)do
   if earlier.owner==tx.owner and earlier.status~='done'and before(earlier,tx)then return false end
  end
  local lot=tx.listing and s.listings[tostring(tx.listing)]
  if tx.listing and tx.op~='sell'then
   -- A terminal lot cannot grant a second copy. Use the persisted intent
   -- even when client UIs refresh/retry in a different order than the sale.
   if not lot or lot.status~='processing' or (lot.pendingTx and lot.pendingTx~=tx.id) or
      not same(lot.item,tx.item) or lot.item.count~=tx.item.count or
      (tx.op=='cancel'and lot.owner~=tx.owner)then
    tx.status='aborted';revision();save();track(tx);return false
   end
  end
  if env.pin and not env.pin(tx.item)then return false end
  if tx.op=='sell'then
   if not env.apply(tx.owner,tx.id..':escrow',{{item=tx.item,count=-tx.item.count}})then return false end
   if not lot then
    s.listings[tostring(tx.listing)]={id=tx.listing,version=1,owner=tx.owner,item=copy(tx.item),
     price=tx.price,startPrice=tx.price,currency=tx.currency,costs=copy(tx.costs),status='open',mode=tx.mode or 0,
     endsAt=tx.endsAt or 0,bidCount=0,category=tx.category}
    liveLots[tx.listing]=s.listings[tostring(tx.listing)]
   end
  elseif tx.op=='buy'then
   local delta=moneyDeltas(tx,-1);delta[#delta+1]={item=tx.item,count=tx.item.count}
   if not env.apply(tx.owner,tx.id..':buyer',delta)then return false end
   if lot then lot.status='sold';lot.version=lot.version+1 end
  elseif tx.op=='bid'then
   if not env.apply(tx.owner,tx.id..':bid',{{item=coin(tx.currency),count=-(tx.debit or tx.price)}})then return false end
   assert(lot,'bid lot missing')
   lot.bidder=tx.owner;lot.price=tx.price;lot.bidCount=(lot.bidCount or 0)+1
   lot.status='open';lot.version=lot.version+1
  elseif tx.op=='cancel'or tx.op=='settle'then
   if not env.apply(tx.owner,tx.id..':return',{{item=tx.item,count=tx.item.count}})then return false end
   if lot then lot.status=tx.op=='settle'and'sold'or'returned';lot.version=lot.version+1 end
  else error('unknown transaction')end
  if lot and lot.pendingTx==tx.id then lot.pendingTx=nil end
  if lot and lot.status~='open'and lot.status~='processing'then liveLots[lot.id]=nil end
  tx.status='done';revision();save();track(tx)
  if env.release then env.release(tx.item)end
  return true
 end
 function self:busy(owner)
  for _,tx in pairs(active)do if tx.owner==owner and tx.status~='done'then return true end end
  return false
 end
 function self:recover(owner)
  if self.frozen then error('storage frozen')end
  for _,tx in ipairs(ordered())do
   if tx.owner==owner and tx.status~='done'then
    -- Never run a newer primary delta around an older unresolved debit.
    if not run(tx)then return false end
   end
   if tx.status=='done'and(tx.owner==owner or tx.seller==owner or tx.refundOwner==owner)then effects(tx)end
  end
  return not self:busy(owner)
 end
 local function settle(lot)
  if lot.status~='open'or(lot.mode or 0)~=1 then return end
  if lot.endsAt>env.now()and not denied(lot.item.refId)then return end
  releaseLot(lot.id)
  local seq=inc();local key='expiry:'..lot.id
  local void=denied(lot.item.refId)
  local winner=not void and lot.bidder or nil
  local tx={id=key,sequence=seq,op=winner and'settle'or'cancel',owner=winner or lot.owner,
   seller=winner and lot.owner or nil,item=copy(lot.item),price=lot.price,currency=lot.currency,
   listing=lot.id,status='pending',time=env.now(),expired=true,invalidated=void}
  if void and lot.bidder then tx.refundOwner=lot.bidder;tx.refundPrice=lot.price end
  -- Expiry is itself durable even when both accounts are offline. Removing it
  -- from open listings does not depend on a client visit or a winner login.
  lot.status='processing';lot.pendingTx=key;lot.version=lot.version+1;s.transactions[key]=tx;track(tx);revision();save()
  if run(tx)then effects(tx)end
 end
 function self:tick()
  if self.frozen then error('storage frozen')end
  expire()
  -- Processing lots have a WAL, so they can never settle twice. Finish bids
  -- before checking the deadline, including bids interrupted by a restart.
  local stopped={}
  for _,tx in ipairs(ordered())do
   if tx.status~='done'and not stopped[tx.owner]then
    if not run(tx)then stopped[tx.owner]=true end
   end
   if tx.status=='done'then effects(tx)end
  end
  local lots={};for _,lot in pairs(liveLots)do
   if lot.status=='open'and(lot.mode or 0)==1 and(lot.endsAt<=env.now()or denied(lot.item.refId))then lots[#lots+1]=lot end
  end
  table.sort(lots,function(a,b)return a.id<b.id end)
  for _,lot in ipairs(lots)do settle(lot)end
 end
 function self:open(pid)
  local owner=env.name(pid);if not owner or owner==''then return nil,'Не выполнен вход'end
  self:close(pid);self:recover(owner);self:tick()
  if self:busy(owner)then return nil,'Предыдущая операция ещё восстанавливается; торговля временно заблокирована'end
  for other,x in pairs(copy(self.sessions))do if x.owner==owner then self:close(other)end end
  s.nextSession=s.nextSession+1;assert(s.nextSession<2147483647);save()
  local x={owner=owner,nonce=s.nextSession,inventory={},last=env.now()};self.sessions[pid]=x;return x
 end
 function self:close(pid)
  for _,q in pairs(copy(self.quotes))do if q.pid==pid then release(q)end end
  self.sessions[pid]=nil
 end
 -- Classification is cosmetic: it never grants inventory, ownership or price.
 local function category(lot)
  if env.category then local ok,n=pcall(env.category,lot.item.refId);if ok and integer(n,1,15)then return n end end
  return integer(lot.category,1,15)and lot.category or 0
 end
 function self:categoryIndex(pid,afterId)
  local x=session(pid);self:tick()
  if not integer(afterId,0,2147483647)then return nil,'Неверный индекс категории'end
  local ids={};for _,lot in pairs(liveLots)do
   if lot.id>afterId and lot.status=='open'and(not denied(lot.item.refId)or lot.owner==x.owner)then ids[#ids+1]=lot.id end
  end
  table.sort(ids);local rows={};x.categoryAllowed={};x.categoryRemaining=0
  for i=1,math.min(64,#ids)do local lot=s.listings[tostring(ids[i])];local c=category(lot)
   rows[#rows+1]={id=lot.id,version=lot.version,refId=lot.item.refId,category=c}
   if c==0 then x.categoryAllowed[lot.id]={version=lot.version,refId=lot.item.refId};x.categoryRemaining=x.categoryRemaining+1 end
  end
  return {rows=rows,after=#ids>64 and rows[#rows].id or 0}
 end
 function self:categoryHints(pid,hints)
  local x=session(pid)
  if type(hints)~='table'or #hints<1 or #hints>8 then return nil,'Неверная категория'end
  for _,h in ipairs(hints)do
   if not integer(h.id,1,2147483647)or not integer(h.version,1,2147483647)or not integer(h.category,1,15)then return nil,'Неверная категория'end
  end
  for _,h in ipairs(hints)do local a=x.categoryAllowed and x.categoryAllowed[h.id]
   if a then
    x.categoryAllowed[h.id]=nil;x.categoryRemaining=x.categoryRemaining-1
    local lot=s.listings[tostring(h.id)]
    if lot and lot.status=='open'and lot.version==h.version and h.version==a.version and lot.item.refId==a.refId and category(lot)==0 then
     lot.category=h.category;x.categoryDirty=true;revision()
    end
   end
  end
  if x.categoryRemaining==0 and x.categoryDirty then x.categoryDirty=nil;save()end
  return true
 end
 function self:snapshot(pid,marketPage,inventoryPage,selectedCategory)
  local x=session(pid);self:tick()
  selectedCategory=selectedCategory or x.category or 0
  if not integer(selectedCategory,0,4)then selectedCategory=0 end;x.category=selectedCategory
  local inv=env.inventory(pid);assert(type(inv)=='table','inventory unavailable')
  local rows={};for _,v in pairs(inv)do local it=item(v)
   if it and not v.equipped then rows[#rows+1]={item=it,blocked=denied(it.refId)or v.bound==true}end
  end
  table.sort(rows,function(a,b)
   if norm(a.item.refId)==norm(b.item.refId)then return(a.item.charge or -1)<(b.item.charge or -1)end
   return norm(a.item.refId)<norm(b.item.refId)
  end)
  x.inventory=rows
  if self.indexRevision~=s.revision then
   self.index={};for _,lot in pairs(liveLots)do if lot.status=='open'then self.index[#self.index+1]=lot.id end end
   table.sort(self.index);self.indexRevision=s.revision
  end
  local lots={};for _,id in ipairs(self.index)do local lot=s.listings[tostring(id)]
   if lot and lot.status=='open'and(not denied(lot.item.refId)or lot.owner==x.owner)then
    local c=category(lot);if c==0 then c=8 end
    if selectedCategory==0 or math.floor(c/2^(selectedCategory-1))%2==1 then lots[#lots+1]=lot end
   end
  end
  local pageSize=14
  marketPage=math.min(math.max(math.floor(tonumber(marketPage)or 0),0),math.max(0,math.ceil(#lots/pageSize)-1))
  inventoryPage=math.min(math.max(math.floor(tonumber(inventoryPage)or 0),0),math.max(0,math.ceil(#rows/pageSize)-1))
  local view={nonce=x.nonce,revision=s.revision,marketPage=marketPage,inventoryPage=inventoryPage,
   marketTotal=#lots,inventoryTotal=#rows,category=selectedCategory,market={},inventory={},balances={}}
  for i=1,#cfg.currencies do
   local count=0;for _,v in ipairs(rows)do
    if norm(v.item.refId)==norm(cfg.currencies[i].id)and v.item.charge==-1 and v.item.enchantmentCharge==-1 and v.item.soul==''then count=count+v.item.count end
   end
   view.balances[i]=count
  end
  for i=marketPage*pageSize+1,math.min(#lots,(marketPage+1)*pageSize)do
   local v=copy(lots[i]);v.mine=v.owner==x.owner;v.busy=self.locks[v.id]~=nil
   v.mode=v.mode or 0;v.endsAt=v.endsAt or 0;v.endsIn=v.mode==1 and math.max(0,v.endsAt-env.now())or 0
   v.hasBid=v.bidder~=nil;v.myBid=v.bidder==x.owner;v.minBid=v.mode==1 and nextBid(v)or 0;v.bidCount=v.bidCount or 0
   view.market[#view.market+1]=v
  end
  for i=inventoryPage*pageSize+1,math.min(#rows,(inventoryPage+1)*pageSize)do
   local v=copy(rows[i]);v.slot=i;view.inventory[#view.inventory+1]=v
  end
  return view
 end
 function self:quote(pid,op,id,version,count,price,currencyId,saleMode,durationSeconds,categoryHint,basket116)
  local x=session(pid);self:recover(x.owner);self:tick()
  if self:busy(x.owner)then return nil,'Предыдущая операция ещё не завершена'end
  if env.canMutate and not env.canMutate(x.owner)then return nil,'Ожидайте синхронизации инвентаря'end
  for _,q in pairs(copy(self.quotes))do if q.pid==pid then release(q)end end
  local q={pid=pid,owner=x.owner,nonce=x.nonce,op=op,expires=env.now()+(cfg.reservationSeconds or 20),mode=0,duration=0,debit=0}
  if op=='sell'then
   local v=x.inventory[id];if not v or v.blocked or denied(v.item.refId)then return nil,'Предмет нельзя выставить'end
   if not integer(count,1,math.min(v.item.count,1000000))or not integer(price,1,1000000000)or not currency(currencyId)then return nil,'Неверное количество, цена или валюта'end
   local costs,n
   if basket116~=nil then costs,n=costsValid(basket116);if not costs then return nil,'Неверная составная цена'end;for id=1,#cfg.currencies do if costs[id]then price=costs[id];currencyId=id;break end end end
   local mode=saleMode or 0
   if mode==1 and n and n>1 then return nil,'Торги со ставками используют одну валюту; выберите фиксированную составную цену'end
   if not integer(mode,0,1)then return nil,'Неверный режим продажи'end
   if mode==1 then
    local duration=durationSeconds or 3600;local valid=false
    for _,n in ipairs(cfg.auctionDurations or{900,3600,21600,86400})do if duration==n then valid=true end end
    if not valid or not integer(duration,1,604800)then return nil,'Недопустимая длительность торгов'end
    q.duration=duration
   end
   local own=0;for _,lot in pairs(liveLots)do
    if lot.owner==x.owner and(lot.status=='open'or lot.status=='processing')then own=own+1 end
   end
   if own>=(env.limit and env.limit(pid)or 1)then return nil,'Достигнут лимит активных лотов'end
   q.item=copy(v.item);q.item.count=count;q.price=price;q.currency=currencyId;q.sourceCount=v.item.count;q.mode=mode;q.costs=mode==0 and costs or nil;q.category=integer(categoryHint,1,15)and categoryHint or nil
  elseif op=='buy'or op=='bid'or op=='cancel'then
   local lot=s.listings[tostring(id)]
   if not lot or lot.status~='open'or lot.version~=version or(op~='cancel'and denied(lot.item.refId))then return nil,'Лот уже изменён или продан'end
   if self.locks[id]then return nil,'Другой игрок подтверждает действие с лотом'end
   if(op~='cancel'and lot.owner==x.owner)or(op=='cancel'and lot.owner~=x.owner)then return nil,'Неверный владелец лота'end
   q.mode=lot.mode or 0
   if op=='cancel'then
    if lot.bidder then return nil,'Нельзя снять лот, на который уже сделана ставка'end
   elseif op=='buy'then
    if q.mode~=0 then return nil,'Для этого лота доступны только ставки'end
    q.debit=lot.price
   else
    if q.mode~=1 or lot.endsAt<=env.now()then return nil,'Торги уже завершены'end
    if not integer(price,nextBid(lot),1000000000)then return nil,'Ставка ниже минимальной или превышает лимит'end
    q.debit=price-(lot.bidder==x.owner and lot.price or 0);q.expires=math.min(q.expires,lot.endsAt)
   end
   q.listing=id;q.version=version;q.item=copy(lot.item);q.price=op=='bid'and price or lot.price
   q.currency=lot.currency;q.costs=op=='buy'and copy(lot.costs)or nil;q.seller=lot.owner;q.duration=q.mode==1 and math.max(0,lot.endsAt-env.now())or 0
  else return nil,'Неизвестная операция'end
  -- Check live authoritative funds before allowing an exclusive reservation.
  if op=='buy'or op=='bid'then
   local inv=env.inventory(pid);if type(inv)~='table'then return nil,'Инвентарь недоступен'end
   local needed=q.op=='bid'and{currency=q.currency,price=q.debit}or q
   if not hasFunds(inv,needed)then return nil,'Недостаточно одной или нескольких валют для резерва'end
  end
  q.token=inc();self.quotes[q.token]=q
  if q.listing then self.locks[q.listing]=q.token;revision()end
  return copy(q)
 end
 function self:cancelQuote(pid,token)
  local x=session(pid);local q=self.quotes[token]
  if q and q.pid==pid and q.nonce==x.nonce then release(q)end
  return true
 end
 function self:confirm(pid,token)
  local x=session(pid)
  local key=x.owner..':'..x.nonce..':'..tostring(token);local previous=s.transactions[key]
  -- Exact token replay precedes expiry checking, including completed trades.
  if previous then
   if run(previous)then effects(previous);return copy(previous)end
   if previous.status=='aborted'then return nil,'Лот уже закрыт; обновите список'end
   return nil,'Сделка ожидает восстановления'
  end
  self:recover(x.owner);self:tick()
  if self:busy(x.owner)then return nil,'Предыдущая операция ещё не завершена'end
  if env.canMutate and not env.canMutate(x.owner)then return nil,'Ожидайте синхронизации инвентаря'end
  local q=self.quotes[token]
  if not q or q.pid~=pid or q.nonce~=x.nonce then return nil,'Подтверждение истекло; выберите предмет заново'end
  if q.op~='cancel'and denied(q.item.refId)then release(q);return nil,'Продажа квестового предмета запрещена'end
  local lot=q.listing and s.listings[tostring(q.listing)]
  if q.listing then
   local locked=self.locks[q.listing]
   if not lot or lot.status~='open'or lot.version~=q.version or locked~=token then release(q);return nil,'Лот изменён; обновите список'end
   if q.op=='bid'and lot.endsAt<=env.now()then release(q);return nil,'Торги уже завершены'end
   if q.op=='cancel'and lot.bidder then release(q);return nil,'На лот уже сделана ставка'end
  end
  local inv=env.inventory(pid);if type(inv)~='table'then return nil,'Инвентарь недоступен'end
  if q.op~='cancel'then
   if q.op=='buy'or q.op=='bid'then
    local needed=q.op=='bid'and{currency=q.currency,price=q.debit}or q
    if not hasFunds(inv,needed)then release(q);return nil,'Недостаточно одной или нескольких валют'end
   else
    local available=0;for _,v in pairs(inv)do if type(v)=='table'and same(v,q.item)and not v.equipped and not v.bound and integer(v.count,0,2147483647)then available=available+v.count end end
    if available<q.item.count then release(q);return nil,'Предмет надет или изменился инвентарь'end
   end
  end
  local tx={id=key,sequence=inc(),op=q.op,owner=x.owner,item=copy(q.item),price=q.price,currency=q.currency,costs=copy(q.costs),
   seller=q.seller,listing=q.listing,status='pending',time=env.now(),mode=q.mode,duration=q.duration,debit=q.debit,category=q.category,
   notice119=q.op=='buy'or nil} -- old settled history must not generate a startup notification storm
  if q.op=='sell'then
   tx.listing=inc();tx.endsAt=q.mode==1 and(env.now()+q.duration)or 0
  else
   if q.op=='bid'and lot.bidder and lot.bidder~=x.owner then tx.refundOwner=lot.bidder;tx.refundPrice=lot.price end
   lot.status='processing';lot.pendingTx=key;revision()
  end
  s.transactions[key]=tx;track(tx);save() -- Intent and exclusive lot state BEFORE inventory mutation.
  release(q)
  if not run(tx)then return nil,'Сделка ожидает восстановления; предмет защищён'end
  effects(tx);return copy(tx)
 end
 function self:legacyStock(pid)
  local who=env.name(pid);local rows={}
  if not who or not env.legacyAllowed or not env.legacyAllowed(pid)then return rows end
  for id,row in pairs(s.legacyStock)do
   if row.owner==who then local v=copy(row);v.id=id;rows[#rows+1]=v end
  end
  table.sort(rows,function(a,b)return tostring(a.id)<tostring(b.id)end)
  return rows
 end
 function self:claimLegacy(pid,id)
  local who=env.name(pid);id=tostring(id)
  if not who or not env.legacyAllowed or not env.legacyAllowed(pid)then return nil,'Получение старых вещей доступно только в прежнем торговом доме.'end
  local key='legacy-pickup81:'..id;local prior=s.transactions[key]
  if prior then
   if prior.owner~=who then return nil,'Это чужой предмет.'end
   if run(prior)then return copy(prior)end
   return nil,'Ожидайте синхронизации инвентаря.'
  end
  local row=s.legacyStock[id]
  if not row or row.owner~=who then return nil,'Это чужой предмет или он уже получен.'end
  self:recover(who)
  if self:busy(who)or env.canMutate and not env.canMutate(who)then return nil,'Ожидайте синхронизации инвентаря.'end
  local tx={id=key,sequence=inc(),op='cancel',owner=who,item=assert(item(row.item)),price=0,currency=1,status='pending',time=env.now(),legacy81=true}
  -- Stock removal and return intent share one durable checkpoint. The normal
  -- inventory receipt/four-channel fence makes repeated GUI answers idempotent.
  s.legacyStock[id]=nil;s.transactions[key]=tx;track(tx);revision();save()
  if run(tx)then return copy(tx)end
  return nil,'Выдача сохранена и ожидает синхронизации.'
 end
 return self
end
return M
