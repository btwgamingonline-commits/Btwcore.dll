-- Execute unmodified TES3MP 0.8.1 JSON constructor, connect and password handler.
local root=assert(arg[1]);unpack=unpack or table.unpack
local base=root..'/source/vendor/tes3mp_0_8_1/rc48_security/'
local vendor=root..'/source/vendor/tes3mp_0_8_1/rc56_security/'
local function copy(t)if type(t)~='table'then return t end;local o={};for k,v in pairs(t)do o[k]=copy(v)end;return o end
local function noop()end
config={dataPath='/data',databaseType='json',recordStoreLoadOrder={{}},maxClientsPerIP=100,loginTime=30,customMenuIds={},chatWindowInstructions='',defaultTimeScale=30}
package.preload.config=function()return config end
package.preload.patterns=function()return{}end
package.preload.stateHelper=function()return{}end
package.preload.commandHandler=function()return{}end
package.preload.fileHelper=function()return{fixFilename=function(s)return s end}end
local helper={fixNumericalKeys=noop,isEmpty=function(t)return next(t)==nil end,getCount=function(t)local n=0;for _ in pairs(t)do n=n+1 end;return n end,containsValue=function(t,v)for _,x in pairs(t)do if x==v then return true end end;return false end}
package.preload.tableHelper=function()return helper end
class=function(_,parent)local c={};c.__index=c;return setmetatable(c,{__index=parent,__call=function(cls,...)local o=setmetatable({},cls);o:__init(...);return o end})end
package.preload['player.base']=function()return dofile(base..'player/base.lua')end
local rawNames,files,writes,kicks,loginDialogs,registerDialogs={},{},{},{},{},{}
local stamp=os.time();local revision=string.rep('a',32)
local fold=dofile(root..'/server/btwNameGuardCasefold.lua')
local entries={}
local function add(name)
 files[name..'.json']={login={passwordSalt='salt',passwordHash='H:secret-salt',name=name},inventory={{refId='gold_001',count=5}},character={name=name}}
 entries[fold(name)]=name..'.json'
end
add('Арранус');add('Ёж');add(string.rep('Я',31))
jsonInterface={load=function(path)
 if path=='custom/nameguard/index.json'then return{version=1,revision=revision,entries=entries,conflicts={}}end
 if path=='custom/nameguard/status.json'then return{version=1,updated=stamp,revision=revision}end
 return copy(files[path:sub(8)])
end,save=function(path,t)writes[#writes+1]=path;files[path:sub(8)]=copy(t);return true end,
 ioLibrary={open=function(path)if files[path:match('/player/(.+)$')]then return{close=noop}end end}}
jsonInterface.quicksave=jsonInterface.save
local before=copy(files['Арранус.json'])
tes3mp=setmetatable({GetAttributeCount=function()return 0 end,GetSkillCount=function()return 0 end,GetName=function(pid)return rawNames[pid]end,GetIP=function(pid)return '192.0.2.'..pid end,
 GetCaseInsensitiveFilename=function(_,n)for f in pairs(files)do if f:lower()==n:lower()then return f end end;return 'invalid'end,
 GetSHA256Hash=function(s)return 'H:'..s end,GenerateRandomString=function()return'salt'end,
 Kick=function(pid)kicks[pid]=true end,StopServer=function()error('bad account crashed server')end,
 CreateTimerEx=function()return 1 end}, {__index=function()return noop end})
enumerations={log={INFO=1,ERROR=2}};Players={};pidsByIpAddress={};RecordStores={};WorldInstance={LoadTime=noop,HasRunStartupScripts=function()return true end}
logicHandler=setmetatable({GetChatName=function(pid)return tostring(pid)end},{__index=function()return noop end})
time={seconds=function(n)return n end};banList={playerNames={}}
guiHelper={ID={LOGIN=1,REGISTER=2},ShowLogin=function(pid)loginDialogs[pid]=(loginDialogs[pid]or 0)+1 end,ShowRegister=function(pid)registerDialogs[pid]=true end}
Player=dofile(base..'player/json.lua')
-- Replace only the post-password state loading; native EventHandler still
-- performs its real salted comparison and calls the guarded FinishLogin.
Player.FinishLogin=function(self)self.loggedIn=true;self.finishCount=(self.finishCount or 0)+1 end
Player.Message=noop
customEventHooks=dofile(base..'customEventHooks.lua')
dofile(root..'/server/btwSecurityGate.lua')
table.insert(package.searchers or package.loaders,1,function(n)if n:sub(1,7)=='custom.'then return loadfile(root..'/server/'..n:sub(8)..'.lua')end end)
local guard=require('custom.btwNameGuard');assert(guard.install())
local event=dofile(vendor..'eventHandler.lua')
_G.OnPlayerDisconnect=function(pid)event.OnPlayerDisconnect(pid)end
customEventHooks.triggerHandlers('OnServerPostInit',customEventHooks.makeEventStatus(true,true),{})
local function connect(pid,name)rawNames[pid]=name;event.OnPlayerConnect(pid,name:sub(1,35));return Players[pid]end
local count=0
local function check(label,fn)fn();count=count+1;print('PASS '..label)end
check('mixed Cyrillic case selects actual filename and LOGIN, no overwrite',function()
 local p=connect(1,'аррАнус');assert(p.accountName=='Арранус'and p.name=='Арранус'and p.accountFile=='Арранус.json'and p.hasAccount)
 assert(loginDialogs[1]and not registerDialogs[1]and not p.loggedIn and #writes==0)
end)
check('REGISTER packet for existing alias redirects to password, never creates or bans IP',function()
 event.OnGUIAction(1,2,'attacker');assert(not Players[1].loggedIn and #writes==0 and not kicks[1]);assert(loginDialogs[1]>=2)
end)
check('wrong and empty password never authenticate or write',function()
 event.OnGUIAction(1,1,'');event.OnGUIAction(1,1,'wrong');assert(not Players[1].loggedIn and #writes==0)
 assert(Players[1].data.login.passwordHash==before.login.passwordHash and files['Арранус.json'].inventory[1].count==5)
end)
check('known-IP server autologin can finish without the password GUI flag',function()
 files['Ёж.json'].login.ipAddresses={'192.0.2.2'}
 local p=connect(2,'ёЖ');assert(p:LoadFromDrive())
 if tableHelper.containsValue(p.data.login.ipAddresses,tes3mp.GetIP(2)) then p:FinishLogin() end
 assert(p.loggedIn and p.finishCount==1 and not kicks[2] and p.accountFile=='Ёж.json')
 assert(#writes==0 and files['Ёж.json'].login.passwordHash=='H:secret-salt')
 Players[2]=nil
end)
check('correct password follows native handler to existing character',function()
 event.OnGUIAction(1,1,'secret-');assert(Players[1].loggedIn and Players[1].finishCount==1 and #writes==0)
 Players[1]:SaveToDrive();assert(writes[1]=='player/Арранус.json'and #writes==1)
end)
check('already online character rejects case alias without touching first session',function()
 local p=connect(3,'АРРАНУС');assert(kicks[3]and not p.loggedIn and Players[1].loggedIn)
 event.OnGUIAction(3,1,'secret-');assert(not p.loggedIn and #writes==1);Players[3]=nil
end)
check('31 Russian characters survive stock 35-byte truncation',function()
 local p=connect(4,string.rep('я',31));assert(p.hasAccount and p.accountName==string.rep('Я',31)and loginDialogs[4])
end)
check('offline moderation reads canonical original without a network login',function()
 local p=Player(nil,'аррАнус');p:LoadFromDrive();assert(p.accountName=='Арранус'and p.data.login.passwordHash==before.login.passwordHash)
end)
check('unauthenticated save and account-file substitution cannot erase original',function()
 local p=connect(5,'ёЖ');assert(p:SaveToDrive()==false and #writes==1);Players[5]=nil
 local q=Players[4];q.accountFile='Арранус.json';assert(q:QuicksaveToDrive()==false and #writes==1)
end)
check('new registration requires reserved name and password submission',function()
 local p=connect(6,'Новое');assert(registerDialogs[6]and not p.hasAccount);assert(p:CreateAccount()==false and not files['Новое.json']);Players[6]=nil
 local q=connect(7,'Другое');event.OnGUIAction(7,2,'new-hash');assert(q.loggedIn and q.isNewlyRegistered)
 q:CreateAccount();assert(q.hasAccount and files['Другое.json'].login.passwordHash=='H:new-hashsalt')
end)
check('stock disconnect omission for unauthenticated sessions releases name lock',function()
 connect(8,'Свободное');OnPlayerDisconnect(8);assert(Players[8]==nil)
 local p=connect(9,'сВОБОДНОЕ');assert(not kicks[9]and not p.hasAccount)
end)
check('terminal security decision survives later validator and suppresses unsafe custom handler',function()
 local ran=false
 customEventHooks.registerValidator('OnGUIAction',function()return customEventHooks.makeEventStatus(true,true)end)
 customEventHooks.registerHandler('OnGUIAction',function()ran=true end)
 event.OnGUIAction(9,1,'fake');assert(not ran and not Players[9].loggedIn)
end)
check('missing/corrupt indexed account rejects only its login, no StopServer or overwrite',function()
 Players[4]=nil;Players[5]=nil;Players[2]=nil
 files['Ёж.json']=nil
 local p=connect(10,'ЁЖ');event.OnGUIAction(10,1,'secret-');assert(kicks[10]and not p.loggedIn)
 Players[10]=nil;files['Ёж.json']={corrupt=true}
 local q=connect(11,'ЁЖ');event.OnGUIAction(11,1,'secret-');assert(kicks[11]and not q.loggedIn)
end)
assert(files['Арранус.json'].login.passwordHash==before.login.passwordHash and files['Арранус.json'].inventory[1].count==5)
print('PASS '..count..' RC56 upstream authentication regressions')
