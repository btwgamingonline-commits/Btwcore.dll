local root=assert(arg[1])
local install=root..'/server_install/scripts/custom/'
local modules={
    'btwSecurityGate','btwContainerPolicy78','btwInventoryDrop','btwNameGuard','oblivion',
    'btwOblivionTime','btwQuest','btwAuctionConfig','btwAuction','btwCraft186','btwBoosty86',
    'CombinedEvents','btwActorRespawn98','btwNpcSalePurge90','BTWEntitySync','btwSyncManager','teamGroup',
}
local function noop() end
local dummy={Drop={InstallFirstValidators=noop},InstallFirstValidators=noop,InstallLast=noop}
for _,module in ipairs(modules) do
    package.preload['custom.'..module]=function() return dummy end
end
table.insert(package.loaders,1,function(module)
    local filename=module:match('^custom%.([%w_]+)$')
    if filename and not package.preload[module] then return loadfile(install..filename..'.lua') end
end)
customEventHooks=dofile(root..'/source/vendor/tes3mp_0_8_1/rc48_security/customEventHooks.lua')
local function copy(value)
    if type(value)~='table' then return value end
    local result={};for k,v in pairs(value) do result[k]=copy(v) end
    return result
end
tableHelper={deepCopy=copy,getCount=function(rows)
    local count=0;for _ in pairs(rows) do count=count+1 end;return count
end}
local pid=1
Players={[pid]={accountName='Tester',IsLoggedIn=function()return true end}}
LoadedCells={}
enumerations={recordType={CELL=1},log={ERROR=1}}
time={seconds=function(n)return n*1000 end}
color={Red=''}
local gui,timer,record,position
local timerCount,restarts,stops=0,0,0
local cell='Seyda Neen'
packetBuilder={AddCellRecord=function(id,data)record={id=id,base=data.baseId}end}
tes3mp={
    LogMessage=function(_,text)error(text)end,
    GetCell=function()return cell end,
    CustomMessageBox=function(player,id,_,choices)
        assert(player==pid);gui={id=id,choices=choices}
    end,
    SendMessage=noop,
    GetHealthBase=function()return 100 end,
    ClearRecords=noop,
    SetRecordType=function(kind)assert(kind==enumerations.recordType.CELL)end,
    SendRecordDynamic=function(player,others,skip)assert(player==pid and not others and not skip and record)end,
    CreateTimerEx=function(callback,delay,_,target,instance,token)
        assert(target==pid);timerCount=timerCount+1;timer={id=16+timerCount,callback=callback,delay=delay,instance=instance,token=token};return timer.id
    end,
    StartTimer=function(id)assert(id==timer.id)end,
    RestartTimer=function(id,ms)assert(id==timer.id and ms==1000);restarts=restarts+1 end,
    StopTimer=function()stops=stops+1 end,
    SetCell=function(player,name)assert(player==pid);cell=name end,
    SendCell=noop,SetRot=noop,SendPos=noop,PlaySpeech=noop,
    SetPos=function(player,x,y,z)assert(player==pid);position={x,y,z}end,
}
require('custom.btwCoreIntegration')
assert(package.loaded['custom.instances'])
require('custom.instances') -- old loader remains compatible, no duplicate hooks
assert(#customEventHooks.validators.OnObjectActivate==1 and #customEventHooks.handlers.OnGUIAction==1)
local valid=customEventHooks.triggerValidators('OnObjectActivate',{
    pid,cell,{['100-0']={refId='!instance_entrance_1',activatingPid=pid}},{}
})
assert(valid.validDefaultHandler==false and gui.id==100001 and gui.choices:find('Идти одному',1,true))
customEventHooks.triggerHandlers('OnGUIAction',customEventHooks.makeEventStatus(true,true),{pid,gui.id,'0'})
assert(record.base=='Addamasartus' and record.id:match('^Addamasartus %- Instance for tester%-%d+$'))
assert(timer.callback=='DelayedInstanceTeleport' and timer.delay==3000)
LoadedCells[record.id]={data={objectData={}}}
_G[timer.callback](pid,timer.instance)
assert(cell==record.id and position[1]==1280 and position[2]==992 and position[3]==3493)
print('PASS server-install loader, one instance registration, entrance GUI, dynamic CELL record and solo teleport')
-- A second normal instance whose cell has not arrived yet: reuse a single
-- retry timer and stop instead of creating a perpetual chain.
cell='Seyda Neen';LoadedCells={};Players[pid].accountName='FixtureTwo'
customEventHooks.triggerValidators('OnObjectActivate',{pid,cell,{['100-0']={refId='!instance_entrance_1',activatingPid=pid}},{}})
customEventHooks.triggerHandlers('OnGUIAction',customEventHooks.makeEventStatus(true,true),{pid,gui.id,'0'})
assert(timer.callback=='DelayedInstanceTeleport');_G[timer.callback](pid,timer.instance)
assert(timer.callback=='BuffInstanceRetry'and timerCount==3)
local retry=timer
for i=1,20 do _G[retry.callback](pid,retry.instance,retry.token)end
assert(timerCount==3 and restarts==15 and stops>=3)
-- A delayed teleport may not apply to a subsequent connection.
cell='Seyda Neen';Players[pid].accountName='FixtureThree'
customEventHooks.triggerValidators('OnObjectActivate',{pid,cell,{['100-0']={refId='!instance_entrance_1',activatingPid=pid}},{}})
customEventHooks.triggerHandlers('OnGUIAction',customEventHooks.makeEventStatus(true,true),{pid,gui.id,'0'})
local original=Players[pid];local delayed=timer
Players[pid]={accountName='NextFixture',IsLoggedIn=original.IsLoggedIn}
_G[delayed.callback](pid,delayed.instance);assert(cell=='Seyda Neen'and timerCount==4)
print('PASS bounded instance retries and connection-local delayed teleport')
