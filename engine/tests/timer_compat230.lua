-- Run in the compiled dedicated-server loopback regression, not in production.
customEventHooks=require('customEventHooks')
local runtime=require('custom.btwTimerCompat230')
assert(runtime.Install())
local clock=require('custom.btwEventClock98')
local count,finished=0,false
local checks=0
function CompatCount230(value,flag)assert(value=='fixture' and flag);count=count+1 end
local function check()
    checks=checks+1
    if count==500 and finished and runtime.Stats().errors==1 and clock.Stats()==0 and runtime.Stats().active==0 then
        tes3mp.LogMessage(1,'PASS BTW230 native host Lua compatibility dispatcher')
        tes3mp.StopServer(0)
        return
    end
    if checks>100 then
        tes3mp.LogMessage(3,'FAIL BTW230 native host Lua compatibility dispatcher')
        tes3mp.StopServer(1);return
    end
    assert(runtime.After(20,check)>=0)
end
function OnServerPostInit()
    for i=1,500 do assert(runtime.Once('CompatCount230',20,'sb','fixture',true)>=0)end
    assert(runtime.After(10,function()error('ordinary isolated fixture error')end)>=0)
    clock.After('replacement',0.01,function()error('cancelled fixture ran')end)
    clock.After('replacement',0.02,function()finished=true end)
    assert(runtime.After(30,check)>=0)
end
function OnServerExit()runtime.Shutdown()end
function OnServerScriptCrash()tes3mp.StopServer(1)end
