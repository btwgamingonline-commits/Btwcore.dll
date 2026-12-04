-- A small host for the release's real Lua shop and auction. Only the TES3MP,
-- native inventory ACK and clock boundaries are supplied by the test.
local root,data,start,eventsPath,eventsFirst=...
local json=dofile(root..'/source/quest/source/tests/vendor/dkjson.lua')
local now=start
local function noop()end
local function load(path)
 local f=io.open(data..'/'..path,'rb');if not f then return nil end
 local bytes=f:read('*a');f:close();return assert(json.decode(bytes))
end
local function save(path,value)
 local f=assert(io.open(data..'/'..path..'.tmp','wb'));f:write(assert(json.encode(value)));f:close()
 return assert(os.rename(data..'/'..path..'.tmp',data..'/'..path))
end
os.time=function()return now end
config={dataPath=data};jsonInterface={load=load,quicksave=save}
time={seconds=function(n)return n*1000 end}
table.insert(package.loaders,1,function(name)
 local stem=name:match('^custom%.([%w_]+)$')
 if stem then
  local scripts=eventsPath and '/scripts/custom/' or '/server/'
  return loadfile(root..scripts..stem..'.lua')
 end
end)
local commands,hooks={},{}
customCommandHooks={registerCommand=function(name,fn)commands[name]=fn end}
customEventHooks={registerHandler=function(n,f)hooks[n]=hooks[n] or {};table.insert(hooks[n],f)end,
 registerValidator=noop,makeEventStatus=function(d,c)return {validDefaultHandler=d,validCustomHandlers=c}end}
if eventsPath then customEventHooks=require('custom.customEventHooks') end
local function fire(event,status,...)
 if eventsPath then
  local args={...}
  status=customEventHooks.triggerValidators(event,args)
  customEventHooks.triggerHandlers(event,status,args)
 else
  for _,fn in ipairs(hooks[event] or {})do fn(status,...)end
 end
end
local dialog,messages,items=nil,{},{}
local function menu(_,id,text,buttons)dialog={id=id,text=text,buttons=buttons}end
tes3mp={GetMillisecondsSinceServerStart=function()return now*1000 end,GetCell=function()return 'Balmora' end,
 GetModDir=function()return data end,ClearInventoryChanges=noop,SetInventoryChangesAction=noop,SendInventoryChanges=noop,
 ClearClientGlobals=noop,AddClientGlobalInteger=noop,SendClientScriptGlobal=noop,StopTimer=noop,
 CreateTimer=function()return 1 end,CreateTimerEx=function()return 2 end,StartTimer=noop,LogMessage=noop,
 MessageBox=noop,CustomMessageBox=menu,InputDialog=menu,ListBox=menu,SendMessage=function(_,s)table.insert(messages,s)end,
 Kick=function()error('unexpected kick')end}
packetBuilder={AddPlayerInventoryItemChange=function(_,row)table.insert(items,row)end};enumerations={inventory={SET=0},log={ERROR=3}}
local player={accountFile='fixture.json',accountName='Fixture',IsLoggedIn=function()return true end,
 data=load('player/fixture.json') or {inventory={},customVariables={}}}
Players={[0]=player}
local auction=require('custom.btwAuction')
if eventsPath and eventsFirst then dofile(root..'/'..eventsPath) end
local shop=require('custom.btwshop')
assert(require('custom.boosty')==shop)
if eventsPath and not eventsFirst then dofile(root..'/'..eventsPath) end
fire('OnServerPostInit');fire('OnPlayerAuthentified',{},0);auction.ready(0,{'btwauctionready','2'})
return function(at,op,a,b)
 now=at;dialog=nil;messages={};items={}
 if op=='open' then commands.btwshop(0,{'btwshop',a})
 elseif op=='tick' then shop.Tick()
 elseif op=='gui' then fire('OnGUIAction',{},0,a,tostring(b))
 elseif op=='gift' then commands.btwgift(0)
 elseif op=='fence' then
  local s=player.data.customVariables.btwAuctionSync
  if s then for _,phase in ipairs({'p','o','w','s'})do auction.syncAck(0,{'btwauctionack',s.token,phase})end end
  auction.tick()
 else error('unknown command') end
 return json.encode({menu=dialog,messages=messages,items=items,inventory=player.data.inventory,receipts=player.data.customVariables.btwAuctionReceipts})
end
