local root=assert(arg[1]);local catalog=dofile(root..'/server/btwSkillCatalog.lua')
package.preload['custom.btwSkillEffects']=function()return {catalog=catalog,Prepare=function()end,Disconnect=function()end}end
local handlers={}
customEventHooks={registerHandler=function(n,f)handlers[n]=f end,registerValidator=function()end}
customCommandHooks={registerCommand=function()end}
local globals={}
tes3mp=setmetatable({ClearClientGlobals=function()globals={}end,
 AddClientGlobalInteger=function(name,value)globals[name]=value end},{__index=function()return function()end end})
enumerations={variableType={LONG=1},inventory={REMOVE=2},spellbook={SET=0,REMOVE=2}}
Players={};jsonInterface={load=function()return {}end,save=function()return true end}
local m=dofile(root..'/server/btwSkills.lua');local now,nonce=1000,0;os.time=function()return now end
local function player(c,points,extra,paid)
 local p={data={spellbook={{spellId=m.classes[c].first}},inventory={},stats={level=10},
  btwSkills={version=2,points=points,purchases=0,revision=1,paidHoming125=paid}}}
 function p:IsLoggedIn()return true end
 function p:QuicksaveToDrive()self.saves=(self.saves or 0)+1;return not self.failSave end
 function p:LoadSpellbook()end
 for _,v in ipairs(extra or {}) do table.insert(p.data.spellbook,{spellId=v}) end
 Players[1]=p;return p
end
local function learn(c,n)
 nonce=nonce+1;now=now+1;return m.Request(1,'learn',nonce,c,n)
end
local function sync()
 assert(m.SyncSpellforge(1,nil,0));return globals.btw_sf_homing
end
for _,pair in ipairs({{2,7},{7,7},{9,18},{8,21}})do
 local c,n=unpack(pair)
 local d=catalog[c][n];assert(d.maxLevel==5 and (d.pointCost or 1)==1 and d.description:find('5 очков',1,true))
 local p=player(c,7,c==7 and {m.GetSkillSpellId(7,21,5)} or nil)
 local s=p.data.btwSkills
 for i=1,5 do
  assert(learn(c,n));assert(m.GetSkillLevel(1,c,n)==i and s.points==7-i)
  assert(sync()==(i==5 and 1 or 0))
 end
 learn(c,n);assert(m.GetSkillLevel(1,c,n)==5 and s.points==2 and not s.paidHoming125)
end
local p=player(2,2,{m.GetSkillSpellId(2,7,1)},{['2:7']=1})
p.failSave=true;assert(not m.SyncSpellforge(1,nil,0));assert(p.data.btwSkills.points==2 and p.data.btwSkills.paidHoming125['2:7']==1)
p.failSave=false;assert(sync()==1 and m.GetSkillLevel(1,2,7)==5 and p.data.btwSkills.points==2)
local saves=p.saves;assert(sync()==1 and p.saves==saves)
p=player(7,2,{m.GetSkillSpellId(7,21,5),'btw_skill_7_7_VII','btw_cast_7_7_VII'},{['7:7']=2})
handlers.OnPlayerFinishLogin(nil,1)
assert(sync()==1 and m.GetSkillLevel(1,7,7)==5 and p.data.btwSkills.points==12 and not p.data.btwSkills.paidHoming125)
for _,entry in ipairs(p.data.spellbook)do
 local id=type(entry)=='table' and entry.spellId or entry
 assert(id~='btw_skill_7_7_VII' and id~='btw_cast_7_7_VII')
end
p=player(9,0,{m.GetSkillSpellId(9,18,1)})
assert(sync()==0 and m.GetSkillLevel(1,9,18)==1 and not p.saves)
learn(9,18);assert(m.GetSkillLevel(1,9,18)==1)
print('PASS 127: four classes, five one-point ranks, activation only at V, legacy credit/refund, rollback and no duplicate refund')
