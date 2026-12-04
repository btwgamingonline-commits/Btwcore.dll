-- Main-thread event clock. One reusable native timer; indexed Lua heap removes
-- cancelled entries instead of accumulating native timers or stale callbacks.
local shared=rawget(_G,"BTWTimerCompat230")
if shared and shared.installed then
 local M={};local jobs,serial,count,started={},0,0,false
 function M.Cancel(key)
  local e=jobs[key];if e then jobs[key]=nil;count=count-1;shared.Cancel(e.id)end
 end
 function M.After(key,seconds,fn)
  assert(type(key)=='string'and type(fn)=='function'and type(seconds)=='number'and seconds==seconds and seconds>=0 and seconds<315360000)
  M.Cancel(key);serial=serial+1
  local e={token=serial,remaining=math.floor(seconds*1000)};jobs[key]=e;count=count+1
  local function arm()
   local delay=math.min(e.remaining,2147483647);e.remaining=e.remaining-delay
   e.id=shared.After(delay,function()
    if jobs[key]~=e then return end
    if e.remaining>0 then arm();return end
    jobs[key]=nil;count=count-1
    local ok,err=pcall(fn,e.token)
    if not ok then M.errors=(M.errors or 0)+1;M.lastError=tostring(err):sub(1,256)end
   end)
   if e.id<0 then jobs[key]=nil;count=count-1;return false end
   return true
  end
  if not arm()then return nil end
  return e.token
 end
 function M.Start()started=true;return true end
 function M.Tick()end -- shared adaptive dispatcher is the only clock
 function M.Stats()return count,nil,started end
 function M.Shutdown()
  for key in pairs(jobs)do M.Cancel(key)end;started=false
 end
 customEventHooks.registerHandler('OnServerPostInit',M.Start)
 customEventHooks.registerHandler('OnServerExit',M.Shutdown)
 return M
end
local M={};local heap,byKey={},{};local timer,started,serial;serial=0
local function swap(a,b)heap[a],heap[b]=heap[b],heap[a];heap[a].index=a;heap[b].index=b end
local function up(i)while i>1 do local p=math.floor(i/2);if heap[p].due<=heap[i].due then break end;swap(p,i);i=p end end
local function down(i)
 while true do local l=i*2;if l>#heap then return end;local r=l+1;local c=r<=#heap and heap[r].due<heap[l].due and r or l
  if heap[i].due<=heap[c].due then return end;swap(i,c);i=c
 end
end
local function remove(e)
 local i=e.index;byKey[e.key]=nil;local last=table.remove(heap)
 if last~=e then heap[i]=last;last.index=i;up(i);down(last.index)end
end
function M.Cancel(key)local e=byKey[key];if e then remove(e)end end
function M.After(key,seconds,fn)
 assert(type(key)=='string'and type(fn)=='function'and type(seconds)=='number'and seconds==seconds and seconds>=0 and seconds<315360000)
 M.Cancel(key);serial=serial+1
 local e={key=key,due=os.time()+seconds,fn=fn,token=serial,index=#heap+1};heap[e.index]=e;byKey[key]=e;up(e.index);return e.token
end
function M.Tick()
 local now=os.time();local budget=128
 while heap[1]and heap[1].due<=now and budget>0 do
  local e=heap[1];remove(e);budget=budget-1
  local ok,err=pcall(e.fn,e.token)
  if not ok then M.errors=(M.errors or 0)+1;M.lastError=tostring(err):sub(1,256)end
 end
end
function M.Start()
 if started then return true end
 timer=tes3mp.CreateTimer('BTWEventClock98Tick',1000)
 if type(timer)~='number'or timer<0 then timer=nil;return false end
 started=true;tes3mp.StartTimer(timer);return true
end
function BTWEventClock98Tick()
 M.Tick();if started then tes3mp.RestartTimer(timer,1000)end
end
function M.Stats()return #heap,timer,started end
function M.Shutdown()
 if timer~=nil and tes3mp.StopTimer then pcall(tes3mp.StopTimer,timer)end
 heap,byKey={},{};timer,started=nil,false
end
customEventHooks.registerHandler('OnServerPostInit',function()M.Start()end)
customEventHooks.registerHandler('OnServerExit',M.Shutdown)
return M
