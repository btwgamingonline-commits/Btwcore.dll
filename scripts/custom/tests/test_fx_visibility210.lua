local root=assert(arg[1]);local reference=arg[2]=='reference'
local now,handlers,timer,timers,packet,queue=1000,{},nil,0,{},{}
os.time=function()return now end
package.preload['custom.btwEventClock98']=function()
 return {After=function(_,_,cb)timer=cb;timers=timers+1 end,Cancel=function()timer=nil end}
end
customEventHooks={registerHandler=function(n,cb)handlers[n]=cb end}
Players={};local cells={[0]='A',[1]='B',[2]='C'}
LoadedCells={A={data={objectData={['2-4']={stats={healthCurrent=10}}}}}}
for pid in pairs(cells)do Players[pid]={data={spellsActive={}},cellsLoaded={},IsLoggedIn=function()return true end}end
tes3mp={GetCell=function(pid)return cells[pid]end,GetName=function(pid)return 'P'..pid end,
 ClearClientGlobals=function()packet={}end,AddClientGlobalInteger=function(n,v)packet[n]=v end,
 SendClientScriptGlobal=function(pid)queue[#queue+1]={pid=pid,n=packet.btw_fx101_count}end}
local fx=dofile(root..'/server/btwSkillFx101.lua')
for pid in pairs(Players)do handlers.OnPlayerAuthentified({},pid)end
queue={}
for _=1,100 do handlers.OnCellLoad({},1,'B')end
if reference then assert(#queue==100);print('REFERENCE 100 repeats emitted '..#queue..' packets');return end
assert(#queue==0);fx.CriticalActor('A','2-4');assert(#queue==1 and queue[1].pid==0)
Players[1].cellsLoaded={'A'};handlers.OnCellLoad({},1,'A')
assert(#queue==2 and queue[2].pid==1 and queue[2].n==1)
Players[1].cellsLoaded={};handlers.OnCellUnload({},1,'A')
assert(#queue==3 and queue[3].pid==1 and queue[3].n==0)
for _=1,80 do fx.CriticalActor('A','2-4')end
assert(timers==1 and #queue==3)
now=1002;timer();assert(queue[#queue].pid==0 and queue[#queue].n==0)
Players[0].data.spellsActive={btw_cast_1_26_i={{startTime=1002,effects={{duration=10}}}}}
fx.Player(0);Players[1].cellsLoaded={'A'};handlers.OnCellLoad({},1,'A');cells[0]='C';queue={};handlers.OnPlayerCellChange({},0)
local seen={};for _,row in ipairs(queue)do seen[row.pid]=row.n end
assert(seen[0]==1 and seen[1]==0 and seen[2]==1)
handlers.OnPlayerDisconnect({},0);Players[0].data.spellsActive={};queue={};handlers.OnPlayerAuthentified({},0)
assert(#queue==1 and queue[1].pid==0 and queue[1].n==0)
print('PASS 0 packets for 100 duplicate loads; observers entering, leaving, moving; one expiry callback under 80 updates; reconnect')
