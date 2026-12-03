local root = assert(arg[1])
package.path = root .. "/server_install/scripts/?.lua;" .. package.path
local now, jobs, packets = 100, {}, {}
os.time = function() return now end
package.preload["custom.btwEventClock98"] = function()
    return {
        After = function(key, delay, fn) jobs[key] = {now + delay, fn} end,
        Cancel = function(key) jobs[key] = nil end
    }
end
local player = {data={spellsActive={}}, IsLoggedIn=function() return true end}
Players, LoadedCells = {[1]=player}, {}
local globals
tes3mp = {
    GetName=function() return "Tester" end,
    GetCell=function() return "Room" end,
    ClearClientGlobals=function() globals={} end,
    AddClientGlobalInteger=function(key,value) globals[key]=value end,
    SendClientScriptGlobal=function(pid,others,skip)
        assert(pid==1 and not others and not skip)
        packets[#packets+1]=globals
    end
}
local fx=require("custom.btwSkillFx101")
local book=player.data.spellsActive
local function contains(kind)
    local rows=assert(packets[#packets])
    for i=1,rows.btw_fx101_count do
        if rows["btw_fx101_"..i.."k"]==kind then return true end
    end
    return false
end
local instance={{startTime=100,effects={{id=23,magnitude=10,timeLeft=8}}}}
book.arbitrary_damage_spell=instance
fx.BleedPlayer(1)
assert(not contains(4))
book.Class_Glad_longblade=instance
fx.BleedPlayer(1)
assert(contains(4) and not contains(1))
local count=#packets
fx.BleedPlayer(1)
assert(#packets==count)
book.btw_cast_1_16_I={{startTime=100,effects={{id=25,timeLeft=15}}}}
fx.Player(1)
assert(contains(4) and contains(1))
now=108
local job=assert(jobs.skillfx101);jobs.skillfx101=nil;job[2]()
assert(not contains(4) and contains(1))
now=115
job=assert(jobs.skillfx101);jobs.skillfx101=nil;job[2]()
assert(not contains(1) and not next(jobs))
print("PASS applied bleed only, coexistence, deduplicated delivery, expiry and timer cleanup")
