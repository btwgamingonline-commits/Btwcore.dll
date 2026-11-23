-- Smith weapon-ground slam. Server owns level, equipment, dual permission,
-- budgets, ground envelope and target list. Client supplies bounded WEAP metadata.
local fold=require('custom.btwCasefold')
local clock=require('custom.btwEventClock98')
local M={MAX_TARGETS=64,MIN_INTERVAL=200};local H;local pending,cooldown,published,rate={},{},{},{}
local epoch=math.random(1,8388607);local sequence=0;local queues={};local sessions={};local schedule
local function nextToken()sequence=sequence%8388607+1;return sequence end
local function now()return tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart()or os.time()*1000 end
local function finite(v)local n=tonumber(v);return n and n==n and math.abs(n)<math.huge and n end
local function int(v,a,b)local n=finite(v);return n and n%1==0 and n>=a and n<=b and n end
local function player(pid)local p=Players and Players[pid];return p and p.IsLoggedIn and p:IsLoggedIn()and p end
local function sameWorld(a,b)return a==b or LoadedCells[a]and LoadedCells[b]and LoadedCells[a].isExterior and LoadedCells[b].isExterior end
local function distance(a,b,c,x,y,z)if not a or not b or not c or not x or not y or not z then return math.huge end;return(a-x)^2+(b-y)^2+(c-z)^2 end
local function nameKey(s)local a,b=1,7;for i=1,#s do local c=s:byte(i);a=(a*131+c)%2147483647;b=(b*137+c)%2147483647 end;return a,b end
local function weaponHash(s)
 local h=2166136261;for i=1,#s do local c=s:byte(i);if c>=65 and c<=90 then c=c+32 end
  local low=h%256;local x,a,b,k=0,low,c,1;for j=1,8 do if a%2~=b%2 then x=x+k end;a=math.floor(a/2);b=math.floor(b/2);k=k*2 end
  h=h-low+x;h=(h*403+(h%256)*16777216)%4294967296
 end;return h%8388607+1
end
function M.Tuning(level)local l=int(level,1,10);if not l then return end;return{level=l,feet=12+2*(l-1),radius=(12+2*(l-1))*22,fireFlat=30*l,physicalShare=.5,fireShare=.5,penetration=.25}end
local function put(n,v)tes3mp.AddClientGlobalInteger('btw_s102_'..n,v,1)end
local function header(pid)tes3mp.ClearClientGlobals();put('epoch',epoch);put('session',sessions[pid]or 0);local clock=now()%4294967296;put('clocklo',clock%65536);put('clockhi',math.floor(clock/65536));local cell=H.cell(pid);put('world',weaponHash(LoadedCells[cell]and LoadedCells[cell].isExterior and'exterior'or(cell or'')));put('level',H.class(pid)==6 and math.min(10,H.level(pid,6,13))or 0)end
function M.Refresh(pid,force)
 if not player(pid)then return end;local l=H.class(pid)==6 and math.min(10,H.level(pid,6,13))or 0;local cell=H.cell(pid)
 local signature=l..':'..weaponHash(LoadedCells[cell]and LoadedCells[cell].isExterior and'exterior'or(cell or''))
 if not sessions[pid]then sessions[pid]=math.random(1,8388607)end
 if force or published[pid]~=signature then
  if published[pid]~=nil and published[pid]~=signature then pending[pid]=nil end
  header(pid);put('probe',0);put('token',0);tes3mp.SendClientScriptGlobal(pid,false,false);published[pid]=signature
 end
end

local bossRate116,bossBudget116={},{}
function M.TierLevel(id)
 if type(id)~='string'or #id>192 then return nil end
 id=id:lower();id=id:match('^rb_(tier_.*)$')or id:match('^w_(tier_.*)$')or id
 local token,suffix=id:match('^tier_([^_]+)(.*)$')
 if not token or suffix=='_'or not(token:match('^[1-5]$')or token:match('^[1-5]%.%d%d?%d?$'))then return nil end
 local rank=tonumber(token);if not rank or rank<1 or rank>5 then return nil end
 return math.floor(rank*2+.5)
end
local function eligible(pid)return player(pid)and H.class(pid)==6 and H.level(pid,6,13)>0 and H.alive(pid)end
local function swing105(pid)
 if not eligible(pid)then return false,'Гнев Даэдра не изучен.'end
 local stamp=now();local p=Players[pid];local old=pending[pid]
 if old and old.player==p and stamp<old.expires then return false,'Предыдущий удар ещё синхронизируется.'end
 if stamp<(cooldown[pid]or 0)then return false,'Удар уже выполняется.'end
 local eq=p.data.equipment or{};local r=eq[16];if not r or type(r.refId)~='string'or r.refId==''then return false,'Возьмите оружие ближнего боя.'end
 local x,y,z=H.pos(pid);x,y,z=finite(x),finite(y),finite(z);if not x or not y or not z then return false,'Положение недоступно.'end
 nextToken();local left=eq[17]
 pending[pid]={player=p,token=sequence,expires=stamp+3000,cell=H.cell(pid),pos={x,y,z},right=r.refId,left=left and left.refId,level=math.min(10,H.level(pid,6,13))}
 cooldown[pid]=stamp+M.MIN_INTERVAL;header(pid);put('probe',sequence);put('token',0);tes3mp.SendClientScriptGlobal(pid,false,false)
 return true,'Удар по земле: синхронизация оружия.'
end
-- Compatibility API deliberately cannot activate a passive skill.
function M.Cast(pid)return false,'Гнев Даэдра срабатывает при ударе оружием.'end
local function record(id)
 local d=RecordStores and RecordStores.weapon and RecordStores.weapon.data
 return d and((d.generatedRecords or{})[id]or(d.permanentRecords or{})[id])
end
local function weapon(item,v)
 if not item or not item.refId or item.refId==''then return 0 end
 if v[10]~=1 or v[1]~=weaponHash(item.refId)or v[2]>8 then return nil end
 local subtype,health,max=v[2],v[3],math.max(v[5],v[7],v[9]);local rec=record(item.refId)
 if rec then local r=rec;local seen={};for i=1,8 do if not r or not r.baseId or seen[r.baseId]then break end;seen[r.baseId]=true;r=record(r.baseId)end
  r=r or rec;local a,b,c=finite(rec.chopMax or r.chopMax),finite(rec.slashMax or r.slashMax),finite(rec.thrustMax or r.thrustMax)
  if a and b and c then max=math.max(a,b,c);health=finite(rec.health or r.health)or health;subtype=finite(rec.subtype or r.subtype)or subtype end
 end
 if subtype<0 or subtype>8 then return nil end
 local condition=finite(item.charge);if condition and condition>=0 and health>0 then max=max*math.min(1,condition/health)end
 return max
end
local function summonAlly(pid,uid,o)
 for owner,p in pairs(Players or{})do if p.summons and p.summons[uid]and H.allies(pid,owner)then return true end end
 local s=o.summon and o.summon.summoner;if type(s)=='table'then
  if s.pid~=nil then return H.allies(pid,tonumber(s.pid))end
  local name=fold(s.playerName or s.accountName or s.name or'')
  for owner,p in pairs(Players or{})do if name~=''and name==fold(p.accountName or p.name or'')then return H.allies(pid,owner)end end
 end
 return false
end
-- Reuse the current server cell snapshot across nearby simultaneous slams.
-- A weak key ties this cache to the existing LoadedCells lifecycle.
local cellSnapshotAt=setmetatable({},{__mode='k'})
local function targets(pid,q)
 local out={};local tuning=M.Tuning(q.level);local x,y,z=unpack(q.pos);local stamp=now()
 for other,p in pairs(Players or{})do if player(other)and H.alive(other)and sameWorld(q.cell,H.cell(other))and(q.actorUID or not H.allies(pid,other))then
  local a,b,c=H.pos(other);local d=distance(x,y,z,a,b,c);if d<=tuning.radius^2 then local r,m=nameKey(tes3mp.GetName(other));out[#out+1]={r=r,m=m,p=1,d=d,key='p:'..other,authority=other,playerPid=other}end
 end end
 local cells={[q.cell]=true};for k,v in pairs(Players[pid].cellsLoaded or{})do cells[type(v)=='string'and v or k]=true end
 local seen={}
 for name in pairs(cells)do local c=LoadedCells[name]
  if c and c.data and sameWorld(name,q.cell)then
   local previous=cellSnapshotAt[c]
   if not previous or stamp-previous>=100 then
    if c.SaveActorPositions then c:SaveActorPositions()end
    if c.SaveActorStatsDynamic then c:SaveActorStatsDynamic()end
    cellSnapshotAt[c]=stamp
   end
   for _,uid in pairs(c.data.packets and c.data.packets.actorList or{})do uid=tostring(uid);local o=c.data.objectData and c.data.objectData[uid];local hp=o and o.stats and finite(o.stats.healthCurrent)
    if hp and hp>0 and not o.cellChangeTo and not seen[uid]and uid~=q.actorUID then
     seen[uid]=true;local a,b,c=H.objPos(o);local d=distance(x,y,z,a,b,c);local r,m=uid:match('^(%d+)%-(%d+)$')
     if d<=tuning.radius^2 and r and int(r,0,4294967295)and int(m,0,4294967295)and(q.actorUID or not summonAlly(pid,uid,o))then out[#out+1]={r=tonumber(r),m=tonumber(m),p=0,d=d,key='a:'..uid,authority=H.authority(name)or pid,cell=name,uid=uid}end
    end
   end
  end
 end
 table.sort(out,function(a,b)return a.d==b.d and a.key<b.key or a.d<b.d end);while #out>M.MAX_TARGETS do table.remove(out)end;return out
end
local function targetOwner(t)
 if t.playerPid~=nil then return player(t.playerPid)and H.alive(t.playerPid)and t.playerPid end
 local c=LoadedCells[t.cell];local o=c and c.data and c.data.objectData and c.data.objectData[t.uid]
 if o and o.stats and(tonumber(o.stats.healthCurrent)or 0)>0 and not o.cellChangeTo then return H.authority(t.cell)end
end
local function publish(pid)
 if not player(pid)then return end
 local list=queues[pid];tes3mp.ClearClientGlobals()
 for channel=1,4 do local q=list and list[channel]
 local function add(n,v)tes3mp.AddClientGlobalInteger('btw_sd102_'..channel..'_'..n,v,1)end
 add('epoch',epoch);add('session',sessions[pid]or 0);add('token',q and q.token or 0)
 if q then
  local finish=q.expires%4294967296;add('endlo',finish%65536);add('endhi',math.floor(finish/65536));add('own',not q.actorUID and q.source==pid and 1 or 0);add('caster',q.actorUID and 0 or 1);add('world',q.world);add('level',q.level);add('right',q.right);add('left',q.left);add('rh',q.rh);add('lh',q.lh);add('x',math.floor(q.pos[1]+.5));add('y',math.floor(q.pos[2]+.5));add('z',q.pos[3]);add('crl',q.cr%65536);add('crh',math.floor(q.cr/65536));add('cml',q.cm%65536);add('cmh',math.floor(q.cm/65536));add('count',#q.targets)
  for i,t in ipairs(q.targets)do for k,v in pairs({rl=t.r%65536,rh=math.floor(t.r/65536),ml=t.m%65536,mh=math.floor(t.m/65536),p=t.playerPid==pid and 2 or t.p,c=t.crit})do add(i..k,v)end end
 end
 end
 tes3mp.SendClientScriptGlobal(pid,false,false)
end
local function enqueue(pid,q,rows,retry)
 if not player(pid)or #rows==0 then return false end
 local list=queues[pid]or{};queues[pid]=list;if #list>=16 then return false end
 list[#list+1]={token=nextToken(),level=q.level,right=q.right,left=q.left,rh=q.rh,lh=q.lh,pos=q.pos,cr=q.cr,cm=q.cm,source=q.source,sourcePlayer=q.player or q.sourcePlayer,actorUID=q.actorUID,world=q.world,targets=rows,retry=retry or 0,expires=now()+3000}
 if #list<=4 then publish(pid)end;return true
end
schedule=function()
 if not next(queues)then clock.Cancel('smith102');return end
 clock.After('smith102',1,function()
  local stamp=now()
  for pid,list in pairs(queues)do
   local changed=false
   for i=#list,1,-1 do if list[i].expires<=stamp or player(list[i].source)~=list[i].sourcePlayer or not player(pid)then table.remove(list,i);changed=true end end
   if #list==0 then queues[pid]=nil end;if changed then publish(pid)end
  end
  schedule()
 end)
end
local function done(pid,cmd)
 if #cmd~=8 or tonumber(cmd[3])~=epoch then return false end
 local list=queues[pid];local q,index
 for i=1,math.min(4,list and #list or 0)do if list[i].token==tonumber(cmd[4])then q=list[i];index=i;break end end;if not q then return false end
 local masks={};for i=1,4 do masks[i]=int(cmd[i+4],0,65535);if not masks[i]then return false end end
 table.remove(list,index);if #list==0 then queues[pid]=nil end;publish(pid)
 if q.retry<1 and q.expires>now()then local redirected={}
  for i,t in ipairs(q.targets)do local mask=masks[math.floor((i-1)/16)+1];local applied=math.floor(mask/2^((i-1)%16))%2==1
   if not applied then local owner=targetOwner(t);if owner~=nil and owner~=false and owner~=pid then redirected[owner]=redirected[owner]or{};table.insert(redirected[owner],t)end end
  end
  for owner,rows in pairs(redirected)do enqueue(owner,q,rows,1)end
 end
 schedule();return true
end
local function proof(pid,cmd)
 local q=pending[pid];local stamp=now();if #cmd~=25 or not q or q.player~=player(pid)or q.committed or q.expires<=stamp or tonumber(cmd[3])~=epoch or tonumber(cmd[4])~=q.token or not eligible(pid)then return false end
 local p=Players[pid];local eq=p.data.equipment or{};local z=int(cmd[5],-8000000,8000000);local x,y,pz=H.pos(pid)
 if not z or H.cell(pid)~=q.cell or not eq[16]or eq[16].refId~=q.right or(eq[17]and eq[17].refId)~=q.left or distance(x,y,pz,unpack(q.pos))>64^2 or math.abs(z-pz)>160 or H.level(pid,6,13)<q.level then pending[pid]=nil;return false end
 local v={};for i=1,20 do v[i]=int(cmd[i+5],0,(i==1 or i==11)and 8388607 or(i==3 or i==13)and 65535 or 255);if not v[i]then return false end end
 for h=0,1 do for i=4,8,2 do if v[h*10+i]>v[h*10+i+1]then return false end end end
 local right=weapon(eq[16],v);if not right or right<=0 then return false end
 local left=0;if eq[17]and H.unlock(pid).twoHand then local w={};for i=1,10 do w[i]=v[i+10]end;local n=weapon(eq[17],w);if n then left=n end end
 local strength=math.max(0,finite(H.strength(p))or 0);local factor=.5+.01*strength
 right=math.floor(right*factor*100+.5);left=math.floor(left*factor*100+.5)
 if right>8388607 or left>8388607 or right<=0 then return false end
 q.pos={x,y,z};q.targets=targets(pid,q);local grouped={}
 for _,t in ipairs(q.targets)do if player(t.authority)then grouped[t.authority]=grouped[t.authority]or{};table.insert(grouped[t.authority],t)end end
 for owner in pairs(grouped)do if queues[owner]and #queues[owner]>=16 then return false end end
 q.committed=true;q.expires=stamp+3000;q.right=right;q.left=left;q.rh=v[1];q.lh=left>0 and v[11]or 0;q.source=pid;q.world=weaponHash(LoadedCells[q.cell]and LoadedCells[q.cell].isExterior and'exterior'or q.cell);q.cr,q.cm=nameKey(tes3mp.GetName(pid));local critical=false
 for _,t in ipairs(q.targets)do t.crit=math.floor(100*(H.critical(pid)or 1)+.5);if t.crit>100 then critical=true end end
 for owner,rows in pairs(grouped)do enqueue(owner,q,rows)end;schedule()
 header(pid);put('probe',0);put('token',q.token);put('x',math.floor(x+.5));put('y',math.floor(y+.5));put('z',z);put('critical',critical and 1 or 0)
 tes3mp.SendClientScriptGlobal(pid,false,false);
 local relay=package.loaded['custom.BTWEntitySync'];if relay then relay.Smith(pid,q.level,q.pos,q.token)end
 return true
end
local function bossCell178(pid,uid)
 local home=H.cell(pid);if not home then return end
 local function find(name)
  local cell=LoadedCells[name]
  if not cell or H.authority(name)~=pid then return end
  local object=cell.data and cell.data.objectData and cell.data.objectData[uid]
  if object then return name,cell,object end
 end
 local name,cell,object=find(home)
 if object then return name,cell,object end
 for k,v in pairs(Players[pid].cellsLoaded or{})do
  local where=type(v)=='string'and v or k
  if type(where)=='string'and where~=home and sameWorld(home,where)then
   name,cell,object=find(where)
   if object then return name,cell,object end
  end
 end
end
local function boss116(pid,cmd)
 if #cmd~=26 or tonumber(cmd[3])~=epoch then return false end
 local second=math.floor(now()/1000);local b=bossBudget116[pid]
 if not b or b.second~=second then b={second=second,n=0};bossBudget116[pid]=b end
 if b.n>=16 then return false end;b.n=b.n+1
 local r,m=int(cmd[4],0,4294967295),int(cmd[5],0,4294967295);if not r or not m or r+m==0 then return false end
 local uid=r..'-'..m;local cell,c,o=bossCell178(pid,uid)
 if not o or o.cellChangeTo or not o.stats or(finite(o.stats.healthCurrent)or 0)<=0 then return false end
 local level=M.TierLevel(o.refId);if not level then return false end
 local stamp=now();local key=cell..'|'..uid
 if stamp<(bossRate116[key]or 0)then return false end
 -- The one live-cell authority provides bounded native WEAP metadata, same as the player path.
 local x,y,pz=H.objPos(o);local z=int(cmd[6],-8000000,8000000)
 if not finite(x)or not finite(y)or not finite(pz)or not z or math.abs(z-pz)>160 then return false end
 local v={};for i=1,20 do v[i]=int(cmd[i+6],0,(i==1 or i==11)and 8388607 or(i==3 or i==13)and 65535 or 255);if not v[i]then return false end end
 for h=0,1 do for i=4,8,2 do if v[h*10+i]>v[h*10+i+1]then return false end end end
 local eq=o.equipment or{};local right=weapon(eq[16],v);if not right or right<=0 then return false end
 local left=0;if eq[17]then local w={};for i=1,10 do w[i]=v[i+10]end;left=weapon(eq[17],w)or 0 end
 local attr=o.attributes and o.attributes.Strength;local strength=type(attr)=='table'and finite(attr.base)or finite(attr);strength=math.max(0,math.min(10000,strength or 50))
 local factor=.5+.01*strength;right=math.floor(right*factor*100+.5);left=math.floor(left*factor*100+.5)
 if right>8388607 or left>8388607 then return false end
 local q={player=Players[pid],source=pid,actorUID=uid,cell=cell,pos={x,y,z},level=level,right=right,left=left,rh=v[1],lh=left>0 and v[11]or 0,cr=r,cm=m,world=weaponHash(c.isExterior and'exterior'or cell)}
 q.targets=targets(pid,q);local grouped={}
 for _,t in ipairs(q.targets)do if player(t.authority)then grouped[t.authority]=grouped[t.authority]or{};table.insert(grouped[t.authority],t)end end
 for owner in pairs(grouped)do if queues[owner]and #queues[owner]>=16 then return false end end
 for _,t in ipairs(q.targets)do t.crit=math.random()<(.02+.23*(level-1)/9)and(200+25*level)or 100 end
 -- Cap/reap actor cooldown keys; never keep per-encounter history forever.
 local count=0;for k,at in pairs(bossRate116)do if at+3000<stamp then bossRate116[k]=nil else count=count+1 end end
 if count>=128 and not bossRate116[key]then return false end;bossRate116[key]=stamp+M.MIN_INTERVAL
 for owner,rows in pairs(grouped)do enqueue(owner,q,rows)end;schedule()
 local relay=package.loaded['custom.BTWEntitySync'];if relay and relay.SmithActor116 then relay.SmithActor116(pid,cell,uid,level,q.pos)end
 return true
end
function M.Command(pid,cmd)
 if not player(pid)or type(cmd)~='table'then return false end
 if cmd[2]=='swing'and #cmd==4 and tonumber(cmd[3])==epoch and int(cmd[4],1,8388607)then
  local seq=tonumber(cmd[4]);local s=rate[pid];if s and seq==s.seq then return false end
  local stamp=now();if s and stamp-s.at<150 then return false end;rate[pid]={seq=seq,at=stamp};return swing105(pid)
 elseif cmd[2]=='boss'then return boss116(pid,cmd)
 elseif cmd[2]=='proof'then return proof(pid,cmd)
 elseif cmd[2]=='done'then return done(pid,cmd)
 elseif cmd[2]=='seen'and #cmd==4 and tonumber(cmd[3])==epoch then
  local q=pending[pid];if not q or q.player~=Players[pid]or not q.committed or tonumber(cmd[4])~=q.token then return false end
  pending[pid]=nil;return true
 end;return false
end
function M.Clear(pid)bossBudget116[pid]=nil;queues[pid]=nil;sessions[pid]=nil;pending[pid]=nil;cooldown[pid]=nil;published[pid]=nil;rate[pid]=nil end
function M.Install(host)
 H=host;customCommandHooks.registerCommand('btwsmith102',M.Command)
 customEventHooks.registerHandler('OnPlayerAuthentified',function(_,pid)M.Clear(pid);M.Refresh(pid,true);publish(pid)end)
 customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)M.Clear(pid)end)
 customEventHooks.registerHandler('OnPlayerDeath',function(_,pid)pending[pid]=nil;M.Refresh(pid,true)end)
 customEventHooks.registerHandler('OnCellLoad',function(_,pid)M.Refresh(pid)end)
 customEventHooks.registerHandler('OnPlayerCellChange',function(_,pid)pending[pid]=nil;M.Refresh(pid,true)end)
 return M
end
M._test={pending=pending,epoch=function()return epoch end,weaponHash=weaponHash,weapon=weapon,queues=queues,publish=publish,tierLevel116=M.TierLevel,boss116=boss116}
return M
