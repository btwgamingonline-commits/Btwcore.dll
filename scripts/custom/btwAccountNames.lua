-- RC12.48: compatibility API; one NameGuard owns account binding/writes.
local guard = require("custom.btwNameGuard")
local M = {fold = require("custom.btwCasefold"), key = guard.key, validate = guard.validate,
    install = guard.install, refresh = guard.refresh}
function M.resolve(name)
    local file, err = guard.resolve(name)
    assert(not err, err)
    return file or (name .. ".json"), file ~= nil
end
return M
