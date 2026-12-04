local root=assert(arg[1],"project path required")
package.path=root.."/server/scripts/?.lua;"..package.path
local digest=string.rep("a",64)
local env,profile
package.preload["custom.btwQuestTopicsProfile"]=function()return profile end
local function copy(values)local out={};for i,v in ipairs(values)do out[i]=v end;return out end
local function reset(topics)
    if not topics then topics={};for i=1,300 do topics[i]="Русская тема "..i.." / topic_"..i end end
    profile={version=1,digest=string.rep("b",64),topics=topics}
    env={clock=10000,packets={},published={},handlers={},pending={},globals={},failPacket=false,failPublish=false}
    local e=env
    Players={[1]={accountFile="one.json",data={topics={"original"},journal={{quest="q",index=10}}},
        logged=true,IsLoggedIn=function(self)return self.logged end}}
    BTWQuest={profile={digest=digest},sessions={[1]={owner=Players[1],nonce=1234,ready=true}}}
    enumerations={variableType={LONG=2}}
    customEventHooks={registerHandler=function(name,fn)e.handlers[name]=fn end}
    tes3mp={GetMillisecondsSinceServerStart=function()return e.clock end,
        ClearTopicChanges=function(pid)assert(pid==1);e.pending={}end,
        AddTopic=function(pid,topic)assert(pid==1);e.pending[#e.pending+1]=topic end,
        SendTopicChanges=function(pid,others,skip)assert(pid==1 and others==false and skip==false)
            if e.failPacket then return false end;e.packets[#e.packets+1]=copy(e.pending);return true end,
        ClearClientGlobals=function()e.globals={}end,
        AddClientGlobalInteger=function(name,value,kind)assert(kind==2);e.globals[name]=value end,
        SendClientScriptGlobal=function(pid,others,skip)assert(pid==1 and others==false and skip==false)
            if e.failPublish then return false end
            local values={};for k,v in pairs(e.globals)do values[k]=v end;e.published[#e.published+1]=values;return true end,
        CreateTimer=function()error("Topics must not create a timer")end}
    package.loaded["custom.btwQuestTopics"]=nil;package.loaded["custom.btwQuestTopicsProfile"]=nil
    e.module=require("custom.btwQuestTopics");return e,e.module
end
local function command(m,cursor,nonce,hash)
    return m.command(1,"/btwquest topics "..(nonce or 1234).." "..cursor.." "..(hash or digest))
end
local count=0
local function test(name,fn)fn();count=count+1;print("PASS topics: "..name)end
test("ready announces once across repeated hello, no eager topic flood",function()
    local e,m=reset();for _=1,100 do assert(m.onReady(1))end
    assert(#e.published==1 and #e.packets==0)
    assert(e.published[1].btw_q_topics_nonce==1234 and e.published[1].btw_q_topics_cursor==0)
end)
test("bounded UTF-8 batch uses the real PlayerTopic API",function()
    local e,m=reset();assert(m.onReady(1));assert(command(m,0));assert(#e.packets==1)
    local packet=e.packets[1];local bytes=32;assert(#packet>0 and #packet<=64)
    for i,value in ipairs(packet)do assert(value==profile.topics[i]);bytes=bytes+#value+16 end
    assert(bytes<=2048 and m.status(1).cursor==#packet)
end)
test("all batches reach the negative final cursor",function()
    local e,m=reset();m.onReady(1);local loaded={}
    while not m.status(1).complete do
        e.clock=e.clock+1000;command(m,m.status(1).cursor)
        for _,v in ipairs(e.packets[#e.packets])do loaded[#loaded+1]=v end
    end
    assert(#loaded==#profile.topics)
    for i,v in ipairs(loaded)do assert(v==profile.topics[i])end
    assert(e.published[#e.published].btw_q_topics_cursor==-#profile.topics)
end)
test("lost cursor publication replays only the preceding exact batch",function()
    local e,m=reset();m.onReady(1);command(m,0);local first=copy(e.packets[1]);local cursor=m.status(1).cursor
    command(m,0);assert(#e.packets==2 and m.status(1).cursor==cursor and m.status(1).resends==1)
    for i,v in ipairs(first)do assert(v==e.packets[2][i])end
end)
test("wrong nonce profile skipped cursor and malformed requests are rejected",function()
    local e,m=reset();m.onReady(1)
    command(m,0,999);command(m,0,1234,string.rep("c",64));command(m,100)
    assert(m.command(1,"/btwquest topics 1234 -1 "..digest))
    assert(m.command(1,"/btwquest topics 1234 0 "..digest.." extra"))
    assert(#e.packets==0 and #e.published==1)
end)
test("ready login and owner object are mandatory",function()
    local e,m=reset();BTWQuest.sessions[1].ready=false;assert(not m.onReady(1));command(m,0);assert(#e.packets==0)
    BTWQuest.sessions[1].ready=true;m.onReady(1);Players[1].logged=false;command(m,0);assert(not m.status(1))
    Players[1].logged=true;m.onReady(1)
    local replacement={accountFile="two.json",logged=true,IsLoggedIn=Players[1].IsLoggedIn};Players[1]=replacement
    command(m,0);assert(#e.packets==0 and not m.status(1))
end)
test("disconnect reconnect nonce and changed account reset progress",function()
    local e,m=reset();m.install();m.onReady(1);command(m,0);assert(m.status(1).cursor>0)
    e.handlers.OnPlayerDisconnect(nil,1);assert(not m.status(1))
    BTWQuest.sessions[1].nonce=5678;assert(m.onReady(1));assert(m.status(1).cursor==0)
    command(m,0,1234);assert(#e.packets==1);command(m,0,5678);assert(#e.packets==2)
    Players[1].accountFile="different.json";command(m,m.status(1)and m.status(1).cursor or 0,5678)
    assert(not m.status(1));m.onReady(1);assert(m.status(1).cursor==0)
end)
test("eight exchanges per second with clock rollback and bounded retries",function()
    local e,m=reset();m.onReady(1);for _=1,100 do command(m,0)end;assert(#e.packets==7)
    e.clock=e.clock+1000;for _=1,100 do command(m,0)end;assert(#e.packets==15)
    e.clock=e.clock-2000;command(m,0);assert(#e.packets==16)
end)
test("failed publication and failed topic packet can retry",function()
    local e,m=reset();e.failPublish=true;assert(not m.onReady(1));assert(not m.status(1).announced)
    e.failPublish=false;assert(m.onReady(1));e.failPacket=true;command(m,0);assert(m.status(1).cursor==0)
    e.failPacket=false;command(m,0);assert(m.status(1).cursor>0 and #e.packets==1)
end)
test("virtual topics never clone or persist the account topic list",function()
    local e,m=reset();local data=Players[1].data;local topics=data.topics;local journal=data.journal
    m.onReady(1);while not m.status(1).complete do e.clock=e.clock+1000;command(m,m.status(1).cursor)end
    assert(Players[1].data==data and data.topics==topics and #topics==1 and topics[1]=="original"and data.journal==journal)
end)
test("large UTF-8 IDs respect the byte budget before the topic count cap",function()
    local topics={};for i=1,100 do topics[i]=string.rep("Д",97)..string.format("%06d",i)end
    local e,m=reset(topics);m.onReady(1);command(m,0);assert(#e.packets[1]==9)
    local bytes=32;for i,v in ipairs(e.packets[1])do assert(v==topics[i]and #v==200);bytes=bytes+#v+16 end
    assert(bytes<=2048)
end)
test("only two topic globals are sent and unrelated commands fall through",function()
    local e,m=reset();assert(not m.command(1,"/btwquest event 1234 1 T 01 "..digest));assert(not m.command(1,"hello"))
    m.onReady(1);local n=0;for name in pairs(e.published[1])do assert(name=="btw_q_topics_nonce"or name=="btw_q_topics_cursor");n=n+1 end
    assert(n==2);m.install();m.install();assert(e.handlers.OnPlayerDisconnect)
end)
assert(count==12);print("PASS all 12 topic server scenarios")
