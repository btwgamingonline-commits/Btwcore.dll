-- BTW 230: server-thread timer compatibility for the existing TES3MP host.
-- One original native timer, indexed heap, no native allocation/free inside
-- gameplay callbacks. The original API and 32-bit server elapsed clock stay.
local prior=rawget(_G,"BTWTimerCompat230")
if prior then return prior end
local M={installed=false,errors=0,wakeups=0}
_G.BTWTimerCompat230=M
local BASE,MAXID,MAXENTRIES,MAXMS,MOD=1073741824,2147483646,65536,2147483647,4294967296
local entries,heap,native={}, {}, {}
local nextId,count=BASE,0
local dispatcher,armedDue,armed,dispatching,closed
local lastRaw,extended,cutoff= nil,0,nil
local lastReport={}
local unpackArgs=table.unpack or unpack
local function number(v,lo,hi,integral)
    return type(v)=="number" and v==v and v>=lo and v<=hi and
        (not integral or v==math.floor(v))
end
local function report(kind,name)
    local key=kind..":"..tostring(name or ""):sub(1,120)
    local t=os.time()
    if lastReport[key] and t-lastReport[key]<60 and t>=lastReport[key] then return end
    lastReport[key]=t
    local api=rawget(_G,"tes3mp")
    if api and type(api.LogMessage)=="function" then
        pcall(api.LogMessage,3,"[BTW230 timer] "..key)
    end
end
local function clock()
    local ok,raw=pcall(native.clock)
    if not ok or not number(raw,0,MOD-1,true) then return nil end
    if not lastRaw then lastRaw=raw;return extended end
    local delta=(raw-lastRaw)%MOD
    -- Old custom hosts may step backwards after a wall-clock correction.
    -- Preserve monotonic elapsed time, including ordinary uint32 rollover.
    if delta<MOD/2 then extended=extended+delta end
    lastRaw=raw
    return extended
end
local function less(a,b)
    return a.due<b.due or (a.due==b.due and a.id<b.id)
end
local function swap(i,j)
    heap[i],heap[j]=heap[j],heap[i];heap[i].index=i;heap[j].index=j
end
local function up(i)
    while i>1 do local p=math.floor(i/2)
        if not less(heap[i],heap[p]) then break end
        swap(i,p);i=p
    end
end
local function down(i)
    while i*2<=#heap do
        local j=i*2
        if j<#heap and less(heap[j+1],heap[j]) then j=j+1 end
        if not less(heap[j],heap[i]) then break end
        swap(i,j);i=j
    end
end
local function remove(entry)
    if not entry.index then return end
    local i=entry.index;local last=table.remove(heap);entry.index=nil
    if last~=entry then heap[i]=last;last.index=i;up(i);down(last.index) end
end
local function forget(entry)
    remove(entry)
    if entries[entry.id]==entry then entries[entry.id]=nil;count=count-1 end
end
local function arm()
    if not M.installed or closed or dispatching then return end
    local first=heap[1]
    if not first then
        if armed then pcall(native.StopTimer,dispatcher) end
        armed,armedDue=false,nil;return
    end
    if armed and armedDue and armedDue<=first.due then return end
    local now=clock()
    local delay=now and math.max(1,math.min(MAXMS,math.ceil(first.due-now))) or 100
    local ok,result=pcall(native.RestartTimer,dispatcher,delay)
    if not ok or result==false then
        armed,armedDue=false,nil;report("dispatcher restart failed");return
    end
    armed,armedDue=true,now and now+delay or nil
end
local function schedule(entry,ms)
    if closed or not entry or not number(ms,0,MAXMS,false) then return false end
    local now=clock();if not now then report("server clock unavailable");return false end
    remove(entry);entry.interval=math.floor(ms)
    entry.due=now+entry.interval
    -- A timer restarted with 0 inside a callback belongs to the next turn.
    if dispatching and entry.due<=cutoff then entry.due=cutoff+1 end
    entry.index=#heap+1;heap[entry.index]=entry;up(entry.index)
    arm();return true
end
local function create(callback,interval,values,n,oneShot)
    if closed or count>=MAXENTRIES or nextId>MAXID or
        not number(interval,0,MAXMS,false) then report("timer allocation refused");return -1 end
    if type(callback)~="function" and (type(callback)~="string" or #callback==0 or #callback>256 or
        callback:find("%z")) then return -1 end
    local id=nextId;nextId=nextId+1
    entries[id]={id=id,callback=callback,interval=math.floor(interval),args=values,n=n,oneShot=oneShot}
    count=count+1;return id
end
local function virtualId(id)
    return number(id,BASE,MAXID,true)
end
local function nativeId(id)
    return number(id,0,BASE-1,true) and id~=dispatcher
end
local function createEx(callback,ms,types,...)
    local n=select("#",...)
    if type(types)~="string" or #types~=n or n>64 then return -1 end
    local values={...}
    for i=1,n do
        local tag=types:sub(i,i);local v=values[i]
        local ok=tag=="i" and number(v,0,MOD-1,true) or
            tag=="q" and number(v,-2147483648,2147483647,true) or
            tag=="f" and number(v,-1.7976931348623157e308,1.7976931348623157e308,false) or
            tag=="s" and type(v)=="string" or tag=="b" and type(v)=="boolean"
        if not ok then return -1 end
    end
    return create(callback,ms,values,n,false)
end
function M.After(ms,fn,...)
    if not M.installed or type(fn)~="function" then return -1 end
    local id=create(fn,ms,{...},select("#",...),true)
    if id<0 then return id end
    if not schedule(entries[id],ms) then forget(entries[id]);return -1 end
    return id
end
function M.Cancel(id)
    if virtualId(id) and entries[id] then forget(entries[id]);arm() end
end
-- Explicit one-shot for modules that do not retain a timer ID. Ordinary
-- CreateTimer remains restartable after it elapses, as in CoreScripts.
function M.Once(callback,ms,types,...)
    if not M.installed then return -1 end
    local id=createEx(callback,ms,types,...)
    if id<0 then return id end
    entries[id].oneShot=true
    if not schedule(entries[id],ms) then forget(entries[id]);return -1 end
    return id
end
function M.Retire(id)
    if virtualId(id) then M.Cancel(id);return end
    -- Compatibility with a timer that predates installation. Stopping it is
    -- safe on the old host; do not recycle a native slot mid-callback.
    if number(id,0,BASE-1,true) and id~=dispatcher and tes3mp and tes3mp.StopTimer then
        pcall(tes3mp.StopTimer,id)
    end
end
function BTWTimerDispatcher230()
    if not M.installed or closed or dispatching then return end
    M.wakeups=M.wakeups+1;armed,armedDue=false,nil
    cutoff=clock()
    if not cutoff then arm();return end
    dispatching=true
    local budget=128
    while heap[1] and heap[1].due<=cutoff and budget>0 do
        local entry=heap[1];remove(entry);budget=budget-1
        local fn=type(entry.callback)=="function" and entry.callback or rawget(_G,entry.callback)
        local ok=type(fn)=="function" and pcall(fn,unpackArgs(entry.args,1,entry.n))
        if not ok then
            M.errors=M.errors+1
            remove(entry)
            report("callback stopped",type(entry.callback)=="string" and entry.callback or "deferred task")
        end
        if entry.oneShot then forget(entry) end
    end
    dispatching=false;cutoff=nil;arm()
end
function M.Install()
    if M.installed then return not closed end
    if config and config.btwTimerCompat230==false then return false end
    local api=rawget(_G,"tes3mp")
    for _,name in ipairs({"CreateTimer","CreateTimerEx","StartTimer","RestartTimer","StopTimer","FreeTimer","IsTimerElapsed"}) do
        if type(api and api[name])~="function" then report("native API missing",name);return false end
        native[name]=api[name]
    end
    native.clock=api.GetMillisecondsSinceServerStart
    if type(native.clock)~="function" or clock()==nil then report("server clock unavailable");return false end
    -- This is the only new native timer. It is created during loading, not
    -- from a gameplay timer iteration; its ID is never recycled.
    local ok,id=pcall(native.CreateTimer,"BTWTimerDispatcher230",1)
    if not ok or not number(id,0,BASE-1,true) then report("dispatcher allocation failed");return false end
    dispatcher=id;M.installed=true;closed=false
    api.CreateTimer=function(callback,ms) return create(callback,ms,{},0,false) end
    api.CreateTimerEx=createEx
    api.StartTimer=function(timer)
        if virtualId(timer) then local e=entries[timer];if e then schedule(e,e.interval) end
        elseif nativeId(timer) then return native.StartTimer(timer) end
    end
    api.RestartTimer=function(timer,ms)
        if virtualId(timer) then schedule(entries[timer],ms)
        elseif nativeId(timer) and number(ms,0,MAXMS,false) then return native.RestartTimer(timer,ms) end
    end
    api.StopTimer=function(timer)
        if virtualId(timer) then local e=entries[timer];if e then remove(e);arm() end
        elseif nativeId(timer) then return native.StopTimer(timer) end
    end
    api.FreeTimer=function(timer)
        if virtualId(timer) then M.Cancel(timer)
        elseif nativeId(timer) then return native.FreeTimer(timer) end
    end
    api.IsTimerElapsed=function(timer)
        if virtualId(timer) then local e=entries[timer];return e~=nil and e.index==nil end
        if nativeId(timer) then return native.IsTimerElapsed(timer) end
        return false
    end
    if customEventHooks and customEventHooks.registerHandler then
        customEventHooks.registerHandler("OnServerExit",M.Shutdown)
    end
    return true
end
function M.Shutdown()
    if closed or not M.installed then return end
    closed=true
    pcall(native.StopTimer,dispatcher)
    entries,heap={},{};count=0;armed,armedDue=false,nil
end
function M.Stats()
    return {installed=M.installed,active=#heap,retained=count,errors=M.errors,wakeups=M.wakeups}
end
return M
