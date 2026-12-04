-- Only used by the isolated compiled-server regression. No accounts or game data.
local pulse, finish, stopped
local pulses, childCalls, errorCalls, checks = 0, 0, 0, 0
local gotString, gotStopped = false, false
local expected = "native timer lifecycle " .. string.rep("x",512)

function OnServerPostInit()
    stopped=tes3mp.CreateTimer("BTW230Stopped",20)
    tes3mp.StartTimer(stopped);tes3mp.StopTimer(stopped);tes3mp.FreeTimer(stopped)
    pulse=tes3mp.CreateTimer("BTW230Pulse",10)
    local message=("native timer lifecycle " .. string.rep("x",512))
    local textTimer=tes3mp.CreateTimerEx("BTW230Text",30,"sib",message,42,true)
    local optional=tes3mp.CreateTimer("BTW230OptionalFailure",35)
    finish=tes3mp.CreateTimer("BTW230Finish",50)
    assert(pulse>=0 and textTimer>=0 and optional>=0 and finish>=0)
    tes3mp.StartTimer(pulse);tes3mp.StartTimer(textTimer)
    tes3mp.StartTimer(optional);tes3mp.StartTimer(finish)
    message=nil;collectgarbage("collect")
end
function BTW230Stopped() gotStopped=true end
function BTW230Child() childCalls=childCalls+1 end
function BTW230Text(value,n,flag)
    gotString=value==expected and n==42 and flag==true
end
function BTW230OptionalFailure()
    errorCalls=errorCalls+1
    error("intentional offline fixture callback failure")
end
function BTW230Pulse()
    pulses=pulses+1
    if pulses==1 then
        local child=tes3mp.CreateTimer("BTW230Child",15)
        assert(child>=0)
        tes3mp.StartTimer(child)
    end
    if pulses<3 then tes3mp.RestartTimer(pulse,10)
    else tes3mp.FreeTimer(pulse) end
end
function BTW230Finish()
    checks=checks+1
    if pulses==3 and childCalls==1 and gotString and not gotStopped and errorCalls==1 then
        tes3mp.LogMessage(1,"PASS BTW230 native timer lifecycle, owned strings, isolated callback error")
        tes3mp.FreeTimer(finish)
        tes3mp.StopServer(0)
    elseif checks>=40 then
        tes3mp.LogMessage(3,"FAIL BTW230 native timer regression: pulses=" .. pulses ..
            " children=" .. childCalls .. " text=" .. tostring(gotString) ..
            " stopped=" .. tostring(gotStopped) .. " errors=" .. errorCalls)
        tes3mp.StopServer(1)
    else tes3mp.RestartTimer(finish,50) end
end
function OnServerScriptCrash()
    tes3mp.StopServer(1)
end
