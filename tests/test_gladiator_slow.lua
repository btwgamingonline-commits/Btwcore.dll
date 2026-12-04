local root = assert(arg[1])
package.path = root .. "/server_install/scripts/?.lua;" .. package.path
local now, jobs, handlers = 1000, {}, {}
os.time = function() return now end
package.preload["custom.btwEventClock98"] = function()
    return {
        After = function(key, delay, callback) jobs[key] = {now + delay, callback} end,
        Cancel = function(key) jobs[key] = nil end
    }
end
local function advance(seconds)
    for i = 1, seconds do
        now = now + 1
        local ready = {}
        for key, job in pairs(jobs) do
            if job[1] <= now then ready[#ready + 1] = job;jobs[key] = nil end
        end
        for _, job in ipairs(ready) do job[2]() end
    end
end
local function magnitude(spells)
    return spells and spells.btw_gladiator_time_shift
end
local positions = {[1]=0,[2]=200,[3]=300,[4]=900,[5]=200}
local groups, busy, overlays, actorEvents, cooldown = {}, {}, {}, {}, {}
enumerations = {spellbook = {ADD = 1, REMOVE = 2}}
customEventHooks = {registerHandler = function(name, callback) handlers[name] = callback end}
Players = {}
for pid = 1, 5 do
    Players[pid] = {
        data = {spellsActive = {retained = {{displayName = "test"}}}},
        IsLoggedIn = function() return true end,
        SaveSpellsActive = function(self, packet)
            local dest = self.data.spellsActive
            for id, spells in pairs(packet.spellsActive) do
                if packet.action == 1 then dest[id] = spells else dest[id] = nil end
            end
        end
    }
end
local function npc(x, owner)
    return {stats = {healthCurrent = 100}, x = x, owner = owner}
end
local targets = {["1-0"] = npc(400),["2-0"] = npc(150,2),["3-0"] = npc(850)}
targets["1-0"].refId="tier_3_5"
LoadedCells = {
    Test = {data = {objectData = targets, packets={spellsActive={}}}, GetAuthority = function() return 2 end}
}
tableHelper = {insertValueIfMissing = function() end}
packetBuilder = {
    AddPlayerSpellsActive = function(_, spells, mode)
        assert(magnitude(spells) and (mode == 1 or mode == 2))
    end,
    AddActorSpellsActive = function(uid, spells, mode)
        assert(magnitude(spells))
        actorEvents[uid] = mode
    end
}
local pendingOverlay
tes3mp = {
    GetAttributeBase = function() return 100 end,
    GetAttributeModifier = function() return 0 end,
    GetAttributeDamage = function() return 4 end,
    SendSpellsActiveChanges = function() end,
    ClearClientGlobals = function() end,
    AddClientGlobalInteger = function(k, v)
        if k == "btw_gladiator_veil_ms" then pendingOverlay = v end
    end,
    SendClientScriptGlobal = function(pid, all, skip)
        assert(not all and not skip);overlays[pid] = pendingOverlay
    end,
    ClearActorList = function() end,
    SetActorListPid = function(pid) assert(pid == 2) end,
    SetActorListCell = function(name) assert(name == "Test") end,
    SendActorSpellsActiveChanges = function(all, skip) assert(all and not skip) end
}
local skill = require("custom.btwGladiatorSlow").Install({
    alive = function(pid) return Players[pid] and not busy[pid] end,
    class = function(pid) return pid == 3 and 7 or 4 end,
    cell = function(pid) return pid == 5 and "Other" or "Test" end,
    pos = function(pid) return positions[pid], 0, 0 end,
    objectPos = function(actor) return actor.x, 0, 0 end,
    distance2 = function(x,y,z,a,b,c) return a and (x-a)^2+(y-b)^2+(z-c)^2 or math.huge end,
    cooldown = function(pid, _, seconds)
        if now < (cooldown[pid] or 0) then return false, cooldown[pid] - now end
        cooldown[pid] = now + seconds;return true
    end,
    nearbyPlayers = function() return {1, 2, 3} end,
    allies = function(a, b) return a == b or groups[a] ~= nil and groups[a] == groups[b] end,
    actorOwner = function(_, actor) return actor.owner end,
    tierLevel = function(id) return id=="tier_3_5" and 6 or nil end,
    grouped = function(pid) return groups[pid] ~= nil end
})
local data = require("custom.btwSkillCatalog")[4][28]
assert(data.gladiatorSlow and data.active and data.durationLevels[1] == 3 and data.durationLevels[10] == 12)
assert(skill.Cast(1, 1, data))
assert(not magnitude(Players[1].data.spellsActive) and overlays[1] == 3000)
assert(magnitude(Players[2].data.spellsActive)[1].effects[1].magnitude == 28 and overlays[2] == 3000)
assert(actorEvents["1-0"] == 1 and not actorEvents["3-0"])
assert(not magnitude(Players[4].data.spellsActive) and not magnitude(Players[5].data.spellsActive))
assert(skill.Cast(2, 1, data)) -- counter a hostile source
assert(not magnitude(Players[2].data.spellsActive) and overlays[2] == 0 and overlays[1] == 3000)
assert(skill.Cast(1, 1, data)) -- cancel the caster's own solo effect
assert(actorEvents["1-0"] == 2 and overlays[1] == 0 and not next(jobs))
assert(Players[2].data.spellsActive.retained and not skill.Cast(1, 1, data))
advance(30)
groups[1], groups[2] = 7, 7
assert(skill.Cast(1, 10, data))
assert(not magnitude(Players[2].data.spellsActive) and not magnitude(targets["2-0"].spellsActive))
assert(overlays[1] == 12000 and not skill.Cast(1, 10, data))
groups[3] = 7
advance(1)
assert(not magnitude(Players[3].data.spellsActive) and overlays[3] == 0)
advance(11)
assert(overlays[1] == 0 and not next(jobs))
skill.ActorCast("Test", "2-0", 150, 0, 0, 6)
assert(not magnitude(Players[1].data.spellsActive) and not next(jobs))
skill.ActorCast("Test", "1-0", 400, 0, 0, 6)
assert(magnitude(Players[1].data.spellsActive)[1].effects[1].duration == 8 and overlays[1] == 8000)
assert(magnitude(Players[2].data.spellsActive) and not magnitude(Players[5].data.spellsActive))
assert(not skill.Cast(3, 1, data))
assert(skill.Cast(1, 10, data) and not magnitude(Players[1].data.spellsActive))
handlers.OnPlayerDisconnect(nil, 2)
assert(not magnitude(Players[2].data.spellsActive))
advance(8)
assert(not next(jobs))
print("PASS ranks, area, party immunity, solo and hostile cancellation, NPC effect, expiry and disconnect")
