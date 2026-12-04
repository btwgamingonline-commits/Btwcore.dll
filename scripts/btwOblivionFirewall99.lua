-- No shell/root execution in the game server. Only native peer IPs and
-- server-owned active ban references enter the bounded kernel-policy feed.
local C=require('custom.btwOblivionConfig99')
local Clock=require('custom.btwEventClock98')
local M={Config=C};local leases,loaded={},false;local revision=0
local nativeIPs,dirty={},false;local nativeCount=0
local nativeBan,nativeUnban=tes3mp.BanAddress,tes3mp.UnbanAddress
local function read(path)
 local ok,d=pcall(jsonInterface.load,path);return ok and type(d)=='table'and d or{}
end
local function active(e)
 return type(e)=='table'and e.active~=false and(e.expiresAt==nil or tonumber(e.expiresAt)and tonumber(e.expiresAt)>os.time())
end
function M.IP(s)
 if type(s)~='string'or #s>45 or s:find('[^0-9a-fA-F:.]')then return end
 local a,b,c,d=s:match('^(%d+)%.(%d+)%.(%d+)%.(%d+)$')
 if a then
  local v={a,b,c,d};for i=1,4 do if #v[i]>3 or tonumber(v[i])>255 then return end;v[i]=tostring(tonumber(v[i]))end
  return table.concat(v,'.')
 end
 s=s:lower();local mapped=s:match('^::ffff:(%d+%.%d+%.%d+%.%d+)$');if mapped then return M.IP(mapped)end
 if s:find('%.')or not s:find(':',1,true)or s:find(':::',1,true)then return end
 local first=s:find('::',1,true);if first and s:find('::',first+2,true)then return end
 local left,right=first and s:sub(1,first-1)or s,first and s:sub(first+2)or''
 local function parts(t)
  local o={};if t==''then return o end
  if t:sub(1,1)==':'or t:sub(-1)==':'then return end
  for x in t:gmatch('[^:]+')do if #x>4 or not x:match('^[0-9a-f]+$')then return end;o[#o+1]=tonumber(x,16)end;return o
 end
 local l,r=parts(left),parts(right);if not l or not r then return end
 local n=#l+#r;if first and n>=8 or not first and n~=8 then return end
 local p={};for _,v in ipairs(l)do p[#p+1]=v end
 if first then for _=1,8-n do p[#p+1]=0 end end;for _,v in ipairs(r)do p[#p+1]=v end
 if #p~=8 then return end
 if p[1]==0 and p[2]==0 and p[3]==0 and p[4]==0 and p[5]==0 and p[6]==65535 then
  return string.format('%d.%d.%d.%d',math.floor(p[7]/256),p[7]%256,math.floor(p[8]/256),p[8]%256)
 end
 local at,len,best,bestLen=1,0,nil,1
 for i=1,9 do if i<=8 and p[i]==0 then if len==0 then at=i end;len=len+1
  else if len>bestLen then best,bestLen=at,len end;len=0 end end
 local out={};for i=1,8 do out[i]=string.format('%x',p[i])end
 if best then return table.concat(out,':',1,best-1)..'::'..table.concat(out,':',best+bestLen,8)end
 return table.concat(out,':')
end
function M.PeerIP(pid)
 if not tes3mp.GetIP then return end;local ok,ip=pcall(tes3mp.GetIP,pid);return ok and M.IP(ip)or nil
end
function M.Enabled()
 return C.firewallEnabled==true and tes3mp.GetOperatingSystemType and tes3mp.GetOperatingSystemType()=='Linux'
end
local function protected(ip)return ip=='::1'or ip:match('^127%.')or ip=='0.0.0.0'or ip=='::'end
local function init()
 if loaded then return end;loaded=true
 local d=read(C.firewallFile);if d.version~=1 or type(d.leases)~='table'then return end
 local n=0;for k,e in pairs(d.leases)do
  if type(k)=='string'and type(e)=='table'and M.IP(e.ip)==e.ip and type(e.key)=='string'and(e.kind=='hardware'or e.kind=='account'or e.kind=='name')and type(e.expiresAt)=='number'and e.expiresAt>os.time()and e.expiresAt<=os.time()+604800 then
   n=n+1;if n>C.maxFirewallLeases then break end;leases[k]=e
  end
 end
end
local function classic()
 local ips={};local b=type(banList)=='table'and banList or read('banlist.json')
 for _,s in pairs(b.ipAddresses or{})do local ip=M.IP(s);if ip and not protected(ip)then ips[ip]=true end end;return ips
end
local function live(e,d)
 local bucket=e.kind=='hardware'and d.hardware or e.kind=='account'and d.accounts or d.names
 return e.expiresAt>os.time()and active(bucket and bucket[e.key])
end
local function publish()
 revision=revision+1
 local f=jsonInterface.quicksave or jsonInterface.save
 local native={};for ip in pairs(nativeIPs)do native[#native+1]=ip end;table.sort(native)
 local ok,res=pcall(f,C.firewallFile,{version=1,updatedAt=os.time(),revision=revision,leases=leases,nativeIPs=native})
 if ok and res~=false then dirty=false end
 return ok and res~=false
end
function M.Sync(d)
 if not M.Enabled()then return end;init();d=d or read('custom/oblivion_bans.json')
 local changed=false;local expired={}
 for k,e in pairs(leases)do if not live(e,d)then expired[e.ip]=true;leases[k]=nil;changed=true end end
 if changed or dirty then publish()end
 local explicit=classic()
 for ip in pairs(expired)do
  local keep=explicit[ip]
  for _,e in pairs(leases)do if e.ip==ip then keep=true;break end end
  if nativeIPs[ip]then keep=true end
  if not keep and nativeUnban then nativeUnban(ip)end
 end
end
function M.IsBlocked(ip,d)
 if not M.Enabled()or not ip then return false end;init()
 if classic()[ip]or nativeIPs[ip]then return true end
 d=d or read('custom/oblivion_bans.json')
 for _,e in pairs(leases)do if e.ip==ip and live(e,d)then return true end end;return false
end
function M.Block(ip,kind,key,d)
 if not M.Enabled()or not ip or protected(ip)or not M.IP(ip)or type(key)~='string'or(kind~='hardware'and kind~='account'and kind~='name')then return false end
 init();local id=ip..'|'..kind..'|'..key
 local e={ip=ip,kind=kind,key=key,expiresAt=os.time()+math.min(C.hardwareIPSeconds,604800)}
 if not live(e,d)then return false end
 local n=0;for _ in pairs(leases)do n=n+1 end;if not leases[id]and n>=C.maxFirewallLeases then return false end
 local old=leases[id];leases[id]=e
 if not publish()then leases[id]=old;return false end
 if nativeBan then nativeBan(ip)end;return true
end
function M.Start()
 if not M.Enabled()then return end
 M.Sync()
 local ips=classic();for _,e in pairs(leases)do ips[e.ip]=true end
 for ip in pairs(ips)do if nativeBan then nativeBan(ip)end end
 local function tick()M.Sync();Clock.After('oblivion99:firewall',5,tick)end
 Clock.After('oblivion99:firewall',5,tick)
end
-- Capture stock LoadBanList and other trusted server-side BanAddress calls,
-- including historical IPs of name-banned accounts. Do not promote our own
-- expiring HWID leases into permanent native entries.
if M.Enabled()then
 tes3mp.BanAddress=function(value)
  if nativeBan then nativeBan(value)end
  local ip=M.IP(value);if ip and not protected(ip)then if not nativeIPs[ip]then
   if nativeCount>=C.maxFirewallLeases then M.nativeCapacityExceeded99=true;return end
   nativeIPs[ip]=true;nativeCount=nativeCount+1
  end;dirty=true;Clock.After('oblivion99:flush',0,function()M.Sync()end)end
 end
 tes3mp.UnbanAddress=function(value)
  if nativeUnban then nativeUnban(value)end
  local ip=M.IP(value);if ip and nativeIPs[ip]then nativeIPs[ip]=nil;nativeCount=nativeCount-1;dirty=true;Clock.After('oblivion99:flush',0,function()M.Sync()end)end
 end
 dirty=true
end
return M
