local root=assert(arg[1]);local catalog=dofile(root..'/server/btwSkillCatalog.lua')
package.preload['custom.btwSkillEffects']=function()return {catalog=catalog,Prepare=function()end,Disconnect=function()end}end
customEventHooks={registerHandler=function()end,registerValidator=function()end}
customCommandHooks={registerCommand=function()end}
local globals={}
tes3mp=setmetatable({ClearClientGlobals=function()globals={}end,
 AddClientGlobalInteger=function(name,value)globals[name]=value end},{__index=function()return function()end end})
enumerations={variableType={LONG=1},inventory={REMOVE=2}}
local p={data={spellbook={},inventory={},stats={},btwSkills={version=2,points=30,purchases=0,revision=1}}}
function p:IsLoggedIn()return true end
function p:QuicksaveToDrive()return not self.failSave end
function p:LoadSpellbook()end
Players={[1]=p};jsonInterface={load=function()return {}end,save=function()return true end}
local m=dofile(root..'/server/btwSkills.lua');local now=1000;os.time=function()return now end
local nonce=0
local function request(c,n)nonce=nonce+1;now=now+1;return m.Request(1,'learn',nonce,c,n)end
assert(m.config.pointScalar(0)==10 and m.config.pointScalar(1)==13 and m.config.pointScalar(10)==123)
for _,pair in ipairs({{2,7},{7,7},{9,18}})do
 local c,n=unpack(pair);local s=p.data.btwSkills
 p.data.spellbook={{spellId=m.classes[c].first}};s.points=4;s.paidHoming125=nil
 request(c,n);assert(m.GetSkillLevel(1,c,n)==0 and s.points==4)
 s.points=5;p.failSave=true;request(c,n);assert(m.GetSkillLevel(1,c,n)==0 and s.points==5 and not s.paidHoming125)
 p.failSave=false;request(c,n);assert(m.GetSkillLevel(1,c,n)==1 and s.points==0 and s.paidHoming125[c..':'..n]==1)
end
p.data.spellbook={{spellId=m.classes[8].first}};p.data.btwSkills.points=20
request(8,12);assert(m.GetSkillLevel(1,8,12)==0 and p.data.btwSkills.points==20)
p.data.spellbook={{spellId=m.classes[2].first},{spellId=m.GetSkillSpellId(2,2,10)}}
m.SyncSpellforge(1,200,0);assert(globals.btw_sf_castspeed==180)
p.data.spellbook={{spellId=m.classes[2].first},{spellId=m.GetSkillSpellId(2,2,1)}}
m.SyncSpellforge(1,201,0);assert(globals.btw_sf_castspeed==108)
print('PASS RC125 server: 5-point costs, rollback, frost deny, 55% purchase growth reduction, 108%/180% cast speeds')
