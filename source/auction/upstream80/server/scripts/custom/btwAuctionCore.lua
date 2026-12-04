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
 local function save()
  if self.frozen then error('storage frozen')end
  if not env.save(copy(s))then self.frozen=true;error('auction persistence failure')end
 end
 local function session(pid)
  local x=self.sessions[pid]
  if not x or env.name(pid)~=x.owner then error('no session')end
  return x
 end
 local function denied(ref)return self.blocked[norm(ref)]==true end
 local function currency(id)return integer(id,1,#cfg.currencies)and cfg.currencies[id]or nil end
 local function coin(id)return {refId=assert(currency(id)).id,charge=-1,enchantmentCharge=-1,soul=''}end
 local function revision()s.revision=s.revision+1 end
 local function inc()
  s.nextId=s.nextId+1;assert(s.nextId<2147483647,'id space exhausted');return s.nextId
 end
 local function release(q)
  if q.listing and self.locks[q.listing]==q.token then self.locks[q.listing]=nil end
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
  if tx.status~='done'then return true end
  if(tx.op=='buy'or tx.op=='settle')and not tx.paid then return true end
  if tx.refundOwner and not tx.refunded then return true end
  if env.notify then
   if tx.refunded and not tx.refundNotified then return true end
   if tx.op=='settle'and(not tx.winnerNotified or(tx.paid and not tx.sellerNotified))then return true end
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
   if env.apply(tx.seller,tx.id..':payout',{{item=coin(tx.currency),count=tx.price}})then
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
  if tx.op=='settle'then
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
  -- Also guard direct replay and expiry calls, not only ordered recovery loops.
  for _,earlier in pairs(active)do
   if earlier.owner==tx.owner and earlier.status~='done'and before(earlier,tx)then return false end
  end
  if env.pin and not env.pin(tx.item)then return false end
  local lot=tx.listing and s.listings[tostring(tx.listing)]
  if tx.op=='sell'then
   if not env.apply(tx.owner,tx.id..':escrow',{{item=tx.item,count=-tx.item.count}})then return false end
   if not lot then
    s.listings[tostring(tx.listing)]={id=tx.listing,version=1,owner=tx.owner,item=copy(tx.item),
     price=tx.price,startPrice=tx.price,currency=tx.currency,status='open',mode=tx.mode or 0,
     endsAt=tx.endsAt or 0,bidCount=0}
    liveLots[tx.listing]=s.listings[tostring(tx.listing)]
   end
  elseif tx.op=='buy'then
   if not env.apply(tx.owner,tx.id..':buyer',{{item=coin(tx.currency),count=-tx.price},
    {item=tx.item,count=tx.item.count}})then return false end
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
  lot.status='processing';lot.version=lot.version+1;s.transactions[key]=tx;track(tx);revision();save()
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
 function self:snapshot(pid,marketPage,inventoryPage)
  local x=session(pid);self:tick()
  local inv=env.inventory(pid);assert(type(inv)=='table','inventory unavailable')
  local rows={};for _,v in pairs(inv)do local it=item(v)
   if it then rows[#rows+1]={item=it,blocked=denied(it.refId)or v.equipped==true or v.bound==true}end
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
   if lot and lot.status=='open'and(not denied(lot.item.refId)or lot.owner==x.owner)then lots[#lots+1]=lot end
  end
  local pageSize=14
  marketPage=math.min(math.max(math.floor(tonumber(marketPage)or 0),0),math.max(0,math.ceil(#lots/pageSize)-1))
  inventoryPage=math.min(math.max(math.floor(tonumber(inventoryPage)or 0),0),math.max(0,math.ceil(#rows/pageSize)-1))
  local view={nonce=x.nonce,revision=s.revision,marketPage=marketPage,inventoryPage=inventoryPage,
   marketTotal=#lots,inventoryTotal=#rows,market={},inventory={},balances={}}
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
 function self:quote(pid,op,id,version,count,price,currencyId,saleMode,durationSeconds)
  local x=session(pid);self:recover(x.owner);self:tick()
  if self:busy(x.owner)then return nil,'Предыдущая операция ещё не завершена'end
  if env.canMutate and not env.canMutate(x.owner)then return nil,'Ожидайте синхронизации инвентаря'end
  for _,q in pairs(copy(self.quotes))do if q.pid==pid then release(q)end end
  local q={pid=pid,owner=x.owner,nonce=x.nonce,op=op,expires=env.now()+(cfg.reservationSeconds or 20),mode=0,duration=0,debit=0}
  if op=='sell'then
   local v=x.inventory[id];if not v or v.blocked or denied(v.item.refId)then return nil,'Предмет нельзя выставить'end
   if not integer(count,1,math.min(v.item.count,1000000))or not integer(price,1,1000000000)or not currency(currencyId)then return nil,'Неверное количество, цена или валюта'end
   local mode=saleMode or 0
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
   q.item=copy(v.item);q.item.count=count;q.price=price;q.currency=currencyId;q.sourceCount=v.item.count;q.mode=mode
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
   q.currency=lot.currency;q.seller=lot.owner;q.duration=q.mode==1 and math.max(0,lot.endsAt-env.now())or 0
  else return nil,'Неизвестная операция'end
  q.token=inc();self.quotes[q.token]=q
  -- Bid previews are optimistic: an unpaid quote must not reserve the last
  -- seconds of a timed auction and prevent other players from competing.
  if q.listing and q.op~='bid'then self.locks[q.listing]=q.token end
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
  if previous then if run(previous)then effects(previous);return copy(previous)end return nil,'Сделка ожидает восстановления'end
  self:recover(x.owner);self:tick()
  if self:busy(x.owner)then return nil,'Предыдущая операция ещё не завершена'end
  if env.canMutate and not env.canMutate(x.owner)then return nil,'Ожидайте синхронизации инвентаря'end
  local q=self.quotes[token]
  if not q or q.pid~=pid or q.nonce~=x.nonce then return nil,'Подтверждение истекло; выберите предмет заново'end
  if q.op~='cancel'and denied(q.item.refId)then release(q);return nil,'Продажа квестового предмета запрещена'end
  local lot=q.listing and s.listings[tostring(q.listing)]
  if q.listing then
   local locked=self.locks[q.listing]
   if not lot or lot.status~='open'or lot.version~=q.version or(q.op=='bid'and locked~=nil)or(q.op~='bid'and locked~=token)then release(q);return nil,'Лот изменён; обновите список'end
   if q.op=='bid'and lot.endsAt<=env.now()then release(q);return nil,'Торги уже завершены'end
   if q.op=='cancel'and lot.bidder then release(q);return nil,'На лот уже сделана ставка'end
  end
  local inv=env.inventory(pid);if type(inv)~='table'then return nil,'Инвентарь недоступен'end
  if q.op~='cancel'then
   local needed=(q.op=='buy'or q.op=='bid')and coin(q.currency)or q.item
   local available=0;for _,v in pairs(inv)do if same(v,needed)and not v.equipped and not v.bound then available=available+(v.count or 0)end end
   local amount=(q.op=='buy'or q.op=='bid')and q.debit or q.item.count
   if available<amount then release(q);return nil,'Недостаточно валюты или изменился инвентарь'end
  end
  local tx={id=key,sequence=inc(),op=q.op,owner=x.owner,item=copy(q.item),price=q.price,currency=q.currency,
   seller=q.seller,listing=q.listing,status='pending',time=env.now(),mode=q.mode,duration=q.duration,debit=q.debit}
  if q.op=='sell'then
   tx.listing=inc();tx.endsAt=q.mode==1 and(env.now()+q.duration)or 0
  else
   if q.op=='bid'and lot.bidder and lot.bidder~=x.owner then tx.refundOwner=lot.bidder;tx.refundPrice=lot.price end
   lot.status='processing';revision()
  end
  s.transactions[key]=tx;track(tx);save() -- Intent and exclusive lot state BEFORE inventory mutation.
  release(q)
  if not run(tx)then return nil,'Сделка ожидает восстановления; предмет защищён'end
  effects(tx);return copy(tx)
 end
 return self
end
return M
