-- Reuse the complete transport fixture, then exercise the actual new command,
-- checkpoint and login paths rather than just the pure journal transformer.
local root=assert(arg[1]);dofile(root..'/source/tests/test_server.lua')
local M=BTWQuest;local p=Players[1];p.LoadJournal=Player.LoadJournal
local oldClock=tes3mp.GetMillisecondsSinceServerStart();local clock=oldClock+10000
tes3mp.GetMillisecondsSinceServerStart=function()clock=clock+40;return clock end
local nonce=M.sessions[1].nonce;local stream=string.rep('c',32)
local function command(t)return M.command(1,'/btwquest '..t)end
command('hello '..nonce..' '..M.profile.digest..' '..stream)
assert(M.sessions[1].ready and M.sessions[1].ack==0)
local qid;for i,q in ipairs(M.profile.quests)do if q.id=='tr_m2_tm_vendetta'then qid=i end end;assert(qid)
local function event(seq,index,kind)
 return command('event '..nonce..' '..seq..' '..(kind or'E')..' '..qid..' '..index..' - '..M.profile.digest)
end
local originalJournal=p.data.journal;local originalCustom=p.data.customVariables;local originalInventory=p.data.inventory
local writer=jsonInterface.save;jsonInterface.save=function()return false end
event(1,200)
assert(M.sessions[1].ack==0 and p.data.journal==originalJournal and p.data.customVariables==originalCustom and p.data.inventory==originalInventory)
jsonInterface.save=writer
local sent={};tes3mp.ClearJournalChanges=function()sent={}end
tes3mp.AddJournalEntry=function(_,q,i)sent[#sent+1]={quest=q,index=i,type=0}end
tes3mp.AddJournalEntryWithTimestamp=function(_,q,i)sent[#sent+1]={quest=q,index=i,type=0}end
tes3mp.AddJournalIndex=function(_,q,i)sent[#sent+1]={quest=q,index=i,type=1}end
event(1,200);assert(M.sessions[1].ack==1)
local n=#p.data.journal;local a,b,c=p.data.journal[n-2],p.data.journal[n-1],p.data.journal[n]
assert(a.index==200 and a.type==0 and b.index==15 and b.type==1 and c.index==15 and c.type==0)
assert(#sent==n and sent[n-1].index==15 and p.data.inventory==originalInventory)
local generation=p.data.customVariables.btwQuestTransport.generation
event(1,200);assert(#p.data.journal==n and p.data.customVariables.btwQuestTransport.generation==generation)
event(2,22,'I');assert(M.sessions[1].ack==2 and p.data.journal[#p.data.journal].index==22)
Player.LoadJournal(p);assert(sent[#sent].index==22)
local checkpoint=require('custom.btwQuestStore');assert(checkpoint.restore==nil)
assert(p.data.journal[#p.data.journal].index==22 and p.data.customVariables.btwQuestTransport.ack==2)
-- A legacy journal is migrated atomically before a successful ready handshake.
p.data.journal={{quest='tr_shrinedead',index=116,type=0,actorRefId='player'}}
local before=p.data.journal;local custom=p.data.customVariables
jsonInterface.save=function()return false end
clock=clock+1000;command('hello '..nonce..' '..M.profile.digest..' '..stream)
assert(not M.sessions[1].ready and p.data.journal==before and p.data.customVariables==custom)
jsonInterface.save=writer
clock=clock+1000;command('hello '..nonce..' '..M.profile.digest..' '..stream)
assert(M.sessions[1].ready and #p.data.journal==3 and p.data.journal[3].index==200)
assert(p.data.customVariables.btwQuestTransport.ack==2)
print('PASS real recovery transaction: save failure rollback/no ACK, atomic note+reset+entry, duplicate/no reward, chronological replay, checkpoint and legacy hello migration')
