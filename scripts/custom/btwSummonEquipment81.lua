-- TES3MP 0.8.1. The server owns copied gear; the native authority reports only
-- the type/ID of its already synchronized right-hand weapon, never a count.
local M={MAX=64}
local classOf,levelOf,installed
local types,requests,rates={},{},{}
local function copy(x)if type(x)~='table'then return x end;local t={};for k,v in pairs(x)do t[k]=copy(v)end;return t end
local function logged(pid)local p=Players and Players[pid];return p and p.IsLoggedIn and p:IsLoggedIn()and p end
local function slot(o,n)local e=o.equipment or{};return e[n]or e[tostring(n)]end
local function same(a,b)return a and b and type(a.refId)=='string'and type(b.refId)=='string'and a.refId:lower()==b.refId:lower()and(a.charge or -1)==(b.charge or -1)and(a.enchantmentCharge or -1)==(b.enchantmentCharge or -1)and(a.soul or'')==(b.soul or'')end
local function alive(o)return o and not o.cellChangeTo and not o.deathState and(not o.stats or(tonumber(o.stats.healthCurrent)or 1)>0)or o and not o.cellChangeTo and tonumber(o.deathState)==0 and(not o.stats or(tonumber(o.stats.healthCurrent)or 1)>0)end
local function owns(pid,uid,o)
 local p=logged(pid);if not p or not p.summons or p.summons[uid]~=o.refId then return false end
 local d=o.summon and o.summon.summoner
 if type(d)~='table'or(d.pid~=nil and d.pid~=pid)or(d.pid==nil and d.playerName~=p.accountName)then return false end
 for id,q in pairs(Players or{})do if id~=pid and q.summons and q.summons[uid]then return false end end
 return true
end
local function allowed(pid)return logged(pid)and classOf(pid)==3 and(tonumber(levelOf(pid,3,22))or 0)>=5 end
local function locate(uid)
 for _,c in pairs(LoadedCells or{})do local o=c.data and c.data.objectData and c.data.objectData[uid];if o and not o.cellChangeTo then return c,o end end
end
local function authority(c)return c.GetAuthority and c:GetAuthority()or c.authority end
local function addPacket(data,name,uid)
 data.packets=data.packets or{};local a=data.packets[name]or{};data.packets[name]=a
 for _,v in pairs(a)do if v==uid then return end end;a[#a+1]=uid
end
local function save(c,old)
 local ok,result=pcall(jsonInterface.quicksave,'cell/'..c.entryFile,c.data)
 if ok and result==true then return true end;c.data=old;return false
end
local function broadcast(c,uid)
 local o=c.data.objectData[uid];local d=o and o.btwDual81;local store=RecordStores and RecordStores.weapon
 if d and store then
  -- The base record is already used in the right hand; dynamic bases and
  -- their exact copy must both be available before container/equipment SET.
  for pid in pairs(Players or{})do if logged(pid)then
   if store.data.generatedRecords[d.baseId]then store:LoadGeneratedRecords(pid,store.data.generatedRecords,{d.baseId},false)end
   store:LoadGeneratedRecords(pid,store.data.generatedRecords,{d.item.refId},false)
  end end
 end
 for pid in pairs(Players or{})do local p=logged(pid)
  if p then local sees=tes3mp.GetCell(pid)==c.description
   for _,n in pairs(p.cellsLoaded or{})do if n==c.description then sees=true end end
   if sees then c:LoadContainers(pid,c.data.objectData,{uid})end
  end
 end
 local auth=authority(c);if logged(auth)then c:LoadActorEquipment(auth,c.data.objectData,{uid})end
end
local function prototype(first)
 local s=RecordStores and RecordStores.weapon
 if not s or not s.recordstoreFile or not s.GenerateRecordId then return end
 s.data.btwSummonWeaponCopies81=s.data.btwSummonWeaponCopies81 or{}
 local key=first.refId:lower();local id=s.data.btwSummonWeaponCopies81[key]
 if id and s.data.generatedRecords[id]then return id end
 local h1,h2=1,7;for i=1,#key do local ch=key:byte(i);h1=(h1*131+ch)%8388606;h2=(h2*137+ch)%8388606 end
 id=s:GenerateRecordId()..'_btw_necro_left81_'..(h1+1)..'_'..(h2+1)
 -- A separate record makes native DedicatedActor::equipItem select a unique
 -- left item instead of toggling the identical right-hand stack off.
 s.data.generatedRecords[id]={baseId=first.refId}
 s.data.btwSummonWeaponCopies81[key]=id
 local ok,result=pcall(jsonInterface.quicksave,'recordstore/'..s.recordstoreFile,s.data)
 if ok and result==true then return id end
 s.data.generatedRecords[id]=nil;s.data.btwSummonWeaponCopies81[key]=nil
end
function M.Remove(c,uid)
 local o=c.data.objectData[uid];local d=o and o.btwDual81;if not c.entryFile or not d then return false end
 local old=c.data;c.data=copy(old);o=c.data.objectData[uid]
 for i,it in pairs(o.inventory or{})do
  if type(it.refId)=='string'and it.refId:lower()==d.item.refId:lower()then o.inventory[i]=nil end
 end
 -- Never overwrite a subsequently changed left item. The old shield stays in
 -- the inventory during the grant and can safely be equipped again.
 local left=slot(o,17)
 if left and type(left.refId)=='string'and left.refId:lower()==d.item.refId:lower()then
  local previous
  for _,it in pairs(o.inventory or{})do if same(it,d.previousLeft)then previous=copy(d.previousLeft);break end end
  o.equipment[17]=previous;o.equipment['17']=nil
 end
 o.btwDual81=nil;addPacket(c.data,'container',uid);addPacket(c.data,'equipment',uid)
 if not save(c,old)then return false end;broadcast(c,uid);return true
end
local function grant(pid,c,uid,o)
 if type(o.refId)=='string'and o.refId:lower():match('^tier_%d')then return false end -- Boss83: never generate or grant boss weapons.
 if o.btwDual81 or not allowed(pid)or not alive(o)or not owns(pid,uid,o)then return false end
 local first=slot(o,16);local t=types[uid]
 if not first or not t or t.player~=logged(t.pid)or t.pid~=authority(c)or t.expires<os.time()or type(first.refId)~='string'or first.refId:lower()~=t.refId or t.kind<0 or t.kind>8 then return false end
 local index;for i,it in pairs(o.inventory or{})do if same(it,first)and(tonumber(it.count)or 0)>=1 then index=i;break end end
 if not index or not c.entryFile then return false end
 local id=prototype(first);if not id then return false end
 local old=c.data;c.data=copy(old);o=c.data.objectData[uid]
 local item=copy(o.inventory[index]);item.refId=id;item.count=1
 local last=0;for i in pairs(o.inventory)do local n=tonumber(i);if n and n>last then last=n end end
 o.inventory[last+1]=copy(item)
 o.btwDual81={owner=logged(pid).accountName,baseId=first.refId,item=item,previousLeft=copy(slot(o,17))}
 o.equipment=o.equipment or{};o.equipment[17]=copy(item);o.equipment['17']=nil
 if c.AddLinkToRecord then c:AddLinkToRecord('weapon',id,uid)end
 addPacket(c.data,'container',uid);addPacket(c.data,'equipment',uid)
 if not save(c,old)then return false end;broadcast(c,uid);return true
end
function M.Poll(pid)
 local p=logged(pid);if not p then return end
 local n=0
 for uid in pairs(p.summons or{})do
  n=n+1;if n>M.MAX then break end
  local c,o=locate(uid)
  if c and o then
   if o.btwDual81 and(not allowed(pid)or not alive(o)or not owns(pid,uid,o))then M.Remove(c,uid)
   elseif allowed(pid)and alive(o)and owns(pid,uid,o)then
    if not o.inventory and c.RequestContainers then
     local auth=authority(c);local r=requests[uid]
     if logged(auth)and not c.isRequestingContainerData and(not r or r.pid~=auth or r.at+2<=os.time())then
      requests[uid]={pid=auth,at=os.time()};c:RequestContainers(auth,{uid})
     end
    end
    grant(pid,c,uid,o)
   end
  end
 end
 -- Bound transient caches by the actual loaded actors; PID reuse does not
 -- authenticate a former authority's delayed report.
 for uid,t in pairs(types)do if t.expires<os.time()or not locate(uid)then types[uid]=nil end end
 for uid,r in pairs(requests)do if r.at+10<os.time()or not locate(uid)then requests[uid]=nil end end
end
function M.Report(pid,cmd)
 if not logged(pid)or type(cmd)~='table'or #cmd~=5 then return false end
 local r,m,k=tonumber(cmd[2]),tonumber(cmd[3]),tonumber(cmd[4]);local h=cmd[5]
 local function integer(x,a,b)return type(x)=='number'and x%1==0 and x>=a and x<=b end
 if not integer(r,0,4294967295)or not integer(m,0,4294967295)or r+m==0 or not integer(k,0,8)or type(h)~='string'or #h<2 or #h>384 or #h%2~=0 or h:find('[^%x]')then return false end
 local ref=h:gsub('..',function(b)return string.char(tonumber(b,16))end)
 if ref:find('[%z\r\n]')then return false end
 local uid=string.format('%.0f-%.0f',r,m);local c,o=locate(uid)
 if not c or authority(c)~=pid or not alive(o)then return false end
 local owner;for id in pairs(Players or{})do if owns(id,uid,o)and allowed(id)then owner=id;break end end
 if not owner then return false end
 local first=slot(o,16);if not first or type(first.refId)~='string'or first.refId:lower()~=ref:lower()or ref:lower():sub(1,4)=='dwr_'or ref:find('_btw_necro_left81',1,true)then return false end
 local rate=rates[pid];local now=os.time();if not rate or rate.at~=now then rate={at=now,count=0};rates[pid]=rate end
 if rate.count>=8 then return false end;rate.count=rate.count+1
 types[uid]={pid=pid,player=logged(pid),kind=k,refId=ref:lower(),expires=now+10}
 M.Poll(owner);return true
end
function M.Install(classes,levels)
 classOf,levelOf=classes,levels;if installed then return M end;installed=true
 customCommandHooks.registerCommand('btwnecrogear81',M.Report)
 customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)
  rates[pid]=nil;for uid,t in pairs(types)do if t.pid==pid then types[uid]=nil end end
  for uid,r in pairs(requests)do if r.pid==pid then requests[uid]=nil end end
 end)
 customEventHooks.registerHandler('OnActorDeath',function()
  for _,c in pairs(LoadedCells or{})do for uid,o in pairs(c.data.objectData or{})do
   if o.btwDual81 and not alive(o)then M.Remove(c,uid)end
  end end
 end)
 return M
end
return M
