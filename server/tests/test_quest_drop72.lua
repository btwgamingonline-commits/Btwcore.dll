-- Both real modules, one GUI transaction; only TES3MP network/storage mocked.
local root=assert(arg[1]);unpack=unpack or table.unpack
table.insert(package.searchers or package.loaders,1,function(n)
 if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end
end)
local savedArg=arg;arg={root..'/server/btwDropConfirm.lua','--fixture'}
local fresh=dofile(root..'/server/tests/integration48_test_drop_authority.lua');arg=savedArg
local function deep(t)if type(t)~='table'then return t end;local r={};for k,v in pairs(t)do r[k]=deep(v)end;return r end
local function setup()
 local e=fresh();local p=e.player
 local json=dofile(root..'/source/quest/source/tests/vendor/dkjson.lua')
 local writer=jsonInterface.quicksave
 jsonInterface.quicksave=function(name,data)
  -- Exercise actual JSON encoding, not table-copy semantics, for checkpoints.
  if name=='player/Tester.json'then
   local encoded=assert(json.encode(data));data=assert(json.decode(encoded))
  end
  return writer(name,data)
 end
 jsonInterface.load=function(name)return deep(e.db[name])end
 -- Reuse actual Quest modules; refresh only their session for the new player.
 local q=require('custom.btwQuest')
 q.sessions[1]={owner=p,ready=true}
 p.data.journal={};p.data.topics={}
 p.data.customVariables.btwQuestTransport={generation=1,profile=q.profile.digest,streams={}}
 p.data.customVariables.btwQuestClaims={source=1}
 p.data.inventory={{refId='misc_skull_llevule',count=5,charge=-1,enchantmentCharge=-1,soul=''}}
 p.data.equipment={[16]=deep(p.data.inventory[1])}
 e.quest=q
 return e,p
end
local selected={refId='misc_skull_llevule',charge=-1,enchantmentCharge=-1,soul=''}
local e,p=setup()
assert(e:request(1,56,selected));local request=e.module.pending[1]
assert(request.quantity==5 and request.phase=='waiting'and e.globals.btw_ob_dropready==0)
assert(not e.module.Gui(1,request.confirmGui,'0')and p.data.inventory[1].count==5)
assert(e.module.Gui(1,request.waitGui,'0')and p.data.inventory[1].count==5 and e.writes==0)
print('PASS quest GUI waits for count; cancel never destroys a copy')
assert(e:request(2,56,selected));local before=deep(p.data);e:ready();local confirmed=e:yes()
assert(#p.data.inventory==0 and p.data.equipment[16]==nil and e.broadcasts==0 and not next(e.cell.data.objectData))
assert(e.globals.btw_ob_dropdone==2 and e.module.pending[1]==nil and not e.module.Gui(1,confirmed.confirmGui,'0'))
assert(WorldInstance.coreVariables.currentMpNum==0 and p.data.customVariables.btwQuestClaims.source==1)
local current=e.db['player/Tester.json']
assert(current and #current.inventory==0 and next(current.equipment)==nil)
assert(require('custom.btwQuestStore').restore==nil)
p.data=deep(current);assert(#p.data.inventory==0 and p.data.equipment[16]==nil)
print('PASS forged56/real5 destroys5 once after confirmation; current account inventory/equipment/claims persist without backups')
e,p=setup();assert(e:request(1,2,selected));e:ready()
e.failPath='player/Tester.json';e:yes()
assert(p.data.inventory[1].count==5 and p.data.equipment[16].count==5 and e.module.pending[1])
e.failPath=nil;e:yes()
assert(p.data.inventory[1].count==3 and e.broadcasts==0 and e.module.pending[1]==nil)
p.data=deep(e.db['player/Tester.json'])
p.data.equipment[16]=p.data.equipment['16'];p.data.equipment['16']=nil
assert(require('custom.btwQuestStore').restore==nil)
assert(p.data.inventory[1].count==3 and p.data.equipment[16].count==3 and p.data.equipment['16']==nil)
print('PASS failed current-account save retains all5; retry destroys only confirmed2')
e,p=setup();e.quest.sessions[1].ready=false
assert(e:request(1,2,selected));assert(e.globals.btw_ob_dropkind==1);e:ready();e:yes()
assert(p.data.inventory[1].count==3 and e.module.pending[1]==nil and e.broadcasts==0)
print('PASS Quest journal readiness no longer blocks an independently confirmed deletion')
e,p=setup();_G.BTWQuest=nil;p.data.customVariables.btwQuestTransport=nil
assert(e:request(1,56,selected));assert(e.globals.btw_ob_dropkind==1);e:ready();e:yes()
assert(#p.data.inventory==0 and e.broadcasts==0 and WorldInstance.coreVariables.currentMpNum==0)
print('PASS Quest module/transport absent: real5 requested56 deletes5 once with no world object')
e,p=setup();assert(e:request(1,2,selected));e:ready();e.failSendInventory=true
local last=e:yes();assert(p.data.inventory[1].count==3 and e.module.pending[1]==nil)
e.failSendInventory=false;e.module.Status(1,last.sequence)
assert(p.data.inventory[1].count==3 and e.broadcasts==0)
print('PASS postcommit send failure cannot repeat a quest inventory debit')
-- Ordinary items keep the complete pre-existing world-drop implementation.
e=fresh();assert(e:request(1,2));e:ready();e:yes()
assert(e.player.data.inventory[1].count==3 and e.broadcasts==1)
print('PASS ordinary confirmed drop still creates exactly2 real world items')
