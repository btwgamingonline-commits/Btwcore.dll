-- RC92: this module emits no runtime diagnostics.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
-- Oblivion 1.1: compatible capability gate plus authoritative drop integration.
-- Server-authoritative supplementary bans + a one-time capability gate.
-- RC99: pre-auth connection gate plus a port-scoped Linux nftables policy feed.
-- Client hardware digest is a correlation signal, not trusted attestation.

local config = {
    schemaVersion = 1,
    protocol = 3,
    -- Oblivion ABI version; bump only when the capability module protocol changes.
    minimumVersion = 0x00010000,
    -- Minimum BTWCore_GetVersion for RC12.99 preauth build. The server checks
    -- this value inside the hashed challenge/proof input and checks the published Core SHA; it is not a client
    -- supplied inventory count or a stale external DLL version.
    minimumCoreVersion = 0x00030667,
    -- Bit 0x8 confirms the client includes the InventoryGuard-compatible
    -- protocol. Counts still come exclusively from the server inventory ledger.
    requiredCapabilities = 31,
    -- Must equal client/oblivion.policy and the embedded-module fallback.
    proofSalt = "BTWCore-RC12.27-oblivion-v1-server-salt-rotate-per-server-20261011",
    requireClient = true,
    authTimeoutSeconds = 60,
    jsonFile = "custom/oblivion_bans.json",
    auditFile = "custom/oblivion_audit.json",
    maxAuditEntries = 1000,
    maxHardwareLinksPerAccount = 8,
    maxNameLinksPerAccount = 32,
    maxReportsPerSession = 3,
}

-- BEGIN GENERATED CORE HASH96
local publishedCoreHash96 = "ff4d29b9a6dd296dc7354f703d376512a8b92801ddd19054767d26cc28462e59"
-- END GENERATED CORE HASH96
local allowedCoreHashes = require("custom.btwClientHashes")
assert(allowedCoreHashes[publishedCoreHash96]==true,"Oblivion: DLL whitelist and oblivion.lua are from different builds")
local Policy99=require("custom.btwOblivionConfig99")
local Clock99=require("custom.btwEventClock98")
local Firewall99=require("custom.btwOblivionFirewall99")
local M = {Config = config,Firewall99=Firewall99}
local sessions, sessionSequence = {}, 0
-- The drop module is also loaded directly by RC2 customScripts; require keeps
-- it a singleton and never enables the hardware gate by itself.
M.Drop = require("custom.btwDropConfirm")
local timerSessions = {}
local btwSkills
do local ok, value = pcall(require, "custom.btwSkills"); if ok then btwSkills = value end end
local accountNames = require("custom.btwAccountNames")

local function now() return os.time() end
local function log(level, text)
    if tes3mp and tes3mp.LogMessage then
        tes3mp.LogMessage(level or enumerations.log.INFO, "[Oblivion] " .. tostring(text))
    end
end
local function read(path, fallback)
    local ok, data = pcall(jsonInterface.load, path)
    return ok and type(data) == "table" and data or fallback or {}
end
local function write(path, data)
    if data and data._unavailable99 then return false end
    local ok, result = pcall(jsonInterface.save, path, data)
    if not ok or result ~= true then
        log(enumerations.log.ERROR, "JSON save failed: " .. path .. " " .. tostring(result))
        return false
    end
    return true
end
local function validName(name)
    return type(name) == "string" and #name >= 1 and #name <= 240
        and not name:find("[/\\%z]") and name ~= "." and name ~= ".."
end
local function fold(name)
    local f = package.loaded["custom.btwCasefold"]
    if type(f) ~= "function" then
        local ok, mod = pcall(require, "custom.btwCasefold")
        if ok then f = mod end
    end
    return type(f) == "function" and f(name) or string.lower(name)
end
local function nameKey(name)
    return validName(name) and fold(name) or nil
end
local function validDigest(value)
    return type(value) == "string" and #value == 64 and value:match("^[0-9a-f]+$") ~= nil
        and value ~= string.rep("0", 64)
end
local function hasCapabilities(value, required)
    -- Lua 5.1 in TES3MP has no portable bitwise operators. Check each
    -- required bit arithmetically and permit future optional high bits.
    local bit = 1
    while bit <= 65536 do
        if math.floor(required / bit) % 2 == 1 and math.floor(value / bit) % 2 == 0 then return false end
        bit = bit * 2
    end
    return true
end
local function data()
    local ok,d=pcall(jsonInterface.load,config.jsonFile)
    local exists=false
    if d==nil and tes3mp.DoesFilePathExist and _G.config and _G.config.dataPath then
        local good,value=pcall(tes3mp.DoesFilePathExist,tostring(_G.config.dataPath).."/"..config.jsonFile)
        exists=good and value==true
    end
    if not ok or d~=nil and type(d)~="table"or d==nil and exists then return {_unavailable99=true}end
    d=d or{}
    for _,key in ipairs({"names","accounts","hardware","identities"})do if d[key]~=nil and type(d[key])~="table"then return {_unavailable99=true}end end
    d.schemaVersion = config.schemaVersion
    d.names = type(d.names) == "table" and d.names or {}
    d.accounts = type(d.accounts) == "table" and d.accounts or {}
    d.hardware = type(d.hardware) == "table" and d.hardware or {}
    d.identities = type(d.identities) == "table" and d.identities or {}
    return d
end
local function audit(kind, target, reason, actor, digest)
    -- RC92: no diagnostic JSON audit. Ban/session persistence stays separate.
end

local function playerAccount(pid)
    local p = Players and Players[pid]
    if not p or not p.IsLoggedIn or not p:IsLoggedIn() then return nil end
    return validName(p.accountName) and p.accountName or nil
end
local function characterName(pid)
    local p = Players and Players[pid]
    if tes3mp.GetName then
        local ok, name = pcall(tes3mp.GetName, pid)
        if ok and validName(name) then return name end
    end
    if p and validName(p.name) then return p.name end
    if p and p.data and p.data.login and validName(p.data.login.name) then return p.data.login.name end
    return nil
end
local function banEntry(name, reason, actor)
    return {name = name, reason = tostring(reason or "Blocked by moderator"),
        actor = tostring(actor or "server"), bannedAt = now(), active = true}
end
local function active(entry)
    return type(entry) == "table" and entry.active ~= false
        and (entry.expiresAt == nil or tonumber(entry.expiresAt) ~= nil and tonumber(entry.expiresAt) > now())
end
local function isBlocked(d, account, name, digest)
    if d._unavailable99 then return true,"unavailable",{}end
    local nk, ak = nameKey(name), nameKey(account)
    if nk and active(d.names[nk]) then return true, "name", d.names[nk] end
    if ak and active(d.accounts[ak]) then return true, "account", d.accounts[ak] end
    if validDigest(digest) and active(d.hardware[digest]) then return true, "hardware", d.hardware[digest] end
    return false
end
local function reject(pid, reason)
    local session = sessions[pid]
    if session and session.rejected then return end
    if session then session.rejected = true end
    if tes3mp.SendMessage then tes3mp.SendMessage(pid, "[Oblivion] " .. tostring(reason) .. "\n", false) end
    audit("reject", characterName(pid), reason, "server")
    if tes3mp.Kick then tes3mp.Kick(pid)
    elseif Players and Players[pid] and Players[pid].Kick then Players[pid]:Kick() end
    if M.ClearSession99 then M.ClearSession99(pid)end
end
local function listHas(items, value)
    for _, existing in ipairs(items or {}) do if existing == value then return true end end
    return false
end
local function boundedInsert(items, value, maximum)
    if not value or listHas(items, value) then return end
    items[#items + 1] = value
    while #items > maximum do table.remove(items, 1) end
end
local function recordIdentity(d, account, name, digest)
    local key = nameKey(account)
    if not key then return false end
    local identity = d.identities[key] or {account = account, names = {}, hardware = {}, firstSeen = now()}
    identity.names = type(identity.names) == "table" and identity.names or {}
    identity.hardware = type(identity.hardware) == "table" and identity.hardware or {}
    boundedInsert(identity.names, name, config.maxNameLinksPerAccount)
    boundedInsert(identity.hardware, digest, config.maxHardwareLinksPerAccount)
    identity.lastSeen = now()
    d.identities[key] = identity
    return true
end

-- Mirrors every current stock ban name, including bans written by social
-- network/admin tools. Linux IP mirroring is owned by Firewall99 separately.
function M.MirrorClassicNames(source)
    local d = data()
    if d._unavailable99 then return false end
    local names = type(source) == "table" and source.playerNames or nil
    if type(names) ~= "table" then
        local classic = read("banlist.json", {})
        names = classic.playerNames or (banList and banList.playerNames) or {}
    end
    local changed = false
    for _, name in ipairs(names) do
        local key = nameKey(name)
        if key and not active(d.names[key]) then
            d.names[key] = banEntry(name, "Mirrored classic TES3MP ban", "classic")
            changed = true
        end
    end
    if changed then return write(config.jsonFile, d) end
    return true
end

function M.BanName(name, reason, actor, targetPid)
    local key = nameKey(name)
    if not key then return false, "Invalid character name" end
    local d = data()
    if d._unavailable99 then return false,"Ban database unavailable"end
    local selectedHardware = {}
    d.names[key] = banEntry(name, reason, actor)
    local account = targetPid and playerAccount(targetPid) or nil
    if not account then
        for _, identity in pairs(d.identities) do
            for _, linkedName in ipairs(identity.names or {}) do
                if nameKey(linkedName) == key then account = identity.account; break end
            end
            if account then break end
        end
    end
    if account then
        local ak = nameKey(account)
        d.accounts[ak] = banEntry(account, reason, actor)
        local identity = d.identities[ak]
        for _, digest in ipairs(identity and identity.hardware or {}) do
            if validDigest(digest) then
                d.hardware[digest] = banEntry(account, reason, actor)
                selectedHardware[digest] = true
            end
        end
    end
    local session = targetPid and sessions[targetPid] or nil
    if session and validDigest(session.hardware) then
        d.hardware[session.hardware] = banEntry(account or name, reason, actor)
        selectedHardware[session.hardware] = true
    end
    if not write(config.jsonFile, d) then return false, "Could not save supplementary ban" end
    audit("ban", name, reason, actor, session and session.hardware)
    for pid, p in pairs(Players or {}) do
        local digest = sessions[pid] and sessions[pid].hardware
        if p then
            local account=playerAccount(pid);local blocked,kind=isBlocked(d,account,account and characterName(pid)or nil,digest)
            if blocked then Firewall99.Block(Firewall99.PeerIP(pid),kind,kind=="hardware"and digest or kind=="account"and nameKey(account)or nameKey(characterName(pid)),d);reject(pid,"Доступ заблокирован администратором.")end
        end
    end
    local hardwareCount = 0
    for _ in pairs(selectedHardware) do hardwareCount = hardwareCount + 1 end
    return true, nil, hardwareCount
end

function M.UnbanName(name, actor)
    local key = nameKey(name)
    if not key then return false, "Invalid character name" end
    local d = data()
    if d._unavailable99 then return false,"Ban database unavailable"end
    local account = d.names[key] and d.names[key].name or nil
    d.names[key] = nil
    -- Find the account and hardware linked to this exact character. Shared
    -- hardware may have another active ban; remove only entries owned by it.
    for ak, identity in pairs(d.identities) do
        for _, linkedName in ipairs(identity.names or {}) do
            if nameKey(linkedName) == key then
                account = identity.account
                d.accounts[ak] = nil
                for _, digest in ipairs(identity.hardware or {}) do
                    local entry = d.hardware[digest]
                    if entry and nameKey(entry.name) == ak then d.hardware[digest] = nil end
                end
                break
            end
        end
    end
    if not write(config.jsonFile, d) then return false, "Could not save unban" end
    Firewall99.Sync(d)
    audit("unban", name, "Moderator unban", actor)
    return true
end

function M.BanHardware(digest, reason, actor)
    if not validDigest(digest) then return false, "Invalid hardware digest" end
    local d = data()
    if d._unavailable99 then return false,"Ban database unavailable"end
    d.hardware[digest] = banEntry("hardware", reason, actor)
    if not write(config.jsonFile, d) then return false end
    audit("ban_hardware", "hardware", reason, actor, digest)
    for pid, session in pairs(sessions) do if session.hardware == digest then Firewall99.Block(session.ip,"hardware",digest,d);reject(pid, "Доступ заблокирован администратором.") end end
    return true
end

function M.UnbanHardware99(digest)
    if not validDigest(digest)then return false,"Invalid hardware digest"end
    local d=data();if d._unavailable99 then return false,"Ban database unavailable"end
    d.hardware[digest]=nil;if not write(config.jsonFile,d)then return false end
    Firewall99.Sync(d);return true
end
function M.BanConnection99(pid,actor)
    local ip=Firewall99.PeerIP(pid);if not ip then return false,"Unknown native connection"end
    local session=sessions[pid];local digest=session and session.verifiedAt and session.hardware
    if validDigest(digest)and not M.BanHardware(digest,"Moderator connection ban",actor)then reject(pid,"Соединение закрыто администратором.");return false,"Could not save hardware ban"end
    local function clone(t)if type(t)~="table"then return t end;local out={};for k,v in pairs(t)do out[k]=clone(v)end;return out end
    local b=clone(type(banList)=="table"and banList or read("banlist.json",{}));b.playerNames=b.playerNames or{};b.ipAddresses=b.ipAddresses or{}
    if not listHas(b.ipAddresses,ip)then b.ipAddresses[#b.ipAddresses+1]=ip end
    if not write("banlist.json",b)then
        if tes3mp.BanAddress then tes3mp.BanAddress(ip)end
        reject(pid,"Соединение закрыто администратором.");return false,"Could not save IP ban"
    end
    banList=b
    if tes3mp.BanAddress then tes3mp.BanAddress(ip)end
    reject(pid,"Соединение заблокировано администратором.")
    return true,ip,digest
end

function M.GetSession(pid) return sessions[pid] end
function M.CheckName(name) local d = data(); local blocked = isBlocked(d, nil, name); return blocked end
function M.CheckAccount(account) local d = data(); local blocked = isBlocked(d, account, nil); return blocked end

function M.Report(pid, command)
    if type(command)~="table"then return false end
    local session = sessions[pid]
    local account = playerAccount(pid)
    if not session or session.rejected or session.account and session.account ~= account
        or session.owner and Players[pid]~=session.owner
        or session.ip and Firewall99.PeerIP(pid)~=session.ip then return false end
    if session.verifiedAt and #command == 9 and command[1] == "btwoblivion"
        and tonumber(command[2]) == config.protocol and tonumber(command[3]) == session.version
        and tonumber(command[4]) == session.capabilities and command[5] == session.hardware
        and command[6] == session.proof and tonumber(command[7]) == session.challenge
        and tonumber(command[8]) == session.coreVersion and command[9] == session.coreHash then return true end
    session.reports = (session.reports or 0) + 1
    if session.reports > config.maxReportsPerSession then reject(pid, "Слишком много сообщений проверки клиента."); return false end
    local protocol, version, caps = tonumber(command[2]), tonumber(command[3]), tonumber(command[4])
    local digest, proof, challenge, coreVersion, coreHash = command[5], command[6], tonumber(command[7]), tonumber(command[8]), command[9]
    if #command ~= 9 or protocol ~= config.protocol or not version or version < config.minimumVersion
        or version~=math.floor(version) or version>4294967295
        or not coreVersion or coreVersion~=math.floor(coreVersion) or coreVersion < config.minimumCoreVersion or coreVersion>4294967295
        or not caps or caps ~= math.floor(caps) or caps < 0 or caps > 65535
        or not hasCapabilities(caps, config.requiredCapabilities) or not validDigest(digest)
        or not validDigest(proof) or not validDigest(coreHash) or allowedCoreHashes[coreHash] ~= true
        or challenge ~= session.challenge then
        reject(pid, "Клиент устарел или не содержит встроенный Oblivion. Установите текущую сборку.")
        return false
    end
    local expected = tes3mp.GetSHA256Hash and tes3mp.GetSHA256Hash(
        "BTW-OBLIVION-PROOF-V3|" .. tostring(challenge) .. "|" .. tostring(version) .. "|" .. tostring(caps) .. "|" .. tostring(coreVersion) .. "|" .. digest .. "|" .. coreHash .. "|" .. config.proofSalt) or ""
    if expected ~= proof then
        reject(pid, "Проверка BTWCore/Oblivion не подтверждена.")
        return false
    end
    local d = data()
    local blocked,kind = isBlocked(d, account, account and characterName(pid)or nil, digest)
    if blocked then
        local key=kind=="hardware"and digest or kind=="account"and nameKey(account)or nameKey(characterName(pid))
        Firewall99.Block(session.ip,kind,key,d)
        reject(pid, "Доступ заблокирован администратором."); return false end
    session.hardware, session.verifiedAt, session.version, session.capabilities, session.coreVersion = digest, now(), version, caps, coreVersion
    session.proof, session.coreHash = proof, coreHash
    if account then
        recordIdentity(d, account, characterName(pid), digest)
        if not write(config.jsonFile, d) then reject(pid, "Не удалось сохранить проверку клиента. Повторите позже."); return false end
    end
    local resume=session.resumeConnect;session.resumeConnect=nil
    if resume then
        session.admitted=true
        local ok,err=pcall(resume,pid)
        if not ok then M.lastAdmissionError99=tostring(err):sub(1,256);reject(pid,"Не удалось завершить вход на сервер.");return false end
    end
    if btwSkills and btwSkills.RefreshBrutalPermission225 then
        -- Do not grant the mode before proof/storage/admission have succeeded.
        -- Optional combat publication must not abort an already valid login.
        local refreshed=pcall(btwSkills.RefreshBrutalPermission225,pid)
        if not refreshed then M.lastBrutalSyncError226="permission publication failed" end
    end
    audit("client_check", characterName(pid), "Oblivion capability accepted", "server", digest)
    return true
end

function M.ClearSession99(pid)
    local session=sessions[pid]
    if session then
        timerSessions[session.id]=nil;session.resumeConnect=nil
        if btwSkills and btwSkills.ClearOblivionSession99 then btwSkills.ClearOblivionSession99(pid)end
    end
    Clock99.Cancel("oblivion99:auth:"..tostring(pid));sessions[pid]=nil
end
function M.BeginPreauth99(pid,owner)
    local ip=Firewall99.PeerIP(pid);local old=sessions[pid]
    if old and not old.rejected and(not old.ip or old.ip==ip)and(not old.owner or not owner or old.owner==owner)then
        if owner then
            old.owner=owner
            if btwSkills and btwSkills.SetOblivionSession then btwSkills.SetOblivionSession(pid,old.id,old.challenge)end
        end;return old
    end
    M.ClearSession99(pid)
    local count=0;for _,v in pairs(sessions)do if not v.verifiedAt then count=count+1 end end
    if count>=Policy99.maxPendingConnections then reject(pid,"Слишком много незавершённых подключений.");return end
    sessionSequence=sessionSequence%2000000000+1
    local session={id=sessionSequence,owner=owner,ip=ip,startedAt=now(),deadline=now()+Policy99.preauthTimeoutSeconds,reports=0}
    sessions[pid]=session
    session.challenge=(now()*1103515245+session.id*12345+pid*97)%2147483647
    if session.challenge<1 then session.challenge=session.id+1 end
    -- Dedicated native globals must not depend on Spellforge class/skill sync.
    if tes3mp.ClearClientGlobals and tes3mp.AddClientGlobalInteger and tes3mp.SendClientScriptGlobal then
    tes3mp.ClearClientGlobals()
    local LONG = enumerations.variableType and enumerations.variableType.LONG or 1
    tes3mp.AddClientGlobalInteger("btw_ob_session", session.id, LONG)
    tes3mp.AddClientGlobalInteger("btw_ob_challenge", session.challenge, LONG)
    tes3mp.SendClientScriptGlobal(pid, false, false)
    end
    if owner and btwSkills and btwSkills.SetOblivionSession then
        btwSkills.SetOblivionSession(pid, session.id, session.challenge)
    end
    timerSessions[session.id]=pid
    Clock99.After("oblivion99:auth:"..tostring(pid),Policy99.preauthTimeoutSeconds,function()BTWOblivionAuthTimeout(session.id)end)
    return session
end
local function beginSession(_,pid)
    local account=playerAccount(pid);if not account then return end
    if accountNames and accountNames.validate then
        local ok,reason=accountNames.validate(Players and Players[pid])
        if not ok then reject(pid,"Ошибка привязки аккаунта: "..tostring(reason));return end
    end
    local session=M.BeginPreauth99(pid,Players[pid]);if not session then return end
    if M.preauthInstalled99 and config.requireClient and not session.verifiedAt then reject(pid,"Клиент ещё не прошёл проверку перед входом.");return end
    session.account=account
    M.MirrorClassicNames();local d=data()
    local blocked,kind=isBlocked(d,account,characterName(pid),session.hardware)
    if blocked then
        Firewall99.Block(session.ip,kind,kind=="hardware"and session.hardware or kind=="account"and nameKey(account)or nameKey(characterName(pid)),d)
        reject(pid,"Доступ заблокирован администратором.");return
    end
    if session.verifiedAt then
        recordIdentity(d,account,characterName(pid),session.hardware)
        if not write(config.jsonFile,d)then reject(pid,"Не удалось сохранить проверку клиента.")end
    end
end
function M.InstallPreauth99()
    if M.preauthInstalled99 then return true end
    local connect,chat,disconnect=rawget(_G,"OnPlayerConnect"),rawget(_G,"OnPlayerSendMessage"),rawget(_G,"OnPlayerDisconnect")
    if type(connect)~="function"or type(chat)~="function"or type(disconnect)~="function"then return false end
    _G.OnPlayerConnect=function(pid)
        local ip=Firewall99.PeerIP(pid)
        if not ip then reject(pid,"Не удалось определить адрес подключения.");return end
        local d=data();if d._unavailable99 then reject(pid,"База блокировок временно недоступна.");return end
        if Firewall99.IsBlocked(ip,d)then reject(pid,"Адрес подключения заблокирован.");return end
        if sessions[pid]and sessions[pid].admitted then reject(pid,"Повтор подключения.");return end
        local session=M.BeginPreauth99(pid)
        if session then
            if not config.requireClient then session.admitted=true;return connect(pid)end
            -- No Lua Player, guessed account or login/registration GUI yet.
            session.resumeConnect=connect
        end
    end
    _G.OnPlayerSendMessage=function(pid,message)
        if type(message)=="string"and(message=="/btwoblivion"or message:sub(1,13)=="/btwoblivion ")then
            if #message>512 then reject(pid,"Неверный ответ проверки клиента.");return end
            local cmd={};for word in message:gmatch("%S+")do cmd[#cmd+1]=word end
            cmd[1]="btwoblivion";M.Report(pid,cmd);return
        end
        return chat(pid,message)
    end
    _G.OnPlayerDisconnect=function(pid)
        local session=sessions[pid];local admitted=session and session.admitted or Players and Players[pid]~=nil
        local ok,err=true,nil;if admitted then ok,err=pcall(disconnect,pid)end
        M.ClearSession99(pid);if not ok then error(err)end
    end
    -- Stock peer callbacks assume Players[pid] exists. While the original
    -- connect is deferred, discard gameplay/GUI/world packets from that peer.
    local callbacks={
        "OnPlayerResurrect",
        "OnPlayerDeath",
        "OnPlayerAttribute",
        "OnPlayerSkill",
        "OnPlayerLevel",
        "OnPlayerShapeshift",
        "OnPlayerCellChange",
        "OnPlayerEquipment",
        "OnPlayerInventory",
        "OnPlayerSpellbook",
        "OnPlayerSpellsActive",
        "OnPlayerCooldowns",
        "OnPlayerQuickKeys",
        "OnPlayerJournal",
        "OnPlayerFaction",
        "OnPlayerTopic",
        "OnPlayerBounty",
        "OnPlayerReputation",
        "OnPlayerBook",
        "OnPlayerItemUse",
        "OnPlayerMiscellaneous",
        "OnPlayerEndCharGen",
        "OnCellLoad",
        "OnCellUnload",
        "OnActorList",
        "OnActorEquipment",
        "OnActorAI",
        "OnActorDeath",
        "OnActorSpellsActive",
        "OnActorCellChange",
        "OnObjectActivate",
        "OnObjectHit",
        "OnObjectPlace",
        "OnObjectSpawn",
        "OnObjectDelete",
        "OnObjectLock",
        "OnObjectDialogueChoice",
        "OnObjectMiscellaneous",
        "OnObjectRestock",
        "OnObjectTrap",
        "OnObjectScale",
        "OnObjectSound",
        "OnObjectState",
        "OnDoorState",
        "OnConsoleCommand",
        "OnContainer",
        "OnVideoPlay",
        "OnRecordDynamic",
        "OnWorldKillCount",
        "OnWorldMap",
        "OnWorldWeather",
        "OnClientScriptLocal",
        "OnClientScriptGlobal",
        "OnGUIAction",
        "OnLoginTimeExpiration",
        "OnDeathTimeExpiration"
    }
    for _,name in ipairs(callbacks)do
        local original=rawget(_G,name)
        if type(original)=="function"then
            _G[name]=function(pid,...)
                local session=sessions[pid]
                if not session or not session.admitted or not(Players and Players[pid])then return end
                return original(pid,...)
            end
        end
    end
    M.preauthInstalled99=true;return true
end

function BTWOblivionAuthTimeout(id)
    local pid = timerSessions[id]
    timerSessions[id] = nil
    local session = pid and sessions[pid]
    if not session or session.id ~= id or session.verifiedAt or session.rejected then return end
    if config.requireClient then reject(pid, "Проверка BTWCore/Oblivion не получена. Установите текущий клиент BTWCore.") end
end
_G.BTWOblivionAuthTimeout = BTWOblivionAuthTimeout

local function moderator(pid)
    local p = Players and Players[pid]
    return p and p:IsLoggedIn() and ((p.IsModerator and p:IsModerator())
        or (p.IsAdmin and p:IsAdmin()) or (p.IsServerOwner and p:IsServerOwner()))
end
local function joinCommand(cmd, start)
    local parts = {}
    for i = start, #cmd do parts[#parts + 1] = tostring(cmd[i]) end
    return table.concat(parts, " ")
end
local function findTargetPid(name)
    local key = nameKey(name)
    if not key then return nil end
    for pid, player in pairs(Players or {}) do
        if player and player.IsLoggedIn and player:IsLoggedIn()
            and (nameKey(player.name) == key or nameKey(player.accountName) == key) then
            return pid
        end
    end
    return nil
end
local classicBan = defaultCommands and defaultCommands.ban
local classicUnban = defaultCommands and defaultCommands.unban
local function banCommand(pid, cmd)
    if not moderator(pid) then return end
    if cmd[2]=="connection"then
        local target=tonumber(cmd[3]);if not target or target~=math.floor(target)or target<0 or target>65535 then return end
        local ok,ip,digest=M.BanConnection99(target,characterName(pid)or"moderator")
        tes3mp.SendMessage(pid,ok and("[Oblivion] Соединение "..target.." закрыто; IP "..ip.."; HWID "..tostring(digest or"не получен").."\n")or"[Oblivion] Постоянную блокировку сохранить не удалось. Проверьте PID и базу банов.\n",false)
        return
    elseif cmd[2]=="hardware"then M.BanHardware(cmd[3],"Moderator hardware ban",characterName(pid));return end
    -- Keep TES3MP's classic name/IP behavior. The supplementary file adds
    -- account/identity/hardware correlation; it never replaces BanAddress.
    if cmd[2] == "ip" then
        if classicBan then classicBan(pid, cmd) end
        Firewall99.Sync()
        return
    end
    local targetPid = tonumber(cmd[2])
    local targetName = targetPid and characterName(targetPid) or nil
    if not targetName and (cmd[2] == "name" or cmd[2] == "player") then targetName = joinCommand(cmd, 3) end
    if not targetName and cmd[2] and cmd[2] ~= "ip" then targetName = joinCommand(cmd, 2) end
    if not validName(targetName) then
        tes3mp.SendMessage(pid, "[Oblivion] Используйте /бан <pid> или /бан name <имя>. Проверка IP/HWID выполняется до входа.\n", false)
        return
    end
    targetPid = targetPid or findTargetPid(targetName)
    local actor = characterName(pid) or "moderator"
    local ok, err, hardwareCount = M.BanName(targetName, "Moderator /бан", actor, targetPid)
    -- Capture and persist the verified account/hardware BEFORE a classic ban
    -- can disconnect/destroy the target and clear its live session.
    if ok and classicBan then classicBan(pid, cmd) end
    if ok then
        banList = banList or {playerNames = {}, ipAddresses = {}}
        banList.playerNames = banList.playerNames or {}
        if not listHas(banList.playerNames, targetName) then banList.playerNames[#banList.playerNames + 1] = targetName end
        if type(SaveBanList) == "function" then SaveBanList() end
        local detail = hardwareCount > 0 and ("аппаратных хэшей: " .. hardwareCount)
            or "подтверждённый аппаратный хэш ещё не получен"
        tes3mp.SendMessage(pid, "[Oblivion] Заблокирован: " .. targetName .. " (" .. detail .. ").\n", false)
    else tes3mp.SendMessage(pid, "[Oblivion] " .. tostring(err) .. "\n", false) end
end
local function unbanCommand(pid, cmd)
    if not moderator(pid) then return end
    if cmd[2]=="hardware"then M.UnbanHardware99(cmd[3]);return end
    if cmd[2] == "ip" then
        if classicUnban then classicUnban(pid, cmd) end
        Firewall99.Sync()
        return
    end
    local name = (cmd[2] == "name" or cmd[2] == "player") and joinCommand(cmd, 3) or joinCommand(cmd, 2)
    if classicUnban then classicUnban(pid, cmd) end
    local ok, err = M.UnbanName(name, characterName(pid))
    if ok then
        for i = #(banList and banList.playerNames or {}), 1, -1 do
            if nameKey(banList.playerNames[i]) == nameKey(name) then table.remove(banList.playerNames, i) end
        end
        if type(SaveBanList) == "function" then SaveBanList() end
        tes3mp.SendMessage(pid, "[Oblivion] Снята блокировка: " .. name .. "\n", false)
    else tes3mp.SendMessage(pid, "[Oblivion] " .. tostring(err) .. "\n", false) end
end

customCommandHooks.registerCommand("btwoblivion", function(pid, cmd) return M.Report(pid, cmd) end)
customCommandHooks.registerCommand("бан", banCommand)
customCommandHooks.registerCommand("ban", banCommand)
customCommandHooks.registerCommand("разбан", unbanCommand)
customCommandHooks.registerCommand("unban", unbanCommand)
customEventHooks.registerHandler("OnPlayerAuthentified", beginSession)
customEventHooks.registerHandler("OnPlayerDisconnect", function(_, pid)
    M.ClearSession99(pid)
end)
customEventHooks.registerHandler("OnPlayerConnect", function(_, pid)
    M.MirrorClassicNames()
    local session=sessions[pid];if session and Players and Players[pid]then session.owner=Players[pid]end
    if M.CheckName(characterName(pid)) then reject(pid, "Имя персонажа заблокировано.") end
end)
customEventHooks.registerHandler("OnServerInit", function() M.MirrorClassicNames() end)
customEventHooks.registerHandler("OnServerPostInit",function()M.InstallPreauth99();Firewall99.Start()end)

_G.BTWOblivion = M
return M
