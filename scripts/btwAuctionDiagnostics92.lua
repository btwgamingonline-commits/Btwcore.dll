-- Auction-only diagnostics. No credentials, account names, email or packet body.
local D={};local maximum=4*1024*1024
local function logfile()local base=config and config.dataPath or 'data';return tostring(base):gsub('/$','')..'/custom/btwAuction.log'end
local sequence=0;local repeated={};local nativeTes3mp=tes3mp
local function safe(v)return tostring(v or''):gsub('[%z\1-\8\11\12\14-\31]','?'):sub(1,12000)end
function D.trace(err)
 local text=safe(err)
 if debug and type(debug.traceback)=='function'then return debug.traceback(text,2)end
 return text..' [debug.traceback unavailable]'
end
function D.log(level,event,details)
 -- Diagnostics must never turn an otherwise valid operation into an error.
 pcall(function()
  local msg='[BTWAuction] '..safe(level)..' '..safe(event)..' '..safe(details)
  local key=level..':'..event..':'..safe(details);local now=os.time();local r=repeated[key]
  if r and now-r.time<5 then r.skipped=r.skipped+1;return end
  if r and r.skipped>0 then msg=msg..' (repeat suppressed='..r.skipped..')'end
  if not r then local n=0;for _ in pairs(repeated)do n=n+1 end;if n>=128 then repeated={}end end
  repeated[key]={time=now,skipped=0};sequence=sequence+1
  local row=os.date('!%Y-%m-%dT%H:%M:%SZ')..' #'..sequence..' '..msg..'\n'
  -- data/custom already exists on TES3MP; never create a parallel scripts DB.
  if io and io.open then
   local path=logfile();local old=io.open(path,'rb');local size=old and old:seek('end')or 0;if old then old:close()end
   if size and size>=maximum then os.remove(path..'.1');os.rename(path,path..'.1')end
   local f=io.open(path,'ab');if f then f:write(row);f:flush();f:close()end
  end
  if nativeTes3mp and nativeTes3mp.LogMessage then nativeTes3mp.LogMessage(level=='ERROR'and 3 or 2,msg)end
 end)
end
function D.context(pid,req,op)
 return 'pid='..safe(pid)..' req='..safe(req)..' op='..safe(op)
end
local function pack(...)return {n=select('#',...),...}end
local wrapped=setmetatable({},{__mode='k'})
function D.protect(label,fn,kind)
 if wrapped[fn]then return wrapped[fn]end
 local function callback(...)
  local args={...};local n=select('#',...);local result
  local ok,err=xpcall(function()result=pack(fn(unpack(args,1,n)))end,D.trace)
  if ok then return unpack(result,1,result.n)end
  D.log('ERROR',label,err)
  -- Initialization failures retain the original fail-closed startup behavior.
  if label=='OnServerPostInit'then error(err,0)end
  if kind=='validator'then
   local s=customEventHooks.makeEventStatus(false,false);s.btwSecurityBlocked=true;return s
  end
  if kind=='command'and nativeTes3mp and nativeTes3mp.SendMessage and type(args[1])=='number'then
   pcall(nativeTes3mp.SendMessage,args[1],'[Аукцион] Ошибка операции записана в журнал сервера.\n',false)
  end
 end
 wrapped[fn]=callback;wrapped[callback]=callback;return callback
end
function D.load(fn)
 D.log('INFO','load.begin','RC12.92')
 local result;local ok,err=xpcall(function()result=fn()end,D.trace)
 if not ok then D.log('ERROR','load.failed',err);error(err,0)end
 D.log('INFO','load.ready','callbacks registered');return result
end
return D
