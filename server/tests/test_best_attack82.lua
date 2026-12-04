local root=assert(arg[1]);local catalog=dofile(root..'/server/btwSkillCatalog.lua')
package.preload['custom.btwSkillCatalog']=function()return catalog end
local E=dofile(root..'/server/btwSkillEffects.lua');package.loaded['custom.btwSkillEffects']=E
package.loaded['custom.btwSecondaryAttackWhitelist']={}
local hooks,commands,globals,records={},{},{},{};local recordId,recordEffects
customEventHooks={registerHandler=function(n,f)hooks[n]=hooks[n]or{};table.insert(hooks[n],f)end,registerValidator=function()end}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
local now=1000;os.time=function()return now end
local saves,spellLoads,packets=0,0,0
local p={data={spellbook={},inventory={},stats={},btwSkills={version=2,points=3,purchases=0,revision=1}}}
function p:IsLoggedIn()return not self.offline end
function p:QuicksaveToDrive()saves=saves+1;return not self.failSave end
function p:LoadSpellbook()spellLoads=spellLoads+1 end
Players={[1]=p};jsonInterface={load=function()return{}end,save=function()return true end}
enumerations={variableType={LONG=1},inventory={REMOVE=2},spellbook={SET=0,REMOVE=2}}
tes3mp=setmetatable({ClearClientGlobals=function()globals={}end,
 AddClientGlobalInteger=function(n,v)globals[n]=v end,SendClientScriptGlobal=function()packets=packets+1 end,
 SetRecordId=function(id)recordId=id;recordEffects=0 end,AddRecordEffect=function()recordEffects=recordEffects+1 end,
 AddRecord=function()records[recordId]=recordEffects end}, {__index=function()return function()end end})
local function fire(n,...)for _,f in ipairs(hooks[n]or{})do f({},...)end end
local S=dofile(root..'/server/btwSkills.lua');assert(#S.commonSkills==9 and S.commonSkills[6].maxLevel==3)
E.SendRecords(1)
for _,r in ipairs({'I','II','III'})do assert(records['btw_best_attack82_'..r]==0)end
assert(records.btw_best_attack82_IV==nil)
local nonce=0
local function cmd(action,a,b)nonce=nonce+1;now=now+1;return commands.btwskills(1,{'btwskills',action,tostring(nonce),tostring(a),tostring(b or 0)})end
local function confirm()fire('OnGUIAction',1,9275,'0')end
-- Every class (including Necromancer), and no selected class: 3 points total.
for c=0,9 do
 p.data.spellbook=c>0 and {S.classes[c].first}or{};p.data.btwSkills.points=3
 for level=1,3 do
  assert(cmd('common',6));assert(S.GetBestAttackLevel82(1)==level-1 and p.data.btwSkills.points==4-level)
  assert(globals.btw_sk_status==27 and globals.btw_sk_ui==11)
  confirm();assert(S.GetBestAttackLevel82(1)==level and p.data.btwSkills.points==3-level)
  assert(globals.btw_sk_g6==level)
  for i=1,5 do assert(globals['btw_sk_gk6_'..i]==0)end
  local points=p.data.btwSkills.points;confirm();assert(points==p.data.btwSkills.points)
 end
 cmd('common',6);assert(p.data.btwSkills.points==0 and S.GetBestAttackLevel82(1)==3)
 assert(not S.Request(1,'common',nonce,6,0),'replayed nonce accepted')
end
-- Failed save is atomic; no free unlock on insufficient points or cancelled popup.
p.data.spellbook={S.classes[4].first};p.data.btwSkills.points=3;p.failSave=true
cmd('common',6);confirm();assert(S.GetBestAttackLevel82(1)==0 and p.data.btwSkills.points==3)
p.failSave=false;cmd('common',6);fire('OnGUIAction',1,9275,'1');assert(S.GetBestAttackLevel82(1)==0)
p.data.btwSkills.points=0;cmd('common',6);assert(S.GetBestAttackLevel82(1)==0)
-- Normalization retains exactly the highest marker; reset refunds 3 points.
p.data.spellbook={S.classes[4].first,'btw_best_attack82_I','BTW_BEST_ATTACK82_II','btw_best_attack82_III'}
p.data.btwSkills.points=0;cmd('sync',0)
local count=0;for _,id in pairs(p.data.spellbook)do local s=type(id)=='table'and(id.spellId or id.refId)or id;if s:lower():find('btw_best_attack82_',1,true)then count=count+1 end end
assert(count==1 and S.GetBestAttackLevel82(1)==3 and globals.btw_sk_g6==3)
for _,r in ipairs(S.resources)do table.insert(p.data.inventory,{refId=r.id,count=r.resetCost})end
cmd('reset',0);confirm();assert(S.GetBestAttackLevel82(1)==0 and p.data.btwSkills.points==3 and globals.btw_sk_g6==0)
-- Login sync, spellbook persistence, disconnect does not write/rewind characters.
p.data.spellbook={S.classes[3].first,'btw_best_attack82_III'}
fire('OnPlayerAuthentified',1);assert(globals.btw_sk_g6==3)
local before=saves;fire('OnPlayerDisconnect',1);assert(saves==before)
p.offline=true;assert(S.GetBestAttackLevel82(1)==0)
print('PASS actual Skills82: all 9 classes + no class, three confirmation-gated levels/points, replay/cancel/cap, save rollback, zero currency, records, normalization, refund, login/disconnect')
