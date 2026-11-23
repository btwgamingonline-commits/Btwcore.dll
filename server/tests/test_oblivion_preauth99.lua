local root=assert(arg[1]);local stamp=100000;os.time=function()return stamp end
table.insert(package.loaders,1,function(n)if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end end)
local function cp(t)if type(t)~='table'then return t end;local r={};for k,v in pairs(t)do r[k]=cp(v)end;return r end
local handlers,commands,db,peers,globals={},{},{},{},{}
local nativeTimers,kicks,created,ordinaryChat,notices=0,0,0,0,0
customEventHooks={registerHandler=function(n,f)handlers[n]=handlers[n]or{};table.insert(handlers[n],f)end}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
local function event(n,pid)for _,fn in ipairs(handlers[n]or{})do fn({},pid)end end
Players={};config={};enumerations={log={INFO=1,ERROR=3},variableType={LONG=1}}
banList={playerNames={},ipAddresses={}};local nativeBans={}
jsonInterface={load=function(path)return cp(db[path])end,save=function(path,d)db[path]=cp(d);return true end}
local core=(function()
 local f=assert(io.open(root..'/server/oblivion.lua','r'));local s=f:read('*a');f:close()
 local h=assert(s:match('local publishedCoreHash96 = "([0-9a-f]+)"'))
 assert(dofile(root..'/server/btwClientHashes.lua')[h]);return h
end)();local proof=string.rep('c',64);local hw=string.rep('a',64);local other=string.rep('b',64)
package.loaded['custom.btwDropConfirm']={};package.loaded['custom.btwSkills']={}
package.loaded['custom.btwAccountNames']={validate=function(p)return p and p:IsLoggedIn()end}
package.loaded['custom.btwCasefold']=string.lower
local outgoing
tes3mp={GetIP=function(pid)return peers[pid]and peers[pid].ip end,GetName=function(pid)return peers[pid]and peers[pid].name or''end,
 LogMessage=function()end,LogAppend=function()end,GetOperatingSystemType=function()return'Linux'end,GetSHA256Hash=function()return proof end,
 Kick=function(pid)kicks=kicks+1;if peers[pid]then peers[pid].kicked=true end end,SendMessage=function()notices=notices+1 end,
 BanAddress=function(ip)nativeBans[ip]=true end,UnbanAddress=function(ip)nativeBans[ip]=nil end,
 ClearClientGlobals=function()outgoing={}end,AddClientGlobalInteger=function(k,v)outgoing[k]=v end,
 SendClientScriptGlobal=function(pid)globals[pid]=outgoing end,
 CreateTimer=function()nativeTimers=nativeTimers+1;return nativeTimers end,StartTimer=function()end,RestartTimer=function()end}
-- Execute the actual stock outer callbacks. Player construction and the
-- authenticated GUI backend are the only fixture seams.
logicHandler={IsNameAllowed=function()return true end,IsPlayerNameLoggedIn=function()return false end,GetChatName=function()return'test'end}
eventHandler={OnPlayerConnect=function(pid,name)
 created=created+1
 local p={name=name,accountName=name,loggedIn=false}
 function p:IsLoggedIn()return self.loggedIn end
 Players[pid]=p;event('OnPlayerConnect',pid)
 if peers[pid].auto then p.loggedIn=true;event('OnPlayerAuthentified',pid)end
end,OnPlayerDisconnect=function(pid)Players[pid]=nil end,
 OnPlayerSendMessage=function(pid,msg)if Players[pid]and Players[pid]:IsLoggedIn()then ordinaryChat=ordinaryChat+1 end end}
local f=assert(io.open(root..'/source/vendor/tes3mp_0_8_1/rc56_security/serverCore.lua'));local src=f:read('*a');f:close()
local function installActual(name,nextName)
 local a=assert(src:find('function '..name..'(',1,true));local b=assert(src:find('function '..nextName..'(',a+1,true));assert(loadstring(src:sub(a,b-1)))()
end
installActual('OnPlayerConnect','OnPlayerDisconnect');installActual('OnPlayerDisconnect','OnPlayerResurrect');installActual('OnPlayerSendMessage','OnPlayerDeath')
local packets=0;OnPlayerInventory=function(pid)assert(Players[pid]);packets=packets+1 end
OnGUIAction=OnPlayerInventory;OnCellLoad=OnPlayerInventory
local O=require('custom.oblivion');event('OnServerInit');event('OnServerPostInit');assert(O.preauthInstalled99)
local function connect(pid,ip,name,auto)peers[pid]={ip=ip,name=name,auto=auto};OnPlayerConnect(pid)end
local function report(pid,digest,challenge)
 local s=O.GetSession(pid);local n=challenge or s.challenge
 OnPlayerSendMessage(pid,'/btwoblivion 3 65536 31 '..digest..' '..proof..' '..n..' '..O.Config.minimumCoreVersion..' '..core)
end
connect(1,'192.0.2.10','',false)
assert(not Players[1]and created==0 and O.GetSession(1).hardware==nil and globals[1].btw_ob_challenge)
OnPlayerInventory(1);OnGUIAction(1);OnCellLoad(1);assert(packets==0)
OnPlayerSendMessage(1,'/ban Admin');assert(ordinaryChat==0 and not Players[1])
report(1,hw);assert(created==1 and Players[1]and not Players[1]:IsLoggedIn()and O.GetSession(1).hardware==hw,tostring(O.lastAdmissionError99))
OnPlayerInventory(1);assert(packets==1)
assert(not next((db['custom/oblivion_bans.json']or{}).identities or{}),'anonymous claims must not enroll accounts')
-- Valid known-IP autologin is retained after the hardware gate.
connect(2,'192.0.2.11','Auto',true);assert(not Players[2]);report(2,other)
assert(Players[2]:IsLoggedIn()and db['custom/oblivion_bans.json'].identities.auto.hardware[1]==other)
assert(notices==0,'routine Oblivion checks must be silent')
assert(O.BanHardware(hw,'test','admin'))
connect(3,'198.51.100.20','Different VPN name',false);local before=created;report(3,hw)
assert(created==before and not Players[3]and peers[3].kicked and nativeBans['198.51.100.20'])
local leases=db['custom/oblivion_firewall99.json'].leases;local found=false
for _,e in pairs(leases)do if e.ip=='198.51.100.20'then assert(e.kind=='hardware'and e.key==hw);found=true end end;assert(found)
-- Known blocked IP is stopped before username access/Player construction.
connect(4,'198.51.100.20','',false);assert(peers[4].kicked and not O.GetSession(4)and not Players[4])
-- Bad nonce/timeout never creates a kernel ban from unverified input.
connect(5,'203.0.113.1','No proof',false);report(5,hw,123)
assert(peers[5].kicked and not nativeBans['203.0.113.1'])
connect(6,'203.0.113.2','No response',false);local s=O.GetSession(6)
stamp=stamp+61;require('custom.btwEventClock98').Tick();assert(peers[6].kicked and not nativeBans['203.0.113.2']and not Players[6])
-- PID reuse gets a new challenge; unauthenticated disconnect releases it.
connect(7,'203.0.113.3','Old',false);local nonce=O.GetSession(7).challenge;OnPlayerDisconnect(7);assert(not O.GetSession(7))
connect(7,'203.0.113.3','New',false);assert(O.GetSession(7).challenge~=nonce);OnPlayerDisconnect(7)
-- A deleted hardware ban clears its linked native lease as well.
db['custom/oblivion_bans.json'].hardware[hw]=nil;O.Firewall99.Sync()
assert(not nativeBans['198.51.100.20']and not O.Firewall99.IsBlocked('198.51.100.20'))
local F=O.Firewall99
assert(F.IP('2001:0db8:0:0:0:0:0:1')=='2001:db8::1'and F.IP('::ffff:192.0.2.1')=='192.0.2.1')
assert(F.IP('::ffff:c000:201')=='192.0.2.1'and F.IP('::')=='::'and not F.IP('1::2::3')and not F.IP('192.0.2.1;flush ruleset'))
-- Moderator can act on a native pid with no account/name/hardware yet.
connect(9,'203.0.113.9','',false);assert(not Players[9])
local good,ip,digest=O.BanConnection99(9,'admin')
assert(good and ip=='203.0.113.9'and not digest and nativeBans[ip]and peers[9].kicked)
assert(db['banlist.json'].ipAddresses[1]==ip)
connect(10,ip,'',false);assert(peers[10].kicked and not Players[10])
-- Stock native-only name-derived historical IP bans reach the kernel feed.
local historical='2001:db8::99';tes3mp.BanAddress(historical);F.Sync()
assert(F.IsBlocked(historical)and db['custom/oblivion_firewall99.json'].nativeIPs[1])
tes3mp.UnbanAddress(historical);F.Sync();assert(not F.IsBlocked(historical))
-- A guessed banned name must not poison an innocent IP or enroll hardware.
O.BanName('BannedName','reason','admin')
connect(13,'203.0.113.13','BannedName',false);report(13,other)
assert(not nativeBans['203.0.113.13']and not next(db['custom/oblivion_bans.json'].hardware or{}))
-- Corrupt ban storage fails closed, without replacing it or banning an IP.
local savedLoad=jsonInterface.load
jsonInterface.load=function(path)if path=='custom/oblivion_bans.json'then error('corrupt JSON')end;return savedLoad(path)end
connect(11,'203.0.113.11','Bad database',false)
assert(peers[11].kicked and not Players[11]and not nativeBans['203.0.113.11'])
assert(not O.BanName('Somebody','reason','admin'));jsonInterface.load=savedLoad
-- Allowing optional clients is an explicit operator policy, not a stuck gate.
O.Config.requireClient=false;connect(12,'203.0.113.12','Optional',true)
assert(Players[12]:IsLoggedIn());OnPlayerDisconnect(12);O.Config.requireClient=true
for i=1,1000 do connect(8,'203.0.113.8','Pending',false);OnPlayerDisconnect(8);assert(not O.GetSession(8))end
assert(nativeTimers==1 and not Players[8])
print('PASS Oblivion99 actual stock outer callbacks: nameless preauth HWID, raw proof, autologin, changed VPN IP, native/kernel lease, nonce/timeout/no poisoning,1000 disconnects,one shared timer')
