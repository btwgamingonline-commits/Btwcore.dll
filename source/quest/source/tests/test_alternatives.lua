local root=assert(arg[1]);package.path=root..'/server/scripts/?.lua;'..package.path
enumerations={journal={ENTRY=0,INDEX=1}}
local m=require('custom.btwQuestAlternatives');local p=require('custom.btwQuestProfile')
local safety=require('custom.btwQuestPolicyProfile');local known={}
for _,q in ipairs(p.quests)do known[q.id]={};for _,i in ipairs(q.indices)do known[q.id][i]=true end end
local function current(journal,id)
 local value=0;for _,v in ipairs(journal)do if v.quest:lower()==id then
  if v.type==1 then value=v.index elseif v.index>value then value=v.index end
 end end;return value
end
local count=0
for key,r in pairs(m.profile.redirects)do
 local id,n=key:match('^(.*):(-?%d+)$');n=tonumber(n)
 assert(known[id]and known[id][n]and known[r.quest]and known[r.quest][r.index])
 assert(not(safety.failures[id]and safety.failures[id][tostring(n)]))
 assert(not(safety.failures[r.quest]and safety.failures[r.quest][tostring(r.index)]))
 local stamp={daysPassed=100,month=3,day=7}
 for _,kind in ipairs({0,1})do
  local source={quest=id,index=n,type=kind,actorRefId='игрок',timestamp=stamp}
  local out,changed=m.expandJournal({source});assert(changed and #out==3)
  assert(out[1].quest==id and out[1].index==n and out[1].type==0)
  assert(out[2].type==1 and out[3].type==0 and out[2].index==r.index)
  assert(out[3].timestamp==stamp and out[3].actorRefId=='игрок')
  assert(current(out,r.quest)==r.index)
  local again,dirty=m.expandJournal(out);assert(not dirty and again==out)
  local newer={quest=r.quest,index=r.index+1000,type=1};out[#out+1]=newer
  again,dirty=m.expandJournal(out);assert(not dirty and current(again,r.quest)==r.index+1000)
  out[#out+1]=source;again,dirty=m.expandJournal(out)
  assert(dirty and #again==4 and current(again,r.quest)==r.index+1000)
 end
 count=count+1
end
assert(count>=20 and m.profile.cases==153)
local original={{quest='a1_1_findspymaster',index=10,type=0}}
local out,dirty=m.expandJournal(original);assert(out==original and not dirty)
-- A source from an old save must be expanded BEFORE the later story stage,
-- including lowering a high failure/refusal index to a known active phase.
out,dirty=m.expandJournal({{quest='tr_m2_tm_vendetta',index=200,type=0},{quest='tr_m2_tm_vendetta',index=180,type=1}})
assert(dirty and current(out,'tr_m2_tm_vendetta')==180)
local before=out;out,dirty=m.expandJournal(out);assert(not dirty and before==out)
print('PASS Lua alternatives: '..count..' redirects x entry/index, existing stages, reset-before-entry, timestamps, duplicate replay and later progress')
