-- BTWQuest 0.5 / TES3MP CoreScripts 0.8.1 JSON. Load LAST in customScripts.lua.
-- Dialogue/result scripts already run locally. This module isolates their
-- personal metadata; it never runs client-supplied scripts or grants items.
local profile=require("custom.btwQuestProfile")
assert(profile.version==2,"BTWQuest requires a version 2 generated profile")
local store=require("custom.btwQuestStore")
local items=require("custom.btwQuestItems")
local safety=require("custom.btwQuestSafety")
local alternatives=require("custom.btwQuestAlternatives")
local M={profile=profile,sessions={}}
BTWQuest=M
M.items=items;M.safety=safety;M.alternatives=alternatives
local control={btw_q_items_version=true,btw_q_nonce=true,btw_q_ack=true,btw_q_ready=true,btw_q_topics_nonce=true,btw_q_topics_cursor=true}
for i=0,3 do control["btw_q_key"..i]=true end
control.btw_qt100_revision=true;control.btw_qt100_count=true
for i=0,31 do control['btw_qt100_id'..i]=true;control['btw_qt100_mp'..i]=true end
-- Server-owned transient world-boss snapshots must never enter character/world
-- persistence or be reflected from a client's forged ClientScriptGlobal packet.
for _,key in ipairs({'n','t','rl','rh','ml','mh','x','y','z','gx','gy','i','a','c','rev'})do control['btw_wb97_'..key]=true end
for _,k in ipairs({"btw_crit101","btw_critver101","btw_fx101_epoch","btw_fx101_rev","btw_fx101_count"})do control[k]=true end
for i=1,32 do for _,s in ipairs({"r","m","p","k","left"})do control["btw_fx101_"..i..s]=true end end
for _,prefix in ipairs({"btw_s102_","btw_sd102_1_","btw_sd102_2_","btw_sd102_3_","btw_sd102_4_"})do
 for _,name in ipairs({"epoch","session","clocklo","clockhi","endlo","endhi","world","level","probe","token","x","y","z","critical","right","left","rh","lh","count","crl","crh","cml","cmh","own"})do control[prefix..name]=true end
 for i=1,64 do for _,field in ipairs({"rl","rh","ml","mh","p","c"})do control[prefix..i..field]=true end end
end
control.btw_es107_epoch=true;control.btw_es107_rev=true
for i=1,8 do for _,k in ipairs({'seq','r','m','p','k','h','level','x','y','z','world'})do control['btw_es107_'..i..k]=true end end
local options={personalFactions=true,killPolicy="shared_world",personalVideos=true}
M.options=options
local function lower(s)return type(s)=="string" and s:lower() or "" end
local function player(pid)
    local p=Players and Players[pid]
    return p and p.IsLoggedIn and p:IsLoggedIn() and p or nil
end
local function scopes()
    local out={}
    local g=clientVariableScopes and clientVariableScopes.globals or {}
    for _,category in ipairs({"unknown","personal","quest","factionRanks","factionExpulsion","kills","worldwide","ignored"})do
        local values=g[category]or{}
        for _,id in pairs(values)do out[lower(id)]=category end
    end
    for id in pairs(control)do out[id]="ignored" end
    return out
end
local scope={}
local function shared(id)
    local category=scope[lower(id)]
    return category=="worldwide" or category=="kills"
        or category=="factionRanks"and config.shareFactionRanks==true
        or category=="factionExpulsion"and config.shareFactionExpulsion==true
end
local function split(vars)
    local personal,world={},{}
    for id,value in pairs(vars or {})do
        if scope[lower(id)]~="ignored" then
            if shared(id)then world[id]=value else personal[id]=value end
        end
    end
    return personal,world
end
M.split=split
local function publish(pid,nonce,ack,ready)
    tes3mp.ClearClientGlobals()
    local long=enumerations.variableType.LONG
    tes3mp.AddClientGlobalInteger("btw_q_nonce",nonce,long)
    tes3mp.AddClientGlobalInteger("btw_q_ack",ack,long)
    tes3mp.AddClientGlobalInteger("btw_q_ready",ready and profile.token or 0,long)
    tes3mp.AddClientGlobalInteger("btw_q_items_version",702,long)
    local s=M.sessions[pid]
    if s then for i=1,4 do tes3mp.AddClientGlobalInteger("btw_q_key"..(i-1),s.key[i],long)end end
    tes3mp.SendClientScriptGlobal(pid,false,false)
end
local function save(p)
    if type(p.accountFile)~="string"or p.accountFile:find("[/\\%z]")then return false end
    local writer=jsonInterface.quicksave or jsonInterface.save
    local ok,result=pcall(writer,"player/"..p.accountFile,p.data)
    return ok and result==true
end
local function repairJournal(p)
    local repaired,changed=alternatives.expandJournal(p.data.journal or{})
    if not changed then return true,false end
    local oldJournal,oldCustom=p.data.journal,p.data.customVariables
    local custom={};for k,v in pairs(oldCustom or{})do custom[k]=v end
    local previous=custom.btwQuestTransport
    local transport={};for k,v in pairs(previous or{})do transport[k]=v end
    transport.generation=(transport.generation or 0)+1
    transport.profile=profile.digest;transport.version=2
    transport.streams=transport.streams or{};transport.ack=transport.ack or 0
    custom.btwQuestTransport=transport
    p.data.journal,p.data.customVariables=repaired,custom
    if store.commit(p,profile.digest)then return true,true end
    p.data.journal,p.data.customVariables=oldJournal,oldCustom
    return false,false
end
local function start(pid)
    local p=player(pid);if not p or not M.transportAvailable then return end
    local old=M.sessions[pid]
    if old and old.owner==p then publish(pid,old.nonce,old.ack,old.ready);return end
    local custom=p.data.customVariables or{};p.data.customVariables=custom
    local key=custom.btwQuestIdentity
    local valid=type(key)=="table"and #key==4
    if valid then for _,v in ipairs(key)do if type(v)~="number"or v<1 or v>1048575 or v~=math.floor(v)then valid=false end end end
    if not valid then
        key={};for i=1,4 do key[i]=math.random(1,1048575)end
        custom.btwQuestIdentity=key
        if not save(p)then custom.btwQuestIdentity=nil;return end
    end
    -- Identity only namespaces recovery files. Authentication always uses pid.
    local nonce=math.random(1,16000000)
    M.sessions[pid]={owner=p,nonce=nonce,ack=0,ready=false,rate=0,stamp=0,key=key}
    publish(pid,nonce,0,false)
end
local function hexdecode(s,max)
    if type(s)~="string" or #s>max*2 or #s%2~=0 or s:find("[^0-9a-f]")then return nil end
    if s=="-"then return ""end
    local result=s:gsub("..",function(v)return string.char(tonumber(v,16))end)
    if result:find("[%z\1-\31\127]")then return nil end
    -- Bound UTF-8, reject overlongs/surrogates, no locale conversion of IDs.
    local i=1
    while i<=#result do
        local a=result:byte(i);local n=a<128 and 1 or a>=194 and a<=223 and 2 or a>=224 and a<=239 and 3 or a>=240 and a<=244 and 4 or 0
        if n==0 or i+n-1>#result then return nil end
        for j=i+1,i+n-1 do local v=result:byte(j);if v<128 or v>191 then return nil end end
        local b=result:byte(i+1)
        if a==224 and b<160 or a==237 and b>=160 or a==240 and b<144 or a==244 and b>=144 then return nil end
        i=i+n
    end
    return result
end
M.hexdecode=hexdecode
local function journalEvent(handler,status,pid,item)
    -- Existing Lua hooks may read tes3mp.GetJournalItem* instead of the event
    -- table. Provide an exact scoped view; the currently received native packet
    -- is a chat packet, so reading its old journal vector would be incorrect.
    local replacements={
        GetJournalChangesSize=function(target)if target==pid then return 1 end end,
        GetJournalItemType=function(target,i)if target==pid and i==0 then return item.type end end,
        GetJournalItemIndex=function(target,i)if target==pid and i==0 then return item.index end end,
        GetJournalItemQuest=function(target,i)if target==pid and i==0 then return item.quest end end,
        GetJournalItemActorRefId=function(target,i)if target==pid and i==0 then return item.actorRefId or ""end end
    }
    local saved={}
    for name,fn in pairs(replacements)do
        local previous=tes3mp[name];local reader=fn;saved[name]=previous
        tes3mp[name]=function(target,...)
            if target==pid then return reader(target,...)end
            if previous then return previous(target,...)end
        end
    end
    local ok,result
    if handler then ok,result=pcall(customEventHooks.triggerHandlers,"OnPlayerJournal",status,{pid,{journal={item}}})
    else ok,result=pcall(customEventHooks.triggerValidators,"OnPlayerJournal",{pid,{journal={item}}})end
    for name in pairs(replacements)do tes3mp[name]=saved[name]end
    if not ok then error(result)end
    return result
end
local function integer(s,min,max)
    if type(s)~="string" or not s:match("^-?%d+$")then return nil end
    local n=tonumber(s);return n and n>=min and n<=max and n==math.floor(n) and n or nil
end
local function echoCommitted(pid,item,topic)
    -- Standard inbound client processors update journal/topic metadata only;
    -- they do not execute dialogue result scripts or grant rewards.
    if item then
        tes3mp.ClearJournalChanges(pid)
        if item.type==enumerations.journal.ENTRY then
            if item.timestamp then
                local t=item.timestamp
                tes3mp.AddJournalEntryWithTimestamp(pid,item.quest,item.index,item.actorRefId,t.daysPassed,t.month,t.day)
            else tes3mp.AddJournalEntry(pid,item.quest,item.index,item.actorRefId)end
        else tes3mp.AddJournalIndex(pid,item.quest,item.index)end
        tes3mp.SendJournalChanges(pid,false,false)
    elseif topic then
        tes3mp.ClearTopicChanges(pid);tes3mp.AddTopic(pid,topic);tes3mp.SendTopicChanges(pid,false,false)
    end
end
local allowed={}
for qid,q in ipairs(profile.quests)do
    allowed[qid]={}
    for _,index in ipairs(q.indices)do allowed[qid][index]=true end
end
local function command(pid,message)
    if M.topics and M.topics.command(pid,message)then return true end
    if message:sub(1,10)~="/btwquest "then return false end
    local p=player(pid);local s=M.sessions[pid]
    if not p or not s or s.owner~=p or #message>512 then return true end
    local words={};for word in message:gmatch("%S+")do words[#words+1]=word end
    local nonce=integer(words[3],1,16000000)
    if nonce~=s.nonce then return true end
    local now=tes3mp.GetMillisecondsSinceServerStart()
    if now<s.stamp or now-s.stamp>=1000 then s.rate=0;s.stamp=now end
    if s.rate>=32 then return true end;s.rate=s.rate+1
    if words[2]=="ensure"then
        if s.ready and #words==6 and M.targets100 then
            local target=integer(words[5],1,4294967295)
            local reference=integer(words[6],0,4294967295)
            if target and reference then M.targets100.ensure(pid,words[4],target,reference)end
        end
        return true
    end
    if words[2]=="hello"and #words==5 then
        local stream=words[5]
        if #stream~=32 or stream:find("[^0-9a-f]")then return true end
        local persisted=p.data.customVariables and p.data.customVariables.btwQuestTransport
        local streams=type(persisted)=="table"and persisted.profile==profile.digest and type(persisted.streams)=="table"and persisted.streams or{}
        -- Bound retained streams; never evict an old ACK silently.
        local n=0;for _ in pairs(streams)do n=n+1 end
        local old=streams[stream]
        local ack=type(old)=="table"and old.ack or 0
        if type(ack)~="number"or ack<0 or ack>16000000 or ack~=math.floor(ack)then return true end
        s.ready=words[4]==profile.digest and(old~=nil or n<32)
        s.stream=stream;s.ack=ack
        if s.ready then
            local repaired,changed=repairJournal(p)
            if not repaired then s.ready=false
            elseif changed and p.LoadJournal then p:LoadJournal()end
        end
        publish(pid,s.nonce,s.ack,s.ready)
        if s.ready and M.adventures then M.adventures.onReady(pid)end
        if s.ready and M.topics then M.topics.onReady(pid)end
        return true
    end
    if words[2]~="event"or not s.ready then return true end
    if words[#words]~=profile.digest then return true end
    words[#words]=nil
    local seq=integer(words[4],1,16000000)
    if not seq then return true end
    if seq<=s.ack or seq~=s.ack+1 then publish(pid,s.nonce,s.ack,true);return true end
    local kind=words[5];local item,topic,dropInventory,blockedFailure
    if (kind=="E"or kind=="I")and #words==8 then
        local qid=integer(words[6],1,#profile.quests)
        local index=integer(words[7],-2147483648,2147483647)
        local actor=words[8]=="-"and "player"or hexdecode(words[8],160)
        if not qid or not profile.quests[qid].managed or not index or not actor or actor==""or(kind=="E"and not allowed[qid][index])then return true end
        item={quest=profile.quests[qid].id,index=index,type=kind=="E"and enumerations.journal.ENTRY or enumerations.journal.INDEX}
        if kind=="E"then
            item.actorRefId=actor
            local time=WorldInstance.data.time
            if time then item.timestamp={daysPassed=time.daysPassed,month=time.month,day=time.day}end
        end
    elseif kind=="D"and #words==8 then
        local qid=integer(words[6],1,items.getItemCount());local amount=integer(words[7],1,2147483647);local payload=hexdecode(words[8],200)
        if not qid or not amount or not payload then return true end
        -- Old Quest D RPC has no visible count/ready/confirmation barrier.
        -- Consume its transport sequence without touching inventory, equipment,
        -- claims or the account file. Core's /btwodrop transaction owns drops.
        s.ack=seq;publish(pid,s.nonce,s.ack,true)
        return true
    elseif kind=="T"and #words==6 then
        topic=hexdecode(words[6],200);if not topic or topic==""then return true end
    else return true end
    local journalStatus
    local changedJournal=false
    local changedTopic=false
    if item and safety.isFailure(item.quest,item.index)then blockedFailure=true;item=nil end
    if item then
        journalStatus=journalEvent(false,nil,pid,item)
        if not journalStatus.validDefaultHandler then return true end
    end
    local oldJournal=p.data.journal;local oldTopics=p.data.topics
    local oldCustom=p.data.customVariables
    local oldInventory=p.data.inventory
    -- New tables permit a clean rollback if durable save fails. No reward,
    -- inventory, actor AI or world operation is replayed with this metadata.
    local journal={};for i,v in ipairs(oldJournal or {})do journal[i]=v end
    local topics={};for i,v in ipairs(oldTopics or {})do topics[i]=v end
    local custom={};for k,v in pairs(oldCustom or {})do custom[k]=v end
    if item then
        local duplicate=false
        if kind=="E"then
            for _,old in ipairs(journal)do
                if old.type==enumerations.journal.ENTRY and lower(old.quest)==item.quest and old.index==item.index then duplicate=true;break end
            end
        elseif kind=="I"then
            for i=#journal,1,-1 do
                local old=journal[i]
                if lower(old.quest)==item.quest then duplicate=old.index==item.index;break end
            end
        end
        -- INDEX deliberately retains decreasing/reset transitions.
        if not duplicate then journal[#journal+1]=item;changedJournal=true end
        if item.quest=="a1_1_findspymaster"and item.index>=14 then custom.deliveredCaiusPackage=true end
    elseif topic then
        local found=false;for _,old in ipairs(topics)do if old==topic then found=true;break end end
        if not found then topics[#topics+1]=topic;changedTopic=true end
    end
    local recoveredJournal=false
    if alternatives.isRedirect(item)then journal,recoveredJournal=alternatives.expandJournal(journal)end
    local previous=oldCustom and oldCustom.btwQuestTransport
    local streams={}
    if previous and previous.profile==profile.digest then for k,v in pairs(previous.streams or{})do streams[k]=v end end
    streams[s.stream]={ack=seq}
    custom.btwQuestTransport={version=2,nonce=s.nonce,ack=seq,profile=profile.digest,streams=streams,
        generation=(previous and previous.profile==profile.digest and previous.generation or 0)+1}
    p.data.journal,p.data.topics,p.data.customVariables=journal,topics,custom
    if dropInventory then p.data.inventory=dropInventory end
    if store.commit(p,profile.digest)then
        s.ack=seq
        if dropInventory then items.sync(pid)end
        if blockedFailure and p.LoadJournal then p:LoadJournal()end
        if recoveredJournal and p.LoadJournal then p:LoadJournal()
        elseif changedJournal or changedTopic then echoCommitted(pid,changedJournal and item or nil,changedTopic and topic or nil)end
        publish(pid,s.nonce,s.ack,true)
        if item and changedJournal then journalEvent(true,journalStatus,pid,item)end
    else p.data.journal,p.data.topics,p.data.customVariables=oldJournal,oldTopics,oldCustom;p.data.inventory=oldInventory end
    return true
end
M.command=command
function M.commitInventoryChange(pid,inventory,claims,addedItems,equipment,deferSync,delivery)
    local p=player(pid);local session=M.sessions[pid]
    -- Server-validated acquisition does not require a client quest RPC handshake.
    if not p or(session and session.owner~=p)then return false end
    local old=p.data.customVariables or{};local previous=old.btwQuestTransport
    if type(previous)~='table'or previous.profile~=profile.digest then
        previous={version=2,profile=profile.digest,ack=0,streams={}}
    end
    local custom={};for k,v in pairs(old)do custom[k]=v end
    local transport={};for k,v in pairs(previous)do transport[k]=v end
    transport.generation=(previous.generation or 0)+1
    custom.btwQuestTransport=transport;custom.btwQuestClaims=claims
    custom.btwQuestPrivateDrops=nil
    local originalInventory,originalEquipment,originalJournal=p.data.inventory,p.data.equipment,p.data.journal
    p.data.inventory=inventory;p.data.customVariables=custom
    if delivery then
        custom.btwQuestContainerDeliveries=delivery.receipts
        p.data.journal=delivery.journal
    end
    if equipment then p.data.equipment=equipment end
    if not store.commit(p,profile.digest)then
        p.data.inventory,p.data.equipment,p.data.journal,p.data.customVariables=originalInventory,originalEquipment,originalJournal,old
        return false
    end
    if not deferSync then if addedItems then items.publishAdd(pid,addedItems)else items.sync(pid)end end;if addedItems and not delivery and not deferSync and #addedItems>0 then local names={};for _,it in ipairs(addedItems)do names[#names+1]=string.format('%s ×%d',it.refId,it.count or 1)end;pcall(tes3mp.PlaySpeech,pid,'item.wav');pcall(tes3mp.MessageBox,pid,-1,'Вы подобрали квестовый предмет:\n'..table.concat(names,'\n'))end;return true
end
local deliveryPending=setmetatable({},{__mode='k'})
function M.retryDelivery(pid,p)
    local pending=deliveryPending[p];if not pending then return true end
    local drop=rawget(_G,'BTWDropConfirm')
    local ok,result=pcall(function()
        for id in pairs(pending.changed)do
            if not drop.Resync(pid,true,{refId=id})then return false end
            pending.changed[id]=nil
        end
        items.refresh(pid)
        alternatives.sendDeliveryGlobals(pid,p)
        if pending.entry then echoCommitted(pid,pending.entry)end
        return true
    end)
    if ok and result then deliveryPending[p]=nil;return true end
    return false
end
function M.commitDelivery(pid,rule,inventory,changed,value)
    local p=player(pid);local drop=rawget(_G,'BTWDropConfirm')
    if not p or not drop or not drop.SanitizeEquipment or drop.pending[pid] or drop.questBusy90[pid] or drop.resyncBusy90[pid] then return false end
    local auction=package.loaded['custom.btwAuction']
    if auction and auction.isSynchronizing and auction.isSynchronizing(pid)then return false end
    for id in pairs(changed)do
        if not drop.RetryQuestCorrection(pid,id)then return false end
    end
    local custom=p.data.customVariables or{};local journal,receipts={},{}
    for i,v in ipairs(p.data.journal or{})do journal[i]=v end
    for k,v in pairs(custom.btwQuestContainerDeliveries or{})do receipts[k]=v end
    receipts[rule.id]=value
    local entry,status
    if rule.next then
        if safety.isFailure(rule.quest,rule.next)then return false end
        entry={quest=rule.quest,index=rule.next,type=enumerations.journal.ENTRY,actorRefId='player'}
        local time=WorldInstance.data and WorldInstance.data.time
        if time then entry.timestamp={daysPassed=time.daysPassed,month=time.month,day=time.day}end
        status=journalEvent(false,nil,pid,entry)
        if not status.validDefaultHandler then return false end
        journal[#journal+1]=entry
    end
    local equipment=drop.SanitizeEquipment(inventory,p.data.equipment)
    if not M.commitInventoryChange(pid,inventory,custom.btwQuestClaims,nil,equipment,true,{journal=journal,receipts=receipts})then return false end
    deliveryPending[p]={changed=changed,entry=entry}
    M.retryDelivery(pid,p)
    if entry then journalEvent(true,status,pid,entry)end
    return true
end
M.targets100=require("custom.btwQuestTargets100")
M.pickups=require("custom.btwQuestPickups")
local function hasUnifiedQuestMaster()
    if not config.enforceDataFiles then return false end
    local hasMaster=false
    for _,file in ipairs(clientDataFiles or{})do
        local name=lower(file)
        if name=="morrowind.esm" and not hasMaster then hasMaster=true
        elseif name~="addon.esp"then return false end
    end
    if not hasMaster then return false end
    local ok, entries=pcall(jsonInterface.load,"requiredDataFiles.json")
    if not ok or type(entries)~="table"then return false end
    -- These two masters differ only in 368 ordinary item prices. Their
    -- placed references, scripts and quest records match byte for byte.
    local known={[0x83db79e8]=true,[0xe51a367f]=true}
    local seen=false
    for _,entry in pairs(entries)do
        if type(entry)~="table"then return false end
        for name,checksums in pairs(entry)do
            name=lower(name)
            if name~="addon.esp"then
                if seen or name~="morrowind.esm"or type(checksums)~="table"or #checksums==0 then return false end
                for _,checksum in pairs(checksums)do
                    if type(checksum)~="string"or not known[tonumber(checksum,16)]then return false end
                end
                seen=true
            end
        end
    end
    return seen
end
function M.install()
    if M.installed then return true end
    assert(not config.databaseType or config.databaseType=="json","BTWQuest requires JSON backend")
    require("custom.btwQuestSimple").configure(config)
    config.shareJournal=false;config.shareTopics=false;config.shareReputation=false
    if options.personalFactions then config.shareFactionRanks=false;config.shareFactionExpulsion=false;config.shareFactionReputation=false end
    if options.personalVideos then config.shareVideos=false end
    if options.killPolicy=="shared_world"then config.shareKills=true end
    scope=scopes()
    M.mergedMaster=hasUnifiedQuestMaster()
    M.transportAvailable=M.mergedMaster
    for _,file in pairs(clientDataFiles or {})do
        local name=lower(file)
        if name=="btwquestcontrol.esp"or name=="btwquest.esp"then M.transportAvailable=true end
    end
    if not M.mergedMaster and config.enforceDataFiles then
        tes3mp.LogAppend(enumerations.log.WARN,"BTWQuest: merged placement index expects Morrowind.esm CRC 0xE51A367F or 0x83DB79E8; addon.esp is optional.")
    end
    -- Split BEFORE save or resend: stock CoreScripts saves the entire variables
    -- table once per variable, leaking personal values through any world value.
    eventHandler.OnClientScriptGlobal=function(pid)
        local p=player(pid);if not p then return end
        tes3mp.ReadReceivedWorldstate()
        local vars=packetReader.GetClientScriptGlobalPacketTable()
        local clean={};for id,v in pairs(vars)do
            if scope[lower(id)]~="ignored"and not(M.mergedMaster and alternatives.isDeliveryGlobal(id))then clean[id]=v end
        end
        if next(clean)==nil then return end
        local status=customEventHooks.triggerValidators("OnClientScriptGlobal",{pid,clean})
        if status.validDefaultHandler then
            local personal,world=split(clean)
            if next(personal)then p:SaveClientScriptGlobal(personal)end
            if next(world)then
                WorldInstance:SaveClientScriptGlobal(world)
                tes3mp.ClearClientGlobals()
                for id,v in pairs(world)do
                    if v.variableType==enumerations.variableType.FLOAT then tes3mp.AddClientGlobalFloat(id,v.floatValue)
                    else tes3mp.AddClientGlobalInteger(id,v.intValue,v.variableType)end
                end
                tes3mp.SendClientScriptGlobal(pid,true,true)
            end
        end
        customEventHooks.triggerHandlers("OnClientScriptGlobal",status,{pid,clean})
    end
    -- Old mixed packets may already have polluted world persistence. Filter on
    -- outbound login as well, without deleting the administrator's old data.
    local original=WorldInstance.LoadClientScriptVariables
    WorldInstance.LoadClientScriptVariables=function(self,pid,...)
        local variables=self.data.clientVariables
        if not variables or not variables.globals then return original(self,pid,...)end
        local saved=variables.globals;local _,world=split(saved)
        if M.mergedMaster then for id in pairs(world)do if alternatives.isDeliveryGlobal(id)then world[id]=nil end end end
        variables.globals=world
        local ok,err=pcall(original,self,pid,...);variables.globals=saved
        if not ok then error(err)end
    end
    if M.mergedMaster then
        local loadVariables=Player.LoadClientScriptVariables
        if loadVariables then
            Player.LoadClientScriptVariables=function(self,...)
                local vars=self.data.clientVariables
                local saved=vars and vars.globals
                if saved then
                    local filtered={}
                    for id,v in pairs(saved)do if not alternatives.isDeliveryGlobal(id)then filtered[id]=v end end
                    vars.globals=filtered
                end
                local ok,err=pcall(loadVariables,self,...)
                if saved then vars.globals=saved end
                if not ok then error(err)end
                alternatives.sendDeliveryGlobals(self.pid,self)
            end
        end
        customEventHooks.registerValidator('OnObjectActivate',alternatives.activateDelivery)
    end
    -- Journal indices may legitimately go backwards (restart/explicit index).
    -- Preserve array order instead of CoreScripts' pairs() iteration on login.
    Player.LoadJournal=function(self)
        safety.cleanJournal(self)
        repairJournal(self)
        local pid=self.pid;tes3mp.ClearJournalChanges(pid)
        for _,item in ipairs(self.data.journal or {})do
            if item.type==enumerations.journal.ENTRY then
                if item.timestamp then
                    tes3mp.AddJournalEntryWithTimestamp(pid,item.quest,item.index,item.actorRefId or "player",item.timestamp.daysPassed,item.timestamp.month,item.timestamp.day)
                else tes3mp.AddJournalEntry(pid,item.quest,item.index,item.actorRefId or "player")end
            else tes3mp.AddJournalIndex(pid,item.quest,item.index)end
        end
        tes3mp.SendJournalChanges(pid,false,false)
    end
    local adventures=false
    for _,file in pairs(clientDataFiles or{})do if (lower(file)=="btwquestadventures.esp"or lower(file)=="btwquest.esp")then adventures=true end end
    if adventures then M.adventures=require("custom.btwAdventures");M.adventures.install()end
    M.topics=require("custom.btwQuestTopics");M.topics.install()
    M.installed=true;return true
end
customEventHooks.registerHandler("OnServerPostInit",function()M.install()end)
customEventHooks.registerHandler("OnPlayerAuthentified",function(_,pid)
    local p=player(pid)
    if p and p.data.customVariables then p.data.customVariables.btwQuestPrivateDrops=nil end
    if p and M.mergedMaster then alternatives.sendDeliveryGlobals(pid,p)end
    start(pid)
end)
customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid)M.sessions[pid]=nil end)
customEventHooks.registerValidator("OnPlayerSendMessage",function(status,pid,message)
    if status.validDefaultHandler and command(pid,message)then return customEventHooks.makeEventStatus(false,false)end
    return status
end)
return M
