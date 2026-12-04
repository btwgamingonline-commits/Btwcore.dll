-- Протокол @BC1. Каталог создания привязан к Morrowind.esm, разбор — к составу файлов.
local inventory = require("custom.btwAuctionCore")
local trade = require("custom.btwAuctionConfig")
local quest = require("custom.btwQuestDropPolicy78")
local M = {}
local catalog, disassemblyCatalog, enchantmentCatalog, questIds, recipes
local sessions, serial = {}, 0
local pageSize, maxInventory = 14, 8192
local widePageSize, maxBulkUnits, maxCraftDeltas = 128, 8192, 128
local protected, spheres, sphereIds = {}, {}, {}
local stationIngredients = {}

-- ============ ЗАЩИЩЁННЫЕ РЕСУРСЫ ============
for _, entry in ipairs(trade.currencies) do
    if entry and entry.id then protected[entry.id:lower()] = true end
end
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

-- ============ ДИНАМИЧЕСКИЕ ИНГРЕДИЕНТЫ СТАНЦИЙ ============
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

-- ============ ДОСТУП К RECORD STORE ============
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
    return protected[id] or stationIngredients[id] or id:find("^aaa_nerevar_fallen_")
        or id:find("^gold_") or questIds[id] or quest.IsQuestItem(id)
end

-- ============ ПРАВИЛО РАЗБОРА ============
local function disassemblyType(row)
    if row[4] then return false end
    if row[2] == "weapon" then return inventory.integer(row[3], 0, 10) end
    return row[2] == "armor" or row[2] == "clothing"
end

local function hasEnchantment(id, depth)
    if depth > 8 then return false end
    local record, kind = lookup(id)
    if not record then return enchantmentCatalog[id] == true end
    if kind ~= "enchantment" or type(record) ~= "table" then return false end
    if type(record.effects) == "table" and next(record.effects) then return true end
    return type(record.baseId) == "string" and record.baseId ~= ""
        and hasEnchantment(record.baseId:lower(), depth + 1)
end

-- ============ МЕТАДАННЫЕ ПРЕДМЕТА ============
local function metadata(id, depth, disassembling)
    if depth > 8 then return end
    local row = catalog[id]
    if disassembling then
        if protectedId(id) or (row and not disassemblyType(row)) then return end
        row = disassemblyCatalog[id]
        if row and not disassemblyType(row) then return end
    end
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
    local flags = tonumber(record.flags)
    local excluded = (category == "light" and (flags and math.floor(flags / 2) % 2 ~= 1 or not flags and not inherited))
        or (category == "miscellaneous" and record.keyState ~= nil and record.keyState ~= false)
    local value = record.value ~= nil and tonumber(record.value) or (inherited and inherited[1]) or 0
    if not inventory.integer(value, 0, 2147483647) then return end
    local enchanted = base ~= "" and inherited[6] == true
    if disassembling and record.enchantmentId ~= nil then
        enchanted = type(record.enchantmentId) == "string" and record.enchantmentId ~= ""
            and hasEnchantment(record.enchantmentId:lower(), 1)
    end
    local result = {value, category, subtype or -1, excluded or (inherited and inherited[4]) or false, 0, enchanted}
    if not disassembling or disassemblyType(result) then return result end
end

local function disassemblyMetadata(id)
    local row = metadata(id, 1, true)
    if row and row[6] == true then return row end
end

function M.CanDisassemble(id)
    return recipes ~= nil and type(id) == "string" and disassemblyMetadata(id:lower()) ~= nil
end

-- ============ ПРОВЕРКА МАСТЕР-ФАЙЛОВ ============
local function checksum(hash)
    if type(hash) == "string" then
        hash = hash:upper():gsub("^0X", "")
        hash = #hash <= 8 and hash:match("^%x+$") and tonumber(hash, 16)
    end
    if inventory.integer(hash, 0, 4294967295) then return ("%08X"):format(hash) end
end

local function configuredContent()
    assert(config.enforceDataFiles, "Включите проверку файлов клиента в конфигурации TES3MP")
    local required = jsonInterface.load("requiredDataFiles.json")
    assert(type(required) == "table" and #required > 0, "Отсутствует data/requiredDataFiles.json")

    local files, order, masterHashes = {}, {}, {}
    local hasPlugins, orderKnown = false, true
    for _, entry in ipairs(required) do
        assert(type(entry) == "table" and next(entry), "Некорректная запись requiredDataFiles.json")
        local count = 0
        for filename, hashes in pairs(entry) do
            assert(type(filename) == "string" and type(hashes) == "table", "Некорректная запись requiredDataFiles.json")
            local lname = filename:lower()
            count = count + 1
            if files[lname] then
                orderKnown = false
            else
                files[lname] = true
                order[#order + 1] = {name = lname, hashes = hashes}
            end
            if lname == "morrowind.esm" then
                assert(#hashes > 0, "В requiredDataFiles.json отсутствует CRC Morrowind.esm")
                for _, hash in ipairs(hashes) do masterHashes[#masterHashes + 1] = hash end
            else
                hasPlugins = true
            end
        end
        if count ~= 1 then orderKnown = false end
    end
    for _, name in pairs(clientDataFiles or {}) do
        if type(name) == "string" and not files[name:lower()] then
            hasPlugins, orderKnown = true, false
        end
    end
    assert(#masterHashes > 0, "В requiredDataFiles.json отсутствует CRC Morrowind.esm")
    if not hasPlugins then return masterHashes end
    return masterHashes, orderKnown and order or {}
end

local function intersect(items, other)
    if not items then return other end
    local shared = {}
    for id, row in pairs(items) do
        local match = other[id]
        if match and row[2] == match[2] and row[3] == match[3]
            and row[4] == match[4] and row[5] == match[5] then
            shared[id] = {math.min(row[1], match[1]), row[2], row[3], row[4], row[5],
                row[6] == true and match[6] == true}
        end
    end
    return shared
end

local function intersectEnchantments(first, other)
    other = type(other) == "table" and other or {}
    if not first then return other end
    local shared = {}
    for id, verified in pairs(first) do
        if verified == true and other[id] == true then shared[id] = true end
    end
    return shared
end

local function indexedEquipment(order, profiles)
    if #order == 0 or type(profiles) ~= "table" then return end
    local available = 0
    for _ in pairs(profiles) do available = available + 1 end

    local choices, combinations = {}, 1
    for i, entry in ipairs(order) do
        if entry.name:find("[|\r\n]") then return end
        local ids, seen = {}, {}
        for _, hash in ipairs(entry.hashes) do
            local crc = checksum(hash)
            if not crc then return end
            if not seen[crc] then
                seen[crc] = true
                ids[#ids + 1] = entry.name .. "=" .. crc
            end
        end
        combinations = combinations * #ids
        if #ids == 0 or combinations > available then return end
        choices[i] = ids
    end

    -- TES3MP accepts each listed checksum independently. Only expose items
    -- whose metadata is known for every installed combination.
    local shared, enchants, parts = nil, nil, {}
    local function visit(i)
        if i > #choices then
            local profile = profiles[table.concat(parts, "|")]
            if type(profile) ~= "table" or type(profile.items) ~= "table" then return false end
            shared = intersect(shared, profile.items)
            enchants = intersectEnchantments(enchants, profile.enchantments)
            return true
        end
        for _, part in ipairs(choices[i]) do
            parts[i] = part
            if not visit(i + 1) then return false end
        end
        return true
    end
    if visit(1) then return shared, enchants end
end

-- ============ ЗАГРУЗКА КАТАЛОГА ============
local function prepare()
    local data = jsonInterface.load("custom/BTWCraftCatalog186.json")
    assert(type(data) == "table" and data.schema == 1 and type(data.masters) == "table",
        "Отсутствует или повреждён data/custom/BTWCraftCatalog186.json")
    local blocklist = jsonInterface.load(trade.blacklist)
    assert(type(blocklist) == "table" and next(blocklist), "Отсутствует или повреждён data/" .. trade.blacklist)
    local hashes, order = configuredContent()
    local combined, enchants, ids = nil, nil, {}
    for _, hash in ipairs(hashes) do
        local key = checksum(hash)
        local set = key and data.masters[key]
        assert(set and type(set.items) == "table", "Для Morrowind.esm с CRC " .. tostring(hash) .. " нужен каталог этой сборки")
        combined = intersect(combined, set.items)
        enchants = intersectEnchantments(enchants, set.enchantments)
    end
    for _, entry in pairs(blocklist) do
        assert(type(entry) == "table" and type(entry.refId) == "string", "Invalid quest blacklist entry")
        ids[entry.refId:lower()] = true
    end
    catalog, questIds = combined, ids
    if order then
        disassemblyCatalog, enchantmentCatalog = indexedEquipment(order, data.loadOrders)
        if not disassemblyCatalog then
            disassemblyCatalog, enchantmentCatalog = {}, {}
            tes3mp.LogMessage(enumerations.log.WARN or enumerations.log.INFO,
                "[BTWCraft186] Для разбора статических предметов нужен индекс текущего списка ESM/ESP и его CRC.")
        end
    else
        disassemblyCatalog, enchantmentCatalog = combined, enchants
    end
    for _, id in ipairs({gold, scroll, golden, crystal, challenge, unpack(sphereIds)}) do
        local row = metadata(id, 1)
        assert(row and not row[4], "Crafting resource has no carryable record: " .. id)
    end
    local options = {}
    for id, row in pairs(catalog) do
        if row[5] ~= 0 and not row[4] and not protected[id] then
            options[#options + 1] = {id = id, value = row[1], origin = row[5]}
        end
    end
    table.sort(options, function(a, b)
        if a.origin ~= b.origin then return a.origin < b.origin end
        if a.value ~= b.value then return a.value > b.value end
        return a.id < b.id
    end)
    assert(#options > 0, "No recipes for the configured master")
    recipes = options
end

-- ============ СТОИМОСТЬ И НАГРАДА ============
function M.cost(value)
    local rank = math.min(1, math.max(0, (value - 5000) / 95000))
    return 10 + math.floor(rank * 90), 250000 + math.floor(rank * 9750000)
end

function M.reward(value, rng)
    local amount = math.sqrt(math.max(0, value) / 100000)
    local rank = math.min(1, amount)
    local roll = rng(1, 10000)
    if roll <= 300 * rank then return crystal, 1 + math.floor(amount) end
    if roll <= 800 * rank then return golden, 1 + math.floor(amount) end
    if roll <= 1500 * rank then return challenge, 1 + math.floor(amount) end
    if roll <= 2700 * rank then return scroll, 1 + math.floor(amount * 2) end
    if roll <= 2000 + 4300 * rank then return gold, rng(10, 50) + math.floor(value / 100) end
    return sphereIds[rng(1, #sphereIds)], 1 + math.floor(amount * 2)
end

-- ============ ИГРОК И AUCTION ============
local function player(pid)
    local p = Players[pid]
    return p and p:IsLoggedIn() and p or nil
end

local function auction() return package.loaded["custom.btwAuction"] end

-- ============ LAZY-ЗАГРУЗКА КАТАЛОГА ============
local nextLoad, loadError = 0, nil
local function ensureCatalog()
    if recipes then return true end
    local now = tes3mp.GetMillisecondsSinceServerStart()
    if now < nextLoad then return false end
    nextLoad = now + 10000
    local ok, err = pcall(prepare)
    if ok then
        loadError = nil
        tes3mp.LogMessage(enumerations.log.INFO, "[BTWCraft186] Рецептов: " .. #recipes)
        return true
    end
    catalog, disassemblyCatalog, enchantmentCatalog, questIds, recipes = nil, nil, nil, nil, nil
    local reason = tostring(err):gsub("^.-:%d+: ", "")
    if reason ~= loadError then
        loadError = reason
        tes3mp.LogMessage(enumerations.log.ERROR, "[BTWCraft186] " .. reason)
    end
    return false
end

-- ============ ГОТОВНОСТЬ ИНВЕНТАРЯ ============
local function unavailable(pid, session, now)
    if not ensureCatalog() then return loadError or "Каталог крафта ещё загружается. Обновите страницу." end
    local a = auction()
    if not a then return "Модуль синхронизации инвентаря не загружен." end
    if not a.CraftReady186(pid) then
        if a.CraftStorageReady186 and not a.CraftStorageReady186() then
            return "Хранилище инвентаря недоступно. Проверьте журнал BTWAuction."
        end
        if a.ready and session.ready and (not session.inventoryHello or now - session.inventoryHello >= 1000) then
            session.inventoryHello = now
            a.ready(pid, {"btwauctionready", "2"})
        end
        if not a.CraftReady186(pid) then return "Инвентарь ещё синхронизируется. Обновите страницу." end
    end
end

-- ============ ПРОТОКОЛ @BC1 ============
local function hex(value) return (value:gsub(".", function(c) return ("%02x"):format(c:byte()) end)) end

local function emit(pid, request, kind, ...)
    local f = {"@BC1", tostring(request), kind, ...}
    for i = 4, #f do f[i] = tostring(f[i]) end
    tes3mp.SendMessage(pid, table.concat(f, "|") .. "\n", false)
end

local function errorTo(pid, req, text) emit(pid, req, "E", hex(text)) end

-- ============ СВОБОДНЫЕ ПРЕДМЕТЫ ИНВЕНТАРЯ ============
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
        if spheres[item.refId:lower()] then
            amount = math.min(2147483647, amount + item.count)
        end
    end
    return amount
end

-- ============ СНИМОК СТРАНИЦЫ ============
local function salvageRows(free)
    local rows, checked = {}, {}
    for _, item in ipairs(free) do
        local id = item.refId:lower()
        if checked[id] == nil then checked[id] = disassemblyMetadata(id) or false end
        if checked[id] then rows[#rows + 1] = {item = item, value = checked[id][1]} end
    end
    table.sort(rows, function(a, b)
        local x, y = a.item, b.item
        if x.refId ~= y.refId then return x.refId < y.refId end
        if x.charge ~= y.charge then return x.charge < y.charge end
        if x.enchantmentCharge ~= y.enchantmentCharge then return x.enchantmentCharge < y.enchantmentCharge end
        if x.soul ~= y.soul then return x.soul < y.soul end
        return x.count < y.count
    end)
    return rows
end

local function bulkCount(rows)
    if #rows >= maxCraftDeltas then return 0 end
    local count = 0
    for _, row in ipairs(rows) do
        count = count + row.item.count
        if count > maxBulkUnits then return 0 end
    end
    return count
end

local function snapshot(pid, req, tab, page, p, s, wide)
    local rows = recipes
    local exchangeCount = 0
    if tab == 1 then
        local free = freeItems(p)
        if not free then return errorTo(pid, req, "Инвентарь превышает допустимый размер.") end
        exchangeCount = exchangeAvailable(free)
        rows = salvageRows(free)
    end
    local span = wide and widePageSize or pageSize
    page = math.min(page, math.max(0, math.floor((#rows - 1) / span)))
    serial = serial % 2147483646 + 1
    local count = math.min(span, #rows - page * span)
    s.quote = {tab = tab, nonce = serial, rows = {}, expires = os.time() + 90}
    if wide then
        emit(pid, req, "B", tab, page, #rows, serial, exchangeCount, count, span)
    else
        emit(pid, req, "B", tab, page, #rows, serial, exchangeCount, count)
    end
    for i = 1, count do
        local row = rows[page * span + i]
        if tab == 2 then
            local current = metadata(row.id, 1)
            row = {id = row.id, value = current and current[1] or row.value, origin = row.origin}
        end
        s.quote.rows[i] = row
        local item = row.item or {refId = row.id, count = 1, charge = -1, enchantmentCharge = -1, soul = ""}
        local sphereCount, drakes = M.cost(row.value)
        emit(pid, req, "I", i, hex(item.refId), item.count, item.charge,
            (("%.9f"):format(item.enchantmentCharge):gsub(",", ".")), hex(item.soul),
            row.value, sphereCount, drakes, row.origin or 0)
    end
    if tab == 1 then
        local units = bulkCount(rows)
        if units > 0 then s.quote.bulk = rows end
        emit(pid, req, "A", units)
    end
    emit(pid, req, "Z")
end

-- ============ ВЫПОЛНЕНИЕ ДЕЙСТВИЯ ============
local function add(ref, count)
    return {item = {refId = ref, count = 1, charge = -1, enchantmentCharge = -1, soul = ""}, count = count}
end

local function collect(items, predicate, count, deltas)
    for _, item in ipairs(items) do
        if predicate(item.refId:lower()) then
            local take = math.min(item.count, count)
            deltas[#deltas + 1] = {item = item, count = -take}
            count = count - take
            if count == 0 then return true end
        end
    end
    return false
end

local function assembleBulk(quoted, free)
    local rows = salvageRows(free)
    if #rows ~= #quoted then return end
    for i, row in ipairs(rows) do
        local previous = quoted[i]
        if row.item.count ~= previous.item.count or row.value ~= previous.value
            or not inventory.same(row.item, previous.item) then return end
    end

    local deltas, rewards, units = {}, {}, 0
    for i, row in ipairs(rows) do
        deltas[i] = {item = row.item, count = -row.item.count}
        units = units + row.item.count
        for _ = 1, row.item.count do
            local ref, count = M.reward(row.value, math.random)
            rewards[ref] = (rewards[ref] or 0) + count
        end
    end
    for ref, count in pairs(rewards) do deltas[#deltas + 1] = add(ref, count) end
    return deltas, units
end

local function act(pid, req, s, p, tab, nonce, index, bulk)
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
    if bulk then
        if not quote.bulk then return errorTo(pid, req, "Массовый разбор недоступен для этого инвентаря.") end
        local items, units = assembleBulk(quote.bulk, free)
        if not items then return errorTo(pid, req, "Инвентарь изменился. Проверьте список и подтвердите заново.") end
        if #items > maxCraftDeltas then
            return errorTo(pid, req, "Слишком много отдельных стопок. Уберите часть вещей и повторите разбор.")
        end
        if not a.ApplyCraft186(pid, items) then return errorTo(pid, req, "Операция не подтверждена. Обновите страницу.") end
        return emit(pid, req, "F", units)
    end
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
            deltas[1] = {item = row.item, count = -1}
            ref, count = M.reward(meta[1], math.random)
        else
            local n, g = M.cost(meta[1])
            for _, coin in ipairs(craftCurrencies) do
                if not collect(free, function(cid) return cid == coin end, coin == gold and g or n, deltas) then
                    return errorTo(pid, req, "Не хватает ресурсов для создания.")
                end
                if #deltas >= maxCraftDeltas then return errorTo(pid, req, "Слишком много отдельных стопок ресурсов.") end
            end
            if math.random(1, 2) == 1 then ref, count = id, 1 end
        end
    end
    if ref then deltas[#deltas + 1] = add(ref, count) end
    if not a.ApplyCraft186(pid, deltas) then
        return errorTo(pid, req, "Операция не подтверждена. Обновите страницу.")
    end
    emit(pid, req, "D", hex(ref or ""), count)
end

-- ============ ОСНОВНАЯ КОМАНДА ============
function M.command(pid, cmd)
    local p = player(pid)
    if not p or type(cmd) ~= "table" or #cmd > 6 then return end

    if cmd[2] == "ready" and #cmd == 2 then
        local now = tes3mp.GetMillisecondsSinceServerStart()
        local s = sessions[pid]
        if not s then s = {tokens = 8, clock = now}; sessions[pid] = s end
        if not s.hello or now < s.hello or now - s.hello >= 1000 then
            s.hello = now
            local a = auction()
            if a and a.ready and not a.CraftReady186(pid) then
                s.inventoryHello = now
                a.ready(pid, {"btwauctionready", "2"})
            end
            s.ready = true
            emit(pid, 0, "W")
            emit(pid, 0, "V")
        end
        return
    end

    local req = tonumber(cmd[2])
    if not inventory.integer(req, 1, 2147483647) then return end

    -- Rate limit: 8 токенов, восстановление 1/250 мс
    local now = tes3mp.GetMillisecondsSinceServerStart()
    local s = sessions[pid]
    if not s then s = {tokens = 8, clock = now}; sessions[pid] = s end
    if now < s.clock then s.clock = now end
    s.tokens = math.min(8, s.tokens + (now - s.clock) / 250)
    s.clock = now
    if s.tokens < 1 then return end
    s.tokens = s.tokens - 1

    local reason = unavailable(pid, s, now)
    if reason then return errorTo(pid, req, reason) end

    local op, tab, arg = cmd[3], tonumber(cmd[4]), tonumber(cmd[5])
    if not inventory.integer(tab, 1, 2) then return end

    if (op == "page" or (op == "list" and tab == 1)) and #cmd == 5 and inventory.integer(arg, 0, 100000) then
        return snapshot(pid, req, tab, arg, p, s, op == "list")
    end
    if op == "all" and #cmd == 5 and tab == 1 and inventory.integer(arg, 1, 2147483647) then
        return act(pid, req, s, p, tab, arg, 0, true)
    end

    local index = tonumber(cmd[6])
    if op == "act" and #cmd == 6 and inventory.integer(arg, 1, 2147483647)
        and inventory.integer(index, 0, tab == 1 and widePageSize or pageSize) and (tab == 1 or index > 0) then
        return act(pid, req, s, p, tab, arg, index)
    end
end

-- ============ ОТКРЫТИЕ ОКНА ============
function M.open(pid, tab)
    if not player(pid) then return end
    if not sessions[pid] or not sessions[pid].ready then
        tes3mp.SendMessage(pid, "[Крафт] Клиент ещё подключает окно крафта.\n", false)
        return
    end
    emit(pid, 0, "O", type(tab) == "number" and tab or 1)
end

-- ============ РЕГИСТРАЦИЯ ХУКОВ ============
local function clear(_, pid) sessions[pid] = nil end
customEventHooks.registerHandler("OnPlayerDisconnect", clear)
customEventHooks.registerHandler("OnPlayerAuthentified", clear)
customEventHooks.registerHandler("OnServerPostInit", function(status)
    if not status or status.validCustomHandlers ~= false then ensureCatalog() end
    return status or {}
end)

customCommandHooks.registerCommand("craft", M.open)
customCommandHooks.registerCommand("btwcraft", M.command)
return M
