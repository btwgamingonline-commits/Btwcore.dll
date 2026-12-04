-- BTW JSON guard RC3 / TES3MP 0.8.1
-- Keeps malformed custom JSON from aborting the Lua VM and replaces direct
-- truncate-then-write persistence with a small atomic write.
local J = jsonInterface
if J == nil or J.__btwJsonGuardInstalled then return J end

local originalLoad = J.load
local originalSave = J.save
local originalQuickSave = J.quicksave
local ioLibrary = function() return J.ioLibrary end
local guardedBackend = ioLibrary()
local originalOpen = guardedBackend and guardedBackend.open
local originalStandardOpen = io and io.open
local originalLookup = tes3mp and tes3mp.GetCaseInsensitiveFilename
J.__btwJsonGuardInstalled = true
J.__btwJsonGuardVersion = "RC3"
local tempCounter = 0
local function openRaw(path, mode)
    local lib = ioLibrary()
    local opener = lib == guardedBackend and originalOpen or (lib == io and originalStandardOpen or (lib and lib.open))
    if type(opener) ~= "function" then return nil end
    return opener(path, mode)
end

local function homePath(fileName)
    return tostring(config.dataPath or ".") .. "/" .. tostring(fileName or "")
end
local function safeName(fileName)
    if type(fileName) ~= "string" or fileName == "" then return false end
    if fileName:find("\0", 1, true) or fileName:sub(1, 1) == "/" or fileName:sub(1, 1) == "\\" then return false end
    if fileName:match("^%a:[/\\]") or fileName:match("%.%.[/\\]") or fileName:match("[/\\]%.%.$")
        or fileName == ".." or fileName:match("^%.%.[/\\]") then return false end
    return true
end
local function log(level, message)
    if tes3mp and tes3mp.LogMessage and enumerations and enumerations.log then
        tes3mp.LogMessage(level or enumerations.log.WARN, "[BTWJsonGuard] " .. tostring(message))
    end
end
local function isCustom(fileName)
    return fileName == "custom" or fileName:sub(1, 7) == "custom/" or fileName:sub(1, 7) == "custom\\"
end
local function optionalFallback(fileName)
    if fileName:find("RPGLeaders.json", 1, true) then return { fractions = {} } end
    if fileName == "custom/kanaHousing.json" then return { houses = {}, cells = {}, owners = {} } end
    return {}
end
local function readRaw(fileName)
    local lib = ioLibrary()
    if not lib or type(lib.open) ~= "function" then return nil end
    local ok, file = pcall(openRaw, homePath(fileName), "r")
    if not ok or not file then return nil end
    local okRead, content = pcall(file.read, file, "*all")
    pcall(file.close, file)
    return okRead and content or nil
end
local function method(file, name)
    local ok, value = pcall(function() return file[name] end)
    return ok and type(value) == "function" and value or nil
end
local function fileExists(fileName)
    local lib = ioLibrary()
    if not lib or type(lib.open) ~= "function" then return nil end
    local ok, file, _, code = pcall(openRaw, homePath(fileName), "rb")
    if ok and file then pcall(file.close, file); return true end
    if ok and (code == 2 or code == 3) then return false end -- ENOENT / Windows path-not-found.
    -- Legacy io2 returns only nil on open failure. A same-path rename probes
    -- existence without requiring file-read permission or changing its bytes.
    local renamed, result, _, renameCode = pcall(os.rename, homePath(fileName), homePath(fileName))
    if renamed and result then return true end
    if renamed and (renameCode == 2 or renameCode == 3) then return false end
    return nil -- Permission or I/O error is not proof that the target is absent.
end
local function renameFile(source, destination)
    local ok, result = pcall(os.rename, homePath(source), homePath(destination))
    return ok and result ~= nil and result ~= false
end
local function removeFile(fileName)
    local ok, result = pcall(os.remove, homePath(fileName))
    return ok and result ~= nil and result ~= false
end
local function recoverBackup(fileName)
    local targetExists = fileExists(fileName)
    if targetExists == true then return true end
    if targetExists == nil then return false end
    local backup = fileName .. ".btw-backup"
    local backupExists = fileExists(backup)
    if backupExists == false then return true end
    if backupExists == nil then return false end
    if not renameFile(backup, fileName) then
        log(enumerations.log.ERROR, "Не удалось восстановить JSON из резервной копии " .. fileName)
        return false
    end
    log(enumerations.log.WARN, "Восстановлен JSON после прерванной замены: " .. fileName)
    return true
end
local function relativeJson(path)
    if type(path) ~= "string" then return nil end
    -- Core joins GetDataPath() and "/player/" verbatim. GetDataPath can
    -- already end in a separator; Windows also accepts mixed slashes.
    local prefix = tostring(config.dataPath or "."):gsub("\\", "/"):gsub("/+", "/"):gsub("/+$", "") .. "/"
    local normalized = path:gsub("\\", "/"):gsub("/+", "/")
    if normalized:sub(1, #prefix) ~= prefix then return nil end
    local name = normalized:sub(#prefix + 1)
    if safeName(name) and name:lower():sub(-5) == ".json" then return name end
end
-- CoreScript constructors test existence *before* J.load: players/cells use
-- the native case-insensitive lookup; world/recordstore use io.open. Restore
-- backup gaps at both narrow entry points, never by scanning all accounts.
if type(originalLookup) == "function" then
    tes3mp.GetCaseInsensitiveFilename = function(directory, filename)
        local found = originalLookup(directory, filename)
        if found ~= "invalid" or type(directory) ~= "string" or type(filename) ~= "string"
            or filename:find("[/\\%z]") then return found end
        local separator = directory:sub(-1) == "/" or directory:sub(-1) == "\\"
        local prefix = directory .. (separator and "" or "/")
        if not relativeJson(prefix .. filename) then return found end
        local backup = originalLookup(directory, filename .. ".btw-backup")
        if type(backup) ~= "string" or backup == "invalid" or backup:lower():sub(-11) ~= ".btw-backup" then return found end
        local target = backup:sub(1, #backup - 11)
        local relative = relativeJson(prefix .. target)
        if not relative then return found end
        if recoverBackup(relative) then
            local restored = originalLookup(directory, filename)
            if restored ~= "invalid" then return restored end
        end
        -- Preserve hasAccount/hasEntry even if recovery is temporarily blocked:
        -- the later guarded loader fails closed instead of creating a new file.
        return target
    end
end
local function recoveryOpen(opener)
    return function(path, mode)
        local relative = relativeJson(path)
        if not relative or (mode ~= nil and (type(mode) ~= "string" or mode:sub(1, 1) ~= "r")) then
            return opener(path, mode)
        end
        local ok, file, errorText, code = pcall(opener, path, mode)
        if ok and file then return file, errorText, code end
        if fileExists(relative .. ".btw-backup") == true then
            if not recoverBackup(relative) then
                error("JSON backup exists but recovery failed; refusing to recreate " .. relative)
            end
            local restored, restoredError, restoredCode = opener(path, mode)
            if not restored then error("Recovered JSON remains unreadable; refusing to recreate " .. relative) end
            return restored, restoredError, restoredCode
        end
        -- Constructors must distinguish absent files from permission/I/O
        -- failures, including a standard io backend unable to open a Windows
        -- filename that io2 can see. Only proven absence permits creation.
        if fileExists(relative) ~= false then
            error("JSON read failed without proven absence; refusing to recreate " .. relative)
        end
        if not ok then error(file) end
        return file, errorText, code
    end
end
if guardedBackend and type(originalOpen) == "function" then guardedBackend.open = recoveryOpen(originalOpen) end
if io and io ~= guardedBackend and type(originalStandardOpen) == "function" then io.open = recoveryOpen(originalStandardOpen) end
local function quarantine(fileName)
    local source = homePath(fileName)
    local target = source .. ".corrupt." .. tostring(os.time())
    local ok = os.rename(source, target)
    if not ok then
        for suffix = 1, 9 do
            ok = os.rename(source, target .. "." .. suffix)
            if ok then break end
        end
    end
    if ok then log(enumerations.log.ERROR, "Повреждённый JSON перемещён в " .. fileName .. ".corrupt.*")
    else log(enumerations.log.ERROR, "Не удалось изолировать повреждённый JSON " .. tostring(fileName)) end
end
function J.load(fileName)
    if not safeName(fileName) then
        log(enumerations.log.ERROR, "Отклонён небезопасный путь JSON: " .. tostring(fileName))
        return nil
    end
    -- Windows may not support rename-over-existing. If a process stopped
    -- between target->backup and temp->target, restore the old complete JSON
    -- before the ordinary loader sees a missing player/world file.
    if not recoverBackup(fileName) then
        log(enumerations.log.ERROR, "JSON недоступен для безопасного восстановления: " .. fileName)
        return isCustom(fileName) and optionalFallback(fileName) or nil
    end
    local ok, value = pcall(originalLoad, fileName)
    if ok and value ~= nil then
        if isCustom(fileName) and type(value) ~= "table" then
            log(enumerations.log.ERROR, "Некорректный корень custom JSON " .. tostring(fileName) .. "; использован fallback")
            local raw = readRaw(fileName)
            if raw ~= nil and #raw > 0 then quarantine(fileName) end
            return optionalFallback(fileName)
        end
        if fileName:find("RPGLeaders.json", 1, true) and
            (type(value) ~= "table" or type(value.fractions) ~= "table") then
            log(enumerations.log.ERROR, "Некорректная структура RPGLeaders.json; использован пустой список фракций")
            return { fractions = {} }
        end
        if fileName == "custom/kanaHousing.json" and type(value) == "table" and
            (type(value.houses) ~= "table" or type(value.cells) ~= "table" or type(value.owners) ~= "table") then
            log(enumerations.log.ERROR, "Некорректная структура kanaHousing.json; использована пустая структура домов")
            return { houses = {}, cells = {}, owners = {} }
        end
        return value
    end
    local raw = readRaw(fileName)
    if raw ~= nil and #raw > 0 then quarantine(fileName) end
    -- Optional custom data is always represented by a table after a failed load;
    -- player/world core files remain fail-closed and are handled by CoreScripts.
    if isCustom(fileName) then return optionalFallback(fileName) end
    return nil
end
function J.writeToFile(fileName, content)
    if not safeName(fileName) then
        log(enumerations.log.ERROR, "Отклонён небезопасный путь записи JSON: " .. tostring(fileName))
        return false
    end
    if type(content) ~= "string" then return false end
    local lib = ioLibrary()
    if not lib or type(lib.open) ~= "function" then return false end
    if not recoverBackup(fileName) then return false end
    tempCounter = tempCounter + 1
    local tempName = fileName .. ".tmp." .. tostring(os.time()) .. "." .. tostring(tempCounter)
    local ok, file = pcall(openRaw, homePath(tempName), "w+b")
    if not ok or not file then return false end
    local writer, flusher, closer = method(file, "write"), method(file, "flush"), method(file, "close")
    -- Stock TES3MP Windows io2 has void write()/close() and no flush(). Only
    -- that recognized backend uses close+byte-for-byte readback verification.
    local legacyIO2 = type(lib.fs) == "table" and flusher == nil
    local wrote, writeResult, writeError = false, nil, nil
    if writer then wrote, writeResult, writeError = pcall(writer, file, content) end
    if not wrote or writeResult == false or (not legacyIO2 and writeResult == nil) then
        if closer then pcall(closer, file) end
        removeFile(tempName)
        log(enumerations.log.ERROR, "Ошибка записи временного JSON " .. fileName .. ": " .. tostring(writeError or writeResult))
        return false
    end
    if not legacyIO2 then
        local flushed, flushResult = false, nil
        if flusher then flushed, flushResult = pcall(flusher, file) end
        if not flushed or flushResult == nil or flushResult == false then
            if closer then pcall(closer, file) end
            removeFile(tempName)
            log(enumerations.log.ERROR, "Не удалось сбросить буфер JSON: " .. fileName)
            return false
        end
    end
    local closed, closeResult = false, nil
    if closer then closed, closeResult = pcall(closer, file) end
    if not closed or closeResult == false or (not legacyIO2 and closeResult == nil) then
        removeFile(tempName)
        log(enumerations.log.ERROR, "Не удалось закрыть временный JSON: " .. fileName)
        return false
    end
    if legacyIO2 and readRaw(tempName) ~= content then
        removeFile(tempName)
        log(enumerations.log.ERROR, "Проверка записанного JSON io2 не пройдена: " .. fileName)
        return false
    end
    if renameFile(tempName, fileName) then
        -- A valid target is installed; any old backup is now redundant.
        if fileExists(fileName .. ".btw-backup") == true then removeFile(fileName .. ".btw-backup") end
        return true
    end

    -- Safe Windows replacement. Never truncate the original as a fallback.
    -- If replacing fails after the first rename, leave/recover the full backup.
    local backup = fileName .. ".btw-backup"
    if fileExists(fileName) ~= true then removeFile(tempName); return false end
    local backupExists = fileExists(backup)
    if backupExists == nil then removeFile(tempName); return false end
    if backupExists == true then
        local loaded, value = pcall(originalLoad, fileName)
        if not loaded or value == nil or not removeFile(backup) then removeFile(tempName); return false end
    end
    if not renameFile(fileName, backup) then removeFile(tempName); return false end
    if renameFile(tempName, fileName) then
        removeFile(backup)
        return true
    end
    if fileExists(fileName) == false and not renameFile(backup, fileName) then
        log(enumerations.log.ERROR, "Замена JSON прервана; сохранена резервная копия " .. backup)
    end
    removeFile(tempName)
    return false
end
function J.save(fileName, data, keyOrder)
    local ok, result = pcall(originalSave, fileName, data, keyOrder)
    if not ok then
        log(enumerations.log.ERROR, "JSON save failed for " .. tostring(fileName) .. ": " .. tostring(result))
        return false
    end
    return result == true
end
function J.quicksave(fileName, data)
    local ok, result = pcall(originalQuickSave, fileName, data)
    if not ok then
        log(enumerations.log.ERROR, "JSON quicksave failed for " .. tostring(fileName) .. ": " .. tostring(result))
        return false
    end
    return result == true
end
log(enumerations.log.INFO, "RC3 loaded; checked writes, no truncate fallback, recoverable replacement")
return J
