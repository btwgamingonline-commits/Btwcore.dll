-- End-to-end server side of the dedicated wait/apply/ready/confirm protocol.
local root=assert(arg[1]);local argv=arg
arg={root..'/server/btwDropConfirm.lua','--fixture'}
local fresh=dofile(root..'/server/tests/integration48_test_drop_authority.lua');arg=argv
local count=0
local function test(label,fn)fn();count=count+1;print('PASS '..label)end
local function wire(e,text)return e.module._test.chat({validDefaultHandler=true,validCustomHandlers=true},1,text)end
local function total(e)local n=0;for _,x in pairs(e.cell.data.objectData)do n=n+x.count end;return n end
local function confirm(e,p)wire(e,'/btwodropconfirm '..p.sequence..' '..p.nonce)end
local function ready(e,p)wire(e,'/btwodropready '..p.sequence..' '..p.nonce)end

test('custom GUI transport starts WAITING with no stock message box or readiness',function()
 local e=fresh();assert(e:request(1,56));local p=e.module.pending[1]
 assert(p.phase=='waiting'and e.globals.btw_ob_dropready==0 and e.globals.btw_ob_dropqty==5)
 assert(e.globals.btw_ob_dropepoch==p.epoch and #e.boxes==0 and e.writes==0)
 confirm(e,p);assert(e.player.data.inventory[1].count==5 and total(e)==0 and e.writes==0)
end)
test('matching applied ACK; confirmed56/real5 drops5 once without chat',function()
 local e=fresh();e:request(1,56);local p=e.module.pending[1];ready(e,p)
 assert(p.phase=='confirm'and e.globals.btw_ob_dropready==p.nonce and #e.boxes==0)
 confirm(e,p);confirm(e,p);assert(#e.player.data.inventory==0 and total(e)==5 and e.broadcasts==1)
 for _,entry in ipairs(e.events)do assert(entry:sub(1,8)~='message:')end
end)
test('Cancel before count synchronization cannot be undone by late Ready/Confirm',function()
 local e=fresh();e:request(1,56);local p=e.module.pending[1]
 wire(e,'/btwodropcancel '..p.sequence);ready(e,p);confirm(e,p)
 assert(not e.module.pending[1]and e.writes==0 and total(e)==0 and e.player.data.inventory[1].count==5)
end)
test('live count decrease revokes the nonce and requires a fresh synchronization',function()
 local e=fresh();e:request(1,56);local p=e.module.pending[1];local old=p.nonce
 e.player.data.inventory[1].count=2;ready(e,p)
 assert(p.phase=='waiting'and p.nonce~=old and p.available==2 and p.quantity==2 and e.globals.btw_ob_dropready==0)
 wire(e,'/btwodropready 1 '..old);wire(e,'/btwodropconfirm 1 '..old)
 assert(e.writes==0 and total(e)==0);ready(e,p);confirm(e,p)
 assert(total(e)==2 and #e.player.data.inventory==0)
end)
test('live growth rechecks the count but never enlarges the initial authorized quantity',function()
 local e=fresh();e:request(1,56);local p=e.module.pending[1]
 e.player.data.inventory[1].count=8;ready(e,p)
 assert(p.phase=='waiting'and p.available==8 and p.quantity==5);ready(e,p);confirm(e,p)
 assert(e.player.data.inventory[1].count==3 and total(e)==5)
end)
test('waiting Status retransmits SET after cooldown, never enables a timeout confirmation',function()
 local e=fresh();e:request();local before=e.player.loads;e.now=5000
 wire(e,'/btwodropstatus 1');assert(e.player.loads==before+1)
 for _=1,20 do wire(e,'/btwodropstatus 1')end
 assert(e.player.loads==before+1 and e.globals.btw_ob_dropready==0 and e.writes==0 and #e.boxes==0)
end)
test('pre-debit storage retry completes from Status after one user confirmation',function()
 local e=fresh();e:request();local p=e.module.pending[1];ready(e,p)
 e.failPath='player/Tester.json';confirm(e,p)
 assert(p.authorized and p.lastError and e.player.data.inventory[1].count==5 and total(e)==0)
 e.failPath=nil;wire(e,'/btwodropstatus 1')
 assert(not e.module.pending[1]and #e.player.data.inventory==0 and total(e)==5 and e.broadcasts==1)
end)
test('journal recovery from Status cannot debit twice after a world write failure',function()
 local e=fresh();e:request();local p=e.module.pending[1];ready(e,p)
 e.failPath='cell/Balmora.json';confirm(e,p)
 assert(p.authorized and #e.player.data.inventory==0 and e.player.data.customVariables.btwOblivionDrop)
 e.failPath=nil;wire(e,'/btwodropstatus 1');wire(e,'/btwodropstatus 1')
 assert(total(e)==5 and #e.player.data.inventory==0 and e.broadcasts==1)
end)
test('arbitrarily late status probes without Confirm never create a world item',function()
 local e=fresh();e:request();local p=e.module.pending[1]
 for i=1,20 do e.now=i*60000;wire(e,'/btwodropstatus 1')end
 assert(p.phase=='waiting'and not p.authorized and e.writes==0 and total(e)==0)
 ready(e,p);for i=1,20 do wire(e,'/btwodropstatus 1')end
 assert(e.writes==0 and total(e)==0 and p.phase=='confirm')
end)
print('PASS '..count..' RC57 server custom GUI synchronization regressions')
