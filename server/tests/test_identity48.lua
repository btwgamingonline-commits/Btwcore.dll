-- Actual Lua verifier receives the report emitted by the production C client.
local modulePath,commandFile,inputFile=assert(arg[1]),assert(arg[2]),assert(arg[3])
local function read(p)local f=assert(io.open(p));local s=f:read('*all');f:close();return s end
local fields={};for s in read(commandFile):gmatch('%S+')do fields[#fields+1]=s end
fields[1]=fields[1]:gsub('^/','')
local expectedInput=read(inputFile)
local hash=fields[9]
local db,handlers={},{}
local kicks,writes=0,0
local clock=1000;os.time=function()return clock end
config={databaseType='json'};enumerations={log={INFO=1,WARN=2,ERROR=3}}
package.preload['custom.btwClientHashes']=function()return {[hash]=true}end
package.preload['custom.btwDropConfirm']=function()return {}end
package.preload['custom.btwAccountNames']=function()return {validate=function()return true end}end
package.preload['custom.btwCasefold']=function()return string.lower end
Players={[1]={accountName='First',name='Hero',IsLoggedIn=function()return true end,Kick=function()kicks=kicks+1 end}}
jsonInterface={load=function(p)return db[p]end,save=function(p,d)writes=writes+1;db[p]=d;return true end}
tes3mp={GetName=function()return Players[1].name end,SendMessage=function()end,LogMessage=function()end,
 GetSHA256Hash=function(s)assert(s==expectedInput,'C/Lua proof input mismatch');return fields[6]end,
 CreateTimerEx=function()return 1 end,StartTimer=function()end}
customCommandHooks={registerCommand=function()end}
customEventHooks={registerHandler=function(n,f)handlers[n]=handlers[n]or{};table.insert(handlers[n],f)end,registerValidator=function()end}
local m=dofile(modulePath);m.Config.proofSalt='legacy-policy'
local function begin()
 handlers.OnPlayerAuthentified[1]({},1);local s=m.GetSession(1);s.challenge=12345;return s
end
local function copy()local t={};for i,v in ipairs(fields)do t[i]=v end;return t end
begin();assert(m.Report(1,copy()));assert(m.GetSession(1).hardware==fields[5])
local before=writes;for i=1,20 do assert(m.Report(1,copy()))end;assert(writes==before)
for _,bad in ipairs({{2,'2'},{3,'1'},{4,'15'},{5,string.rep('0',64)},{6,string.rep('f',64)},
 {7,'999'},{8,'198192'},{9,string.rep('e',64)},{9,hash:upper()},{4,'nan'},{8,'198197.5'}})do
 begin();local t=copy();t[bad[1]]=bad[2];local n=kicks;assert(not m.Report(1,t));assert(kicks==n+1)
end
local old=begin();local oldId=old.id;local current=begin();BTWOblivionAuthTimeout(oldId);assert(not current.rejected)
BTWOblivionAuthTimeout(current.id);assert(current.rejected)
begin();assert(m.Report(1,copy()));assert(m.BanHardware(fields[5],'test','admin'))
assert(db.oblivion_bans==nil and db['custom/oblivion_bans.json'].hardware[fields[5]])
Players[1].accountName='Renamed';Players[1].name='OtherName';clock=clock+20
begin();assert(not m.Report(1,copy()),'hardware ban bypassed by renamed account/reconnect')
assert(not m.BanHardware('192.0.2.1','bad','test'))
print('PASS V3 C/Lua proof equality, 11 malformed/stale reports, replay without IO, timer/PID reuse, durable HW ban after rename/reconnect.')
