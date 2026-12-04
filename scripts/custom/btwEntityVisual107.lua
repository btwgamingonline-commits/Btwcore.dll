-- BTWEntityVisual107: finite cosmetic observer channel. Loaded by the
-- original BTWEntitySync module; never replaces its NPC lifecycle or public API.
local M={};local epoch=math.random(1,8388607);local sequence=0
local rings,rate,dedup={},{},{}
local cueWindow={at=-1,n=0,rows={}}
local kinds={fxc=1,fxs=2,fxt=3,fxi=4,fxb=5,fxm=6,fxg=7,fxend=8}
local function player(pid)local p=Players and Players[pid];return p and p.IsLoggedIn and p:IsLoggedIn()and p end
local function nameKey(n)local a,b=1,7;for i=1,#n do a=(a*131+n:byte(i))%2147483647;b=(b*137+n:byte(i))%2147483647 end;return a,b end
local function hash(s)
 local h=2166136261;for i=1,#s do local c=s:byte(i);if c>=65 and c<=90 then c=c+32 end
  local low=h%256;local x,a,b,k=0,low,c,1;for j=1,8 do if a%2~=b%2 then x=x+k end;a=math.floor(a/2);b=math.floor(b/2);k=k*2 end
  h=h-low+x;h=(h*403+(h%256)*16777216)%4294967296
 end;return h%8388607+1
end
local function cell(pid)return tes3mp.GetCell(pid)end
local function observes(pid,where)
 if cell(pid)==where then return true end
 for k,v in pairs(Players[pid].cellsLoaded or{})do if (type(v)=='string'and v or k)==where then return true end end
 return false
end
local function add(n,v)tes3mp.AddClientGlobalInteger('btw_es107_'..n,v,1)end
local function clear(pid)
 rings[pid]=nil;rate[pid]=nil;dedup[pid]=nil
 if player(pid)then tes3mp.ClearClientGlobals();add('epoch',epoch);add('rev',0);for i=1,8 do add(i..'seq',0)end;tes3mp.SendClientScriptGlobal(pid,false,false)end
end
local function publish(source,kind,hand,level,pos,actor)
 local p=player(source);if not p then return false end
 local where=cell(source);if type(where)~='string'then return false end
 local r,m=nameKey(tes3mp.GetName(source));if actor then r,m=actor.r,actor.m end;local c=LoadedCells and LoadedCells[where];local world=hash(c and c.isExterior and'exterior'or where)
 for pid in pairs(Players or{})do if pid~=source and player(pid)and observes(pid,where)then
  local ring=rings[pid];if not ring or ring.owner~=Players[pid]then ring={owner=Players[pid],head=0};rings[pid]=ring end
  ring.head=ring.head%8+1;sequence=sequence%8388607+1
  tes3mp.ClearClientGlobals();add('epoch',epoch)
  local row={seq=sequence,r=r,m=m,p=actor and 0 or 1,k=kind,h=hand,level=level or 0,x=math.floor(pos[1]),y=math.floor(pos[2]),z=math.floor(pos[3]),world=world}
  for k,v in pairs(row)do add(ring.head..k,v)end;add('rev',sequence);tes3mp.SendClientScriptGlobal(pid,false,false)
 end end
 return true
end
function M.Smith(pid,level,pos,token)
 if not player(pid)or type(level)~='number'or level<1 or level>10 or type(pos)~='table'then return false end
 for i=1,3 do if type(pos[i])~='number'or pos[i]~=pos[i]or math.abs(pos[i])>8000000 then return false end end
 return publish(pid,9,1,level,pos)
end
local function command(pid,c)
 if not player(pid)or type(c)~='table'or #c~=6 then return false end
 local v={};for i=2,6 do local n=tonumber(c[i]);if not n or n~=math.floor(n)then return false end;v[i-1]=n end
 if v[1]<0 or v[1]>2147483646 or v[2]<0 or v[2]>2147483646 or(v[3]~=0 and v[3]~=1)or v[4]<1 or v[4]>8 or(v[5]~=1 and v[5]~=2)then return false end
 local now=os.time();local budget=rate[pid];if not budget or budget.owner~=Players[pid]or budget.at~=now then budget={owner=Players[pid],at=now,n=0};rate[pid]=budget end
 if budget.n>=24 then return false end;budget.n=budget.n+1
 local source,actor
 if v[3]==1 then
  for other in pairs(Players or{})do if player(other)and observes(pid,cell(other))then local a,b=nameKey(tes3mp.GetName(other));if a==v[1]and b==v[2]then source=other;break end end end
 else
  local where=cell(pid);local loaded=LoadedCells and LoadedCells[where];local uid=v[1]..'-'..v[2]
  local o=loaded and loaded.data and loaded.data.objectData and loaded.data.objectData[uid]
  if o and not o.deathState then source=pid;actor={r=v[1],m=v[2],object=o}end
 end
 if not source then return false end
 local eq=actor and actor.object.equipment or Players[source].data and Players[source].data.equipment or{}
 if v[4]~=6 and not eq[v[5]==2 and 17 or 16]then return false end
 local ms=tes3mp.GetMillisecondsSinceServerStart and tes3mp.GetMillisecondsSinceServerStart()or now*1000
 local key=cell(source)..':'..table.concat(v,':')
 if cueWindow.at~=now then cueWindow={at=now,n=0,rows={}}end
 if cueWindow.rows[key]and ms>=cueWindow.rows[key]and ms-cueWindow.rows[key]<120 then return true end
 if cueWindow.n>=256 then return false end
 if not cueWindow.rows[key]then cueWindow.n=cueWindow.n+1 end;cueWindow.rows[key]=ms

 local pos={tes3mp.GetPosX(source),tes3mp.GetPosY(source),tes3mp.GetPosZ(source)}
 if actor then local l=actor.object.location;if not l or type(l.posX)~='number'or type(l.posY)~='number'or type(l.posZ)~='number'then return false end;pos={l.posX,l.posY,l.posZ}end
 return publish(source,v[4],v[5],0,pos,actor)
end
M.Command=command;M.Clear=clear;M.NameKey=nameKey;M.kinds=kinds
customCommandHooks.registerCommand('btwentity107',command)
customEventHooks.registerHandler('OnPlayerAuthentified',function(_,pid)clear(pid)end)
customEventHooks.registerHandler('OnPlayerCellChange',function(_,pid)clear(pid)end)
customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)rings[pid]=nil;rate[pid]=nil;dedup[pid]=nil end)
return M
