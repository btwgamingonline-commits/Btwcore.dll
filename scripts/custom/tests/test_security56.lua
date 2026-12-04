-- RC56 live event policy plus persisted hardware bans across reconnect/restart.
local root=assert(arg[1]);unpack=unpack or table.unpack
local base=root..'/source/vendor/tes3mp_0_8_1/rc48_security/'
table.insert(package.searchers or package.loaders,1,function(n)if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end end)
local original=arg;arg={root..'/server/btwDropConfirm.lua','--fixture'}
local fresh=dofile(root..'/server/tests/integration48_test_drop_authority.lua');arg=original
local e=fresh();BTWDropConfirm=nil
customEventHooks=dofile(base..'customEventHooks.lua');dofile(root..'/server/btwSecurityGate.lua')
local authority=require('custom.btwInventoryDrop');local drop=BTWDropConfirm
assert(authority.config.mode=='drop-only'and BTWInventoryAuthority==authority)
local kicks=0;tes3mp.Kick=function()kicks=kicks+1 end;e.player.Kick=tes3mp.Kick
local function event(name,...)
 local args={...};local status=customEventHooks.triggerValidators(name,args)
 customEventHooks.triggerHandlers(name,status,args);return status
end
--118: REMOVE must refer to real server-owned units. The old fixture was
--asserting an overdraw of absent gold was valid; real mutation is covered by118.
assert(not event('OnPlayerInventory',1,{action=2,inventory={{refId='gold_001',count=1}}}).validDefaultHandler and kicks==0)
e.player.data.inventory[2]={refId='gold_001',count=100,charge=-1,enchantmentCharge=-1,soul=''}
for i=1,100 do
 assert(event('OnPlayerInventory',1,{action=1,inventory={{refId='quest_reward_not_in_RecordStores',count=5}}}).validDefaultHandler)
 assert(event('OnPlayerInventory',1,{action=2,inventory={{refId='gold_001',count=1}}}).validDefaultHandler)
end
customEventHooks.triggerHandlers('OnPlayerAuthentified',customEventHooks.makeEventStatus(true,true),{1})
assert(kicks==0 and e.player.data.inventory[1].count==5)
e.player.data.inventory[2]=nil -- restore drop-only fixture, no gameplay rollback
print('PASS normal ADD/owned REMOVE/authentication accepted without punishment; absent-item REMOVE safely rejected')
local packet={action=0,inventory={{refId='iron_ingot',count=56,charge=-1,enchantmentCharge=-1,soul=''}}}
assert(not event('OnPlayerInventory',1,packet).validDefaultHandler)
assert(e.player.data.inventory[1].count==5 and kicks==0)
print('PASS forged absolute SET cannot turn server count5 into56; correction has no kick/ban')
assert(drop.Request(1,0,1,56,{refId='iron_ingot',charge=-1,enchantmentCharge=-1,soul=''}))
local pending=assert(drop.pending[1]);assert(pending.quantity==5 and pending.phase=='waiting')
assert(#e.boxes==0 and e.globals.btw_ob_dropready==0)
assert(e.player.data.inventory[1].count==5 and not next(e.cell.data.objectData))
-- Cancel remains available before Ready; confirmation must stay unavailable.
assert(not drop.Gui(1,pending.confirmGui,'0'))
assert(drop.Gui(1,pending.waitGui,'0'));assert(e.player.data.inventory[1].count==5)
assert(drop.Request(1,0,2,56,{refId='iron_ingot',charge=-1,enchantmentCharge=-1,soul=''}))
local second=drop.pending[1];assert(drop.Ready(1,second.sequence,second.nonce))
assert(e.globals.btw_ob_dropready==second.nonce)
assert(drop.Gui(1,second.confirmGui,'0'))
local total=0;for _,item in pairs(e.cell.data.objectData)do total=total+item.count end
assert(total==5 and #e.player.data.inventory==0 and not drop.Gui(1,second.confirmGui,'0')and kicks==0)
print('PASS forged56/real5 waits for count sync; Cancel retains5; confirmed Yes drops5 exactly once')
local handlerRan=false
customEventHooks.registerValidator('OnObjectPlace',function()return customEventHooks.makeEventStatus(true,true)end)
customEventHooks.registerHandler('OnObjectPlace',function()handlerRan=true end)
local s=event('OnObjectPlace',1,'Balmora',{fake={refId='iron_ingot',count=56}})
assert(s.btwSecurityBlocked and not s.validDefaultHandler and not handlerRan)
print('PASS native CoreScripts status merge cannot re-enable a terminal drop; unsafe later handlers suppressed')

-- Hardware fixtures use the actual Lua protocol, with durable table copies.
local function deep(t)if type(t)~='table'then return t end;local o={};for k,v in pairs(t)do o[k]=deep(v)end;return o end
local db,commands,handlers={}, {}, {};local classicCalls=0
local coreHash=(function()
 local f=assert(io.open(root..'/server/oblivion.lua','r'));local s=f:read('*a');f:close()
 local h=assert(s:match('local publishedCoreHash96 = "([0-9a-f]+)"'))
 assert(dofile(root..'/server/btwClientHashes.lua')[h]);return h
end)();local proof=string.rep('c',64);local hw=string.rep('a',64);local otherHw=string.rep('b',64)
local fold=dofile(root..'/server/btwNameGuardCasefold.lua')
package.loaded['custom.btwCasefold']=fold
package.loaded['custom.btwAccountNames']={validate=function()return true end}
package.loaded['custom.btwDropConfirm']={version=0x00020000}
package.loaded['custom.btwClientHashes']={[coreHash]=true}
package.loaded['custom.btwSkills']={}
config={databaseType='json'};enumerations={log={INFO=1,WARN=2,ERROR=3}};banList={playerNames={},ipAddresses={}}
SaveBanList=function()return true end;time={seconds=function(n)return n end}
jsonInterface={load=function(path)return deep(db[path])end,save=function(path,t)db[path]=deep(t);return true end}
local function dispatch(name,pid)for _,fn in ipairs(handlers[name]or{})do fn({},pid)end end
local function make(pid,name,moderator,ip)
 local p={pid=pid,name=name,accountName=name,loggedIn=true,ip=ip}
 function p:IsLoggedIn()return self.loggedIn end
 function p:IsModerator()return moderator==true end
 function p:Kick()self.loggedIn=false;kicks=kicks+1;dispatch('OnPlayerDisconnect',self.pid)end
 Players[pid]=p;return p
end
Players={};make(1,'Admin',true,'192.0.2.1');make(2,'Арранус',false,'192.0.2.2')
tes3mp={GetName=function(pid)return Players[pid]and Players[pid].name end,
 GetIP=function(pid)return Players[pid]and Players[pid].ip end,GetSHA256Hash=function()return proof end,
 LogMessage=function()end,SendMessage=function()end,CreateTimerEx=function()return 1 end,StartTimer=function()end}
local function loadOblivion()
 commands,handlers={},{}
 defaultCommands={ban=function(_,cmd)
  classicCalls=classicCalls+1
  assert(db.oblivion_bans==nil) -- no accidental use of a non-durable global.
  assert(db['custom/oblivion_bans.json'].hardware[hw],'classic ban ran before durable hardware capture')
  local pid=tonumber(cmd[2]);if pid and Players[pid]then Players[pid]:Kick();Players[pid]=nil end
 end,unban=function()end}
 customCommandHooks={registerCommand=function(n,fn)commands[n]=fn end}
 customEventHooks={registerValidator=function()end,registerHandler=function(n,fn)handlers[n]=handlers[n]or{};table.insert(handlers[n],fn)end}
 return dofile(root..'/server/oblivion.lua')
end
local deliveredGlobals={}
tes3mp.ClearClientGlobals=function()deliveredGlobals={}end
tes3mp.AddClientGlobalInteger=function(n,v,kind)assert(kind==1);deliveredGlobals[n]=v end
tes3mp.SendClientScriptGlobal=function()end
local module=loadOblivion()
local function report(pid,digest)
 dispatch('OnPlayerAuthentified',pid);local session=assert(module.GetSession(pid))
 assert(deliveredGlobals.btw_ob_session==session.id and deliveredGlobals.btw_ob_challenge==session.challenge, 'hardware challenge must work without Spellforge')
 return module.Report(pid,{'btwoblivion','3','65536','31',digest,proof,tostring(session.challenge),tostring(module.Config.minimumCoreVersion),coreHash})
end
assert(report(2,hw));commands.ban(1,{'ban','2'})
assert(classicCalls==1 and db['custom/oblivion_bans.json'].hardware[hw]and db['custom/oblivion_bans.json'].accounts[fold('Арранус')])
print('PASS /ban persists verified hardware/account before classic ban can destroy target session')
module=loadOblivion();make(3,'ДругоеИмя',false,'203.0.113.230')
assert(not report(3,hw)and not Players[3].loggedIn)
print('PASS persisted HW ban survives module restart, new account/name and changed VPN IP')
make(4,'ДругойКомпьютер',false,'203.0.113.230');assert(report(4,otherHw)and Players[4].loggedIn)
print('PASS same VPN IP on different unbanned hardware is accepted by hardware gate')
Players[4]=nil
assert(module.BanName('другойКОМПЬЮТЕР','offline','Admin'))
assert(db['custom/oblivion_bans.json'].hardware[otherHw])
print('PASS offline case-alias ban uses stored identity hardware')
make(4,'ОбычныйИгрок',false,'192.0.2.4')
local before=db['custom/oblivion_bans.json'].hardware[hw]
commands.ban(4,{'ban','1'});assert(db['custom/oblivion_bans.json'].hardware[hw].name==before.name)
print('PASS non-moderator command cannot modify hardware bans')
print('PASS 9 RC56 live policy/hardware regressions')
