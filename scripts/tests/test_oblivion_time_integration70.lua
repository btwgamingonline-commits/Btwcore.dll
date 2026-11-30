local root=assert(arg[1]);unpack=unpack or table.unpack
local kicks=0
local searchers=package.searchers or package.loaders
table.insert(searchers,1,function(n)if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end end)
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

assert(report(2,hw));local auth=module.GetSession(2)
local realMs=1000;local timeGlobals={};local nonceIndex=0
-- Current Oblivion protocol3/session, not the older standalone fixture.
tes3mp.GetMillisecondsSinceServerStart=function()return realMs end
tes3mp.GenerateRandomString=function()nonceIndex=nonceIndex+1;return string.rep('X',24)..tostring(nonceIndex)end
tes3mp.GetSHA256Hash=function()nonceIndex=nonceIndex+1;return string.format('%06x',nonceIndex*7919)..string.rep('a',58)end
tes3mp.CreateTimer=function(name,ms)assert(name=='BTWOblivionTimePoll'and ms==5000);return 0 end
tes3mp.StartTimer=function(id)assert(id==0 or id==1)end
tes3mp.ClearClientGlobals=function()timeGlobals={}end
tes3mp.AddClientGlobalInteger=function(name,value)timeGlobals[name]=value end
tes3mp.SendClientScriptGlobal=function()end
local check=dofile(root..'/server/btwOblivionTime.lua');assert(check.Start())
assert(check.Report(2,{'btwtime','1',tostring(auth.id),'hello'}))
for i=1,3 do
 realMs=realMs+5300
 assert(check.Report(2,{'btwtime','1',tostring(auth.id),tostring(timeGlobals.btw_ot_nonce),tostring(timeGlobals.btw_ot_seq),'1','5000','10000','20000','20000','7'}))
end
assert(auth.rejected and not Players[2].loggedIn)
local bans=db['custom/oblivion_bans.json'];assert(bans.hardware[hw].actor=='OblivionTime')
assert(bans.accounts[fold('Арранус')]and bans.names[fold('Арранус')])
assert(not next(banList.ipAddresses),'time enforcement must not ban VPN IP')
-- Reload the real module, then attempt a new account/name and different IP.
tes3mp.GetSHA256Hash=function()return proof end
tes3mp.ClearClientGlobals=function()deliveredGlobals={}end
tes3mp.AddClientGlobalInteger=function(n,v)deliveredGlobals[n]=v end
module=loadOblivion();make(3,'ДругойПерсонаж',false,'203.0.113.99')
assert(not report(3,hw)and not Players[3].loggedIn)
print('PASS time70 real integration: protocol3 enrollment, server verdict, durable account/name/current-HW ban, disconnect, changed-name/VPN reconnect denied')
