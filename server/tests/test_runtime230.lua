local root=assert(arg[1])
local scripts=root..'/scripts/'
local raw,elapsed,due=4294967200,0,nil
local nativeCreates,nativeRestarts,nativeStops,logs,stopServer=0,0,0,0,0
local MOD=4294967296
local function noop()end
tes3mp={
 GetMillisecondsSinceServerStart=function()return raw end,
 CreateTimer=function(name,ms)assert(name=='BTWTimerDispatcher230'and ms==1);nativeCreates=nativeCreates+1;return 0 end,
 CreateTimerEx=function()error('unexpected native creation')end,
 StartTimer=function()error('unexpected native StartTimer')end,
 RestartTimer=function(id,ms)assert(id==0 and ms>=1);nativeRestarts=nativeRestarts+1;due=elapsed+ms end,
 StopTimer=function(id)assert(id==0);nativeStops=nativeStops+1;due=nil end,
 FreeTimer=function()error('unexpected native free')end,
 IsTimerElapsed=function()return due==nil end,
 LogMessage=function()logs=logs+1 end,StopServer=function(code)assert(code==1);stopServer=stopServer+1 end,
}
local function advance(ms)
 elapsed=elapsed+ms;raw=(raw+ms)%MOD
 if due and due<=elapsed then due=nil;BTWTimerDispatcher230()end
end
customEventHooks=dofile(scripts..'customEventHooks.lua')
local h=customEventHooks
assert(dofile(scripts..'custom/customEventHooks.lua')==h)
local n=0
local function increment()n=n+1;return true end
h.registerHandler('ordinary',increment);h.registerHandler('ordinary',increment)
h.registerValidator('ordinary',function()return h.makeEventStatus(false,false)end)
h.registerValidator('ordinary',function()return h.makeEventStatus(true,true)end)
local status=h.triggerValidators('ordinary',{})
assert(status.validDefaultHandler and status.validCustomHandlers)
h.triggerHandlers('ordinary',status,{})
assert(n==1 and #h.handlers.ordinary==1)
h.registerValidator('failure',function()error('local optional validator error')end)
h.registerValidator('failure',increment);h.registerHandler('failure',increment)
status=h.triggerValidators('failure',{})
assert(status.btwRuntimeFailed230 and not status.validDefaultHandler and not status.validCustomHandlers)
h.triggerHandlers('failure',status,{});assert(n==1)
h.registerHandler('OnPlayerDisconnect',function()error('local cleanup error')end)
h.registerHandler('OnPlayerDisconnect',increment)
status=h.triggerHandlers('OnPlayerDisconnect',h.makeEventStatus(true,true),{})
assert(n==2 and status.btwRuntimeFailed230 and status.validDefaultHandler)
h.registerValidator('terminal',function()return {btwSecurityBlocked=true}end)
h.registerValidator('terminal',increment)
status=h.triggerValidators('terminal',{});h.triggerHandlers('terminal',status,{})
assert(n==2 and status.btwSecurityBlocked and not status.validDefaultHandler)
h.registerHandler('OnServerInit',function()error('local mandatory initialization error')end)
assert(not pcall(h.triggerHandlers,'OnServerInit',h.makeEventStatus(true,true),{}) and stopServer==1)
-- Production dispatcher wrapping one mutable, pre-existing TES3MP table.
local runtime=dofile(scripts..'custom/btwTimerCompat230.lua')
assert(runtime.Install()and runtime.Install()and nativeCreates==1 and due==nil)
local fired=0
_G.Name230=function(s,v,b)assert(s=='hello'and v==42 and b);fired=fired+1 end
local id=tes3mp.CreateTimerEx('Name230',120,'sib','hello',42,true)
assert(id>0 and tes3mp.IsTimerElapsed(id))
tes3mp.StartTimer(id);assert(not tes3mp.IsTimerElapsed(id))
advance(119);assert(fired==0);advance(1);assert(fired==1 and raw<1000 and tes3mp.IsTimerElapsed(id))
tes3mp.RestartTimer(id,100);tes3mp.StopTimer(id);advance(500);assert(fired==1 and due==nil)
tes3mp.StartTimer(id);advance(100);assert(fired==2);tes3mp.FreeTimer(id)
assert(runtime.Stats().retained==0)
local first=runtime.After(10,function()fired=fired+1 end)
runtime.Cancel(first);advance(100);assert(fired==2)
local failed=runtime.After(1,function()error('local optional timer error')end)
assert(failed>=0);runtime.After(1,function()fired=fired+1 end);advance(1)
assert(fired==3 and runtime.Stats().errors==1 and runtime.Stats().retained==0)
local again=0
local repeated=tes3mp.CreateTimer('Repeat230',0)
function Repeat230()again=again+1;if again<3 then tes3mp.RestartTimer(repeated,0)else tes3mp.FreeTimer(repeated)end end
tes3mp.StartTimer(repeated)
advance(1);assert(again==1);advance(1);assert(again==2);advance(1);assert(again==3)
local ones=0;_G.One230=function(k)assert(k==7);ones=ones+1 end
for i=1,2000 do assert(runtime.Once('One230',1,'i',7)>=0)end
assert(runtime.Stats().active==2000)
advance(1);assert(ones==128)
for i=1,16 do advance(1)end
assert(ones==2000 and runtime.Stats().active==0 and runtime.Stats().retained==0 and due==nil)
assert(nativeCreates==1)
local clock=dofile(scripts..'custom/btwEventClock98.lua')
clock.Start();local done=0
clock.After('job',1,function()error('replaced keyed timer ran')end)
clock.After('job',2,function()done=done+1 end)
advance(1000);assert(done==0);advance(1000);assert(done==1 and clock.Stats()==0)
clock.After('cancelled',1,function()error('cancelled keyed timer ran')end)
clock.Cancel('cancelled');advance(1000);assert(clock.Stats()==0 and nativeCreates==1)
-- Ensure one authority owner is responsible for healthy NPC cells.
local authority=1;local repairs=0
config={};LoadedCells={room={GetAuthority=function()return authority end}}
logicHandler={IsCellAuthorityValid=function(_,pid)return pid==1 end,
 ReassignCellAuthority=function()repairs=repairs+1;authority=1;return authority end}
local sync=dofile(scripts..'custom/btwSyncManager.lua')
sync.Initialize();assert(sync.mode=='event'and sync.timerId==nil and sync.Rebalance()==0)
authority=2;assert(sync.Rebalance()==1 and repairs==1 and sync.Rebalance()==0)
runtime.Shutdown();advance(1000);assert(nativeCreates==1 and runtime.Stats().retained==0 and logs>=3)
print('PASS BTW230: hook containment, timer lifecycle, 2000 one-shots, 128 budget, wraparound, shared event clock and sticky authority')
