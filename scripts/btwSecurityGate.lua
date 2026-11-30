-- CoreScripts 0.8.1 drops unknown status fields during validator merges and
-- runs custom handlers even when validCustomHandlers=false. Preserve only our
-- explicit terminal security decision; ordinary event semantics are retained.
local hooks = customEventHooks
if hooks.__btwSecurityGate then return hooks end
local merge, handlers = hooks.updateEventStatus, hooks.triggerHandlers
assert(type(merge) == "function" and type(handlers) == "function", "BTW security requires CoreScripts customEventHooks")
hooks.updateEventStatus = function(old, new)
    local result = merge(old, new)
    if (old and old.btwSecurityBlocked) or (new and new.btwSecurityBlocked) then
        result.validDefaultHandler, result.validCustomHandlers, result.btwSecurityBlocked = false, false, true
    end
    return result
end
hooks.triggerHandlers = function(event, status, args)
    if status and status.btwSecurityBlocked then return status end
    return handlers(event, status, args)
end
hooks.__btwSecurityGate = true
return hooks
