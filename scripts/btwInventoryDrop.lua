-- RC92: this module emits no runtime diagnostics.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
-- RC59: single inventory entry. No login inventory scanner, strikes or bans.
local drop = require("custom.btwDropConfirm")
local authority = {config={mode="drop-only"},__btwIntegratedGuard=true}
authority.Config=authority.config
BTWInventoryAuthority=authority
function authority.Resync(pid,force) return drop.Resync(pid,force) end
function authority.GetCount(pid,refId)
 local p=Players and Players[pid];local count=0
 for _,item in pairs(p and p.data and p.data.inventory or {}) do
  if type(item.refId)=="string" and item.refId:lower()==tostring(refId):lower() then count=count+(tonumber(item.count) or 0) end
 end
 return count
end
function authority.Normalize() return true end
function authority.AuthorizeServerAdd() return true end
function authority.DisableLegacyCallbacks()
    if not debug or not debug.getinfo then return 0 end
    local removed = 0
    for _, registry in ipairs({customEventHooks.validators or {}, customEventHooks.handlers or {}}) do
        for _, rows in pairs(registry) do
            if type(rows) == "table" then
                for i = #rows, 1, -1 do
                    local info = type(rows[i]) == "function" and debug.getinfo(rows[i], "S")
                    local path = info and tostring(info.source):gsub("\\", "/"):lower() or ""
                    if path:match("/inventoryguard%.lua$") or path:match("/btwinventoryauthority%.lua$") then
                        table.remove(rows, i); removed = removed + 1
                    end
                end
            end
        end
    end
    if removed > 0 and tes3mp.LogMessage then
        tes3mp.LogMessage(2, "[BTWDrop59] Removed " .. removed .. " legacy inventory callbacks; drop-only checks active.")
    end
    return removed
end
authority.DisableLegacyCallbacks()
drop.InstallFirstValidators()
customEventHooks.registerHandler("OnServerPostInit", function() authority.DisableLegacyCallbacks() end)
return authority
