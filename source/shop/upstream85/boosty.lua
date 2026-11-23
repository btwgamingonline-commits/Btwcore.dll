-- Morrowind BTW - Boosty subscriptions, entitlements and legacy bans
-- v26: server-authoritative monthly rewards for the real Boosty tiers.
--
-- Trust boundary:
--   * the client can only open the public Boosty page and display a claim code;
--   * account/tier/period/reward decisions come from a verified gateway event;
--   * player/account/refId/count fields from a client or raw JSON queue are never
--     accepted as a grant target;
--   * the server catalog is the only source of reward items.
--
-- A production gateway must provide _G.BTWBoostyVerifyEvent(event) before this
-- module is loaded.  The hook verifies the canonical event with the gateway's
-- HMAC/mTLS layer.  Without it, incoming events are held in manual_review and
-- no item is granted.  Lua/TES3MP does not expose the Boosty credentials.

local config = {
    -- Existing compatibility queue.  It is now fail-closed: arbitrary items
    -- are never trusted; only a verified catalog event can be processed.
    boostRequestsFile = "custom/boost_requests.json",
    processedRequestsFile = "custom/boost_processed.json",

    -- Gateway inbox and idempotent state.
    eventsFile = "custom/boosty_events.json",
    processedEventsFile = "custom/boosty_event_ledger.json",
    subscriptionsFile = "custom/boosty_subscriptions.json",
    entitlementsFile = "custom/btw_entitlements.json",
    rewardOutboxFile = "custom/btw_reward_outbox.json",
    catalogFile = "custom/btwshop_catalog.json",

    boostCheckInterval = 30,
    banListFile = "banlist.json",
    banCheckInterval = 30,

    gatewaySource = "btw-gateway",
    requireGatewayVerifier = true,
    maxEventAge = 90 * 24 * 60 * 60,
    maxPeriodSeconds = 370 * 24 * 60 * 60,
    maxItemsPerBundle = 32,
    maxItemStack = 1000,
    maxRewardAttempts = 8,
}

local DAY = 24 * 60 * 60
local chatColor = "#00FFFF"
local boostSystem = {}
local catalogCache = nil
local stateBusy = false

-- The fallback is intentionally the same catalog shipped as
-- data/custom/btwshop_catalog.json.  Keeping it in code lets an already installed
-- RC12 server upgrade without losing the existing JSON files.
local DEFAULT_CATALOG = {
    schemaVersion = 1,
    provider = "boosty",
    tiers = {
        adept = {
            tierId = "adept", name = "Адепт", aliases = {"Адепт", "Adept", "adept"},
            rank = 1, bundleId = "boosty_adept_monthly", bundleVersion = 1,
            storageAccess = "support_chest", storageCapacity = 170000,
            chestOnJoin = true, chestRenewalMonth = 3,
            specialRole = true,
            items = {{refId = "w_wave_orb", count = 10}, {refId = "aaa_nerevar_fallen_39_2", count = 5}},
        },
        expert = {
            tierId = "expert", name = "Эксперт", aliases = {"Эксперт", "Expert", "expert"},
            rank = 2, bundleId = "boosty_expert_monthly", bundleVersion = 1,
            storageAccess = "improved_support_storage", storageCapacity = 230000,
            chestOnJoin = true, chestRenewalMonth = 3,
            specialRole = true,
            items = {{refId = "w_wave_orb", count = 20}, {refId = "aaa_nerevar_fallen_39_2", count = 10}},
        },
        master = {
            tierId = "master", name = "Мастер", aliases = {"Мастер", "Master", "master"},
            rank = 3, bundleId = "boosty_master_monthly", bundleVersion = 1,
            storageAccess = "ritual_reliquary", storageCapacity = 300000,
            chestOnJoin = true, chestRenewalMonth = 3,
            specialRole = true,
            items = {{refId = "w_wave_orb", count = 25}, {refId = "aaa_nerevar_fallen_39_2", count = 20}},
        },
        grandmaster = {
            tierId = "grandmaster", name = "Грандмастер",
            aliases = {"Грандмастер", "Grandmaster", "grandmaster", "grand_master"},
            rank = 4, bundleId = "boosty_grandmaster_monthly", bundleVersion = 1,
            storageAccess = "oblivion_vault", storageCapacity = 380000,
            chestOnJoin = true, chestRenewalMonth = 3,
            specialRole = true, uniqueEquipment = true,
            items = {{refId = "w_wave_orb", count = 50}, {refId = "aaa_nerevar_fallen_39_2", count = 30}},
        },
    },
}

local function now()
    return os.time()
end

local function log(level, message)
    if tes3mp and tes3mp.LogMessage then
        tes3mp.LogMessage(level or (enumerations and enumerations.log and enumerations.log.INFO) or 1,
            "[BTWShop/Boosty] " .. tostring(message))
    end
end

local function loadJson(path, fallback)
    local ok, value = pcall(jsonInterface.load, path)
    if ok and type(value) == "table" then return value end
    return fallback or {}
end

local function saveJson(path, value)
    local ok, result = pcall(jsonInterface.save, path, value)
    if not ok or result == false then
        log(enumerations and enumerations.log and enumerations.log.ERROR or 3,
            "JSON save failed for " .. tostring(path) .. ": " .. tostring(result))
        return false
    end
    return true
end

local function lower(value)
    if value == nil then return "" end
    return string.lower(tostring(value))
end

local function integer(value, lo, hi)
    local n = tonumber(value)
    return n ~= nil and n == math.floor(n) and n >= lo and n <= hi
end

local function safeId(value, minLen, maxLen)
    return type(value) == "string" and #value >= (minLen or 1) and #value <= (maxLen or 160)
        and value:match("^[%w%._:%-]+$") ~= nil
end

local function cloneItem(item)
    local result = {}
    for key, value in pairs(item or {}) do result[key] = value end
    return result
end

local function cloneInventory(inventory)
    local result = {}
    for index, item in pairs(inventory or {}) do
        if type(item) == "table" then result[index] = cloneItem(item) end
    end
    return result
end

local function playersAccount(pid)
    local p = Players and Players[pid]
    if not p or not p.IsLoggedIn or not p:IsLoggedIn() then return nil end
    local account = p.accountName
    if type(account) ~= "string" or account == "" then return nil end
    return account
end

local function findOnlinePid(account)
    if type(account) ~= "string" or account == "" then return nil end
    for pid, player in pairs(Players or {}) do
        if player and player.IsLoggedIn and player:IsLoggedIn()
            and type(player.accountName) == "string"
            and lower(player.accountName) == lower(account) then
            return pid
        end
    end
    return nil
end

local function recordKnown(refId)
    if type(refId) ~= "string" or refId == "" or #refId > 128 then return false end
    -- Test harnesses and pre-record-load startup do not expose RecordStores.
    -- Once records are available, fail closed for missing IDs.
    if type(RecordStores) ~= "table" or next(RecordStores) == nil then return true end
    for _, store in pairs(RecordStores) do
        if store and store.data and store.data.permanentRecords
            and store.data.permanentRecords[refId] then return true end
    end
    return false
end

local function validRewardItem(item)
    if type(item) ~= "table" then return false end
    local count = tonumber(item.count)
    return recordKnown(item.refId) and integer(count, 1, config.maxItemStack)
end

local function defaultCatalog()
    local copy = {}
    for key, tier in pairs(DEFAULT_CATALOG.tiers) do
        copy[key] = {}
        for field, value in pairs(tier) do
            if type(value) == "table" then
                local arr = {}
                for i, entry in pairs(value) do
                    arr[i] = type(entry) == "table" and cloneItem(entry) or entry
                end
                copy[key][field] = arr
            else
                copy[key][field] = value
            end
        end
    end
    return {schemaVersion = DEFAULT_CATALOG.schemaVersion, provider = DEFAULT_CATALOG.provider, tiers = copy}
end

local function loadCatalog()
    if catalogCache then return catalogCache end
    local candidate = loadJson(config.catalogFile, {})
    if type(candidate.tiers) ~= "table" then
        catalogCache = defaultCatalog()
        return catalogCache
    end
    -- Do not silently accept malformed bundles.  Missing/invalid entries fall
    -- back to the immutable built-in catalog rather than becoming grants.
    local merged = defaultCatalog()
    for tierId, tier in pairs(candidate.tiers) do
        if type(tier) == "table" and safeId(tostring(tierId), 2, 64)
            and type(tier.items) == "table" and #tier.items <= config.maxItemsPerBundle then
            local ok = true
            for _, item in ipairs(tier.items) do if not validRewardItem(item) then ok = false; break end end
            if ok then
                merged.tiers[lower(tostring(tierId))] = tier
            else
                log(enumerations and enumerations.log and enumerations.log.WARN or 2,
                    "catalog tier rejected: " .. tostring(tierId))
            end
        end
    end
    catalogCache = merged
    return catalogCache
end

local function tierFor(value)
    local catalog = loadCatalog()
    local supplied = tostring(value or "")
    local ascii = lower(supplied):gsub("[%s_%-]", "")
    for tierId, tier in pairs(catalog.tiers) do
        if ascii == lower(tierId):gsub("[%s_%-]", "")
            or ascii == lower(tier.tierId or tierId):gsub("[%s_%-]", "")
            or supplied == tostring(tier.name or "") then
            return tier, lower(tierId)
        end
        for _, alias in ipairs(tier.aliases or {}) do
            if supplied == tostring(alias) or ascii == lower(alias):gsub("[%s_%-]", "") then
                return tier, lower(tierId)
            end
        end
    end
    return nil, nil
end

local function validEventType(eventType)
    local kind = lower(eventType)
    return kind == "initial" or kind == "renewal" or kind == "cancel"
        or kind == "expire" or kind == "refund" or kind == "chargeback"
end

local function canonicalEvent(event)
    -- This exact field order is shared with the external gateway.  Signature
    -- calculation stays outside TES3MP Lua; the verifier hook receives both the
    -- original event and this canonical string.
    local fields = {
        event.provider, event.event_id, event.event_type, event.provider_user_id,
        event.subscription_id, event.tier_id, event.period_start, event.period_end,
        event.grace_until, event.claim_code, event.occurred_at,
    }
    local out = {}
    for i, value in ipairs(fields) do out[i] = tostring(value or "") end
    return table.concat(out, "|")
end

local function verifyGatewayEvent(event)
    if type(event) ~= "table" then return false, "event is not an object" end
    if event.provider ~= "boosty" then return false, "provider is not boosty" end
    if event.source ~= config.gatewaySource then return false, "untrusted event source" end
    if event.verified ~= true or (event.signature_verified ~= true and event.signatureVerified ~= true) then
        return false, "gateway has not marked the event as verified" end
    if type(event.signature) ~= "string" or #event.signature < 16 or #event.signature > 256 then
        return false, "missing gateway signature" end
    local verifier = _G.BTWBoostyVerifyEvent
    if type(verifier) ~= "function" then
        if config.requireGatewayVerifier then return false, "BTWBoostyVerifyEvent is not installed" end
        return true
    end
    local ok, result = pcall(verifier, event, canonicalEvent(event))
    if not ok or result ~= true then return false, "gateway signature rejected" end
    return true
end

local function loadState()
    return {
        events = loadJson(config.eventsFile, {}),
        processed = loadJson(config.processedEventsFile, {}),
        subscriptions = loadJson(config.subscriptionsFile, {}),
        entitlements = loadJson(config.entitlementsFile, {}),
        outbox = loadJson(config.rewardOutboxFile, {}),
    }
end

local function saveState(state)
    -- Files are written in a deterministic order.  The gateway must atomically
    -- replace its inbox file; TES3MP itself is single-threaded, so this guard
    -- prevents re-entrant timers from interleaving local writes.
    if stateBusy then return false end
    stateBusy = true
    local ok = saveJson(config.processedEventsFile, state.processed)
        and saveJson(config.subscriptionsFile, state.subscriptions)
        and saveJson(config.entitlementsFile, state.entitlements)
        and saveJson(config.rewardOutboxFile, state.outbox)
    stateBusy = false
    return ok
end

local function subscriptionKey(event)
    return tostring(event.subscription_id or "")
end

local function rewardKey(subscriptionId, periodStart, bundleVersion)
    return table.concat({"boosty", tostring(subscriptionId), tostring(periodStart), tostring(bundleVersion or 1)}, "|")
end

local function shopModule()
    if type(_G.BTWShop) == "table" then return _G.BTWShop end
    return nil
end

local function resolveAccount(event)
    local providerUserId = tostring(event.provider_user_id or "")
    local shop = shopModule()
    if not shop then return nil, "BTWShop is not loaded before boosty.lua" end
    local account = shop.GetAccountForProvider and shop.GetAccountForProvider(providerUserId) or nil
    if account then return tostring(account) end
    if type(event.claim_code) == "string" and event.claim_code ~= "" and shop.BindProviderFromClaim then
        local ok, result = shop.BindProviderFromClaim(event.claim_code, providerUserId, event.subscription_id)
        if ok then return tostring(result) end
        return nil, tostring(result)
    end
    return nil, "provider identity is not linked; a one-time claim_code is required"
end

local function validateSubscriptionEvent(event)
    local ok, reason = verifyGatewayEvent(event)
    if not ok then return false, reason end
    if not safeId(event.event_id, 8, 180) then return false, "invalid event_id" end
    if not validEventType(event.event_type) then return false, "invalid event_type" end
    if not safeId(event.provider_user_id, 2, 160) then return false, "invalid provider_user_id" end
    if not safeId(event.subscription_id, 2, 160) then return false, "invalid subscription_id" end
    local eventTime = tonumber(event.occurred_at or 0)
    if eventTime > 0 and eventTime < now() - config.maxEventAge then return false, "event is too old" end
    local kind = lower(event.event_type)
    if kind == "initial" or kind == "renewal" then
        local tier = tierFor(event.tier_id or event.tier)
        if not tier then return false, "tier is not on the server allowlist" end
        local startAt, endAt = tonumber(event.period_start), tonumber(event.period_end)
        if not integer(startAt, 1, 4102444800) or not integer(endAt, 1, 4102444800)
            or endAt <= startAt or endAt - startAt > config.maxPeriodSeconds then
            return false, "invalid subscription period" end
        if tonumber(event.grace_until or endAt) < endAt then return false, "invalid grace_until" end
    end
    return true
end

local function recomputeEntitlement(account, subscriptions, entitlements)
    local best = nil
    local current = entitlements[account]
    local timestamp = now()
    for _, subscription in pairs(subscriptions) do
        if type(subscription) == "table" and tostring(subscription.account or "") == account then
            local periodEnd = tonumber(subscription.activeUntil or subscription.periodEnd or 0) or 0
            local graceUntil = tonumber(subscription.graceUntil or periodEnd) or periodEnd
            local status = lower(subscription.status)
            local usable = (status == "active" or status == "renewed" or status == "cancelled") and periodEnd > timestamp
            local grace = (periodEnd <= timestamp and graceUntil > timestamp)
            if usable or grace then
                if not best or periodEnd > (best.activeUntil or 0)
                    or (periodEnd == (best.activeUntil or 0) and (subscription.rank or 0) > (best.rank or 0)) then
                    best = subscription
                    best._inGrace = grace
                end
            end
        end
    end
    if best then
        local tier = tierFor(best.tierId)
        local out = {
            schemaVersion = 1,
            provider = "boosty",
            account = account,
            providerUserId = best.providerUserId,
            subscriptionId = best.subscriptionId,
            tierId = best.tierId,
            bundleId = best.bundleId,
            bundleVersion = best.bundleVersion,
            status = best._inGrace and "grace" or (best.status == "cancelled" and "cancelled" or "active"),
            activeFrom = best.periodStart,
            activeUntil = best.activeUntil,
            graceUntil = best.graceUntil,
            storageAccess = tier and tier.storageAccess or nil,
            storageCapacity = tier and tier.storageCapacity or nil,
            specialRole = tier and tier.specialRole == true or false,
            uniqueEquipment = tier and tier.uniqueEquipment == true or false,
            chestOnJoin = tier and tier.chestOnJoin == true or false,
            chestRenewalMonth = tier and tier.chestRenewalMonth or nil,
            updatedAt = timestamp,
            lastEventId = best.lastEventId,
        }
        best._inGrace = nil
        entitlements[account] = out
        return out
    end
    if current then
        current.status = "expired"
        current.updatedAt = timestamp
        entitlements[account] = current
        return current
    end
    return nil
end

local function queueMonthlyReward(state, account, subscription, tier, event)
    local key = rewardKey(subscription.subscriptionId, event.period_start, tier.bundleVersion)
    local existing = state.outbox[key]
    if existing then return existing, false end
    -- A monthly reward is only issued for an active period.  A late callback for
    -- an already-ended month updates the entitlement but does not mint a new
    -- reward after expiry.
    if tonumber(event.period_end) <= now() then return nil, false end
    local entry = {
        schemaVersion = 1,
        idempotencyKey = key,
        provider = "boosty",
        account = account,
        providerUserId = subscription.providerUserId,
        subscriptionId = subscription.subscriptionId,
        tierId = subscription.tierId,
        bundleId = tier.bundleId,
        bundleVersion = tier.bundleVersion or 1,
        periodStart = tonumber(event.period_start),
        periodEnd = tonumber(event.period_end),
        state = "pending",
        attempts = 0,
        nextAttemptAt = now(),
        createdAt = now(),
    }
    state.outbox[key] = entry
    return entry, true
end

local function applyOnlineBundle(pid, tier)
    local player = Players and Players[pid]
    if not player or not player.data or not player:IsLoggedIn() then return false, "player is offline" end
    local items = tier and tier.items
    if type(items) ~= "table" or #items == 0 or #items > config.maxItemsPerBundle then return false, "catalog bundle is empty" end
    local additions = {}
    for _, item in ipairs(items) do
        if not validRewardItem(item) then return false, "catalog contains an invalid or missing record" end
        additions[#additions + 1] = {
            refId = tostring(item.refId), count = tonumber(item.count), charge = item.charge or -1,
            enchantmentCharge = item.enchantmentCharge or -1, soul = item.soul or "",
        }
    end
    player.data.inventory = player.data.inventory or {}
    local before = cloneInventory(player.data.inventory)
    for _, item in ipairs(additions) do table.insert(player.data.inventory, cloneItem(item)) end
    local loadOk = true
    if player.LoadItemChanges and enumerations and enumerations.inventory then
        local ok, result = pcall(player.LoadItemChanges, player, additions, enumerations.inventory.ADD)
        loadOk = ok and result ~= false
    elseif player.LoadInventory then
        local ok, result = pcall(player.LoadInventory, player)
        loadOk = ok and result ~= false
    end
    local saveOk = false
    if loadOk and player.QuicksaveToDrive then
        local ok, result = pcall(player.QuicksaveToDrive, player)
        saveOk = ok and result ~= false
    else
        saveOk = loadOk
    end
    if not loadOk or not saveOk then
        player.data.inventory = before
        if player.LoadInventory then pcall(player.LoadInventory, player) end
        return false, "authoritative inventory save failed; transaction rolled back"
    end
    return true, additions
end

local function notifyReward(pid, tier, entry)
    if tes3mp and tes3mp.SendMessage then
        local name = tier and tier.name or entry.tierId
        tes3mp.SendMessage(pid, "[BTWShop] Награда подписки «" .. tostring(name)
            .. "» за период выдана. Повторная выдача за этот месяц заблокирована.\n", false)
    end
end

function boostSystem.ProcessPendingRewards(state)
    state = state or loadState()
    local changed = false
    local catalog = loadCatalog()
    for key, entry in pairs(state.outbox) do
        if type(entry) == "table" and (entry.state == "pending" or entry.state == "retry")
            and tonumber(entry.nextAttemptAt or 0) <= now() then
            local tier = catalog.tiers[lower(entry.tierId or "")]
            local pid = findOnlinePid(entry.account)
            if not tier then
                entry.state = "manual_review";entry.error = "tier removed from catalog";changed = true
            elseif not pid then
                -- Offline delivery remains in the outbox and is reconciled on
                -- OnPlayerAuthentified/OnPlayerFinishLogin; no direct JSON edit.
                entry.nextAttemptAt = now() + 60
            else
                local ok, result = applyOnlineBundle(pid, tier)
                entry.attempts = tonumber(entry.attempts or 0) + 1
                if ok then
                    entry.state = "committed";entry.committedAt = now();entry.itemsGiven = result;entry.error = nil
                    notifyReward(pid, tier, entry);changed = true
                    log(enumerations and enumerations.log and enumerations.log.INFO or 1,
                        "monthly reward committed account=" .. tostring(entry.account) .. " key=" .. key)
                else
                    entry.error = tostring(result)
                    if entry.attempts >= config.maxRewardAttempts then entry.state = "manual_review"
                    else entry.state = "retry";entry.nextAttemptAt = now() + math.min(900, entry.attempts * 30) end
                    changed = true
                    log(enumerations and enumerations.log and enumerations.log.WARN or 2,
                        "monthly reward deferred account=" .. tostring(entry.account) .. ": " .. tostring(result))
                end
            end
        end
    end
    return changed
end

function boostSystem.ReconcileEntitlements(state)
    state = state or loadState()
    local accounts = {}
    for _, subscription in pairs(state.subscriptions) do
        if type(subscription) == "table" and subscription.account then accounts[subscription.account] = true end
    end
    local changed = false
    for account in pairs(accounts) do
        local before = state.entitlements[account]
        local after = recomputeEntitlement(account, state.subscriptions, state.entitlements)
        if after and (not before or before.status ~= after.status or before.activeUntil ~= after.activeUntil
            or before.tierId ~= after.tierId) then changed = true end
    end
    return changed
end

local function processSubscriptionEvent(state, event)
    local valid, reason = validateSubscriptionEvent(event)
    local eventId = tostring(event and event.event_id or "")
    if not valid then return false, reason, "manual_review" end
    if state.processed[eventId] and state.processed[eventId].status == "committed" then
        return true, "duplicate event ignored", "duplicate"
    end
    local account, accountError = resolveAccount(event)
    if not account then return false, accountError, "manual_review" end
    local subId = subscriptionKey(event)
    local existing = state.subscriptions[subId]
    if existing and existing.providerUserId ~= event.provider_user_id then
        return false, "subscription identity changed", "manual_review" end
    local kind = lower(event.event_type)
    local tier, tierId = tierFor(event.tier_id or event.tier)
    local subscription = existing or {
        schemaVersion = 1, provider = "boosty", subscriptionId = subId,
        providerUserId = event.provider_user_id, account = account,
    }
    if subscription.account and lower(subscription.account) ~= lower(account) then
        return false, "subscription already belongs to another account", "manual_review" end
    subscription.lastEventId = eventId
    subscription.updatedAt = now()
    if kind == "initial" or kind == "renewal" then
        local startAt, endAt = tonumber(event.period_start), tonumber(event.period_end)
        if subscription.periodStart and startAt < tonumber(subscription.periodStart) then
            return false, "stale subscription period", "duplicate" end
        subscription.tierId = tierId
        subscription.bundleId = tier.bundleId
        subscription.bundleVersion = tier.bundleVersion or 1
        subscription.rank = tier.rank or 0
        subscription.periodStart = startAt
        subscription.periodEnd = endAt
        subscription.activeUntil = endAt
        subscription.graceUntil = tonumber(event.grace_until or endAt)
        subscription.status = kind == "renewal" and "renewed" or "active"
        subscription.providerUserId = event.provider_user_id
        subscription.account = account
        state.subscriptions[subId] = subscription
        queueMonthlyReward(state, account, subscription, tier, event)
    elseif kind == "cancel" then
        if not existing then return false, "cancel for unknown subscription", "manual_review" end
        subscription.status = "cancelled"
        if tonumber(event.period_end or 0) > 0 then
            subscription.periodEnd = tonumber(event.period_end)
            subscription.activeUntil = tonumber(event.period_end)
        end
        state.subscriptions[subId] = subscription
    elseif kind == "expire" or kind == "refund" or kind == "chargeback" then
        if not existing then return false, "state change for unknown subscription", "manual_review" end
        subscription.status = kind == "expire" and "expired" or kind
        -- An explicit expire/refund/chargeback closes any remaining grace
        -- window.  Otherwise the periodic reconciler could keep an expired
        -- subscription in `grace` because the original event carried a future
        -- grace_until value.
        subscription.graceUntil = now()
        if kind ~= "expire" then subscription.activeUntil = math.min(tonumber(subscription.activeUntil or now()), now()) end
        subscription.updatedAt = now()
        state.subscriptions[subId] = subscription
    end
    recomputeEntitlement(account, state.subscriptions, state.entitlements)
    state.processed[eventId] = {
        schemaVersion = 1, status = "committed", provider = "boosty", eventId = eventId,
        eventType = kind, subscriptionId = subId, account = account,
        periodStart = event.period_start, processedAt = now(), rawHash = event.raw_hash,
    }
    return true, "event committed", "committed"
end

local function entries(data)
    local result = {}
    if type(data) ~= "table" then return result end
    if #data > 0 then
        for _, value in ipairs(data) do result[#result + 1] = value end
    else
        for key, value in pairs(data) do
            if type(value) == "table" then
                if value.event_id == nil and value.eventId == nil then value.event_id = key end
                result[#result + 1] = value
            end
        end
    end
    return result
end

function boostSystem.ProcessSubscriptionEvents(state)
    state = state or loadState()
    local incoming = entries(state.events)
    local changed = false
    local report = {processed = 0, duplicate = 0, manualReview = 0}
    for _, event in ipairs(incoming) do
        local eventId = tostring(event and (event.event_id or event.eventId) or "")
        if event and not event.event_id then event.event_id = eventId end
        if eventId ~= "" and not (state.processed[eventId] and state.processed[eventId].status == "committed") then
            local ok, reason, status = processSubscriptionEvent(state, event)
            if ok then
                if status == "duplicate" then report.duplicate = report.duplicate + 1 else report.processed = report.processed + 1 end
                changed = true
            else
                report.manualReview = report.manualReview + 1
                state.processed[eventId] = {
                    schemaVersion = 1, status = status or "manual_review", eventId = eventId,
                    reason = tostring(reason), seenAt = now(), source = event and event.source,
                }
                changed = true
                log(enumerations and enumerations.log and enumerations.log.WARN or 2,
                    "Boosty event held for manual review " .. eventId .. ": " .. tostring(reason))
            end
        end
    end
    if changed then saveState(state) end
    return report
end

function boostSystem.GetEntitlement(account)
    if type(account) ~= "string" or account == "" then return nil end
    local state = loadState()
    return state.entitlements[account]
end

function boostSystem.CanonicalEvent(event)
    return canonicalEvent(event)
end

function boostSystem.LoadBoostRequests()
    local success, data = pcall(jsonInterface.load, config.boostRequestsFile)
    if success and type(data) == "table" then return data end
    if not success then log(enumerations and enumerations.log and enumerations.log.ERROR or 3,
        "legacy boost queue load failed: " .. tostring(data)) end
    return nil
end

-- Kept for compatibility with older admin scripts.  New subscription grants
-- never call this path; they use the idempotent outbox above.
function boostSystem.GiveItemToPlayer(playerName, refId, count)
    if type(playerName) ~= "string" or playerName == "" or not validRewardItem({refId = refId, count = count}) then return false end
    local pid = findOnlinePid(playerName)
    if pid then
        local tier = {items = {{refId = refId, count = count}}}
        local ok = applyOnlineBundle(pid, tier)
        return ok == true
    end
    -- Preserve the legacy API without editing an offline player JSON file from
    -- a timer.  Offline grants are now queued through a verified subscription.
    log(enumerations and enumerations.log and enumerations.log.WARN or 2,
        "legacy offline GiveItemToPlayer rejected; use verified Boosty outbox")
    return false
end

function boostSystem.GiveItemsToPlayer(playerName, items)
    if type(items) ~= "table" or #items == 0 or #items > config.maxItemsPerBundle then return 0 end
    local pid = findOnlinePid(playerName)
    if not pid then return 0 end
    local tier = {items = {}}
    for _, item in ipairs(items) do
        if not validRewardItem(item) then return 0 end
        tier.items[#tier.items + 1] = {refId = item.refId, count = item.count}
    end
    local ok = applyOnlineBundle(pid, tier)
    return ok and #tier.items or 0
end

function boostSystem.SendMessageToAll(message, colorHex)
    if not colorHex then colorHex = chatColor end
    local formattedMessage = colorHex .. tostring(message or "")
    for pid, player in pairs(Players or {}) do
        if player and player.IsLoggedIn and player:IsLoggedIn() and tes3mp and tes3mp.SendMessage then
            tes3mp.SendMessage(pid, formattedMessage, false)
        end
    end
end

local function checkLegacyBoostQueue()
    local data = boostSystem.LoadBoostRequests()
    if type(data) ~= "table" then return end
    local changed, processed = false, {}
    for _, request in ipairs(entries(data)) do
        if type(request) == "table" and request.status == "pending" then
            -- The historical queue contains arbitrary player/items fields.  It
            -- cannot be promoted to a payment event.  Keep it visible for an
            -- operator instead of granting anything from untrusted JSON.
            request.status = "manual_review"
            request.error = "legacy raw item queue disabled; submit a verified boosty event"
            request.reviewedAt = now()
            changed = true
            processed[#processed + 1] = {
                transaction_id = request.transaction_id,
                status = request.status,
                reason = request.error,
                seenAt = now(),
            }
        end
    end
    if changed then
        saveJson(config.boostRequestsFile, data)
        local old = loadJson(config.processedRequestsFile, {})
        for _, item in ipairs(processed) do old[#old + 1] = item end
        saveJson(config.processedRequestsFile, old)
    end
end

function boostSystem.CheckBoosts()
    local ok, result = pcall(function()
        local state = loadState()
        boostSystem.ProcessSubscriptionEvents(state)
        -- Reload after event processing so a failed save cannot be hidden by a
        -- stale in-memory table.
        state = loadState()
        boostSystem.ReconcileEntitlements(state)
        boostSystem.ProcessPendingRewards(state)
        saveState(state)
        checkLegacyBoostQueue()
    end)
    if not ok then log(enumerations and enumerations.log and enumerations.log.ERROR or 3,
        "critical CheckBoosts error: " .. tostring(result)) end
end

-- ===================== СИСТЕМА БАНОВ (legacy compatibility) =====================

if not banList then banList = {playerNames = {}, ipAddresses = {}} end

function boostSystem.LoadBanList()
    local success, data = pcall(jsonInterface.load, config.banListFile)
    if success and type(data) == "table" then
        banList.playerNames = data.playerNames or {}
        banList.ipAddresses = data.ipAddresses or {}
        return banList
    end
    if not success then log(enumerations and enumerations.log and enumerations.log.ERROR or 3,
        "ban list load failed: " .. tostring(data)) end
    return nil
end

function SaveBanList()
    local success, err = pcall(jsonInterface.save, config.banListFile, banList)
    if not success or err == false then
        log(enumerations and enumerations.log and enumerations.log.ERROR or 3,
            "ban list save failed: " .. tostring(err))
    end
    return success and err ~= false
end

function boostSystem.BanIP(ipAddress)
    if not ipAddress or ipAddress == "" then return false end
    if not tableHelper.containsValue(banList.ipAddresses, ipAddress) then
        table.insert(banList.ipAddresses, ipAddress)
        tes3mp.BanAddress(ipAddress)
        SaveBanList()
        return true
    end
    return false
end

function boostSystem.DeleteCharacter(pid)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    local playerName = Players[pid].data.login and Players[pid].data.login.name
    if not playerName then return end
    local ipAddress = tes3mp.GetIP(pid)
    boostSystem.BanIP(ipAddress)
    if not tableHelper.containsValue(banList.playerNames, playerName) then table.insert(banList.playerNames, playerName) end
    SaveBanList()
    Players[pid]:Kick()
    log(enumerations and enumerations.log and enumerations.log.INFO or 1,
        "player " .. playerName .. " banned and kicked")
end

function boostSystem.BanPlayer(playerName)
    local pid = nil
    for onlinePid, player in pairs(Players or {}) do
        if player and player.data and player.data.login and player.data.login.name
            and lower(player.data.login.name) == lower(playerName) then pid = onlinePid; break end
    end
    if pid then
        boostSystem.DeleteCharacter(pid)
        return true
    end
    if not tableHelper.containsValue(banList.playerNames, playerName) then
        table.insert(banList.playerNames, playerName)
        SaveBanList()
        local fileName = "player/" .. fileHelper.fixFilename(playerName) .. ".json"
        local playerData = jsonInterface.load(fileName)
        if playerData and playerData.ipAddresses then
            for _, ip in ipairs(playerData.ipAddresses) do if ip and ip ~= "" then boostSystem.BanIP(ip) end end
        end
        log(enumerations and enumerations.log and enumerations.log.INFO or 1,
            "offline player " .. playerName .. " added to ban list")
        return true
    end
    return false
end

function boostSystem.CheckBans()
    local success, result = pcall(function()
        -- Read the disk snapshot without replacing `banList` first.  The old
        -- implementation loaded into the live table and then compared that
        -- same table, so bans added by another process were never applied.
        local ok, banData = pcall(jsonInterface.load, config.banListFile)
        if not ok or type(banData) ~= "table" or type(banData.playerNames) ~= "table" then return end
        local known = {}
        for _, playerName in ipairs(banList.playerNames or {}) do known[lower(playerName)] = true end
        local newBans = {}
        for _, playerName in ipairs(banData.playerNames) do
            if not known[lower(playerName)] then table.insert(newBans, playerName) end
        end
        for _, playerName in ipairs(newBans) do boostSystem.BanPlayer(playerName) end
    end)
    if not success then log(enumerations and enumerations.log and enumerations.log.ERROR or 3,
        "critical CheckBans error: " .. tostring(result)) end
end

customEventHooks.registerHandler("OnServerInit", function()
    boostSystem.LoadBanList()
    loadCatalog()
end)

-- Reconcile queued monthly rewards as soon as the authoritative player object
-- is loaded.  The outbox idempotency key makes duplicate login hooks harmless.
local function reconcilePlayer(pid)
    local account = playersAccount(pid)
    if not account then return end
    local state = loadState()
    -- A login is an explicit reconciliation point.  Do not wait for the
    -- periodic retry delay left by an earlier offline pass.
    for _, entry in pairs(state.outbox) do
        if type(entry) == "table" and entry.account == account
            and (entry.state == "pending" or entry.state == "retry") then
            entry.nextAttemptAt = 0
        end
    end
    boostSystem.ProcessPendingRewards(state)
    saveState(state)
end
customEventHooks.registerHandler("OnPlayerAuthentified", function(_, pid) reconcilePlayer(pid) end)
customEventHooks.registerHandler("OnPlayerFinishLogin", function(_, pid) reconcilePlayer(pid) end)

customEventHooks.registerHandler("OnPlayerCellChange", function(eventStatus, pid, playerPacket)
    if not Players[pid] or not Players[pid]:IsLoggedIn() then return end
    local cell = tes3mp.GetCell(pid)
    if cell == "endpoint" then
        local playerName = Players[pid].data.login.name
        local ipAddress = tes3mp.GetIP(pid)
        boostSystem.BanIP(ipAddress)
        if not tableHelper.containsValue(banList.playerNames, playerName) then table.insert(banList.playerNames, playerName) end
        SaveBanList();Players[pid]:Kick()
        log(enumerations and enumerations.log and enumerations.log.INFO or 1,
            "player " .. playerName .. " banned for endpoint cell")
    end
end)

function BoostPeriodicCheck()
    local success, result = pcall(boostSystem.CheckBoosts)
    if not success then log(enumerations and enumerations.log and enumerations.log.ERROR or 3,
        "BoostPeriodicCheck error: " .. tostring(result)) end
    local timer = tes3mp.CreateTimer("BoostPeriodicCheck", time.seconds(config.boostCheckInterval))
    tes3mp.StartTimer(timer)
end

function BanPeriodicCheck()
    local success, result = pcall(boostSystem.CheckBans)
    if not success then log(enumerations and enumerations.log and enumerations.log.ERROR or 3,
        "BanPeriodicCheck error: " .. tostring(result)) end
    local timer = tes3mp.CreateTimer("BanPeriodicCheck", time.seconds(config.banCheckInterval))
    tes3mp.StartTimer(timer)
end

function boostSystem.OnServerPostInit()
    log(enumerations and enumerations.log and enumerations.log.INFO or 1,
        "Boosty entitlement/ban system initialized; verified gateway events only")
    local boostTimer = tes3mp.CreateTimer("BoostPeriodicCheck", time.seconds(config.boostCheckInterval))
    tes3mp.StartTimer(boostTimer)
    local banTimer = tes3mp.CreateTimer("BanPeriodicCheck", time.seconds(config.banCheckInterval))
    tes3mp.StartTimer(banTimer)
end

customEventHooks.registerHandler("OnServerPostInit", boostSystem.OnServerPostInit)

-- Expose immutable-ish configuration for diagnostics/tests without allowing a
-- client command to change it at runtime.
boostSystem.Config = config
boostSystem.VerifyGatewayEvent = verifyGatewayEvent
boostSystem.ValidateSubscriptionEvent = validateSubscriptionEvent

return boostSystem
