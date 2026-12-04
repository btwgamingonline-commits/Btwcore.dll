-- Morrowind BTW - BTWShop v26 email binding, Boosty claim gate and account link
-- Load AFTER defaultCommands.lua so /btwshop overrides the legacy token command.

local M = {}

local GUI_EMAIL = 25180
local GUI_CONFIRM = 25181
local ACCOUNT_FILE = "custom/btwshop_accounts.json"
local EMAIL_INDEX_FILE = "custom/btwshop_email_index.json"
local SESSION_FILE = "custom/btwshop_sessions.json"
local CLAIM_FILE = "custom/btwshop_claims.json"
local PROVIDER_INDEX_FILE = "custom/btwshop_provider_index.json"
local LEGACY_EMAIL_FILE = "custom/email/playerEmails.json"
local SESSION_TTL = 30 * 60
local CLAIM_TTL = 10 * 60

local pending = {}
local recent = {}
local FLOW_TTL = 120

local function cancel(pid, p)
    pending[pid] = nil
    if p and not p.change then
        tes3mp.SendMessage(pid, "[[BTWSHOP:CANCEL:" .. p.token .. "]]\n", false)
    end
end

local function busy(pid)
    local p = pending[pid]
    if p and os.time() - p.startedAt >= FLOW_TTL then cancel(pid, p); p = nil end
    return p ~= nil
end

local function log(level, text)
    if tes3mp and tes3mp.LogMessage then
        tes3mp.LogMessage(level or enumerations.log.INFO, "[BTWShop] " .. tostring(text))
    end
end

local function loadJson(path, fallback)
    local ok, value = pcall(jsonInterface.load, path)
    if ok and type(value) == "table" then return value end
    return fallback or {}
end

local function saveJson(path, value)
    local ok, err = pcall(jsonInterface.save, path, value)
    if not ok or err == false then
        log(enumerations.log.ERROR, "JSON save failed for " .. path .. ": " .. tostring(err))
        return false
    end
    return true
end

local function normalizeEmail(value)
    if value == nil then return nil end
    local email = tostring(value):lower():gsub("^%s+", ""):gsub("%s+$", "")
    if #email < 5 or #email > 254 then return nil end
    -- Deliberately do not whitelist providers: Boosty users may use any valid provider.
    if not email:match("^[%w%.%+%-%_]+@[%w%.%-]+%.[%a%d]+$") then return nil end
    return email
end

local function validToken(token)
    return type(token) == "string" and #token >= 20 and #token <= 80
        and token:match("^[A-Za-z0-9_%-]+$") ~= nil
end

local function validClaimCode(code)
    return type(code) == "string" and #code >= 12 and #code <= 32
        and code:match("^[A-Za-z0-9]+$") ~= nil
end

local function validProviderId(value)
    return type(value) == "string" and #value >= 2 and #value <= 160
        and value:match("^[%w%._:%-]+$") ~= nil
end

local function playerAccount(pid)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return nil end
    return tostring(Players[pid].accountName or "")
end

local function playerCharacter(pid)
    if not Players[pid] then return "" end
    if tes3mp and tes3mp.GetName then return tostring(tes3mp.GetName(pid) or "") end
    return tostring((Players[pid].data.login or {}).name or "")
end

local function findLegacyEmail(account)
    local legacy = loadJson(LEGACY_EMAIL_FILE, {})
    for email, accounts in pairs(legacy) do
        if type(accounts) == "table" then
            for _, name in pairs(accounts) do
                if tostring(name):lower() == account:lower() then
                    return normalizeEmail(email)
                end
            end
        end
    end
    return nil
end

local function getBinding(account)
    local accounts = loadJson(ACCOUNT_FILE, {})
    local entry = accounts[account]
    if type(entry) == "table" and (normalizeEmail(entry.email) or validProviderId(entry.providerUserId)) then
        return entry, accounts
    end

    -- One-time migration from the older EmailRegister database supplied by the project.
    local legacyEmail = findLegacyEmail(account)
    if legacyEmail then
        local index = loadJson(EMAIL_INDEX_FILE, {})
        local owner = index[legacyEmail]
        if owner == nil or tostring(owner):lower() == account:lower() then
            accounts[account] = {
                email = legacyEmail,
                linkedAt = os.time(),
                source = "legacy-emailRegister",
                verifiedByBoosty = false
            }
            index[legacyEmail] = account
            saveJson(ACCOUNT_FILE, accounts)
            saveJson(EMAIL_INDEX_FILE, index)
            return accounts[account], accounts
        end
    end
    return nil, accounts
end

local function saveBinding(account, email)
    local accounts = loadJson(ACCOUNT_FILE, {})
    local index = loadJson(EMAIL_INDEX_FILE, {})
    local existingOwner = index[email]
    if existingOwner and tostring(existingOwner):lower() ~= account:lower() then
        return false, "Этот email уже привязан к другому игровому аккаунту."
    end

    -- Remove an old reverse-index entry if the account changes its email.
    local old = accounts[account]
    if type(old) == "table" and old.email and old.email ~= email and index[old.email] == account then
        index[old.email] = nil
    end

    accounts[account] = {
        email = email,
        linkedAt = os.time(),
        source = "btwshop-v25",
        verifiedByBoosty = type(old) == "table" and old.verifiedByBoosty == true or false,
        provider = type(old) == "table" and old.provider or nil,
        providerUserId = type(old) == "table" and old.providerUserId or nil,
        providerVerifiedAt = type(old) == "table" and old.providerVerifiedAt or nil
    }
    index[email] = account
    if not saveJson(ACCOUNT_FILE, accounts) then return false, "Не удалось сохранить привязку." end
    if not saveJson(EMAIL_INDEX_FILE, index) then return false, "Не удалось сохранить индекс email." end
    return true
end

-- The browser marker is deliberately kept compatible with BTWShop.cpp: it only
-- contains the client token.  The separate claim code is bound to the
-- authenticated TES3MP account and is the only value the external gateway may
-- use to link a Boosty identity.  Email input remains a UI convenience and is
-- never treated as proof of payment or ownership.
local function claimCodeForToken(token)
    if not validToken(token) then return nil end
    return string.lower(token:sub(1, 16))
end

local function saveClaim(claimCode, entry)
    local claims = loadJson(CLAIM_FILE, {})
    claims[claimCode] = entry
    return saveJson(CLAIM_FILE, claims)
end

local function getClaim(code)
    if not validClaimCode(code) then return nil end
    local claims = loadJson(CLAIM_FILE, {})
    local claim = claims[code]
    if type(claim) ~= "table" then return nil end
    local now = os.time()
    if claim.usedAt or tonumber(claim.expiresAt or 0) < now then return nil end
    if type(claim.account) ~= "string" or claim.account == "" then return nil end
    return claim, claims
end

local function providerOwner(providerUserId)
    if not validProviderId(providerUserId) then return nil end
    local index = loadJson(PROVIDER_INDEX_FILE, {})
    local account = index[providerUserId]
    if type(account) == "string" and account ~= "" then return account end
    -- Compatibility fallback for databases created before the reverse index.
    local accounts = loadJson(ACCOUNT_FILE, {})
    for accountName, entry in pairs(accounts) do
        if type(entry) == "table" and entry.provider == "boosty"
            and tostring(entry.providerUserId or "") == providerUserId then
            return tostring(accountName)
        end
    end
    return nil
end

local function bindProviderFromClaim(claimCode, providerUserId, subscriptionId)
    if not validProviderId(providerUserId) then return false, "Некорректный идентификатор Boosty." end
    local claim, claims = getClaim(claimCode)
    if not claim then return false, "Код привязки недействителен, истёк или уже использован." end
    local account = tostring(claim.account)
    local owner = providerOwner(providerUserId)
    if owner and owner:lower() ~= account:lower() then
        return false, "Этот Boosty-аккаунт уже привязан к другому игровому аккаунту." 
    end

    local accounts = loadJson(ACCOUNT_FILE, {})
    local entry = accounts[account]
    if type(entry) ~= "table" then entry = {} end
    local oldProvider = entry.providerUserId
    if oldProvider and tostring(oldProvider) ~= providerUserId then
        return false, "Игровой аккаунт уже связан с другим Boosty-аккаунтом." 
    end
    entry.provider = "boosty"
    entry.providerUserId = providerUserId
    entry.providerVerifiedAt = os.time()
    entry.verifiedByBoosty = true
    entry.source = entry.source or "btwshop-v26-claim"
    entry.subscriptionId = subscriptionId or entry.subscriptionId
    accounts[account] = entry

    local index = loadJson(PROVIDER_INDEX_FILE, {})
    index[providerUserId] = account
    claim.usedAt = os.time()
    claim.provider = "boosty"
    claim.providerUserId = providerUserId
    claim.subscriptionId = subscriptionId
    claim.status = "consumed"
    claims[claimCode] = claim

    if not saveJson(ACCOUNT_FILE, accounts) then return false, "Не удалось сохранить привязку игрового аккаунта." end
    if not saveJson(PROVIDER_INDEX_FILE, index) then return false, "Не удалось сохранить индекс Boosty." end
    if not saveJson(CLAIM_FILE, claims) then return false, "Не удалось завершить код привязки." end
    return true, account
end

local function createSession(pid, token, email)
    local account = playerAccount(pid)
    if not account then return false end
    local now = os.time()
    local sessions = loadJson(SESSION_FILE, {})

    -- Remove old expired sessions while we are already writing this file.
    for key, entry in pairs(sessions) do
        if type(entry) ~= "table" or tonumber(entry.expiresAt or 0) < now - 60 then sessions[key] = nil end
    end

    local claimCode = claimCodeForToken(token)
    if not claimCode then return false end
    local claims = loadJson(CLAIM_FILE, {})
    -- Remove expired/consumed entries while writing the new claim.
    for key, entry in pairs(claims) do
        if type(entry) ~= "table" or entry.usedAt or tonumber(entry.expiresAt or 0) < now - 60 then
            claims[key] = nil
        end
    end
    claims[claimCode] = {
        schemaVersion = 1,
        claimCode = claimCode,
        token = token,
        account = account,
        character = playerCharacter(pid),
        createdAt = now,
        expiresAt = now + CLAIM_TTL,
        usedAt = nil,
        status = "pending"
    }
    if not saveJson(CLAIM_FILE, claims) then return false end

    sessions[token] = {
        version = 3,
        token = token,
        account = account,
        character = playerCharacter(pid),
        email = email,
        claimCode = claimCode,
        createdAt = now,
        expiresAt = now + SESSION_TTL,
        consumed = false
    }
    if not saveJson(SESSION_FILE, sessions) then return false end

    -- This transport marker is intercepted by BTWShop.dll and is not displayed in chat.
    tes3mp.SendMessage(pid, "[[BTWSHOP:OPEN:" .. token .. "]]\n", false)
    tes3mp.SendMessage(pid, "[BTWShop] Код привязки Boosty: " .. claimCode .. ". Он действует 10 минут и связывает покупку с этим игровым аккаунтом.\n", false)
    log(enumerations.log.INFO, "shop session created for account=" .. account .. " character=" .. playerCharacter(pid))
    return true
end

-- Public server API consumed by boosty.lua.  These functions intentionally
-- derive the account from the authenticated session/claim; callers must not
-- pass a client-supplied player name as an entitlement target.
M.GetClaim = function(code)
    local claim = getClaim(code)
    return claim
end

M.GetAccountForProvider = function(providerUserId)
    return providerOwner(providerUserId)
end

M.BindProviderFromClaim = function(code, providerUserId, subscriptionId)
    return bindProviderFromClaim(code, providerUserId, subscriptionId)
end

M.GetBinding = function(account)
    if type(account) ~= "string" or account == "" then return nil end
    local entry = getBinding(account)
    return entry
end

_G.BTWShop = M

local function askEmail(pid, token, change)
    pending[pid] = { token = token, change = change == true, stage = "email", startedAt = os.time() }
    tes3mp.InputDialog(pid, GUI_EMAIL,
        "Магазин Morrowind BTW — email",
        "Введите email, который используется в вашем аккаунте Boosty.\n\n" ..
        "Email хранится только на сервере BTW и нужен для сопоставления покупки с игровым аккаунтом.\n" ..
        "Он не передаётся в URL магазина.")
end

local function openForPlayer(pid, token)
    local account = playerAccount(pid)
    if not account then return end
    local binding = getBinding(account)
    if binding and (normalizeEmail(binding.email) or validProviderId(binding.providerUserId)) then
        if not createSession(pid, token, normalizeEmail(binding.email)) then
            cancel(pid, {token=token})
            tes3mp.MessageBox(pid, -1, "Не удалось создать сессию магазина. Повторите позже.")
        end
    else
        askEmail(pid, token, false)
    end
end

M.command = function(pid, cmd)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    local token = cmd and cmd[2]
    if not validToken(token) then
        log(enumerations.log.WARN, "invalid shop token from pid=" .. tostring(pid))
        return
    end
    if busy(pid) then return end
    local now = os.time()
    if recent[pid] and now - recent[pid] < 2 then cancel(pid, {token=token}); return end
    recent[pid] = now
    openForPlayer(pid, token)
end

M.emailCommand = function(pid, cmd)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    if busy(pid) then return end
    local token = "email-change-" .. tostring(pid) .. "-" .. tostring(os.time())
    askEmail(pid, token, true)
end

local function onGuiAction(eventStatus, pid, idGui, data)
    idGui = tonumber(idGui)
    if idGui ~= GUI_EMAIL and idGui ~= GUI_CONFIRM then return end
    if not busy(pid) then return end
    if not playerAccount(pid) then cancel(pid, pending[pid]); return end
    if idGui == GUI_EMAIL then
        local p = pending[pid]
        if not p or p.stage ~= "email" then return end
        if data == nil or tostring(data) == "" or tostring(data) == "-1" then cancel(pid, p); return end
        local email = normalizeEmail(data)
        if not email then
            tes3mp.MessageBox(pid, -1, "Некорректный email. Проверьте адрес и повторите ввод.")
            askEmail(pid, p.token, p.change)
            return
        end
        p.stage = "confirm"
        p.email = email
        pending[pid] = p
        tes3mp.CustomMessageBox(pid, GUI_CONFIRM,
            "Привязать к игровому аккаунту email:\n" .. email .. " ?\n\n" ..
            "Используйте тот же email, что и на Boosty. Простого ввода адреса недостаточно для подтверждения владения: " ..
            "backend пометит привязку подтверждённой только после успешного совпадения с данными Boosty.",
            "Привязать;Изменить;Отмена")
        return
    end

    if idGui == GUI_CONFIRM then
        local p = pending[pid]
        if not p or p.stage ~= "confirm" then return end
        local choice = tonumber(data) or -1
        if choice == 1 then
            askEmail(pid, p.token, p.change)
            return
        elseif choice ~= 0 then
            cancel(pid, p)
            tes3mp.SendMessage(pid, "[BTWShop] Открытие магазина отменено.\n", false)
            return
        end

        local account = playerAccount(pid)
        if not account or not p.email then cancel(pid, p); return end
        local ok, err = saveBinding(account, p.email)
        if not ok then
            cancel(pid, p)
            tes3mp.MessageBox(pid, -1, err or "Не удалось сохранить email.")
            return
        end
        local token = p.token
        local isChange = p.change
        pending[pid] = nil
        tes3mp.SendMessage(pid, "[BTWShop] Email привязан к игровому аккаунту.\n", false)
        if not isChange and validToken(token) then
            if not createSession(pid, token, p.email) then
                cancel(pid, p)
                tes3mp.MessageBox(pid, -1, "Не удалось создать сессию магазина. Повторите позже.")
            end
        end
    end
end

local function onDisconnect(eventStatus, pid)
    pending[pid] = nil
    recent[pid] = nil
end

-- This script must be required after defaultCommands.lua; registerCommand replaces
-- the prior callback for the same command in CoreScripts.
customCommandHooks.registerCommand("btwshop", M.command)
customCommandHooks.registerCommand("btwemail", M.emailCommand)
customEventHooks.registerHandler("OnGUIAction", onGuiAction)
customEventHooks.registerHandler("OnPlayerDisconnect", onDisconnect)

return M
