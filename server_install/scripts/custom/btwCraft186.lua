-- All choices are server-owned. The client can only pick an entry in its current page.
local inventory = require("custom.btwAuctionCore")
local trade = require("custom.btwAuctionConfig")
local quest = require("custom.btwQuestDropPolicy78")
local M = {}
local catalog, questIds, recipes
local sessions, serial = {}, 0
local pageSize, maxInventory = 14, 8192
local protected, spheres, sphereIds = {}, {}, {}
local stationIngredients = {}
for _, entry in ipairs(trade.currencies) do protected[entry.id:lower()] = true end
local gold, scroll, golden, crystal, challenge = "gold_001", "clas_pieces", "w_wave_orb", "arm_orb", "aaa_nerevar_fallen_39_2"
local craftCurrencies = {crystal, golden, challenge, scroll, gold}
for _, id in ipairs(craftCurrencies) do protected[id] = true end
local function sphere(suffix)
    local ref = "aaa_nerevar_fallen_" .. suffix .. "_2"
    spheres[ref] = true
    sphereIds[#sphereIds + 1] = ref
end
sphere("life")
for _, n in ipairs({2,3,4,5,6,7,8,9,11,12,13,14,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,38,41}) do
    sphere(n)
end
function M.SetStationIngredients(stations)
    local ingredients = {}
    for _, station in pairs(stations) do
        local products = type(station) == "table" and station.products
        if type(products) == "table" then
            for _, product in pairs(products) do
                local recipe = type(product) == "table" and product.recipe
                if type(recipe) == "table" then
                    for id in pairs(recipe) do
                        if type(id) == "string" then ingredients[id:lower()] = true end
                    end
                end
            end
        end
    end
    stationIngredients = ingredients
end
local function lookup(id)
    local store = logicHandler.GetRecordStoreByRecordId(id)
    local data = store and store.data
    local record = data and ((data.generatedRecords and data.generatedRecords[id])
        or (data.permanentRecords and data.permanentRecords[id]))
    return record, store and store.storeType
end
local itemTypes = {
    weapon=true, armor=true, clothing=true, miscellaneous=true, book=true, potion=true,
    ingredient=true, apparatus=true, probe=true, lockpick=true, repair=true, light=true,
}
local function protectedId(id)
    -- Includes alternate forms of spheres and coin piles in the merged master.
    return protected[id] or stationIngredients[id] or id:find("^aaa_nerevar_fallen_")
        or id:find("^gold_") or questIds[id] or quest.IsQuestItem(id)
end
local function disassemblyType(row)
    if row[4] then return false end
    if row[2] == "weapon" then return inventory.integer(row[3], 0, 10) end
    return row[2] == "armor" or row[2] == "clothing"
end
local function metadata(id, depth, disassembling)
    if depth > 8 then return end
    local row = catalog[id]
    if disassembling and ((row and not disassemblyType(row)) or protectedId(id)) then return end
    -- Honor permanent/generated overrides, including changes to subtype and price.
    local record, category = lookup(id)
    if not record then return row end
    if type(record) ~= "table" or not itemTypes[category] then return end
    if record.baseId ~= nil and type(record.baseId) ~= "string" then return end
    local base = type(record.baseId) == "string" and record.baseId:lower() or ""
    local inherited = row
    if base ~= "" then
        inherited = metadata(base, depth + 1, disassembling)
        if not inherited or inherited[2] ~= category then return end
    end
    local subtype = tonumber(record.subtype) or (inherited and inherited[3])
    if category == "weapon" and not inventory.integer(subtype, 0, 13) then return end
    -- For lights without authoritative Carry flags, reject rather than allow a world-only record.
    local flags = tonumber(record.flags)
    local excluded = (category == "light" and (flags and math.floor(flags / 2) % 2 ~= 1 or not flags and not inherited))
        or (category == "miscellaneous" and record.keyState ~= nil and record.keyState ~= false)
    local value = record.value ~= nil and tonumber(record.value) or (inherited and inherited[1]) or 0
    if not inventory.integer(value, 0, 2147483647) then return end
    local enchantment = record.enchantmentId
    local enchanted = inherited and inherited[6] == true or false
    if enchantment ~= nil then
        enchanted = type(enchantment) == "string" and enchantment:find("%S") ~= nil
    end
    local result = {value, category, subtype or -1, excluded or (inherited and inherited[4]) or false, 0, enchanted}
    if not disassembling or disassemblyType(result) then return result end
end
local function disassemblyMetadata(id)
    local row = metadata(id, 1, true)
    if row and row[6] == true then return row end
end

function M.CanDisassemble(id)
    return catalog ~= nil and type(id) == "string" and disassemblyMetadata(id:lower()) ~= nil
end

local function configuredMasters()
    assert(config.enforceDataFiles, "Включите проверку файлов клиента в конфигурации TES3MP")
    local required = jsonInterface.load("requiredDataFiles.json")
    assert(type(required) == "table" and #required > 0, "Отсутствует data/requiredDataFiles.json")
    -- addon.esp changes independently of the merged master catalogue.
    local combinedError = "Каталог требует один объединённый Morrowind.esm"
    for _, name in pairs(clientDataFiles or {}) do
        assert(type(name) == "string", combinedError)
        name = name:lower()
        assert(name == "morrowind.esm" or name == "addon.esp", combinedError)
    end
    local masterHashes
    for _, files in ipairs(required) do
        assert(type(files) == "table" and next(files), combinedError)
        for filename, hashes in pairs(files) do
            assert(type(filename) == "string", combinedError)
            filename = filename:lower()
            if filename ~= "addon.esp" then
                assert(filename == "morrowind.esm" and not masterHashes, combinedError)
                assert(type(hashes) == "table" and #hashes > 0, "В requiredDataFiles.json отсутствует CRC Morrowind.esm")
                masterHashes = hashes
            end
        end
    end
    assert(masterHashes, "В requiredDataFiles.json отсутствует CRC Morrowind.esm")
    return masterHashes
end
local function prepare()
    local data = jsonInterface.load("custom/BTWCraftCatalog186.json")
    assert(type(data)=="table" and data.schema==1 and type(data.masters)=="table",
        "Отсутствует или повреждён data/custom/BTWCraftCatalog186.json")
    local blocklist = jsonInterface.load(trade.blacklist)
    assert(type(blocklist)=="table" and next(blocklist), "Отсутствует или повреждён data/"..trade.blacklist)
    local hashes = configuredMasters()
    local combined, ids = {}, {}
    for i, hash in ipairs(hashes) do
        local key = type(hash)=="number" and ("%08X"):format(hash) or type(hash)=="string" and hash:upper():gsub("^0X", "")
        local set = key and data.masters[key]
        assert(set and set.items, "Для Morrowind.esm с CRC "..tostring(hash).." нужен каталог этой сборки")
        if i == 1 then
            combined = set.items
        else
            for id, row in pairs(combined) do
                local other = set.items[id]
                if not other or row[2] ~= other[2] or row[3] ~= other[3] or row[4] ~= other[4] or row[5] ~= other[5] then
                    combined[id] = nil
                else
                    -- Economy stays single-valued while the server accepts either master.
                    row[1] = math.min(row[1], other[1])
                    row[6] = row[6] == true and other[6] == true
                end
            end
        end
    end
    for _, entry in pairs(blocklist) do
        assert(type(entry) == "table" and type(entry.refId) == "string", "Invalid quest blacklist entry")
        ids[entry.refId:lower()] = true
    end
    catalog, questIds = combined, ids
    for _, id in ipairs({gold, scroll, golden, crystal, challenge, unpack(sphereIds)}) do
        local row = metadata(id, 1)
        assert(row and not row[4], "Crafting resource has no carryable record: " .. id)
    end
    local options = {}
    for id, row in pairs(catalog) do
        if row[5] ~= 0 and not row[4] and not protected[id] then options[#options + 1] = {id=id, value=row[1], origin=row[5]} end
    end
    table.sort(options, function(a,b)
        if a.origin ~= b.origin then return a.origin < b.origin end
        if a.value ~= b.value then return a.value > b.value end
        return a.id < b.id
    end)
    assert(#options > 0, "No recipes for the configured master")
    recipes = options
end

function M.cost(value)
    local rank = math.min(1, math.max(0, (value - 5000) / 95000))
    return 10 + math.floor(rank * 90), 250000 + math.floor(rank * 9750000)
end
function M.reward(value, rng)
    local amount = math.sqrt(math.max(0, value) / 100000)
    local rank = math.min(1, amount)
    local roll = rng(1, 10000)
    -- Cumulative probabilities increase for every quality cutoff.
    if roll <= 300 * rank then return crystal, 1 + math.floor(amount) end
    if roll <= 800 * rank then return golden, 1 + math.floor(amount) end
    if roll <= 1500 * rank then return challenge, 1 + math.floor(amount) end
    if roll <= 2700 * rank then return scroll, 1 + math.floor(amount * 2) end
    if roll <= 2000 + 4300 * rank then return gold, rng(10, 50) + math.floor(value / 100) end
    return sphereIds[rng(1, #sphereIds)], 1 + math.floor(amount * 2)
end
local function player(pid)
    local p = Players[pid]
    return p and p:IsLoggedIn() and p or nil
end
local function auction() return package.loaded["custom.btwAuction"] end
local nextLoad, loadError = 0, nil
local function ensureCatalog()
    if recipes then return true end
    local now=tes3mp.GetMillisecondsSinceServerStart()
    if now<nextLoad then return false end
    nextLoad=now+10000
    local ok,err=pcall(prepare)
    if ok then
        loadError=nil
        tes3mp.LogMessage(enumerations.log.INFO,"[BTWCraft186] Рецептов: "..#recipes)
        return true
    end
    catalog,questIds,recipes=nil,nil,nil
    local reason=tostring(err):gsub("^.-:%d+: ","")
    if reason~=loadError then
        loadError=reason
        tes3mp.LogMessage(enumerations.log.ERROR,"[BTWCraft186] "..reason)
    end
    return false
end
local function unavailable(pid,session,now)
    if not ensureCatalog() then return loadError or "Каталог крафта ещё загружается. Обновите страницу." end
    local a=auction()
    if not a then return "Модуль синхронизации инвентаря не загружен." end
    if not a.CraftReady186(pid) then
        if a.CraftStorageReady186 and not a.CraftStorageReady186() then return "Хранилище инвентаря недоступно. Проверьте журнал BTWAuction." end
        if a.ready and session.ready and (not session.inventoryHello or now-session.inventoryHello>=1000) then
            session.inventoryHello=now
            a.ready(pid,{"btwauctionready","2"})
        end
        if not a.CraftReady186(pid) then return "Инвентарь ещё синхронизируется. Обновите страницу." end
    end
end
local function hex(value) return (value:gsub(".", function(c) return ("%02x"):format(c:byte()) end)) end
local function emit(pid, request, kind, ...)
    local f = {"@BC1", tostring(request), kind, ...}
    for i = 4, #f do f[i] = tostring(f[i]) end
    tes3mp.SendMessage(pid, table.concat(f, "|") .. "\n", false)
end
local function errorTo(pid, req, text) emit(pid, req, "E", hex(text)) end
local function freeItems(p)
    local items, equipment, seen = {}, {}, 0
    for _, v in pairs(p.data.equipment or {}) do
        if v.refId then
            local id = v.refId:lower()
            equipment[id] = equipment[id] or {}
            table.insert(equipment[id], v)
        end
    end
    for _, v in pairs(p.data.inventory or {}) do
        seen = seen + 1
        if seen > maxInventory then return end
        local it = inventory.item(v)
        if it and not v.bound then
            local id = it.refId:lower()
            local free = true
            for _, equipped in ipairs(equipment[id] or {}) do
                if inventory.same(equipped, it) then free = false; break end
            end
            if free then items[#items + 1] = it end
        end
    end
    return items
end
local function exchangeAvailable(items)
    local amount = 0
    for _, item in ipairs(items) do
        if spheres[item.refId:lower()] then amount = math.min(2147483647, amount + item.count) end
    end
    return amount
end
local function snapshot(pid, req, tab, page, p, s)
    local rows = recipes
    local exchangeCount = 0
    if tab == 1 then
        local free = freeItems(p)
        if not free then return errorTo(pid, req, "Инвентарь превышает допустимый размер.") end
        exchangeCount = exchangeAvailable(free)
        rows = {}
        local checked = {}
        for _, item in ipairs(free) do
            local id = item.refId:lower()
            if checked[id] == nil then checked[id] = disassemblyMetadata(id) or false end
            if checked[id] then rows[#rows + 1] = {item=item, value=checked[id][1]} end
        end
        table.sort(rows, function(a,b) return a.item.refId:lower() < b.item.refId:lower() end)
    end
    page = math.min(page, math.max(0, math.floor((#rows - 1) / pageSize)))
    serial = serial % 2147483646 + 1
    local count = math.min(pageSize, #rows - page * pageSize)
    s.quote = {tab=tab, nonce=serial, rows={}, expires=os.time()+90}
    emit(pid, req, "B", tab, page, #rows, serial, exchangeCount, count)
    for i = 1, count do
        local row = rows[page * pageSize + i]
        if tab == 2 then
            local current = metadata(row.id, 1)
            row = {id=row.id, value=current and current[1] or row.value, origin=row.origin}
        end
        s.quote.rows[i] = row
        local item = row.item or {refId=row.id, count=1, charge=-1, enchantmentCharge=-1, soul=""}
        local sphereCount, drakes = M.cost(row.value)
        emit(pid, req, "I", i, hex(item.refId), item.count, item.charge,
            (("%.9f"):format(item.enchantmentCharge):gsub(",", ".")), hex(item.soul),
            row.value, sphereCount, drakes, row.origin or 0)
    end
    emit(pid, req, "Z")
end

local function add(ref, count)
    return {item={refId=ref, count=1, charge=-1, enchantmentCharge=-1, soul=""}, count=count}
end
local function collect(items, predicate, count, deltas)
    for _, item in ipairs(items) do
        if predicate(item.refId:lower()) then
            local take = math.min(item.count, count)
            deltas[#deltas + 1] = {item=item, count=-take}
            count = count - take
            if count == 0 then return true end
        end
    end
    return false
end
local function act(pid, req, s, p, tab, nonce, index)
    local a = auction()
    local quote = s.quote
    if not quote or quote.tab ~= tab or quote.nonce ~= nonce or os.time() > quote.expires then
        return errorTo(pid, req, "Выбор устарел. Обновите страницу.")
    end
    s.quote = nil
    local drop = package.loaded["custom.btwDropConfirm"]
    if a.isSynchronizing(pid) or (drop and drop.pending and drop.pending[pid]) then
        return errorTo(pid, req, "Инвентарь синхронизируется. Обновите страницу через несколько секунд.")
    end
    local free, deltas, ref, count = freeItems(p), {}, nil, 0
    if not free then return errorTo(pid, req, "Инвентарь превышает допустимый размер.") end
    if index == 0 and tab == 1 then
        if not collect(free, function(id) return spheres[id] end, 40, deltas) then
            return errorTo(pid, req, "Нужно 40 сфер навыков и атрибутов.")
        end
        ref, count = challenge, 1
    else
        local row = quote.rows[index]
        local id = row and (row.id or row.item.refId):lower()
        local meta
        if id then
            if tab == 1 then meta = disassemblyMetadata(id)
            else meta = metadata(id, 1) end
        end
        if not meta then return errorTo(pid, req, "Предмет недоступен для операции.") end
        if meta[1] ~= row.value then return errorTo(pid, req, "Цена предмета изменилась. Обновите страницу.") end
        if tab == 1 then
            local found = false
            for _, item in ipairs(free) do
                if inventory.same(item, row.item) then found = true; break end
            end
            if not found then return errorTo(pid, req, "Предмет уже изменился или перемещён.") end
            deltas[1] = {item=row.item, count=-1}
            ref, count = M.reward(meta[1], math.random)
        else
            local n, g = M.cost(meta[1])
            for _, coin in ipairs(craftCurrencies) do
                if not collect(free, function(id) return id == coin end, coin == gold and g or n, deltas) then
                    return errorTo(pid, req, "Не хватает ресурсов для создания.")
                end
                if #deltas > 127 then return errorTo(pid, req, "Слишком много отдельных стопок ресурсов.") end
            end
            if math.random(1,2) == 1 then ref, count = id, 1 end
        end
    end
    if ref then deltas[#deltas + 1] = add(ref, count) end
    if not a.ApplyCraft186(pid, deltas) then return errorTo(pid, req, "Операция не подтверждена. Обновите страницу.") end
    emit(pid, req, "D", hex(ref or ""), count)
end
function M.command(pid, cmd)
    local p = player(pid)
    if not p or type(cmd) ~= "table" or #cmd > 6 then return end
    if cmd[2] == "ready" and #cmd == 2 then
        local now = tes3mp.GetMillisecondsSinceServerStart()
        local s = sessions[pid]
        if not s then s = {tokens=8,clock=now}; sessions[pid]=s end
        if not s.hello or now < s.hello or now-s.hello>=1000 then
            s.hello=now
            local a=auction()
            -- The craft client uses the same native SET/ACK receiver as the
            -- auction client. Negotiate it through the existing readiness path.
            if a and a.ready and not a.CraftReady186(pid) then
                s.inventoryHello=now
                a.ready(pid,{"btwauctionready","2"})
            end
            s.ready=true;emit(pid,0,"V")
        end
        return
    end
    local req = tonumber(cmd[2])
    if not inventory.integer(req, 1, 2147483647) then return end
    local now = tes3mp.GetMillisecondsSinceServerStart()
    local s = sessions[pid]
    if not s then s = { tokens=8, clock=now }; sessions[pid] = s end
    if now < s.clock then s.clock = now end
    s.tokens = math.min(8, s.tokens + (now - s.clock) / 250)
    s.clock = now
    if s.tokens < 1 then return end
    s.tokens = s.tokens - 1
    local reason=unavailable(pid,s,now)
    if reason then return errorTo(pid,req,reason) end
    local op, tab, arg = cmd[3], tonumber(cmd[4]), tonumber(cmd[5])
    if not inventory.integer(tab, 1, 2) then return end
    if op == "page" and #cmd == 5 and inventory.integer(arg, 0, 100000) then
        return snapshot(pid, req, tab, arg, p, s)
    end
    local index = tonumber(cmd[6])
    if op == "act" and #cmd == 6 and inventory.integer(arg, 1, 2147483647)
        and inventory.integer(index, 0, pageSize) and (tab == 1 or index > 0) then
        return act(pid, req, s, p, tab, arg, index)
    end
end
function M.open(pid, tab)
    if not player(pid) then return end
    if not sessions[pid] or not sessions[pid].ready then
        tes3mp.SendMessage(pid,"[Крафт] Клиент ещё подключает окно крафта.\n",false)
        return
    end
    emit(pid, 0, "O", type(tab) == "number" and tab or 1)
end
local function clear(_, pid) sessions[pid] = nil end
customEventHooks.registerHandler("OnPlayerDisconnect", clear)
customEventHooks.registerHandler("OnPlayerAuthentified", clear)
-- The dispatcher merges hook returns into eventStatus. Keep the readiness
-- boolean local to the catalogue/page code.
customEventHooks.registerHandler("OnServerPostInit",function()
    ensureCatalog()
end)
customCommandHooks.registerCommand("craft", M.open)
customCommandHooks.registerCommand("btwcraft", M.command)
return M
