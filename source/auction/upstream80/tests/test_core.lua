local root=arg[1];package.path=root..'/server/scripts/?.lua;'..package.path
local C=require('custom.btwAuctionCore');local clock=100
local cfg={reservationSeconds=20,currencies={{id='gold_001'},{id='clas_pieces'},{id='w_wave_orb'},{id='arm_orb'},{id='aaa_nerevar_fallen_39_2'}}}
local function check(x,msg)assert(x,msg or'check failed')end
local function scenario()
 local players={Alice={{refId='iron_sword',count=2,charge=73,enchantmentCharge=12.5,soul='winged twilight'}},Bob={{refId='gold_001',count=600,charge=-1},{refId='gold_001',count=400,charge=-1}},Eve={{refId='gold_001',count=1000,charge=-1}}}
 local names={[0]='Alice',[1]='Bob',[2]='Eve'};local receipts={};local disk;local failSave=false;local online={Alice=true,Bob=true,Eve=true};local applyCalls=0
 local env={now=function()return clock end,name=function(pid)return names[pid]end,inventory=function(pid)return C.copy(players[names[pid]])end,limit=function()return 12 end}
 env.save=function(s)if failSave then return false end;disk=C.copy(s);return true end
 env.apply=function(owner,id,deltas)
  if not online[owner]then return false end;receipts[owner]=receipts[owner]or{};if receipts[owner][id]then return true end
  local inv=C.copy(players[owner]);for _,d in ipairs(deltas)do if d.count<0 then local left=-d.count;for _,v in ipairs(inv)do if C.same(v,d.item)then local n=math.min(left,v.count);left=left-n;v.count=v.count-n end end;if left>0 then return false end end end
  for _,d in ipairs(deltas)do if d.count>0 then local v=C.copy(d.item);v.count=d.count;inv[#inv+1]=v end end
  players[owner]=inv;receipts[owner][id]=true;applyCalls=applyCalls+1;return true
 end
 local m=C.new(env,nil,{quest_sword=true},cfg)
 local function amount(owner,ref)local n=0;for _,v in ipairs(players[owner])do if v.refId==ref then n=n+v.count end end;return n end
 return {m=m,env=env,players=players,online=online,receipts=receipts,amount=amount,disk=function()return disk end,fail=function(v)failSave=v end,calls=function()return applyCalls end,cfg=cfg}
end
local tests=0
local function test(name,fn)fn();tests=tests+1;print('PASS '..name)end
local function listed(t)
 t.m:open(0);t.m:snapshot(0,0,0);local q=assert(t.m:quote(0,'sell',1,0,1,250,1));assert(t.m:confirm(0,q.token));for _,l in pairs(t.m.state.listings)do return l end
end
test('prepare never mutates inventory',function()local t=scenario();t.m:open(0);t.m:snapshot(0,0,0);local q=assert(t.m:quote(0,'sell',1,0,1,250,1));check(t.amount('Alice','iron_sword')==2);t.m:cancelQuote(0,q.token);check(t.amount('Alice','iron_sword')==2)end)
test('exact state, split currency stacks, receipt replay',function()
 local t=scenario();local lot=listed(t);t.m:open(1);local q=assert(t.m:quote(1,'buy',lot.id,lot.version));local tx=assert(t.m:confirm(1,q.token));check(t.amount('Bob','gold_001')==750);check(t.amount('Alice','gold_001')==250);check(t.amount('Bob','iron_sword')==1)
 local found;for _,v in ipairs(t.players.Bob)do if v.refId=='iron_sword'then found=v end end;check(found.charge==73 and found.enchantmentCharge==12.5 and found.soul=='winged twilight');local calls=t.calls();assert(t.m:confirm(1,q.token));check(t.calls()==calls);check(tx.status=='done')
end)
test('two buyers, one reservation and one item',function()
 local t=scenario();local l=listed(t);t.m:open(1);t.m:open(2);local q=assert(t.m:quote(1,'buy',l.id,l.version));check(not t.m:quote(2,'buy',l.id,l.version));assert(t.m:confirm(1,q.token));check(not t.m:quote(2,'buy',l.id,l.version));check(t.amount('Eve','gold_001')==1000)
end)
test('expired reservation does not debit; disconnect releases',function()
 local t=scenario();local l=listed(t);t.m:open(1);t.m:open(2);local q=assert(t.m:quote(1,'buy',l.id,l.version));clock=clock+21;check(not t.m:confirm(1,q.token));check(t.amount('Bob','gold_001')==1000);local q2=assert(t.m:quote(2,'buy',l.id,l.version));t.m:close(2);check(t.m.locks[l.id]==nil)
end)
test('quest case blacklist and equipped item',function()
 local t=scenario();t.players.Alice[1].refId='QUEST_SWORD';t.m:open(0);t.m:snapshot(0,0,0);check(not t.m:quote(0,'sell',1,0,1,1,1));t.players.Alice[1].refId='iron_sword';t.players.Alice[1].equipped=true;t.m:snapshot(0,0,0);check(not t.m:quote(0,'sell',1,0,1,1,1))
end)
test('negative fractional NaN invalid price and amount',function()
 local t=scenario();t.m:open(0);t.m:snapshot(0,0,0)
 for _,n in ipairs({-1,0,.5,1000000001,math.huge})do check(not t.m:quote(0,'sell',1,0,1,n,1))end
 check(not t.m:quote(0,'sell',1,0,3,1,1));check(not t.m:quote(0,'sell',1,0,1,1,6))
end)
test('offline seller receives deferred payout once',function()
 local t=scenario();local l=listed(t);t.online.Alice=false;t.m:open(1);local q=assert(t.m:quote(1,'buy',l.id,l.version));local tx=assert(t.m:confirm(1,q.token));check(not tx.paid);check(t.amount('Alice','gold_001')==0);t.online.Alice=true;t.m:recover('Alice');t.m:recover('Alice');check(t.amount('Alice','gold_001')==250)
end)
test('WAL write failure stops before debit',function()
 local t=scenario();local l=listed(t);t.m:open(1);local q=assert(t.m:quote(1,'buy',l.id,l.version));t.fail(true);check(not pcall(t.m.confirm,t.m,1,q.token));check(t.amount('Bob','gold_001')==1000)
end)
test('restart after buyer saved before ledger completion',function()
 local t=scenario();local l=listed(t);t.m:open(1);local q=assert(t.m:quote(1,'buy',l.id,l.version));local real=t.env.apply
 t.env.apply=function(...)local ok=real(...);if ok then t.fail(true)end;return ok end
 check(not pcall(t.m.confirm,t.m,1,q.token));check(t.amount('Bob','gold_001')==750)
 t.fail(false);t.env.apply=real;local m=C.new(t.env,C.copy(t.disk()),{quest_sword=true},cfg);m:recover('Bob');m:recover('Alice');check(t.amount('Bob','gold_001')==750 and t.amount('Bob','iron_sword')==1 and t.amount('Alice','gold_001')==250)
end)
test('price version invalidation and insufficient money',function()
 local t=scenario();local l=listed(t);t.m:open(1);check(not t.m:quote(1,'buy',l.id,l.version+1));local q=assert(t.m:quote(1,'buy',l.id,l.version));t.players.Bob={};check(not t.m:confirm(1,q.token));check(l.status=='open')
end)
test('owner return preserves state and needs confirmation',function()
 local t=scenario();local l=listed(t);local q=assert(t.m:quote(0,'cancel',l.id,l.version));check(t.amount('Alice','iron_sword')==1);assert(t.m:confirm(0,q.token));check(t.amount('Alice','iron_sword')==2)
end)
test('large currency stacks are retained',function()
 local t=scenario();local l=listed(t);t.players.Bob={{refId='gold_001',count=91555730,charge=-1}};t.m:open(1);local v=t.m:snapshot(1,0,0);check(v.balances[1]==91555730);local q=assert(t.m:quote(1,'buy',l.id,l.version));assert(t.m:confirm(1,q.token));check(t.amount('Bob','gold_001')==91555480)
end)
test('new blacklist entry permits owner return but prevents buy',function()
 local t=scenario();local l=listed(t);t.m.blocked.iron_sword=true;t.m:open(1);check(#t.m:snapshot(1,0,0).market==0);check(not t.m:quote(1,'buy',l.id,l.version));check(#t.m:snapshot(0,0,0).market==1);local q=assert(t.m:quote(0,'cancel',l.id,l.version));assert(t.m:confirm(0,q.token));check(t.amount('Alice','iron_sword')==2)
end)
test('JSON float round-trip tolerance never merges distinct float32 charges',function()
 check(C.same({refId='a',enchantmentCharge=12.345678329467773,soul=-1},{refId='a',enchantmentCharge=12.345678329468,soul=''}))
 check(not C.same({refId='a',enchantmentCharge=12.345678329467773},{refId='a',enchantmentCharge=12.34567928314209}))
 check(not C.same({refId='a',charge=73},{refId='a',charge=74}))
end)
print('TOTAL '..tests)
