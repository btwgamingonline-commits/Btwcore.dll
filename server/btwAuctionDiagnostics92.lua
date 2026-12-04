-- Auction-only diagnostics. No credentials, account names, email or packet body.
local D={}
local nativeTes3mp=tes3mp
local function safe(v)return tostring(v or''):gsub('[%z\1-\8\11\12\14-\31]','?'):sub(1,12000)end
function D.trace(err)
 local text=safe(err)
 if debug and type(debug.traceback)=='function'then return debug.traceback(text,2)end
 return text..' [debug.traceback unavailable]'
end
function D.log() end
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
   pcall(nativeTes3mp.SendMessage,args[1],'[Аукцион] Операция остановлена. Обновите список.\n',false)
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
