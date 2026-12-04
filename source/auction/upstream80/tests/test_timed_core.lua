local root=arg[1];package.path=root..'/server/scripts/?.lua;'..package.path
local C=require('custom.btwAuctionCore')
local tests=0
local function test(name,fn)fn();tests=tests+1;print('PASS '..name)end
local function check(v,msg)assert(v,msg or'check failed')end
local function scenario()
 local t={clock=10000,disk=nil,failSave=false,saveCount=0,applyCount=0,notices={},noticeReceipts={},receipts={},
  online={Alice=true,Bob=true,Eve=true,Fred=true},names={[0]='Alice',[1]='Bob',[2]='Eve',[3]='Fred'},
  cfg={reservationSeconds=20,auctionDurations={900,3600,21600,86400},bidStepPercent=5,bidStepMinimum=1,
   currencies={{id='gold_001',name='Дрейки'},{id='clas_pieces',name='Обрывки'}}},
  players={Alice={{refId='iron_sword',count=3,charge=73,enchantmentCharge=12.5,soul='winged twilight'}},
   Bob={{refId='gold_001',count=1000},{refId='gold_001',count=500}},Eve={{refId='gold_001',count=1500}},Fred={{refId='gold_001',count=1500}}}}
 local env={now=function()return t.clock end,name=function(pid)return t.names[pid]end,limit=function()return 100 end,
  inventory=function(pid)return C.copy(t.players[t.names[pid]])end}
 t.env=env
 function env.save(state)
  t.saveCount=t.saveCount+1
  if t.failSave or t.failAtSave==t.saveCount then return false end
  t.disk=C.copy(state);return true
 end
 function env.apply(who,key,deltas)
  if not t.online[who]then return false end
  t.receipts[who]=t.receipts[who]or{}
  if t.receipts[who][key]then return true end
  if t.beforeApply then local v=t.beforeApply(who,key,deltas);if v==false then return false end end
  local inv=C.copy(t.players[who])
  for _,d in ipairs(deltas)do if d.count<0 then
   local left=-d.count
   for _,v in ipairs(inv)do if C.same(v,d.item)then local n=math.min(left,v.count);v.count=v.count-n;left=left-n end end
   if left~=0 then return false end
  end end
  for _,d in ipairs(deltas)do if d.count>0 then local v=C.copy(d.item);v.count=d.count;inv[#inv+1]=v end end
  t.players[who]=inv;t.receipts[who][key]=true;t.applyCount=t.applyCount+1
  if t.afterApply then t.afterApply(who,key,deltas)end
  return true
 end
 function env.notify(who,key,msg)
  if not t.online[who]then return false end
  t.noticeReceipts[who]=t.noticeReceipts[who]or{}
  if t.noticeReceipts[who][key]then return true end
  t.notices[#t.notices+1]={owner=who,key=key,text=msg};t.noticeReceipts[who][key]=true
  if t.afterNotify then t.afterNotify(who,key,msg)end
  return true
 end
 function t.amount(who,ref)
  local n=0;for _,v in ipairs(t.players[who])do if v.refId==ref then n=n+v.count end end;return n
 end
 function t.restart()
  t.failSave=false;t.failAtSave=nil;t.beforeApply=nil;t.afterApply=nil;t.afterNotify=nil
  t.m=C.new(env,C.copy(t.disk),{},t.cfg)
 end
 function t.open(pid)t.m:open(pid);return t.m:snapshot(pid,0,0)end
 function t.list(mode,duration)
  t.open(0);local q=assert(t.m:quote(0,'sell',1,0,1,250,1,mode==nil and 1 or mode,duration or 900));assert(t.m:confirm(0,q.token))
  return t.m.state.listings[tostring(t.m.state.nextId)]or(function()for _,l in pairs(t.m.state.listings)do if l.status=='open'then return l end end end)()
 end
 function t.bid(pid,lot,price)
  if not t.m.sessions[pid]then t.open(pid)end
  local q=assert(t.m:quote(pid,'bid',lot.id,lot.version,0,price,0));local tx=assert(t.m:confirm(pid,q.token));return q,tx
 end
 t.m=C.new(env,nil,{},t.cfg);return t
end

test('timed sell stores fixed deadline and validates presets/mode',function()
 local t=scenario();t.open(0)
 check(not t.m:quote(0,'sell',1,0,1,250,1,2,900))
 check(not t.m:quote(0,'sell',1,0,1,250,1,1,899))
 local lot=t.list();check(lot.mode==1 and lot.endsAt==10900 and lot.startPrice==250 and not lot.bidder)
 local endAt=lot.endsAt;t.restart();t.m:tick();check(t.m.state.listings[tostring(lot.id)].endsAt==endAt)
end)
test('preparing bid does not debit or highlight; confirmed bid escrows exact amount',function()
 local t=scenario();local lot=t.list();t.open(1)
 local q=assert(t.m:quote(1,'bid',lot.id,lot.version,0,250,0))
 check(t.amount('Bob','gold_001')==1500 and not lot.bidder)
 t.m:cancelQuote(1,q.token);q=t.bid(1,lot,250)
 local v=t.m:snapshot(1,0,0).market[1]
 check(t.amount('Bob','gold_001')==1250 and t.amount('Alice','gold_001')==0)
 check(v.hasBid and v.myBid and v.minBid==263 and v.bidCount==1 and v.endsIn==900)
end)
test('second bidder refunds former bidder once with notice',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.bid(2,lot,300)
 check(t.amount('Bob','gold_001')==1500 and t.amount('Eve','gold_001')==1200 and lot.bidder=='Eve')
 check(#t.notices==1 and t.notices[1].owner=='Bob'and t.notices[1].text:find('250',1,true))
 t.m:recover('Bob');t.m:tick();check(t.amount('Bob','gold_001')==1500 and #t.notices==1)
end)
test('own raise debits only difference without self refund',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250)
 local q,tx=t.bid(1,lot,400);check(q.debit==150 and tx.debit==150)
 check(t.amount('Bob','gold_001')==1100 and #t.notices==0 and lot.price==400 and lot.bidCount==2)
end)
test('minimum bid, seller bid, fixed buy and timed cancel constraints',function()
 local t=scenario();local lot=t.list();t.open(1)
 check(not t.m:quote(0,'bid',lot.id,lot.version,0,250,0))
 check(not t.m:quote(1,'buy',lot.id,lot.version))
 check(not t.m:quote(1,'bid',lot.id,lot.version,0,249,0))
 t.bid(1,lot,250);check(not t.m:quote(0,'cancel',lot.id,lot.version))
 check(not t.m:quote(1,'bid',lot.id,lot.version,0,262,0))
 local fixed=t.list(0);check(not t.m:quote(1,'bid',fixed.id,fixed.version,0,300,0))
end)
test('owner removes accidental timed listing without bids after confirmation',function()
 local t=scenario();local lot=t.list();local q=assert(t.m:quote(0,'cancel',lot.id,lot.version))
 check(t.amount('Alice','iron_sword')==2);assert(t.m:confirm(0,q.token));check(t.amount('Alice','iron_sword')==3 and lot.status=='returned')
end)
test('two optimistic bidder previews compete by confirmed latest version',function()
 local t=scenario();local lot=t.list();t.open(1);t.open(2)
 local old=lot.version;local q=assert(t.m:quote(1,'bid',lot.id,old,0,250,0))
 local q2=assert(t.m:quote(2,'bid',lot.id,old,0,300,0));check(t.m.locks[lot.id]==nil)
 assert(t.m:confirm(1,q.token));check(not t.m:confirm(2,q2.token));check(t.amount('Eve','gold_001')==1500)
 check(not t.m:quote(2,'bid',lot.id,old,0,300,0));t.bid(2,lot,300)
 check(lot.bidder=='Eve'and t.amount('Bob','gold_001')==1500 and t.amount('Eve','gold_001')==1200)
end)
test('bid confirmation at deadline cannot debit even with quote',function()
 local t=scenario();local lot=t.list();t.open(1);t.clock=lot.endsAt-1
 local q=assert(t.m:quote(1,'bid',lot.id,lot.version,0,250,0));check(q.expires==lot.endsAt)
 t.clock=lot.endsAt;check(not t.m:confirm(1,q.token));check(t.amount('Bob','gold_001')==1500 and t.amount('Alice','iron_sword')==3)
end)
test('expiry with winner delivers exact item and pays seller once',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.clock=lot.endsAt-1;t.m:tick()
 check(t.amount('Bob','iron_sword')==0);t.clock=lot.endsAt;t.m:tick();t.m:tick()
 check(lot.status=='sold'and t.amount('Bob','iron_sword')==1 and t.amount('Alice','gold_001')==250)
 local sword;for _,v in ipairs(t.players.Bob)do if v.refId=='iron_sword'then sword=v end end
 check(sword.charge==73 and sword.enchantmentCharge==12.5 and sword.soul=='winged twilight')
 check(t.amount('Bob','gold_001')+t.amount('Eve','gold_001')+t.amount('Fred','gold_001')+t.amount('Alice','gold_001')==4500)
 check(#t.notices==2)
end)
test('expiry no bids returns seller item, including restart offline',function()
 local t=scenario();local lot=t.list();t.online.Alice=false;t.clock=lot.endsAt+1000;t.restart();t.m:tick()
 check(t.m.state.listings[tostring(lot.id)].status=='processing'and t.amount('Alice','iron_sword')==2)
 t.online.Alice=true;check(t.m:recover('Alice'));t.m:recover('Alice');check(t.amount('Alice','iron_sword')==3)
end)
test('offline outbid refund and chat delivered at next login once',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.online.Bob=false;t.bid(2,lot,300)
 check(t.amount('Bob','gold_001')==1250 and #t.notices==0)
 t.restart();t.m:tick();check(t.amount('Bob','gold_001')==1250)
 t.online.Bob=true;t.m:recover('Bob');t.m:recover('Bob')
 check(t.amount('Bob','gold_001')==1500 and #t.notices==1 and t.notices[1].owner=='Bob')
end)
test('offline winner leaves market immediately and receives after login',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.online.Bob=false;t.clock=lot.endsAt;t.m:tick()
 check(lot.status=='processing'and #t.m:snapshot(0,0,0).market==0 and t.amount('Alice','gold_001')==0)
 t.restart();t.online.Bob=true;t.m:recover('Bob');t.m:recover('Alice');t.m:tick()
 check(t.amount('Bob','iron_sword')==1 and t.amount('Alice','gold_001')==250)
end)
test('offline seller payout remains durable after winner delivery',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.online.Alice=false;t.clock=lot.endsAt;t.m:tick()
 check(t.amount('Bob','iron_sword')==1 and t.amount('Alice','gold_001')==0)
 t.restart();t.online.Alice=true;t.m:recover('Alice');t.m:recover('Alice');check(t.amount('Alice','gold_001')==250)
end)
test('bid token replay and disconnected quote cannot duplicate escrow',function()
 local t=scenario();local lot=t.list();local q=t.bid(1,lot,250);local count=t.applyCount
 assert(t.m:confirm(1,q.token));check(t.applyCount==count)
 local q2=assert(t.m:quote(1,'bid',lot.id,lot.version,0,300,0));t.m:close(1);t.open(1)
 check(not t.m:confirm(1,q2.token));check(t.amount('Bob','gold_001')==1250)
end)
test('durable bid intent blocks lot and player if apply unresolved',function()
 local t=scenario();local lot=t.list();t.open(1)
 local q=assert(t.m:quote(1,'bid',lot.id,lot.version,0,250,0))
 t.beforeApply=function(who,key)if who=='Bob'and key:find(':bid',1,true)then return false end end
 check(not t.m:confirm(1,q.token));check(lot.status=='processing'and t.m:busy('Bob'))
 check(not t.m:quote(1,'sell',1,0,1,1,1));check(not t.m:open(1))
 t.open(2);check(not t.m:quote(2,'bid',lot.id,lot.version,0,300,0))
 t.beforeApply=nil;check(t.m:recover('Bob'));check(not t.m:busy('Bob')and lot.bidder=='Bob'and t.amount('Bob','gold_001')==1250)
end)
test('predeadline accepted bid WAL settles only after recovery, never old bidder',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.open(2)
 local q=assert(t.m:quote(2,'bid',lot.id,lot.version,0,300,0))
 t.beforeApply=function(who,key)if who=='Eve'and key:find(':bid',1,true)then return false end end
 check(not t.m:confirm(2,q.token));t.clock=lot.endsAt;t.m:tick()
 check(lot.status=='processing'and t.amount('Bob','iron_sword')==0 and t.amount('Eve','iron_sword')==0)
 t.beforeApply=nil;t.m:tick();check(t.amount('Eve','iron_sword')==1 and t.amount('Bob','gold_001')==1500 and t.amount('Alice','gold_001')==300)
end)
test('WAL failure before bid debit freezes before any currency change',function()
 local t=scenario();local lot=t.list();t.open(1);local q=assert(t.m:quote(1,'bid',lot.id,lot.version,0,250,0));t.failSave=true
 check(not pcall(t.m.confirm,t.m,1,q.token));check(t.amount('Bob','gold_001')==1500)
 t.restart();t.m:tick();check(t.amount('Bob','gold_001')==1500)
end)
test('crash after first bid debit before leader checkpoint replays receipt',function()
 local t=scenario();local lot=t.list();t.open(1);local q=assert(t.m:quote(1,'bid',lot.id,lot.version,0,250,0))
 t.afterApply=function(who,key)if key:find(':bid',1,true)then t.failSave=true end end
 check(not pcall(t.m.confirm,t.m,1,q.token));check(t.amount('Bob','gold_001')==1250)
 t.restart();t.m:tick();local l=t.m.state.listings[tostring(lot.id)]
 check(l.bidder=='Bob'and l.price==250 and t.amount('Bob','gold_001')==1250)
end)
test('crash after outbid debit before new leader checkpoint conserves both bids',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.open(2);local q=assert(t.m:quote(2,'bid',lot.id,lot.version,0,300,0))
 t.afterApply=function(who,key)if who=='Eve'and key:find(':bid',1,true)then t.failSave=true end end
 check(not pcall(t.m.confirm,t.m,2,q.token));check(t.amount('Eve','gold_001')==1200 and t.amount('Bob','gold_001')==1250)
 t.restart();t.m:tick();check(t.m.state.listings[tostring(lot.id)].bidder=='Eve')
 check(t.amount('Eve','gold_001')==1200 and t.amount('Bob','gold_001')==1500)
end)
test('crash after outbid refund player save never refunds twice',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.open(2);local q=assert(t.m:quote(2,'bid',lot.id,lot.version,0,300,0))
 t.afterApply=function(who,key)if key:find(':refund',1,true)then t.failSave=true end end
 check(not pcall(t.m.confirm,t.m,2,q.token));check(t.amount('Bob','gold_001')==1500)
 t.restart();t.m:tick();check(t.amount('Bob','gold_001')==1500 and #t.notices==1)
end)
test('crash after notification receipt never duplicates notice or refund',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.open(2);local q=assert(t.m:quote(2,'bid',lot.id,lot.version,0,300,0))
 t.afterNotify=function()t.failSave=true end
 check(not pcall(t.m.confirm,t.m,2,q.token));check(#t.notices==1)
 t.restart();t.m:tick();check(#t.notices==1 and t.amount('Bob','gold_001')==1500)
end)
test('crash after winner item save before settlement checkpoint never duplicates item',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.clock=lot.endsAt
 t.afterApply=function(who,key)if who=='Bob'and key:find(':return',1,true)then t.failSave=true end end
 check(not pcall(t.m.tick,t.m));check(t.amount('Bob','iron_sword')==1)
 t.restart();t.m:tick();t.m:tick();check(t.amount('Bob','iron_sword')==1 and t.amount('Alice','gold_001')==250)
end)
test('crash after seller payout player save never pays seller twice',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.clock=lot.endsAt
 t.afterApply=function(who,key)if key:find(':payout',1,true)then t.failSave=true end end
 check(not pcall(t.m.tick,t.m));check(t.amount('Alice','gold_001')==250)
 t.restart();t.m:tick();check(t.amount('Alice','gold_001')==250 and t.amount('Bob','iron_sword')==1)
end)
test('multiple outbids preserve currency through restart and deferred returns',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.online.Bob=false;t.bid(2,lot,300);t.online.Eve=false;t.bid(3,lot,400)
 t.restart();t.online.Bob=true;t.online.Eve=true;t.m:recover('Bob');t.m:recover('Eve');t.clock=lot.endsAt;t.m:tick()
 check(t.amount('Bob','gold_001')==1500 and t.amount('Eve','gold_001')==1500 and t.amount('Fred','gold_001')==1100)
 check(t.amount('Alice','gold_001')==400 and t.amount('Fred','iron_sword')==1)
end)
test('max bid leaves no valid higher bid without overflowing integer fields',function()
 local t=scenario();local lot=t.list();t.players.Bob={{refId='gold_001',count=1000000000}};t.bid(1,lot,1000000000)
 local v=t.m:snapshot(1,0,0).market[1];check(v.minBid==1050000000)
 check(not t.m:quote(1,'bid',lot.id,lot.version,0,1050000000,0))
end)
test('new forbidden timed record returns item and refunds reserved money',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,250);t.m.blocked.iron_sword=true;t.m:tick()
 check(t.amount('Alice','iron_sword')==3 and t.amount('Bob','gold_001')==1500 and t.amount('Bob','iron_sword')==0)
end)
test('expiry cannot bypass older unresolved inventory transaction of winner',function()
 local t=scenario();local timed=t.list();t.bid(1,timed,250);local fixed=t.list(0)
 local q=assert(t.m:quote(1,'buy',fixed.id,fixed.version))
 t.beforeApply=function(who,key)if who=='Bob'and key:find(':buyer',1,true)then return false end end
 check(not t.m:confirm(1,q.token));t.clock=timed.endsAt;t.m:tick()
 check(t.amount('Bob','iron_sword')==0 and timed.status=='processing')
 t.beforeApply=nil;t.m:tick();check(t.amount('Bob','iron_sword')==2 and t.amount('Alice','gold_001')==500)
end)
test('funds lost after bid quote fail before WAL without freezing owner',function()
 local t=scenario();local lot=t.list();t.open(1)
 local q=assert(t.m:quote(1,'bid',lot.id,lot.version,0,250,0));t.players.Bob={}
 check(not t.m:confirm(1,q.token));check(not t.m:busy('Bob')and lot.status=='open'and not lot.bidder)
 t.players.Bob={{refId='gold_001',count=300}};t.bid(1,lot,250);check(t.amount('Bob','gold_001')==50)
end)
test('own higher bid needs only delta even when full bid exceeds wallet',function()
 local t=scenario();local lot=t.list();t.bid(1,lot,1200);check(t.amount('Bob','gold_001')==300)
 local q=t.bid(1,lot,1400);check(q.debit==200 and t.amount('Bob','gold_001')==100)
 t.clock=lot.endsAt;t.m:tick();check(t.amount('Alice','gold_001')==1400 and t.amount('Bob','iron_sword')==1)
end)
test('unpaid last-second bid preview cannot reserve auction or block competitor',function()
 local t=scenario();local lot=t.list();t.open(1);t.open(2);t.players.Bob={};t.clock=lot.endsAt-1
 local q=assert(t.m:quote(1,'bid',lot.id,lot.version,0,1000000,0));check(not t.m.locks[lot.id])
 t.bid(2,lot,250);check(not t.m:confirm(1,q.token));t.clock=lot.endsAt;t.m:tick()
 check(t.amount('Eve','iron_sword')==1 and t.amount('Alice','gold_001')==250)
end)
print('TOTAL TIMED '..tests)
