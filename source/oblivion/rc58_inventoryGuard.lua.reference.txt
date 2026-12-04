-- RC58 compatibility module. Only a requested world drop is checked.
-- This file registers no event handlers and contains no kick/ban policy.
local M = { Config = { mode = "drop-only" }, installed = true, __btwIntegratedGuard = true }
M.config = M.Config
function M.Resync(pid, force)
    local drop = rawget(_G, "BTWDropConfirm")
    return drop and drop.Resync(pid, force) or false
end
function M.GetCount(pid, refId)
    local p = Players and Players[pid]
    local total = 0
    for _, item in pairs(p and p.data and p.data.inventory or {}) do
        if type(item.refId) == "string" and item.refId:lower() == tostring(refId):lower() then
            total = total + (tonumber(item.count) or 0)
        end
    end
    return total
end
function M.Normalize() return true end
function M.AuthorizeServerAdd() return true end
return M
