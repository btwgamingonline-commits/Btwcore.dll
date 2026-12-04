-- BTW NameGuard 1.1, TES3MP 0.8.1 CoreScripts JSON backend.
-- Load LAST in customScripts.lua (after BTWAccountNames).
-- HTTP availability is only UX. This code controls account selection and writes.
local fold = require("custom.btwNameGuardCasefold")
local M = { version = 0x00010101 }
BTWNameGuard = M
local index, conflicts, created, locks = {}, {}, {}, {}
local snapshotAt, loadedAt, fresh = 0, -1, false
local revision
local bound = setmetatable({}, { __mode = "k" })
local originalLookup = tes3mp.GetCaseInsensitiveFilename
local dir = tostring(config.dataPath or "."):gsub("[/\\]+$", "") .. "/player/"
local function pathkey(s) return tostring(s):gsub("\\", "/"):gsub("/+", "/"):gsub("/$", ""):lower() end
local function basename(s)
    return type(s) == "string" and #s > 5 and #s <= 255 and not s:find("[/\\%z]")
        and s:sub(-5):lower() == ".json" and s:sub(1, 1) ~= "."
end
local function canonical(s)
    if type(s) ~= "string" or s == "" or #s > 240 or s:find("[/\\%z]") then return nil end
    local ok, k = pcall(fold, s:gsub("^ +", ""):gsub(" +$", ""))
    return ok and k or nil
end
M.key = canonical
local function valid(s)
    if type(s) ~= "string" or s == "" or s:sub(1,1) == " " or s:sub(-1) == " " then return false end
    local i, n = 1, 0
    while i <= #s do
        local a, b = s:byte(i, i+1)
        if (a >= 65 and a <= 90) or (a >= 97 and a <= 122) or (a >= 48 and a <= 57)
            or a == 32 or a == 95 or a == 39 or a == 45 then i = i+1
        elseif (a == 208 and b and ((b >= 144 and b <= 191) or b == 129))
            or (a == 209 and b and ((b >= 128 and b <= 143) or b == 145)) then i = i+2
        else return false end
        n = n+1
        if n > 31 then return false end
    end
    local k = canonical(s)
    return k and not (k == "con" or k == "prn" or k == "aux" or k == "nul"
        or k:match("^com[1-9]$") or k:match("^lpt[1-9]$"))
end
M.valid = valid
local function refresh()
    local now = os.time()
    if loadedAt ~= now then
        loadedAt, fresh, snapshotAt = now, false, 0
        local statusOk, state = pcall(jsonInterface.load, "custom/nameguard/status.json")
        if not statusOk or type(state) ~= "table" or state.version ~= 1 or type(state.updated) ~= "number"
            or type(state.revision) ~= "string" or #state.revision ~= 32 then return false end
        if state.revision == revision then
            snapshotAt = state.updated
            fresh = now-snapshotAt >= -1 and now-snapshotAt <= 3
            return fresh
        end
        local ok, doc = pcall(jsonInterface.load, "custom/nameguard/index.json")
        if ok and type(doc) == "table" and doc.version == 1 and doc.revision == state.revision
            and type(doc.entries) == "table" and type(doc.conflicts) == "table" then
            local clean, bad, count, good = {}, {}, 0, true
            for k, file in pairs(doc.entries) do
                count = count+1
                if count > 100000 or not basename(file) or canonical(file:sub(1,-6)) ~= k then good = false; break end
                clean[k] = file
            end
            for k, value in pairs(doc.conflicts) do
                if type(k) ~= "string" or value ~= true then good = false; break end
                bad[k] = true
            end
            if good then index, conflicts, snapshotAt, revision = clean, bad, state.updated, state.revision end
        end
    end
    fresh = snapshotAt > 0 and now-snapshotAt >= -1 and now-snapshotAt <= 3
    return fresh
end
local function exists(file)
    local lib = jsonInterface.ioLibrary or io
    if not lib or not lib.open then return nil end
    local ok, f = pcall(lib.open, dir .. file, "rb")
    if ok and f then pcall(f.close, f); return true end
    return false -- A missing file alone NEVER authorizes creation: fresh index required too.
end
local function resolve(name)
    refresh()
    local k = canonical(name)
    if not k then return nil, "Некорректное имя." end
    if conflicts[k] then return nil, "Есть конфликт файлов этого имени. Обратитесь к администратору." end
    local file = created[k] or index[k]
    if file then return file, nil, k end
    -- Use canonical name lookup only. Never restore or promote account backups.
    -- A direct UTF-8 io2 open catches a new alias before the next index refresh.
    local ok, native = pcall(originalLookup, dir, name .. ".json")
    if ok and basename(native) then
        if canonical(native:sub(1,-6)) ~= k then return nil, "Имя файла не соответствует запрошенному персонажу." end
        return native, nil, k
    end
    if exists(name .. ".json") then return name .. ".json", nil, k end
    return nil, nil, k
end
M.resolve = resolve
tes3mp.GetCaseInsensitiveFilename = function(directory, file)
    if pathkey(directory) == pathkey(dir) and basename(file) then
        local result, err = resolve(file:sub(1,-6))
        if result then return result end
        if err then return "invalid" end
    end
    return originalLookup(directory, file)
end
local function reject(player, reason)
    if not player then return false end
    player._btwNameGuardRejected = true
    player.loggedIn = false
    if player.pid ~= nil then
        if tes3mp.SendMessage then tes3mp.SendMessage(player.pid, "[NameGuard] " .. reason .. "\n", false) end
        if tes3mp.Kick then tes3mp.Kick(player.pid) end
    end
    return false
end
local function available(player, reserve)
    if not player or player._btwNameGuardRejected or not valid(player.accountName) then return false, "Недопустимое новое имя." end
    local file, err, k = resolve(player.accountName)
    if err then return false, err end
    if file then return false, "Имя занято. Используйте вход в существующий аккаунт." end
    if not fresh then return false, "Проверка имён сервера недоступна. Создание аккаунта отложено." end
    if locks[k] and locks[k] ~= player then return false, "Имя уже регистрируется другим игроком." end
    if reserve then locks[k] = player end
    return true, nil, k
end
local function bindExisting(player, file, k)
    -- The actual filename is the identity, including its stored spelling.
    player.accountFile, player.accountName, player.name, player.hasAccount = file, file:sub(1,-6), file:sub(1,-6), true
    bound[player] = {key=k, file=file, pending=false, offline=player.pid == nil}
end
local function duplicate(player, k)
    for pid, other in pairs(Players or {}) do
        if other ~= player and pid ~= player.pid and not other._btwNameGuardRejected
            and canonical(other.accountName) == k then return true end
    end
    return false
end
local function release(pid)
    local p = Players and Players[pid]
    for k, owner in pairs(locks) do if owner == p or owner.pid == pid then locks[k] = nil end end
    if p then bound[p] = nil end
end
function M.install()
    if M.installed then return true end
    if not Player or not Player.Register or not Player.CreateAccount then return false end
    if config.databaseType and config.databaseType ~= "json" then error("BTWNameGuard requires JSON accounts") end
    local register, create, initialize, finish = Player.Register, Player.CreateAccount, Player.__init, Player.FinishLogin
    if initialize then Player.__init = function(self, pid, name, ...)
        initialize(self, pid, name, ...)
        -- Offline moderation also constructs Player(nil, name). Bind its reads
        -- to the canonical file; it cannot register a network character.
        if pid == nil then
            local file, err, k = resolve(self.accountName)
            if file and not err then bindExisting(self, file, k) end
        end
    end end
    Player.Register = function(self, ...)
        local old = bound[self]
        if not old or not old.pending or self.pid == nil then return reject(self, "Для этого имени требуется вход с паролем.") end
        local ok, err, k = available(self, true)
        if not ok then return reject(self, err) end
        self.accountFile = self.accountName .. ".json"
        bound[self] = { key = k, file = self.accountFile, pending = true, registered = true, authenticated = true }
        return register(self, ...)
    end
    Player.CreateAccount = function(self, ...)
        local state = bound[self]
        local ok, err, k = available(self, false)
        if not ok or not state or not state.pending or not state.registered or state.key ~= k or locks[k] ~= self
            or self.accountFile ~= state.file then
            return reject(self, err or "Нет разрешённой регистрации этого имени.")
        end
        -- This call is synchronous on the one Lua server thread. Retain the
        -- reservation through all chargen; release only after confirmed write.
        local result = create(self, ...)
        if self.hasAccount then
            created[k], state.pending, locks[k] = self.accountFile, false, nil
        end
        return result
    end
    for _, method in ipairs({"SaveToDrive", "QuicksaveToDrive", "LoadFromDrive"}) do
        local method = method -- Each wrapper owns its method on Lua 5.1 too.
        local previous = Player[method]
        if previous then
            Player[method] = function(self, ...)
                local state = bound[self]
                if self._btwNameGuardRejected or not state or state.pending
                    or state.file ~= self.accountFile or state.file:sub(1,-6) ~= self.accountName
                    or (method ~= "LoadFromDrive" and not state.offline and not state.authenticated) then
                    return reject(self, "Запрещена смена файла аккаунта в текущей сессии.")
                end
                if method == "LoadFromDrive" then
                    -- Vanilla LoadFromDrive calls StopServer on a nil JSON.
                    -- An absent/corrupt account must reject this login only.
                    local ok, document = pcall(jsonInterface.load, "player/" .. state.file)
                    if not ok or type(document) ~= "table" or type(document.login) ~= "table" then
                        return reject(self, "Не удалось прочитать существующего персонажа. Обратитесь к администратору.")
                    end
                    local previousDocument=self.data
                    self.data = document
                    local migrated=pcall(function()
                        if tableHelper and tableHelper.fixNumericalKeys then tableHelper.fixNumericalKeys(self.data) end
                        if document.login.password ~= nil and document.login.passwordHash == nil then self:ConvertPlaintextPassword() end
                    end)
                    if not migrated then
                        self.data=previousDocument;self._btwLoadFailed230=true
                        return reject(self,"Не удалось прочитать существующего персонажа. Обратитесь к администратору.")
                    end
                    self._btwLoadFailed230=nil
                    state.loaded = true
                    return true
                end
                return previous(self, ...)
            end
        end
    end
    if finish then Player.FinishLogin = function(self, ...)
        local state = bound[self]
        -- FinishLogin is a TRUSTED server entry, also used by the server's
        -- known-IP autologin. A password-GUI-only flag must not veto it.
        -- CoreScripts still verifies manual GUI passwords; the autologin
        -- script retains its own authentication policy. NameGuard owns only
        -- canonical account identity, writes and duplicate-session exclusion.
        if not state or state.pending or duplicate(self, state.key)
            or state.file ~= self.accountFile or state.file:sub(1,-6) ~= self.accountName then
            return reject(self, "Неверная привязка персонажа или персонаж уже подключён.")
        end
        if not state.loaded and not state.registered then
            local ok, result = pcall(self.LoadFromDrive, self)
            if not ok or result == false or not state.loaded then return false end
        end
        state.passwordVerified, state.authenticated = false, true
        return finish(self, ...)
    end end
    M.installed = true
    return true
end
local function deny(player, reason)
    reject(player, reason)
    local result = customEventHooks.makeEventStatus(false, false)
    result.btwSecurityBlocked = true
    return result
end
local function swallow()
    local result = customEventHooks.makeEventStatus(false, false)
    result.btwSecurityBlocked = true
    return result
end
customEventHooks.registerValidator("OnPlayerConnect", function(status, pid)
    if not status.validDefaultHandler then return status end
    local p = Players[pid]
    if not p or not M.install() then return deny(p, "Защита имён не установлена.") end
    -- CoreScripts truncates names to 35 BYTES before constructing Player.
    -- Recover the complete UTF-8 network name before selecting any account.
    if tes3mp.GetName then
        local raw = tes3mp.GetName(pid)
        if type(raw) == "string" and raw ~= "" then p.accountName = raw end
    end
    local file, err, k = resolve(p.accountName)
    if err or not k then return deny(p, err or "Недопустимое имя.") end
    if duplicate(p, k) then return deny(p, "Этот персонаж уже подключён. Повторный вход запрещён.") end
    if file then
        bindExisting(p, file, k)
    else
        local ok, why = available(p, true)
        if not ok then return deny(p, why) end
        p.accountFile, p.hasAccount = p.accountName .. ".json", false
        bound[p] = {key = k, file = p.accountFile, pending = true}
    end
    return status
end)
customEventHooks.registerValidator("OnGUIAction", function(status, pid, id, password)
    local p, ids = Players and Players[pid], guiHelper and guiHelper.ID
    if not p or not ids or (id ~= ids.LOGIN and id ~= ids.REGISTER) then return end
    if not status.validDefaultHandler then return status end
    local state = bound[p]
    if p._btwNameGuardRejected or not state then return deny(p, "Нет разрешённой сессии входа.") end
    if p:IsLoggedIn() then return swallow() end
    if duplicate(p, state.key) then return deny(p, "Этот персонаж уже подключён.") end
    if id == ids.REGISTER then
        if not state.pending or p.hasAccount then
            if guiHelper.ShowLogin then guiHelper.ShowLogin(pid) end
            return swallow()
        end
        return
    end
    if state.pending then return deny(p, "У этого имени нет существующего персонажа.") end
    state.passwordVerified = false
    local file, err = resolve(p.accountName)
    if err or file ~= state.file then return deny(p, err or "Файл персонажа изменился.") end
    local ok, result = pcall(p.LoadFromDrive, p)
    local login = ok and result ~= false and p.data and p.data.login
    if type(login) ~= "table" or type(login.passwordSalt) ~= "string"
        or type(login.passwordHash) ~= "string" or login.passwordHash == "" then
        return deny(p, "Не удалось безопасно прочитать данные входа.")
    end
    if type(password) ~= "string" or login.passwordHash ~= tes3mp.GetSHA256Hash(password .. login.passwordSalt) then
        if p.Message then p:Message("Неверный пароль.\n") end
        if guiHelper.ShowLogin then guiHelper.ShowLogin(pid) end
        return swallow()
    end
    state.passwordVerified = true
end)
customEventHooks.registerHandler("OnPlayerDisconnect", function(_, pid)
    release(pid)
end)
customEventHooks.registerHandler("OnServerPostInit", function()
    assert(M.install(), "BTWNameGuard: Player hooks unavailable")
    refresh()
    -- Vanilla omits disconnect handlers for unauthenticated players. Release
    -- their reservations too, after the normal logged-in save has completed.
    local disconnect = rawget(_G, "OnPlayerDisconnect")
    if disconnect and not M.disconnectInstalled then
        _G.OnPlayerDisconnect = function(pid)
            disconnect(pid)
            release(pid)
            if Players[pid] and not Players[pid]:IsLoggedIn() then Players[pid] = nil end
        end
        M.disconnectInstalled = true
    end
end)
function M.validate(player)
    if not player or player._btwNameGuardRejected then return false, "Имя отклонено." end
    local state = bound[player]
    if not state or state.pending or state.file ~= player.accountFile
        or state.key ~= canonical(player.accountName) then return false, "Нет подтверждённой привязки аккаунта." end
    local file, err = resolve(player.accountName)
    if err or file ~= state.file then return false, err or "Файл аккаунта изменился." end
    if duplicate(player, state.key) then return false, "Имя занято другой сессией." end
    return true
end
M.refresh = refresh
return M
