local root=assert(arg[1]);package.path=root.."/server/scripts/?.lua;"..package.path
config={dataPath="/data",databaseType="json",shareJournal=true,shareTopics=true,shareFactionRanks=true,shareReputation=true}
clientDataFiles={"Morrowind.esm","Bloodmoon.esm","BTWQuestControl.esp"}
Player={}
enumerations={variableType={SHORT=0,LONG=1,FLOAT=2},journal={ENTRY=0,INDEX=1}}
clientVariableScopes={globals={ignored={"gamehour"},personal={"rent"},quest={"colonyside"},kills={"smugdead"},worldwide={"colonystate"}}}
local validators,handlers={},{}
local allowJournal=true;local journalEffects=0
customEventHooks={
 registerValidator=function(n,f)validators[n]=validators[n]or{};table.insert(validators[n],f)end,
 registerHandler=function(n,f)handlers[n]=handlers[n]or{};table.insert(handlers[n],f)end,
 makeEventStatus=function(a,b)return{validDefaultHandler=a,validCustomHandlers=b}end,
 triggerValidators=function(name,args)
  if name=="OnPlayerJournal"then
   assert(tes3mp.GetJournalChangesSize(args[1])==1 and tes3mp.GetJournalItemQuest(args[1],0)==args[2].journal[1].quest)
   return{validDefaultHandler=allowJournal,validCustomHandlers=allowJournal}
  end
  return{validDefaultHandler=true,validCustomHandlers=true}
 end,
 triggerHandlers=function(name,status,args)if name=="OnPlayerJournal"then journalEffects=journalEffects+1 end end
}
local sent={},{}
local globals={};local calls={};local now=10000;local disk={};local canSave=true
tes3mp={
 ClearClientGlobals=function()globals={}end,
 AddClientGlobalInteger=function(k,v,t)globals[k]={intValue=v,variableType=t}end,
 AddClientGlobalFloat=function(k,v)globals[k]={floatValue=v,variableType=2}end,
 SendClientScriptGlobal=function(pid,others,skip)calls[#calls+1]={pid=pid,others=others,skip=skip,values=globals}end,
 GetMillisecondsSinceServerStart=function()return now end,
 ReadReceivedWorldstate=function()end,
 ClearJournalChanges=function()end,AddJournalEntryWithTimestamp=function()end,
 AddJournalEntry=function()end,AddJournalIndex=function()end,SendJournalChanges=function()end,
 ClearTopicChanges=function()end,AddTopic=function()end,SendTopicChanges=function()end
}
local received={}
packetReader={GetClientScriptGlobalPacketTable=function()return received end}
local function cp(t)local r={};for k,v in pairs(t or{})do r[k]=type(v)=="table"and cp(v)or v end;return r end
jsonInterface={save=function(path,data)if canSave then disk[path]=cp(data);return true end;return false end,
 load=function(path)return cp(disk[path])end}
local p={pid=1,accountFile="One.json",data={journal={},topics={},inventory={{refId="gold_001",count=5}}},IsLoggedIn=function()return true end}
function p:SaveClientScriptGlobal(v)self.savedGlobals=cp(v)end
Players={[1]=p}
WorldInstance={data={time={daysPassed=9,month=2,day=4},clientVariables={globals={colonyside={intValue=1,variableType=1},colonystate={intValue=10,variableType=1}}}},
 SaveClientScriptGlobal=function(self,v)self.savedGlobals=cp(v)end,
 LoadClientScriptVariables=function(self,pid)self.loaded=cp(self.data.clientVariables.globals)end}
eventHandler={OnClientScriptGlobal=function()error("stock mixed-packet route was not replaced")end}
local M=require("custom.btwQuest");M.install()
do
    local simplified=require("custom.btwQuestSimple")
    local c={synchronizedClientScriptIds={"GG_OpenGate1","KarrodMovement","STRONG_BUILD1_H","SomeCustomMechanism"}}
    simplified.configure(c)
    assert(#c.synchronizedClientScriptIds==2 and c.synchronizedClientScriptIds[1]=="GG_OpenGate1"
        and c.synchronizedClientScriptIds[2]=="SomeCustomMechanism")
    simplified.configure(c)
    assert(#c.synchronizedClientScriptIds==2)
end
for _,fn in ipairs(handlers.OnPlayerAuthentified)do fn({},1)end
local nonce=M.sessions[1].nonce
local profile=M.profile
local stream=string.rep("a",32)
local function cmd(rest)now=now+40;return M.command(1,"/btwquest "..rest)end
local function hex(s)return(s:gsub(".",function(c)return string.format("%02x",c:byte())end))end
local function event(seq,kind,qid,index,payload)
 local tail=kind=="T"and hex(payload)or qid.." "..index.." "..(payload and hex(payload)or"-")
 return cmd("event "..nonce.." "..seq.." "..kind.." "..tail.." "..profile.digest)
end
local qid,index
for n,q in ipairs(profile.quests)do if q.managed and #q.indices>0 then qid=n;index=q.indices[1];break end end
local n=0;local function test(name,fn)fn();n=n+1;print("PASS "..name)end
test("journals, topics, faction progress and reputation are personal",function()
 assert(config.shareJournal==false and config.shareTopics==false and config.shareReputation==false and config.shareFactionRanks==false)
 assert(config.shareKills==true and config.shareVideos==false)
end)
test("mixed global packet never leaks personal values",function()
 received={colonyside={intValue=2,variableType=1},colonystate={intValue=20,variableType=1},smugdead={intValue=3,variableType=1},gamehour={floatValue=9,variableType=2},btw_q_ack={intValue=999,variableType=1}}
 eventHandler.OnClientScriptGlobal(1)
 assert(p.savedGlobals.colonyside and not p.savedGlobals.colonystate and not p.savedGlobals.gamehour)
 assert(WorldInstance.savedGlobals.colonystate and WorldInstance.savedGlobals.smugdead and not WorldInstance.savedGlobals.colonyside)
 local packet=calls[#calls];assert(packet.others and packet.skip and not packet.values.colonyside and not packet.values.btw_q_ack)
end)
test("world login replay does not overwrite personal quest globals",function()
 WorldInstance:LoadClientScriptVariables(1);assert(WorldInstance.loaded.colonystate and not WorldInstance.loaded.colonyside)
 assert(WorldInstance.data.clientVariables.globals.colonyside.intValue==1)
end)
test("profile mismatch does not enable custom journal interception",function()
 cmd("hello "..nonce.." bad "..stream);assert(not M.sessions[1].ready)
end)
test("matching profile enables transport",function()
 cmd("hello "..nonce.." "..profile.digest.." "..stream);assert(M.sessions[1].ready)
end)
test("journal write and ack commit together",function()
 event(1,"E",qid,index,"actor");assert(M.sessions[1].ack==1 and #p.data.journal==1 and journalEffects==1)
 local saved=disk["player/One.json"];assert(saved.customVariables.btwQuestTransport.ack==1 and #saved.journal==1)
 assert(saved.journal[1].timestamp.daysPassed==9 and saved.inventory[1].count==5)
end)
test("lost ACK retry is idempotent and does not repeat handlers",function()
 event(1,"E",qid,index,"actor");assert(#p.data.journal==1 and journalEffects==1 and M.sessions[1].ack==1)
end)
test("out of order request cannot skip a journal change",function()
 event(3,"I",qid,10);assert(M.sessions[1].ack==1)
end)
test("explicit index reset/decrease is preserved",function()
 event(2,"I",qid,50);event(3,"I",qid,10);assert(p.data.journal[#p.data.journal].index==10)
end)
test("failed durable save sends no success and rolls state back",function()
 local len=#p.data.journal;canSave=false;event(4,"I",qid,20)
 assert(M.sessions[1].ack==3 and #p.data.journal==len);canSave=true
 event(4,"I",qid,20);assert(M.sessions[1].ack==4)
end)
test("translated topic IDs survive UTF-8 and retries",function()
 event(5,"T",0,0,"русский топик");event(5,"T",0,0,"русский топик")
 assert(#p.data.topics==1 and p.data.topics[1]=="русский топик"and M.sessions[1].ack==5)
end)
test("journal validators remain authoritative",function()
 allowJournal=false;event(6,"I",qid,40);assert(M.sessions[1].ack==5)
 allowJournal=true;event(6,"I",qid,40);assert(M.sessions[1].ack==6)
end)
test("nonexistent journal entry is rejected",function()
 event(7,"E",qid,2147483000,"actor");assert(M.sessions[1].ack==6)
end)
test("invalid UTF-8, controls and oversized messages are rejected",function()
 assert(not M.hexdecode("c080",10)and not M.hexdecode("00",10)and not M.hexdecode("edb080",10))
 cmd("event "..nonce.." 7 T "..string.rep("41",201));assert(M.sessions[1].ack==6)
end)
test("wrong nonce and unauthenticated players cannot write",function()
 local old=#p.data.journal;cmd("event 0 7 I 1 80 -");assert(#p.data.journal==old)
 p.IsLoggedIn=function()return false end;event(7,"I",qid,80);assert(#p.data.journal==old);p.IsLoggedIn=function()return true end
end)
test("another player has independent journal, topics and globals",function()
 local other={pid=2,accountFile="Two.json",data={journal={},topics={}},IsLoggedIn=function()return true end};Players[2]=other
 assert(#other.data.journal==0 and #other.data.topics==0 and disk["player/Two.json"]==nil)
end)
test("repeat auth hook does not reset a live queue/session",function()
 for _,fn in ipairs(handlers.OnPlayerAuthentified)do fn({},1)end
 assert(M.sessions[1].nonce==nonce and M.sessions[1].ack==6)
end)
test("duplicate entry with a new sequence does not re-run rewards/hooks",function()
 local before=journalEffects;event(7,"E",qid,index,"actor")
 assert(M.sessions[1].ack==7 and journalEffects==before)
end)
test("synthetic native journal getters are always restored",function()
 assert(tes3mp.GetJournalChangesSize==nil and tes3mp.GetJournalItemQuest==nil)
end)
test("journal replay retains entry/index array order",function()
 local replay={}
 tes3mp.ClearJournalChanges=function()replay={}end
 tes3mp.AddJournalEntryWithTimestamp=function(pid,q,i)replay[#replay+1]=i end
 tes3mp.AddJournalEntry=function(pid,q,i)replay[#replay+1]=i end
 tes3mp.AddJournalIndex=function(pid,q,i)replay[#replay+1]=i end
 tes3mp.SendJournalChanges=function()end
 Player.LoadJournal(p);assert(#replay==#p.data.journal)
 for i,v in ipairs(replay)do assert(v==p.data.journal[i].index)end
end)
test("missing control ESP disables handshake without breaking privacy mode",function()
 M.transportAvailable=false
 for _,fn in ipairs(handlers.OnPlayerAuthentified)do fn({},2)end
 assert(M.sessions[2]==nil and config.shareJournal==false);M.transportAvailable=true
end)
test("reconnect resumes the same durable stream ACK without repeating rewards",function()
    M.sessions[1]=nil
    for _,fn in ipairs(handlers.OnPlayerAuthentified)do fn({},1)end
    nonce=M.sessions[1].nonce
    cmd("hello "..nonce.." "..profile.digest.." "..stream)
    local before=journalEffects
    assert(M.sessions[1].ack==7)
    event(7,"E",qid,index,"actor");assert(journalEffects==before)
end)
test("different client streams use independent sequence numbers",function()
    local another=string.rep("b",32)
    cmd("hello "..nonce.." "..profile.digest.." "..another)
    assert(M.sessions[1].ack==0)
    event(1,"I",qid,12);assert(M.sessions[1].ack==1)
    cmd("hello "..nonce.." "..profile.digest.." "..stream)
    assert(M.sessions[1].ack==7)
end)
test("failed current-account save is retried without checkpoint recovery",function()
    local before=cp(p.data);local baseWriter=jsonInterface.save
    jsonInterface.save=function()return false end
    event(8,"T",0,0,"Сохранение без отката")
    assert(M.sessions[1].ack==7 and require("custom.btwQuestStore").same(before,p.data))
    jsonInterface.save=baseWriter
    event(8,"T",0,0,"Сохранение без отката")
    assert(M.sessions[1].ack==8 and p.data.topics[#p.data.topics]=="Сохранение без отката")
end)
test("a lying writer with truncated readback is never acknowledged",function()
    local baseWriter=jsonInterface.save;local old=#p.data.journal
    jsonInterface.save=function(name,data)disk[name]={broken=true};return true end
    event(9,"I",qid,999)
    assert(M.sessions[1].ack==8 and #p.data.journal==old)
    jsonInterface.save=baseWriter
end)
test("obsolete quest backups never override the current character",function()
    local store=require("custom.btwQuestStore");assert(store.restore==nil)
    local current=cp(p.data)
    disk["player/One.json.btwquest0.json"]={version=2,generation=999999,body={inventory={}}}
    M.sessions[1]=nil
    for _,fn in ipairs(handlers.OnPlayerAuthentified)do fn({},1)end
    nonce=M.sessions[1].nonce;cmd("hello "..nonce.." "..profile.digest.." "..stream)
    assert(store.same(current,p.data))
end)
test("recovery identity never leaks into other players globals",function()
    local personal,world=M.split({btw_q_key0={intValue=1,variableType=1},colonystate={intValue=9,variableType=1}})
    assert(not personal.btw_q_key0 and not world.btw_q_key0 and world.colonystate)
end)
test("duplicate and hello floods have a bounded reply budget",function()
    now=now+1000;local before=#calls
    for i=1,200 do M.command(1,"/btwquest hello "..nonce.." "..profile.digest.." "..stream)end
    assert(#calls-before<=32 and M.sessions[1].ack==8)
end)
test("millisecond counter wrap does not permanently disable recovery",function()
    now=1
    M.command(1,"/btwquest hello "..nonce.." "..profile.digest.." "..stream)
    assert(M.sessions[1].rate==1 and M.sessions[1].ready)
end)
local function itemNumber(id)
    for i,v in ipairs(require("custom.btwQuestPolicyProfile").itemIds)do if v:lower()==id then return i end end
    error("item missing")
end
test("obsolete quest D RPC is ACKed but never debits or rebuilds inventory",function()
    local base=M.sessions[1].ack;local reloads=0;p.LoadInventory=function()reloads=reloads+1 end
    p.data.inventory={{refId="misc_skull_llevule",count=3},{refId="gold_001",count=5}};now=now+1000
    event(base+1,"D",itemNumber("misc_skull_llevule"),2147483647,"702:-1:bf800000:")
    assert(M.sessions[1].ack==base+1 and #p.data.inventory==2 and p.data.inventory[1].count==3 and p.data.inventory[2].count==5)
    event(base+1,"D",itemNumber("misc_skull_llevule"),2147483647,"702:-1:bf800000:")
    assert(M.sessions[1].ack==base+1 and #p.data.inventory==2 and reloads==0)
end)
test("obsolete quest D RPC cannot change inventory even with storage unavailable",function()
    local base=M.sessions[1].ack;p.data.inventory={{refId="misc_skull_llevule",count=4}}
    canSave=false;event(base+1,"D",itemNumber("misc_skull_llevule"),2,"702:-1:bf800000:");canSave=true
    assert(M.sessions[1].ack==base+1 and p.data.inventory[1].count==4)
    event(base+1,"D",itemNumber("misc_skull_llevule"),2,"702:-1:bf800000:")
    assert(M.sessions[1].ack==base+1 and p.data.inventory[1].count==4)
end)
test("personal pickup checkpoint commits inventory and claim together",function()
    local base=M.sessions[1].ack;local inv=cp(p.data.inventory)
    inv[1].count=3;assert(M.commitInventoryChange(1,inv,{source=1}))
    assert(M.sessions[1].ack==base and p.data.inventory[1].count==3 and p.data.customVariables.btwQuestClaims.source==1)
    canSave=false;assert(not M.commitInventoryChange(1,{{refId="gold_001",count=999}},{source=2}));canSave=true
    assert(p.data.inventory[1].count==3 and p.data.customVariables.btwQuestClaims.source==1)
end)
test("obsolete quest D RPC consumes only transport sequence without account writes",function()
    local base=M.sessions[1].ack;local stale=cp(p.data);local writer=jsonInterface.save
    jsonInterface.save=function()return false end
    event(base+1,"D",itemNumber("misc_skull_llevule"),1,"702:-1:bf800000:")
    assert(M.sessions[1].ack==base+1 and require("custom.btwQuestStore").same(stale,p.data))
    jsonInterface.save=writer
    event(base+1,"D",itemNumber("misc_skull_llevule"),1,"702:-1:bf800000:")
    assert(M.sessions[1].ack==base+1 and p.data.inventory[1].count==3)
    event(base+1,"D",itemNumber("misc_skull_llevule"),1,"702:-1:bf800000:");assert(p.data.inventory[1].count==3)
end)
test("blocked failure consumes its ACK without blocking later events",function()
    local failed;for i,q in ipairs(profile.quests)do if q.id=="mg_apprentice"then failed=i end end
    local base=M.sessions[1].ack;local before=#p.data.journal
    event(base+1,"E",failed,200,"player");assert(M.sessions[1].ack==base+1 and #p.data.journal==before)
    event(base+2,"T",0,0,"Очередь после провала");assert(M.sessions[1].ack==base+2)
end)
print("PASS "..n.." quest server scenarios")
