local root=assert(arg[1]);local scripts=root..'/scripts/'
local function noop()end
local log,kicks,worldSaves,cleanup,invalid,released,retired,destroyed,saves=0,0,0,0,0,0,0,0,0
time={seconds=function(x)return x*1000 end};config={btwChatLogFlushSeconds=30,customMenuIds={}}
color={Green='',Red='',White=''};guiHelper={ID={LOGIN=1,REGISTER=2},ShowLogin=noop,ShowRegister=noop}
Players={};LoadedCells={};RecordStores={};pidsByIpAddress={}
tableHelper={containsValue=function(t,v)for _,x in pairs(t)do if x==v then return true end end;return false end,
 removeValue=function(t,v)for i=#t,1,-1 do if t[i]==v then table.remove(t,i)end end end}
tes3mp={SendMessage=noop,LogMessage=function()log=log+1 end,StopTimer=function()retired=retired+1 end,
 Kick=function()kicks=kicks+1 end}
WorldInstance={storedRegions={},SaveToDrive=function()worldSaves=worldSaves+1 end}
logicHandler={SetCellAuthorityPlayerInvalid=function(_,v)assert(v);invalid=invalid+1 end,
 ReleaseCellAuthorityForPlayer=function()released=released+1 end,UnloadCellForPlayer=noop,UnloadRegionForPlayer=noop}
packetReader={GetPlayerPacketTables=function()return nil end}
package.loaded.commandHandler={};customEventHooks=dofile(scripts..'customEventHooks.lua')
local h=customEventHooks
local handler=dofile(scripts..'eventHandler.lua')
h.registerHandler('OnPlayerDisconnect',function()error('optional cleanup fixture')end)
h.registerHandler('OnPlayerDisconnect',function(_,pid)assert(Players[pid]==nil);cleanup=cleanup+1 end)
local function player(pid,logged)
 return {name='Fixture',accountName='Fixture',ipAddress='offline-fixture',cellsLoaded={},loginTimerId=19,
  loggedIn=logged,IsLoggedIn=function(self)return self.loggedIn end,
  data={timestamps={lastLogin=os.time()-10},location={cell='saved cell'},stats={healthCurrent=71}},
  Destroy=function(self)self.loggedIn=false;destroyed=destroyed+1 end,
  UpdateActiveSpellTimes=noop,DeleteSummons=noop,
  SaveCell=function()error('missing cell packet overwrote valid state')end,
  SaveStatsDynamic=function()error('missing stats packet overwrote valid state')end,
  SaveToDrive=function(self)assert(self.data.location.cell=='saved cell'and self.data.stats.healthCurrent==71);saves=saves+1 end}
end
Players[1]=player(1,false);pidsByIpAddress['offline-fixture']={1}
handler.OnPlayerDisconnect(1);handler.OnPlayerDisconnect(1)
assert(not next(Players)and not next(pidsByIpAddress)and worldSaves==1 and destroyed==1 and cleanup==1 and saves==0)
Players[2]=player(2,true);pidsByIpAddress['offline-fixture']={2}
handler.OnPlayerDisconnect(2);handler.OnPlayerDisconnect(2)
assert(saves==1 and destroyed==2 and cleanup==2 and worldSaves==2 and retired==2 and released==2 and invalid==2)
local unreadable=player(3,false);local finishes=0
unreadable.LoadFromDrive=function()return false end
unreadable.FinishLogin=function()finishes=finishes+1 end
unreadable.Message=noop;Players[3]=unreadable
handler.OnGUIAction(3,guiHelper.ID.LOGIN,'fixture')
assert(kicks==1 and finishes==0 and unreadable._btwLoadFailed230 and saves==1)
handler.OnPlayerDisconnect(3);assert(saves==1 and cleanup==3 and not next(Players)and log>=2)
print('PASS BTW230: nonlogged and logged disconnect once, missing final packets preserved, corrupt account isolated')
