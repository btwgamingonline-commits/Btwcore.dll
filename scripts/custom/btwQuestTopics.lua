-- TES3MP 0.8.1: PlayerTopic inherits HIGH_PRIORITY/RELIABLE_ORDERED.
-- Only knowledge is added: the engine still evaluates each NPC's INFO filters.
-- Virtual profile topics are never cloned into the account save on each login.
local profile=require("custom.btwQuestTopicsProfile")
assert(profile.version==1 and type(profile.digest)=="string"and #profile.digest==64,"Invalid topic profile")
assert(type(profile.topics)=="table"and #profile.topics>0 and #profile.topics<2147483647,"Invalid topic catalog")
for _,topic in ipairs(profile.topics)do
    assert(type(topic)=="string"and #topic>0 and #topic<=200 and not topic:find("[%z\1-\31\127]"),"Invalid topic ID")
end
local M={sessions={}}
local function session(pid,create)
    local p=Players and Players[pid];local core=BTWQuest;local owner=core and core.sessions and core.sessions[pid]
    if not p or not p.IsLoggedIn or not p:IsLoggedIn()or not owner or owner.owner~=p or not owner.ready
        or type(owner.nonce)~="number"or owner.nonce<1 or owner.nonce>16000000
        or type(p.accountFile)~="string"or p.accountFile==""then M.sessions[pid]=nil;return end
    local s=M.sessions[pid]
    if s and(s.owner~=p or s.nonce~=owner.nonce or s.account~=p.accountFile)then M.sessions[pid]=nil;s=nil end
    if not s and create then
        local known={}
        local saved=p.data and p.data.topics
        if config and config.shareTopics then
            saved=WorldInstance and WorldInstance.data and WorldInstance.data.topics
        end
        for _,topic in pairs(saved or {})do
            if type(topic)=='string'then known[topic:lower()]=true end
        end
        s={owner=p,account=p.accountFile,nonce=owner.nonce,cursor=0,complete=false,packets=0,resends=0,
            rate=0,stamp=0,announced=false,known=known};M.sessions[pid]=s
    end
    return s,core
end
local function budget(s)
    local now=tes3mp.GetMillisecondsSinceServerStart()
    if now<s.stamp or now-s.stamp>=1000 then s.rate=0;s.stamp=now end
    if s.rate>=8 then return false end;s.rate=s.rate+1;return true
end
local function publish(pid,s)
    local ok,result=pcall(function()
        tes3mp.ClearClientGlobals();local long=enumerations.variableType.LONG
        tes3mp.AddClientGlobalInteger("btw_q_topics_nonce",s.nonce,long)
        tes3mp.AddClientGlobalInteger("btw_q_topics_cursor",s.complete and-#profile.topics or s.cursor,long)
        return tes3mp.SendClientScriptGlobal(pid,false,false)
    end)
    return ok and result~=false
end
local function packet(pid,s,first,last)
    local ok,sent=pcall(function()
        local count=0
        for i=first,last do
            local topic=profile.topics[i]
            if not s.known[topic:lower()]then
                if count==0 then tes3mp.ClearTopicChanges(pid)end
                tes3mp.AddTopic(pid,topic)
                count=count+1
            end
        end
        if count>0 and tes3mp.SendTopicChanges(pid,false,false)==false then return end
        return count
    end)
    if ok then return sent end
end
function M.onReady(pid)
    local s=session(pid,true);if not s then return false end
    -- hello is retried independently by the metadata transport. Announce once
    -- per connection; repeated hello must not consume this eight/sec budget.
    if s.announced then return true end
    if not budget(s)or not publish(pid,s)then return false end
    s.announced=true;return true
end
function M.command(pid,message)
    if type(message)~="string"or message:sub(1,17)~="/btwquest topics "then return false end
    local s,core=session(pid,false);if not s or not s.announced or #message>192 then return true end
    local nonce,cursor,digest=message:match("^/btwquest topics (%d+) (%d+) ([0-9a-f]+)$")
    nonce=tonumber(nonce);cursor=tonumber(cursor)
    if nonce~=s.nonce or not cursor or cursor<0 or cursor>#profile.topics or cursor~=math.floor(cursor)
        or not core.profile or digest~=core.profile.digest then return true end
    local replay=s.lastStart~=nil and cursor==s.lastStart
    if not replay and(cursor~=s.cursor or s.complete)then return true end
    if not budget(s)then return true end
    local first,last
    if replay then first=s.lastStart+1;last=s.lastEnd
    else
        first=cursor+1;last=cursor;local bytes,count=32,0
        while last<#profile.topics and last-cursor<256 do
            local topic=profile.topics[last+1]
            if not s.known[topic:lower()]then
                local cost=#topic+16
                if count==64 or bytes+cost>2048 then break end
                bytes=bytes+cost;count=count+1
            end
            last=last+1
        end
        if last<first then return true end
    end
    local sent=packet(pid,s,first,last)
    if sent==nil then return true end
    if sent>0 then s.packets=s.packets+1 end
    if replay then
        if sent>0 then s.resends=s.resends+1 end
    else
        s.lastStart=cursor;s.lastEnd=last;s.cursor=last;s.complete=last==#profile.topics
        if s.complete then
            -- Only the final page can be replayed once the catalog is complete.
            local replayKnown={}
            for i=first,last do
                local topic=profile.topics[i]:lower()
                if s.known[topic]then replayKnown[topic]=true end
            end
            s.known=replayKnown
        end
    end
    publish(pid,s);return true
end
function M.status(pid)
    local s=session(pid,false);if not s then return nil end
    return{cursor=s.cursor,total=#profile.topics,complete=s.complete,nonce=s.nonce,digest=profile.digest,
        packets=s.packets,resends=s.resends,announced=s.announced}
end
function M.install()
    if M.installed then return true end
    customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid)M.sessions[pid]=nil end)
    M.installed=true;return true
end
return M
