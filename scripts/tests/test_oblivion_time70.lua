local path=assert(arg[1]).."/server/btwOblivionTime.lua"
local cases=0
local function harness(realOblivion)
    local h={ms=1000,bans=0,kicks=0,nonces={},audit={},handlers={},commands={},seq=0}
    Players={[1]={accountName="Арранус",name="Арранус",IsLoggedIn=function() return true end,Kick=function() h.kicks=h.kicks+1 end}}
    h.auth={id=41,account="Арранус",verifiedAt=1,hardware=string.rep("a",64)}
    BTWOblivion={GetSession=function(pid) return pid==1 and h.auth end,BanName=function(name,reason,actor,pid)
        assert(name=="Арранус" and actor=="OblivionTime" and pid==1);h.bans=h.bans+1;h.digest=h.auth.hardware
        return not h.failSave
    end}
    enumerations={variableType={LONG=2}}
    tes3mp={GetMillisecondsSinceServerStart=function() return h.ms%4294967296 end,
        GenerateRandomString=function() h.seq=h.seq+1;return "ABCDEFGHIJKLMNOP"..tostring(h.seq) end,
        GetSHA256Hash=function(s) h.seq=h.seq+1;return string.format("%07x",h.seq*7919)..string.rep("a",57) end,
        ClearClientGlobals=function() end,AddClientGlobalInteger=function(k,v) if k=="btw_ot_nonce" or k=="btw_ot_seq" then assert(v>0 and v<=8388607 and v==math.floor(v)) end;h.nonces[k]=v end,
        SendClientScriptGlobal=function(pid,a,b) assert(pid==1 and a==false and b==false) end,
        GetName=function() return "Арранус" end,SendMessage=function() end,LogMessage=function(level,text) h.audit[#h.audit+1]=text end,
        CreateTimer=function(name,ms) assert(name=="BTWOblivionTimePoll" and ms==5000);return 5 end,StartTimer=function(id) assert(id==5) end}
    customCommandHooks={registerCommand=function(k,v) h.commands[k]=v end}
    customEventHooks={registerHandler=function(k,v) h.handlers[k]=v end}
    time={seconds=function(s) return s*1000 end}
    h.m=dofile(path)
    function h.hello() return h.m.Report(1,{"btwtime","1",tostring(h.auth.id),"hello"}) end
    function h.report(ref,fast,dt,epoch)
        h.ms=h.ms+(dt or 5300)
        local cmd={"btwtime","1",tostring(h.auth.id),tostring(h.nonces.btw_ot_nonce),tostring(h.nonces.btw_ot_seq),tostring(epoch or 1),tostring(ref or 5000),tostring(fast or 5000),"20000","20000","7"}
        return h.m.Report(1,cmd),cmd
    end
    assert(h.hello());return h
end
local h=harness();for i=1,100 do assert(h.report()) end;assert(h.bans==0);cases=cases+1
h=harness();h.report(5000,10000);h.report(5000,10000);assert(h.bans==0);h.report(5000,10000);assert(h.bans==1 and h.digest==string.rep("a",64));cases=cases+1
h=harness();h.report(5000,10000);h.report(5000,10000);h.report(5000,5000);assert(h.m.Status(1).streak==0 and h.bans==0);cases=cases+1
h=harness();for i=1,20 do h.report(5000,5000,i%4==0 and 40000 or 5300) end;assert(h.bans==0);cases=cases+1
h=harness();for i=1,10 do h.report(5000,10000,20000) end;assert(h.bans==0);cases=cases+1
h=harness();local ok,cmd=h.report(5000,10000);local seq=h.m.Status(1).seq;for i=1,3 do assert(h.m.Report(1,cmd)) end;assert(h.m.Status(1).seq==seq and h.bans==0);cases=cases+1
h=harness();local staleNonce=h.nonces.btw_ot_nonce;h.report(5000,10000);local bad={"btwtime","1","41",tostring(staleNonce),"99","1","5000","10000","1","1","7"};assert(not h.m.Report(1,bad) and h.bans==0);cases=cases+1
h=harness();local cmd={"btwtime","1","42","1","1","1","5000","10000","1","1","7"};assert(not h.m.Report(1,cmd));cases=cases+1
h=harness();h.auth.verifiedAt=nil;assert(not h.report(5000,10000) and h.bans==0);cases=cases+1
h=harness();h.report(5000,10000);h.report(5000,10000);h.report(5000,10000,5300,2);assert(h.bans==0);cases=cases+1
h=harness();local old=h.auth;h.report(5000,10000);h.auth={id=42,account="Арранус",verifiedAt=1,hardware=string.rep("b",64)};assert(h.hello());h.report(5000,10000);h.report(5000,10000);assert(h.bans==0);cases=cases+1
h=harness();h.m.Poll();for i=1,14 do h.ms=h.ms+5000;h.m.Poll() end;assert(h.kicks==1 and h.bans==0);cases=cases+1
h=harness();h.m.Poll();h.ms=h.ms+120000;h.m.Poll();assert(h.kicks==0 and h.bans==0);cases=cases+1
h=harness();h.failSave=true;for i=1,3 do h.report(5000,10000) end;assert(h.bans==1 and h.kicks==1 and not h.m.Status(1).banned);cases=cases+1
h=harness();h.m.Config.autoBan=false;for i=1,5 do h.report(5000,10000) end;assert(h.bans==0 and h.m.Status(1).detected);cases=cases+1
h=harness();for i=1,3 do h.report(5000,10000,5300,i) end;assert(h.bans==0);cases=cases+1
h=harness();h.ms=4294965000;h.hello();for i=1,3 do h.report(5000,5000) end;assert(h.bans==0);cases=cases+1
h=harness();h.m.Start();h.handlers.OnPlayerDisconnect(nil,1);assert(h.m.Status(1)==nil);cases=cases+1
h=harness();for i=1,20 do h.report(5000,5000,5300) end;assert(h.bans==0);local malformed={"btwtime","1","41","nan","1","1","5000","10000","0","0","7"};assert(not h.m.Report(1,malformed));cases=cases+1
h=harness();h.ms=h.ms+7000;assert(h.hello());-- duplicate hello must not shift send time
h.ms=h.ms+5300;local ok=h.m.Report(1,{"btwtime","1","41",tostring(h.nonces.btw_ot_nonce),"1","1","5000","10000","20000","20000","7"});assert(ok and h.m.Status(1).streak==0);cases=cases+1
h=harness();for i=1,4 do
 h.ms=h.ms+5300
 assert(h.m.Report(1,{"btwtime","1","41",tostring(h.nonces.btw_ot_nonce),tostring(h.nonces.btw_ot_seq),"1","5000","10000","0","0","7"}))
end;assert(h.bans==0);cases=cases+1
h=harness();local saved=BTWOblivion;BTWOblivion=nil;assert(not h.m.Start());BTWOblivion=saved;assert(h.m.Start());cases=cases+1
print("PASS server: "..cases.." scenarios (clock windows, nonce replay, loss, lag, reconnect, HW ownership, missing reports, persistence failure).")
