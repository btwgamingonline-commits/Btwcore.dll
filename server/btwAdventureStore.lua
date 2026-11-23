-- RC74: ordinary verified current-account save. No alternate account
-- files, startup promotion or Player constructor/LoadFromDrive replacement.
local accountStore=require("custom.btwQuestStore")
local M={}
local function generation(data)
    local c=type(data)=="table"and data.customVariables
    local s=type(c)=="table"and c.btwAdventures
    if s==nil then return 0 end
    return type(s)=="table"and type(s.generation)=="number"and s.generation or -1
end
function M.commit(p,candidate)
    if not p or type(candidate)~="table"or type(candidate.inventory)~="table"
        or type(candidate.customVariables)~="table"or not accountStore.same(p.data.login,candidate.login)then
        return false,"account identity"
    end
    local before,after=generation(p.data),generation(candidate)
    if before<0 or after~=before+1 or after>2147483647 then return false,"generation"end
    if not accountStore.saveAccount(p,candidate)then return false,"account save"end
    return true,candidate
end
M.generation=generation
return M
