local root=assert(arg[1]);local catalog=dofile(root..'/server/btwSkillCatalog.lua')
package.preload['custom.btwSkillEffects']=function()return {catalog=catalog,Prepare=function()end,Disconnect=function()end}end
customEventHooks={registerHandler=function()end,registerValidator=function()end}
customCommandHooks={registerCommand=function()end}
local globals={};tes3mp=setmetatable({ClearClientGlobals=function()globals={}end,
 AddClientGlobalInteger=function(name,value)globals[name]=value end},{__index=function()return function()end end})
enumerations={variableType={LONG=1},inventory={REMOVE=2}}
local p={data={spellbook={},inventory={},stats={},btwSkills={version=2,points=30,purchases=0,revision=1}}}
function p:IsLoggedIn()return true end
function p:QuicksaveToDrive()return not self.failSave end
function p:LoadSpellbook()end
Players={[1]=p};jsonInterface={load=function()return {}end,save=function()return true end}
local m=dofile(root..'/server/btwSkills.lua');local clock=1000;os.time=function()return clock end
local nonce=0
local function request(c,n)nonce=nonce+1;clock=clock+1;return m.Request(1,'learn',nonce,c,n)end
for _,c in ipairs({1,4,5,6})do
 p.data.spellbook={{spellId=m.classes[c].first}};p.data.btwSkills.points=30
 for l=1,10 do
  assert(request(c,23));assert(m.GetSkillLevel(1,c,23)==l)
  assert(p.data.btwSkills.points==30-l)
  assert(globals['btw_sk_l'..c..'_23']==l,'node 23 absent from real sync globals')
 end
 local points=p.data.btwSkills.points;request(c,23);assert(m.GetSkillLevel(1,c,23)==10 and p.data.btwSkills.points==points)
 local other=c==4 and 6 or 4;request(other,23);assert(m.GetSkillLevel(1,other,23)==0,'cross-class purchase accepted')
 p.data.spellbook={{spellId=m.classes[c].first}};p.failSave=true;request(c,23);assert(m.GetSkillLevel(1,c,23)==0 and p.data.btwSkills.points==points);p.failSave=false
end
print('PASS real Skills Request: four class-scoped node-23 purchases I-X, point costs, authoritative globals, cap, other-class denial and failed-save rollback.')
