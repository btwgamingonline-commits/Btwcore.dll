-- Active curse visuals follow accepted active-spell state, never cast input.
local clock=require('custom.btwEventClock98')
local M={};local live,sent={},{};local rev=0;local epoch=math.random(1,8388607)
local function nameKey(name)
 local a,b=1,7;for i=1,#name do local c=name:byte(i);a=(a*131+c)%2147483647;b=(b*137+c)%2147483647 end;return a,b
end
local function player(pid)local p=Players and Players[pid];return p and p.IsLoggedIn and p:IsLoggedIn()and p end
local function kind(id)
 id=type(id)=='string'and id:lower()or''
 if id:match('^btw_cast_1_26_[ivx]+$')then return 2 end
 if id:match('^btw_cast_1_1[678]_[ivx]+$')then return 1 end
end
local function scan(spells)
 local chosen,ends=0,0;local now=os.time()
 for id,instances in pairs(spells or{})do local k=kind(id)
  if k then for _,s in pairs(instances)do for _,e in pairs(s.effects or{})do
   local duration=tonumber(e.timeLeft or e.duration)or 0;local finish=(tonumber(s.startTime)or now)+duration
   if duration>0 and finish>now then if k>chosen then chosen=k;ends=finish elseif k==chosen then ends=math.max(ends,finish)end end
  end end end
 end
 return chosen,ends
end
local function bleedEnd(spells)
 local now,ends=os.time(),0
 local instances=spells and (spells.Class_Glad_longblade or spells.class_glad_longblade)
 for _,s in pairs(instances or {})do
  for _,e in pairs(s.effects or {})do
   if e.id==23 and (tonumber(e.magnitude)or 0)>0 then
    local duration=tonumber(e.timeLeft or e.duration)or 0
    local finish=(tonumber(s.startTime)or now)+duration
    if duration>0 and finish>now then ends=math.max(ends,finish)end
   end
  end
 end
 return ends
end
local function publish(forcePid,onlyPid)
 local now=os.time()
 local byCell={}
 for _,v in pairs(live)do
  if v.untilAt>now then
   local cell=v.cell or (player(v.pid)and tes3mp.GetCell(v.pid)) or ''
   local rows=byCell[cell]
   if not rows then rows={};byCell[cell]=rows end
   rows[#rows+1]=v
  end
 end
 local function sendVisible(pid)
  if not player(pid)then return end
  local cell=tes3mp.GetCell(pid);local rows={};local loaded={[cell or '']=true}
  for k,v in pairs(Players[pid].cellsLoaded or{})do loaded[type(v)=='string'and v or k]=true end
  for name in pairs(loaded)do
   for _,v in ipairs(byCell[name] or {})do rows[#rows+1]=v end
  end
  table.sort(rows,function(a,b)return a.key<b.key end);while #rows>32 do table.remove(rows)end
  local sig={cell or ""};for _,v in ipairs(rows)do sig[#sig+1]=v.key..':'..v.kind..':'..v.untilAt end;sig=table.concat(sig,'|')
  if pid==forcePid or sent[pid]~=sig then
   rev=rev%16000000+1;tes3mp.ClearClientGlobals()
   local function add(n,v)tes3mp.AddClientGlobalInteger('btw_fx101_'..n,v,1)end
   add('epoch',epoch);add('count',#rows);add('rev',rev)
   for i,v in ipairs(rows)do add(i..'r',v.r);add(i..'m',v.m);add(i..'p',v.pid==pid and 2 or v.pid~=nil and 1 or 0);add(i..'k',v.kind);add(i..'left',math.ceil((v.untilAt-now)*1000))end
   tes3mp.SendClientScriptGlobal(pid,false,false)
   sent[pid]=sig
  end
 end
 if onlyPid~=nil then sendVisible(onlyPid)
 else for pid in pairs(Players or{})do sendVisible(pid)end end
end
function M.Publish(forcePid)
 publish(forcePid,nil)
end
local scheduled=false
local function schedule()
 if not next(live)then
  if scheduled then clock.Cancel('skillfx101');scheduled=false end
  return
 end
 if scheduled then return end
 clock.After('skillfx101',1,function()
  scheduled=false
  for k,v in pairs(live)do
   local c=LoadedCells[v.cell];local object=v.pid~=nil and player(v.pid)or c and c.data and c.data.objectData and c.data.objectData[v.uid]
   local stats=object and(object.stats or object.data and object.data.stats);local dead=not object or stats and(tonumber(stats.healthCurrent)or 1)<=0 or object.deathState==true or(tonumber(object.deathState)or 0)>0
   if dead then live[k]=nil
   elseif v.kind==4 then
    local ends=bleedEnd(object.data.spellsActive)
    if ends>os.time()then v.untilAt=ends else live[k]=nil end
   elseif v.kind~=3 then
    local spells=v.pid~=nil and object.data.spellsActive or object.spellsActive
    local kind,ends=scan(spells);if kind>0 then v.kind=kind;v.untilAt=ends else live[k]=nil end
   elseif v.untilAt<=os.time()then live[k]=nil end
  end
  M.Publish();schedule()
 end)
 scheduled=true
end
local function trackBleed(pid,p)
 local key='bleed|p'..pid
 local ends=p and bleedEnd(p.data.spellsActive)or 0
 if ends==0 then live[key]=nil;return end
 if not live[key]then
  local count=0
  for _ in pairs(live)do count=count+1 end
  if count>=256 then return end
 end
 local r,m=nameKey(tes3mp.GetName(pid))
 live[key]={key=key,pid=pid,r=r,m=m,kind=4,untilAt=ends}
end
function M.BleedPlayer(pid)
 trackBleed(pid,player(pid))
 M.Flush()
end
function M.Player(pid,force)
 local p=player(pid);local key='p'..pid
 local count=0;for _ in pairs(live)do count=count+1 end
 if count>=256 and not live[key]then if force then M.Publish(pid)end;return end
 if not p then live[key]=nil else
  local k,ends=scan(p.data.spellsActive);local r,m=nameKey(tes3mp.GetName(pid))
  live[key]=k>0 and{key=key,pid=pid,r=r,m=m,kind=k,untilAt=ends}or nil
 end
 trackBleed(pid,p)
 M.Publish(force and pid or nil);schedule()
end
function M.Flush()M.Publish();schedule()end
function M.CriticalPlayer(pid,defer)
 local p=player(pid);if not p then return end
 local r,m=nameKey(tes3mp.GetName(pid));local key='critical|p'..pid
 local count=0;for _ in pairs(live)do count=count+1 end;if count>=256 and not live[key]then return end
 live[key]={key=key,pid=pid,r=r,m=m,kind=3,untilAt=os.time()+2};if not defer then M.Flush()end
end
function M.CriticalActor(cell,uid,defer)
 local r,m=uid:match("^(%d+)%-(%d+)$");if not r then return end
 local count=0;for _ in pairs(live)do count=count+1 end;if count>=256 and not live["critical|"..cell.."|"..uid]then return end
 local key="critical|"..cell.."|"..uid;live[key]={key=key,cell=cell,uid=uid,r=tonumber(r),m=tonumber(m),kind=3,untilAt=os.time()+2};if not defer then M.Flush()end
end
function M.Actor(cell,uid,defer)
 local c=LoadedCells[cell];local o=c and c.data.objectData[uid];local key=cell..'|'..uid
 local r,m=uid:match('^(%d+)%-(%d+)$');local k,ends=scan(o and o.spellsActive)
 local count=0;for _ in pairs(live)do count=count+1 end
 if k>0 and r and(count<256 or live[key])then live[key]={key=key,cell=cell,uid=uid,r=tonumber(r),m=tonumber(m),kind=k,untilAt=ends}
 else live[key]=nil end
 if not defer then M.Flush()end
end
if customEventHooks then
 customEventHooks.registerHandler('OnPlayerSpellsActive',function(status,pid)if not status or status.validDefaultHandler~=false then M.Player(pid)end end)
 customEventHooks.registerHandler('OnActorSpellsActive',function(status,pid,cell,actors)
  if (status and status.validDefaultHandler==false)or not actors or not next(actors)then return end
  for uid in pairs(actors)do M.Actor(cell,uid,true)end
  M.Flush()
 end)
 customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)live['p'..pid]=nil;live['critical|p'..pid]=nil;live['bleed|p'..pid]=nil;M.Publish();sent[pid]=nil;schedule()end)
 customEventHooks.registerHandler('OnPlayerAuthentified',function(_,pid)M.Player(pid,true)end)
 local function loadedCellsChanged(status,pid)
  if not status or status.validDefaultHandler~=false then publish(nil,pid)end
 end
 customEventHooks.registerHandler('OnCellLoad',loadedCellsChanged)
 customEventHooks.registerHandler('OnCellUnload',loadedCellsChanged)
 customEventHooks.registerHandler('OnPlayerCellChange',function()M.Publish()end)
end
M.Scan=scan
return M
