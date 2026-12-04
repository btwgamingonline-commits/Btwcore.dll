local root=assert(arg[1]);local catalog=dofile(root.."/server/btwSkillCatalog.lua")
package.preload["custom.btwSkillEffects"]=function()return {catalog=catalog,Prepare=function()end,Disconnect=function()end}end
local handlers,commands,globals={},{},{}
customEventHooks={registerHandler=function(k,f)handlers[k]=f end,registerValidator=function()end}
customCommandHooks={registerCommand=function(k,f)commands[k]=f end}
tes3mp=setmetatable({ClearClientGlobals=function()globals={}end,AddClientGlobalInteger=function(k,v)globals[k]=v end},{__index=function()return function()end end})
enumerations={variableType={LONG=1},inventory={REMOVE=2}}
local p={data={spellbook={},inventory={},stats={level=4},btwSkills={version=2,points=0,purchases=0,revision=1}}}
function p:IsLoggedIn()return true end
function p:QuicksaveToDrive()return true end
function p:LoadSpellbook()end
Players={[1]=p};jsonInterface={load=function()return {}end,save=function()return true end}
local m=dofile(root.."/server/btwSkills.lua")
local function ready(c,n,skill,level,expect)
 p.data.stats.level=level
 p.data.spellbook={{spellId=m.classes[c].first},{spellId=m.GetSkillSpellId(c,n,skill)},{spellId="fire spell"}}
 m.SyncSpellforge(1,nil,0);assert(globals.btw_sf_handenabled==expect)
end
for c=1,9 do for n,d in ipairs(catalog[c])do
 if d.handChooser and not d.retired81 and not d.disabled then
  ready(c,n,4,5,0);ready(c,n,5,4,0);ready(c,n,5,5,1)
 end
end end
ready(2,14,5,4,0);p.data.stats.level=5;handlers.OnPlayerLevel(nil,1)
assert(globals.btw_sf_handenabled==1)
print("PASS weaving126: both level gates across permitted classes; level-up refresh without relog")
