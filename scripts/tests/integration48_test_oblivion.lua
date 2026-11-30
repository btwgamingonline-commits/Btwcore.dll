-- RC99 isolated harness loads the new real policy/clock dependencies too.
local serverDir=assert(arg[1]):match('^(.*)/[^/]+$')or'.'
local deps={['custom.btwOblivionConfig99']='btwOblivionConfig99',['custom.btwOblivionFirewall99']='btwOblivionFirewall99',['custom.btwEventClock98']='btwEventClock98'}
table.insert(package.searchers or package.loaders,1,function(name)
 if deps[name]then return assert(loadfile(serverDir..'/'..deps[name]..'.lua'))end
end)
local f=assert(io.open(assert(arg[1]),'rb'));local source=f:read('*a');f:close()
local coreHash=assert(source:match('local publishedCoreHash96 = "([0-9a-f]+)"'))
package.preload["custom.btwClientHashes"]=function()return {[coreHash]=true}end
package.preload["custom.btwDropConfirm"]=function()return {version=0x00020000}end
-- Mocked TES3MP 0.8.1 contract test for the supplementary ban/capability path.
local db, commands, handlers = {}, {}, {}
local writes = 0
package.preload["custom.btwDropConfirm"] = function() return {version=0x00020000} end
local kicks, ipBans = 0, 0
local now = 2000000000
os.time = function() return now end
time = {seconds = function(value) return value end}
package.preload["custom.btwCasefold"] = function() return function(value) return string.lower(value) end end
package.preload["custom.btwAccountNames"] = function() return {validate=function() return true end} end

enumerations = {log = {INFO = 1, WARN = 2, ERROR = 3}}
banList = {playerNames = {}, ipAddresses = {}}
function SaveBanList() return true end
defaultCommands = {
    ban = function() end,
    unban = function() end,
}
Players = {
    [1] = {name = "Moderator", accountName = "Moderator", IsLoggedIn = function() return true end,
        IsModerator = function() return true end, IsAdmin = function() return false end,
        IsServerOwner = function() return false end, Kick = function() kicks = kicks + 1 end},
    [2] = {name = "Target Hero", accountName = "TargetHero", IsLoggedIn = function() return true end,
        IsModerator = function() return false end, IsAdmin = function() return false end,
        IsServerOwner = function() return false end, Kick = function() kicks = kicks + 1 end},
}
jsonInterface = {
    load = function(path) return db[path] end,
    save = function(path, value) writes=writes+1;db[path] = value; return true end,
}
tes3mp = {
    GetName = function(pid) return Players[pid] and Players[pid].name end,
    SendMessage = function() end,
    Kick = function() kicks = kicks + 1 end,
    LogMessage = function() end,
    BanAddress = function() ipBans = ipBans + 1 end,
    CreateTimerEx = function() return {} end,
    StartTimer = function() end,
    GetSHA256Hash = function() return string.rep("c", 64) end,
}
customCommandHooks = {registerCommand = function(name, fn) commands[name] = fn end}
customEventHooks = {registerHandler = function(name, fn) handlers[name] = handlers[name] or {}; handlers[name][#handlers[name] + 1] = fn end,
    registerValidator = function() end}

local obl = dofile(arg[1] or "../oblivion.lua")
db["banlist.json"] = {playerNames = {"Legacy Name"}, ipAddresses = {"192.0.2.1"}}
handlers.OnServerInit[1]()
assert(db["custom/oblivion_bans.json"].names["legacy name"], "classic name was not mirrored")
assert(db["custom/oblivion_bans.json"].hardware["192.0.2.1"] == nil, "IP leaked into supplementary hardware bans")

handlers.OnPlayerAuthentified[1]({}, 1)
local digest = string.rep("a", 64)
local proof = string.rep("c", 64)
assert(commands.btwoblivion(1, {"btwoblivion", "3", "65536", "31", digest, proof, tostring(obl.GetSession(1).challenge), tostring(obl.Config.minimumCoreVersion), coreHash}) == true,
    "valid capability report rejected")
assert(obl.GetSession(1).hardware == digest, "hardware digest was not bound to session")
local beforeRepeatedWrites, beforeRepeatedKicks = writes, kicks
for _=1,10 do assert(commands.btwoblivion(1, {"btwoblivion", "3", "65536", "31", digest, proof, tostring(obl.GetSession(1).challenge), tostring(obl.Config.minimumCoreVersion), coreHash}) == true) end
assert(writes==beforeRepeatedWrites and kicks==beforeRepeatedKicks,"idempotent proof retries performed IO or exhausted report budget")
assert(db["custom/oblivion_bans.json"].identities["moderator"].hardware[1] == digest,
    "hardware digest was not persisted as identity correlation")

handlers.OnPlayerAuthentified[1]({}, 2)
local beforeKicks = kicks
assert(commands.btwoblivion(2, {"btwoblivion", "1", "1", "7", digest}) == false,
    "old module version accepted")
assert(kicks > beforeKicks, "old module was not rejected")

-- A valid current client can be correlated before the moderator action.
handlers.OnPlayerAuthentified[1]({}, 2)
local targetDigest = string.rep("b", 64)
assert(commands.btwoblivion(2, {"btwoblivion", "3", "65536", "31", targetDigest, proof, tostring(obl.GetSession(2).challenge), tostring(obl.Config.minimumCoreVersion), coreHash}) == true,
    "valid target capability report rejected")
local beforeIp = ipBans
commands.ban(1, {"ban", "2"})
assert(db["custom/oblivion_bans.json"].names["target hero"], "ban name missing from supplementary file")
assert(db["custom/oblivion_bans.json"].hardware[targetDigest], "known hardware was not added to supplementary file")
assert(ipBans == beforeIp, "supplementary /ban unexpectedly issued an IP ban")
assert(db["custom/oblivion_audit.json"] == nil, "RC92 disabled audit must not write diagnostic JSON")

assert(obl.BanHardware(string.rep("b", 64), "manual hardware ban", "Moderator"))
print("PASS Oblivion: classic name/IP compatibility, supplementary names, hardware digest, old-client rejection, silent audit, idempotent capability retries without IO")
