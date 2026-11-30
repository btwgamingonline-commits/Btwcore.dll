local root = assert(arg[1])
local modulePath = root .. "/server/btwSyncManager.lua"
local pings, calls, visits = {}, {}, {}
local activeTimers, nextTimer, freed, restarted = {}, 0, 0, 0
local now = 10000
local failCreation = false
os.time = function() return now end
time = { seconds = function(v) return v * 1000 end }
tes3mp = {
    GetAvgPing = function(pid)
        calls[pid] = (calls[pid] or 0) + 1
        return pings[pid]
    end,
    CreateTimer = function(callback, ms)
        assert(callback == "BTWSyncRebalanceTimer" and ms == 5000)
        if failCreation then return -1 end
        local id = nextTimer
        nextTimer = nextTimer + 1
        activeTimers[id] = false
        return id
    end,
    StartTimer = function(id)
        assert(activeTimers[id] == false)
        activeTimers[id] = true
    end,
    RestartTimer = function(id, ms)
        assert(activeTimers[id] and ms == 5000)
        restarted = restarted + 1
    end,
    StopTimer = function(id)
        assert(activeTimers[id])
        activeTimers[id] = false
    end,
    FreeTimer = function(id)
        assert(activeTimers[id] == false)
        activeTimers[id] = nil
        freed = freed + 1
    end,
}
local function player(pid, online)
    return {IsLoggedIn = function()
        visits[pid] = (visits[pid] or 0) + 1
        return online
    end}
end
Players = {[0]=player(0, true), [1]=player(1, true), [2]=player(2, true), [4]=player(4, false)}
local function cell(visitors, authority, isResetting)
    return {
        visitors = visitors, authority = authority, isResetting = isResetting,
        GetAuthority = function(self) return self.authority end,
        SetAuthority = function(self, pid) self.authority = pid end,
    }
end
local manager = dofile(modulePath)
local size = 100
LoadedCells = {}
pings[0], pings[1], pings[2] = 100, 40, 5
for i = 1, size do LoadedCells["exterior" .. i] = cell({0, 1, 4}, 2) end
LoadedCells.resetting = cell({0, 1}, 2, true)
LoadedCells.empty = cell({}, 2)
config = nil
assert(manager.Rebalance() == size)
assert(LoadedCells.exterior100.authority == 1)
assert(LoadedCells.resetting.authority == 2 and LoadedCells.empty.authority == 2)
assert(calls[0] == 1 and calls[1] == 1 and calls[2] == nil and calls[4] == nil)
assert(visits[0] == 1 and visits[1] == 1 and visits[4] == 1)
pings[0], pings[1] = 5, 110
assert(manager.Rebalance() == 0) -- the existing owner is valid and cooldown is active
now = now + 16
assert(manager.Rebalance() == size and LoadedCells.exterior1.authority == 0)
pings[0], pings[1] = 35, 32
now = now + 20
assert(manager.Rebalance() == 0)
LoadedCells = {missing=cell({1}, 2), unknown=cell({0, 4}, nil), empty=cell({}, nil)}
pings[0], pings[2] = -1, 5
assert(manager.Rebalance() == 2)
assert(LoadedCells.missing.authority == 1 and LoadedCells.unknown.authority == 0)
assert(LoadedCells.empty.authority == nil and manager.lastSwitchAt.exterior1 == nil)
config = {btwSync={enabled=false}}
assert(manager.Rebalance() == 0)
manager.Initialize()
assert(not manager.initialized and not next(activeTimers))
config = {btwSync={enabled=true}}
failCreation = true
manager.Initialize()
assert(not manager.initialized and not next(activeTimers))
failCreation = false
manager.Initialize()
manager.Initialize()
assert(manager.timerId == 0 and nextTimer == 1)
BTWSyncRebalanceTimer()
assert(restarted == 1)
manager.Shutdown()
manager.Shutdown()
BTWSyncRebalanceTimer()
assert(restarted == 1 and freed == 1 and not next(activeTimers))
for _ = 1, 1000 do
    manager.Initialize()
    manager.Shutdown()
end
assert(freed == 1001 and not next(activeTimers))
print("PASS 100 shared cells use 2 ping calls per pass; unloaded owner, valid visitor fallback, cooldown and cell cleanup")
print("PASS timer ID 0, failed allocation, idempotent start/stop and 1001 timers freed")
