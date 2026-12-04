-- BTW230: compatible CoreScripts dispatcher with explicit runtime failure containment.
-- Ordinary validators retain their historical status semantics. Terminal BTW
-- denial and runtime failures cannot be undone by later callbacks.
local existing=package.loaded["customEventHooks"]
if type(existing)=="table" and existing.__btwStable230 then return existing end
local hooks={validators={},handlers={},__btwStable230=true}
local unpackArgs=table.unpack or unpack
local cleanup={OnPlayerDisconnect=true,OnCellUnload=true,OnServerExit=true}
local startup={OnServerInit=true,OnServerPostInit=true}
local errors,lastReport={},{}
local function logFailure(event,kind,callback)
    local where="callback"
    if debug and debug.getinfo and type(callback)=="function" then
        local ok,info=pcall(debug.getinfo,callback,"S")
        if ok and info then
            where=tostring(info.short_src or "?"):match("([^/\\]+)$") or "callback"
            where=where..":"..tostring(info.linedefined or 0)
        end
    end
    local key=event.." "..kind.." "..where
    errors[key]=(errors[key] or 0)+1
    local now=os.time()
    if not lastReport[key] or now<lastReport[key] or now-lastReport[key]>=60 then
        lastReport[key]=now
        if tes3mp and type(tes3mp.LogMessage)=="function" then
            pcall(tes3mp.LogMessage,3,"[BTW230 Lua] "..key.." failed; count="..errors[key])
        end
    end
end
function hooks.makeEventStatus(validDefaultHandler,validCustomHandlers)
    return {validDefaultHandler=validDefaultHandler,validCustomHandlers=validCustomHandlers}
end
function hooks.updateEventStatus(old,new)
    old=old or hooks.makeEventStatus(true,true)
    if new==nil and not old.btwSecurityBlocked and not old.btwRateLimited and not old.btwRuntimeFailed230 then return old end
    new=new or {}
    local result={}
    for _,field in ipairs({"validDefaultHandler","validCustomHandlers"}) do
        if new[field]~=nil then result[field]=new[field] else result[field]=old[field] end
    end
    for _,field in ipairs({"btwSecurityBlocked","btwRateLimited","btwRuntimeFailed230","btwCleanup230"}) do
        if old[field]==true or new[field]==true then result[field]=true end
    end
    if result.btwSecurityBlocked or result.btwRateLimited or
        (result.btwRuntimeFailed230 and not result.btwCleanup230) then
        result.validDefaultHandler=false;result.validCustomHandlers=false
    end
    return result
end
local function register(groups,event,callback)
    assert(type(event)=="string" and type(callback)=="function","Invalid custom event registration")
    local rows=groups[event] or {};groups[event]=rows
    for _,current in ipairs(rows) do if current==callback then return end end
    rows[#rows+1]=callback
end
function hooks.registerValidator(event,callback) register(hooks.validators,event,callback) end
function hooks.registerHandler(event,callback) register(hooks.handlers,event,callback) end
local function callbackSnapshot(rows)
    local result={}
    for _,callback in ipairs(rows or {}) do result[#result+1]=callback end
    return result
end
local function apply(event,kind,rows,eventStatus,args)
    if not rows then return eventStatus end
    args=args or {}
    local n=type(args.n)=="number" and args.n or #args
    for _,callback in ipairs(callbackSnapshot(rows)) do
        if not cleanup[event] and (eventStatus.btwSecurityBlocked or eventStatus.btwRateLimited or
            eventStatus.btwRuntimeFailed230) then break end
        local ok,new=pcall(callback,eventStatus,unpackArgs(args,1,n))
        if not ok or (kind=="validator" and new~=nil and type(new)~="table") then
            logFailure(event,kind,callback)
            if startup[event] then
                -- A failed mandatory initialization must not announce an
                -- apparently ready and only partially initialized server.
                if tes3mp and type(tes3mp.StopServer)=="function" then pcall(tes3mp.StopServer,1) end
                error("BTW initialization callback failed: "..event,0)
            end
            if cleanup[event] then
                eventStatus=hooks.updateEventStatus(eventStatus,{btwRuntimeFailed230=true,btwCleanup230=true})
            else
                eventStatus=hooks.updateEventStatus(eventStatus,{validDefaultHandler=false,validCustomHandlers=false,btwRuntimeFailed230=true})
                break
            end
        else
            -- Some older handlers return a success boolean from their
            -- helper. It is not an event-status override.
            eventStatus=hooks.updateEventStatus(eventStatus,type(new)=="table" and new or nil)
        end
    end
    return eventStatus
end
function hooks.triggerValidators(event,args)
    return apply(event,"validator",hooks.validators[event],hooks.makeEventStatus(true,true),args)
end
function hooks.triggerHandlers(event,eventStatus,args)
    return apply(event,"handler",hooks.handlers[event],eventStatus or hooks.makeEventStatus(true,true),args)
end
function hooks.runtimeErrors230() local copy={};for k,v in pairs(errors) do copy[k]=v end;return copy end
-- Both historically shipped paths must refer to the same handler table.
package.loaded["customEventHooks"]=hooks
package.loaded["custom.customEventHooks"]=hooks
return hooks
