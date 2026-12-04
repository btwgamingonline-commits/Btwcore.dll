local root = assert(arg[1])
local callbacks, messages, sent, files = {}, {}, {}, {}
local writes, failSave = 0, false
local json = dofile(root .. '/source/quest/source/tests/vendor/dkjson.lua')
local function copy(value)
    if type(value) ~= 'table' then return value end
    local result = {}
    for key, entry in pairs(value) do result[key] = copy(entry) end
    return result
end
local function noop() end
local function makePlayer(pid, x)
    return {
        pid = pid, x = x, accountFile = 'p' .. pid .. '.json', hasAccount = true, authentified = true,
        data = {
            stats = { level = 1, healthBase = 100, healthCurrent = 41, levelProgress = 7 },
            attributes = { Strength = { base = 40, damage = 5 }, Agility = 30, Speed = { base = 90 } },
            customVariables = {}, kills = {},
        },
        IsLoggedIn = function() return true end,
        QuicksaveToDrive = function(self) jsonInterface.quicksave('player/' .. self.accountFile, self.data) end,
        LoadLevel = function(self)
            local saved = assert(json.decode(files['player/' .. self.accountFile]))
            assert(saved.stats.level == self.data.stats.level, 'level sent before saving')
            sent.level = (sent.level or 0) + 1
        end,
    }
end
Players = { [0] = makePlayer(0, 0), [1] = makePlayer(1, 2001) }
local p = Players[0]
local cell = '-2, -9'
LoadedCells = { [cell] = { data = { objectData = { ['0-1'] = {
    refId = 'tier_1_1', stats = { healthBase = 500 }, location = { posX = 0, posY = 0, posZ = 0 },
} } } } }
tableHelper = { deepCopy = copy }
enumerations = { log = { ERROR = 1 } }
config = { databaseType = 'json' }
jsonInterface = { quicksave = function(path, data)
    writes = writes + 1
    if failSave then return false end
    files[path] = assert(json.encode(data))
    return true
end }
package.preload['custom.teamGroup'] = function() return {} end
customEventHooks = {
    registerHandler = function(event, handler) callbacks[event] = handler end,
    registerValidator = noop,
}
tes3mp = {
    GetPosX = function(pid) return Players[pid].x end, GetPosY = function() return 0 end,
    GetPosZ = function() return 0 end, GetCell = function() return cell end,
    ClearKillChanges = noop, AddKill = noop, SendWorldKillCount = noop, LogMessage = noop,
    IsWerewolf = function() return false end, PlaySpeech = noop,
    SetHealthBase = function(_, value) sent.hp = value end, SendStatsDynamic = noop,
    GetAttributeId = function(name) return name end,
    SetAttributeBase = function(_, id, value) sent[id] = value end, SendAttributes = noop,
    MessageBox = function(pid, _, msg) assert(pid == 0); messages[#messages + 1] = msg end,
}
local progress = assert(dofile(arg[2] or root .. '/server/playerKillCount/main.lua'))
local function kill()
    callbacks.OnActorDeath({}, 0, cell, { ['0-1'] = { refId = 'tier_1_1', killer = { pid = 0 } } })
end
local function saved() return assert(json.decode(files['player/p0.json'])) end

-- Check a capped account first, reproducing the exact false-success message.
p.data.stats.level = 50
p.data.customVariables.playerLevel = { soul = 123, capSoul = 2500, levelSoul = 50 }
kill()
assert(messages[#messages]:find('Достигнут максимальный уровень 50', 1, true), 'level cap advertised an award')
assert(writes == 1 and saved().kills.tier_1_1 == 1 and saved().customVariables.playerLevel.soul == 123)
writes = 0
p.data.stats.level = 1
p.data.customVariables.playerLevel = nil
kill()
assert(writes == 1 and saved().customVariables.playerLevel.soul == 500)
assert(messages[#messages]:find('500 / 2500', 1, true))
assert(not Players[1].data.customVariables.playerLevel)

assert(progress.AddXp(0, 2200) == 2200)
local account = saved()
assert(writes == 2 and account.stats.level == 2 and account.stats.healthBase == 110)
assert(account.customVariables.playerLevel.levelSoul == 2 and account.customVariables.playerLevel.capSoul == 5000)
assert(account.customVariables.playerLevel.soul == 200 and sent.level == 1 and sent.hp == 110)
assert(account.stats.healthCurrent == 41 and account.stats.levelProgress == 7)
assert(account.attributes.Strength.base == 41 and account.attributes.Strength.damage == 5)
assert(account.attributes.Agility == 31 and sent.Agility == 31 and account.attributes.Speed.base == 90 and not sent.Speed)
p.data = account  -- Reconnect from the stored JSON and carry exactly the saved XP forward.
kill()
assert(saved().stats.level == 2 and saved().customVariables.playerLevel.soul == 700)
assert(progress.AddXp(0, 14500) == 14500)
account = saved()
assert(account.stats.level == 4 and account.customVariables.playerLevel.soul == 200 and sent.level == 2)

p.data.stats.level = 49
p.data.customVariables.playerLevel = { soul = 2400, capSoul = 2500, levelSoul = 49 }
local credited, status = progress.AddXp(0, 500)
assert(credited == 100 and status == 'cap' and saved().stats.level == 50)
assert(saved().customVariables.playerLevel.soul == 0 and sent.level == 3)

p.data.stats.level = 1
p.data.customVariables.playerLevel = { soul = 2400, capSoul = 2500, levelSoul = 1 }
failSave = true
local stored, sentLevels = files['player/p0.json'], sent.level
kill()
assert(p.data.stats.level == 1 and p.data.customVariables.playerLevel.soul == 2400)
assert(files['player/p0.json'] == stored and sent.level == sentLevels)
assert(messages[#messages] == 'Не удалось сохранить опыт.')
print('PASS kill XP: truthful cap notice, carry-over and multiple levels, rates unchanged, JSON reload, failed save rollback, no native level-progress overwrite')
