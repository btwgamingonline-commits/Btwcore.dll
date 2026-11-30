-- Load through BTWQuest.install(), once at server startup. No timers or polling.
-- These are per-player progression/state-machine locals, not mechanical doors.
local data=require("custom.btwQuestSimpleProfile")
assert(data.version==7,"BTWQuest simple-script profile version mismatch")
local M={profile=data}
local function lower(s)return type(s)=="string"and(s:gsub("[A-Z]",string.lower))or""end
function M.configure(configuration)
    local personal={}
    for _,id in ipairs(data.scripts)do personal[lower(id)]=true end
    local keep={}
    for _,id in ipairs(configuration.synchronizedClientScriptIds or{})do
        if not personal[lower(id)]then keep[#keep+1]=id end
    end
    configuration.synchronizedClientScriptIds=keep
    return true
end
return M
