-- BTWCore RC12.53. TES3MP 0.8.1 authoritative summon orders.
-- Existing summon creation, scaling and HUD remain in weaponMastery/teamGroup.
-- Client sends bound-button edges; only this module chooses legal AI targets.
local M = { VERSION = 53, Config = { classId=3, range=4096, radius=400,
    maxSummons=16, maxTargets=32, attackLeaseMs=2500, commandRate=8,
    moveMonitorMs=30000, snapshotMs=250 } }
local states, clockOverride, leaseSerial = {}, nil, 0
local snapshots=setmetatable({},{__mode="k"})
local function finite(v)
    local n=tonumber(v)
    if n and n==n and n>-1000000000 and n<1000000000 then return n end
end
local function lower(v)return type(v)=="string" and string.lower(v) or "" end
local function deadObject(obj)
    if type(obj)~="table" then return true end
    local hp=obj.stats and finite(obj.stats.healthCurrent)
    local death=finite(obj.deathState)
    return hp~=nil and hp<=0 or obj.deathState==true or death~=nil and death>0
end
local function now()
    if clockOverride then return clockOverride() end
    if tes3mp.GetMillisecondsSinceServerStart then return tes3mp.GetMillisecondsSinceServerStart() end
    return os.time()*1000
end
local function player(pid)
    local p=Players and Players[pid]
    if p and p.IsLoggedIn and p:IsLoggedIn() then return p end
end
local function alive(pid)
    local p=player(pid)
    return p and p.data and p.data.stats and (finite(p.data.stats.healthCurrent) or 0)>0
end
local function skills()
    local s=package.loaded["custom.btwSkills"]
    if type(s)=="table" then return s end
    local ok,value=pcall(require,"custom.btwSkills")
    return ok and type(value)=="table" and value or nil
end
function M.IsNecromancer(pid)
    if not player(pid) then return false end
    local s=skills();if not s or type(s.GetMasteryLevel)~="function" then return false end
    -- Exact same current-class rule as btwSkills.classMaskAndCurrent: highest
    -- learned mastery wins; ties keep the lowest class number.
    local best,current=0,0
    for c=1,9 do local level=finite(s.GetMasteryLevel(pid,c)) or 0
        if level>best then best,current=level,c end
    end
    return current==M.Config.classId
end
local function cellOf(pid)
    local p=player(pid);if not p then return nil end
    local cell=tes3mp.GetCell(pid)
    return type(cell)=="string" and cell~="" and cell or nil
end
local function posOf(pid)
    local x,y,z=finite(tes3mp.GetPosX(pid)),finite(tes3mp.GetPosY(pid)),finite(tes3mp.GetPosZ(pid))
    if x and y and z then return x,y,z end
end
local function dist2(ax,ay,az,bx,by,bz)
    return (ax-bx)^2+(ay-by)^2+(az-bz)^2
end
local function exterior(name)
    local c=LoadedCells and LoadedCells[name]
    return c and c.isExterior==true
end
local function sameWorld(a,b)return a~=nil and b~=nil and (a==b or exterior(a) and exterior(b)) end
local function pointCell(ownerCell,x,y)
    if not exterior(ownerCell) then return ownerCell end
    local gx,gy=math.floor(x/8192),math.floor(y/8192)
    for name,c in pairs(LoadedCells or {}) do
        if c.isExterior and c.gridX==gx and c.gridY==gy then return name end
    end
end
local function state(pid)
    local p=player(pid);local s=states[pid]
    local account=p and lower(p.accountName or p.name)
    if not s or s.account~=account then
        s={account=account,sequence=0,reset=0,rateAt=-math.huge,rateCount=0,
           marker=nil,mode=nil,targets={},owned={},issuedAt=0,timer=0,applied={},
           diagnostics={batches=0,aiEntries=0,fallbackCalls=0,failures=0,authorityRepairs=0,snapshotReads=0}}
        states[pid]=s
    end
    return s
end
local function allies(pid,other)
    if pid==other then return true end
    local p,q=player(pid),player(other);if not p or not q then return false end
    local team=package.loaded["custom.teamGroup"]
    if team and type(team.getGroupData)=="function" then
        local group=team.getGroupData(pid)
        local name=lower(q.accountName or q.name)
        if type(group)=="table" and group[name] then return true end
    end
    -- CoreScripts' alliedPlayers is an array of account names. Check both
    -- ends so a half-completed party update cannot expose a teammate.
    local function listed(a,b)
        for _,name in pairs(a.data and a.data.alliedPlayers or {}) do
            if lower(name)==lower(b.accountName or b.name) then return true end
        end
        return false
    end
    return listed(p,q) or listed(q,p)
end
local function objectOwner(uid,obj)
    local summon=obj and obj.summon
    local owner=type(summon)=="table" and summon.summoner
    if type(owner)=="table" then
        if owner.pid~=nil then return tonumber(owner.pid) end
        local name=lower(owner.playerName or owner.accountName or owner.name)
        for other,p in pairs(Players or {}) do
            if name~="" and name==lower(p.accountName or p.name) then return other end
        end
        return false -- known player ownership, offline/unresolved: protected
    end
    local mapped
    for other,p in pairs(Players or {}) do
        if p.summons and p.summons[uid]~=nil then
            if mapped~=nil and mapped~=other then return false end
            mapped=other
        end
    end
    return mapped
end
local function owned(pid)
    local p=player(pid);local out={};if not p then return out end
    local ids={};for uid in pairs(p.summons or {}) do ids[#ids+1]=tostring(uid) end
    table.sort(ids)
    local hints={};for _,r in ipairs(states[pid] and states[pid].owned or {}) do hints[r.uid]=r.cell end
    local function valid(uid,cellName)
        local cell=LoadedCells and LoadedCells[cellName]
        local obj=cell and cell.data and cell.data.objectData and cell.data.objectData[uid]
        if not obj or obj.cellChangeTo or deadObject(obj) then return false end
        local ref=p.summons[uid]
        return (type(ref)~="string" or lower(ref)==lower(obj.refId)) and objectOwner(uid,obj)==pid
    end
    for _,uid in ipairs(ids) do
        if #out>=M.Config.maxSummons then break end
        local found=hints[uid]
        if not found or not valid(uid,found) then
            found=nil
            for name in pairs(LoadedCells or {}) do if valid(uid,name) then found=name;break end end
        end
        if found then out[#out+1]={cell=found,uid=uid} end
    end
    return out
end
local function action(name)return enumerations and enumerations.ai and enumerations.ai[name] end
local function aiCommand(kind,target,x,y,z)return {kind=kind,target=target,x=x,y=y,z=z} end
local function readyCell(record)
    local c=LoadedCells and LoadedCells[record.cell]
    local o=c and c.data and c.data.objectData and c.data.objectData[record.uid]
    if not c or not o or o.cellChangeTo or not player(c.authority) then return nil end
    if type(c.visitors)=="table" then
        local present=false;for _,pid in pairs(c.visitors) do if pid==c.authority then present=true;break end end
        if not present then return nil end
    end
    return c
end
-- AiTravel clears Flag_Run on every execute. Addressed leases enable the
-- native pathTo wrapper on the actual cell authority, including authorities
-- other than the summoner. No movement flags or modified AI coordinates.
local runGrants53,runSessions53,runSerial53={},{},0
local function runToken53()
    runSerial53=runSerial53%2000000000+1;return runSerial53
end
local function runSession53(pid)
    if not runSessions53[pid] then runSessions53[pid]=runToken53() end
    return runSessions53[pid]
end
local function runSuffix53(uid)
    local ref,mp=tostring(uid):match("^(%d+)%-(%d+)$")
    ref,mp=tonumber(ref),tonumber(mp)
    if not ref or not mp or ref>4294967295 or mp>4294967295 or ref+mp==0 then return nil end
    return string.format("%.0f_%.0f",ref,mp)
end
local function runQueue53(queue,authority,key,value)
    if authority==nil then return end
    queue[authority]=queue[authority] or {};queue[authority][key]=value
end
local function runFlush53(queue)
    if not tes3mp.ClearClientGlobals or not tes3mp.AddClientGlobalInteger or not tes3mp.SendClientScriptGlobal then return end
    for authority,values in pairs(queue) do
        if player(authority) then
            local count=0
            for _,g in pairs(runGrants53) do if g.authority==authority then count=count+1 end end
            values.btw_n_count53=count;values.btw_n_self53=authority+1
            values.btw_n_session53=runSession53(authority)
            tes3mp.ClearClientGlobals()
            for key,value in pairs(values) do tes3mp.AddClientGlobalInteger(key,value,1) end
            tes3mp.SendClientScriptGlobal(authority,false,false)
        end
    end
end
local function runRemove53(uid,queue,owner)
    local old=runGrants53[uid]
    if old and (owner==nil or old.owner==owner) then
        runQueue53(queue,old.authority,"btw_nr53_"..old.suffix,0)
        runGrants53[uid]=nil
    end
end
local function runPlan53(pid,plan,queue)
    local r=plan.record;local cmd=plan.commands[#plan.commands];local c=readyCell(r)
    if not c or not cmd or cmd.kind~="TRAVEL" then runRemove53(r.uid,queue,pid);return end
    local suffix=runSuffix53(r.uid);if not suffix then return end
    local old=runGrants53[r.uid]
    if old and (old.owner~=pid or old.authority~=c.authority or old.cell~=r.cell) then runRemove53(r.uid,queue) end
    local g={uid=r.uid,suffix=suffix,owner=pid,authority=c.authority,cell=r.cell,
        x=cmd.x,y=cmd.y,z=cmd.z,token=runToken53(),session=runSession53(c.authority)}
    runGrants53[r.uid]=g
    local values={r=g.token,a=g.authority+1,o=pid+1,s=g.session,
        x=math.floor(g.x*8+.5),y=math.floor(g.y*8+.5),z=math.floor(g.z*8+.5)}
    for kind,value in pairs(values) do runQueue53(queue,g.authority,"btw_n"..kind.."53_"..suffix,value) end
end
local function runClearOwner53(pid)
    local queue={};local remove={}
    for uid,g in pairs(runGrants53) do if g.owner==pid then remove[#remove+1]=uid end end
    for _,uid in ipairs(remove) do runRemove53(uid,queue,pid) end
    runFlush53(queue)
end
local function runRefresh53(pid,s,list)
    local queue={};local live={}
    for _,r in ipairs(list) do
        local c=readyCell(r);local old=s.applied[r.uid];local g=runGrants53[r.uid]
        if c and old and old.cell==r.cell and old.authority==c.authority and g and
           g.owner==pid and g.cell==r.cell and g.authority==c.authority and s.marker and
           g.x==s.marker.x and g.y==s.marker.y and g.z==s.marker.z then
            g.token=runToken53();live[r.uid]=true
            runQueue53(queue,g.authority,"btw_nr53_"..g.suffix,g.token)
        end
    end
    local remove={}
    for uid,g in pairs(runGrants53) do if g.owner==pid and not live[uid] then remove[#remove+1]=uid end end
    for _,uid in ipairs(remove) do runRemove53(uid,queue,pid) end
    runFlush53(queue)
end
local function apply(pid,plans)
    -- CoreScripts SetAIForActor saves to disk and sends a packet PER ENTRY.
    -- Here one ordered ActorAI packet and one save per cell replace up to
    -- 16*(CANCEL+32 COMBAT) packets/saves. The engine iterates duplicates in
    -- vector order, so CANCEL -> all COMBAT entries retains its semantics.
    local s=states[pid] or state(pid);local diag=s.diagnostics;local groups={}
    local result={};local runQueue={}
    for _,plan in ipairs(plans) do
        local r=plan.record;local c=readyCell(r)
        if c then
            groups[r.cell]=groups[r.cell] or {};table.insert(groups[r.cell],plan)
            runPlan53(pid,plan,runQueue)
        else
            runRemove53(r.uid,runQueue,pid)
            diag.failures=diag.failures+1;diag.lastError="cell-authority-or-actor-unavailable"
        end
    end
    -- Reliable ordered globals precede the ActorAI package they authorize.
    runFlush53(runQueue)
    local batch=packetBuilder and type(packetBuilder.AddAIActor)=="function" and
        dataTableBuilder and type(dataTableBuilder.BuildAIData)=="function" and
        type(tes3mp.ClearActorList)=="function" and type(tes3mp.SendActorAI)=="function"
    for name,list in pairs(groups) do
        local c=LoadedCells[name]
        if batch then
            local final={};local entries=0
            local ok,err=pcall(function()
                tes3mp.ClearActorList();tes3mp.SetActorListPid(c.authority);tes3mp.SetActorListCell(name)
                for _,plan in ipairs(list) do
                    for _,cmd in ipairs(plan.commands) do
                        local target=cmd.target;local value=assert(action(cmd.kind),"missing AI enumeration")
                        local data=dataTableBuilder.BuildAIData(target and target.pid,target and target.uid,value,
                            cmd.x,cmd.y,cmd.z,0,0,false)
                        packetBuilder.AddAIActor(plan.record.uid,target and target.pid,data)
                        final[plan.record.uid]=data;entries=entries+1
                    end
                end
                assert(tes3mp.SendActorAI(true,false)~=false,"ActorAI send failed")
            end)
            if ok then
                c.data.packets=c.data.packets or {};c.data.packets.ai=c.data.packets.ai or {}
                for uid,data in pairs(final) do
                    c.data.objectData[uid].ai=data
                    local found=false;for _,v in pairs(c.data.packets.ai) do if v==uid then found=true;break end end
                    if not found then table.insert(c.data.packets.ai,uid) end
                    result[uid]={cell=name,authority=c.authority}
                end
                diag.batches=diag.batches+1;diag.aiEntries=diag.aiEntries+entries
                if c.QuicksaveToDrive then
                    local saved,errorText=pcall(c.QuicksaveToDrive,c)
                    if not saved then diag.lastError="save: "..tostring(errorText):sub(1,120) end
                end
            else
                local revoke={};for _,plan in ipairs(list) do runRemove53(plan.record.uid,revoke,pid) end;runFlush53(revoke)
                diag.failures=diag.failures+1;diag.lastError=tostring(err):sub(1,160)
            end
        else
            -- Compatible custom CoreScripts and isolated host fixtures may
            -- expose only the canonical helper. Preserve that API fallback.
            for _,plan in ipairs(list) do
                local success=true
                for _,cmd in ipairs(plan.commands) do
                    local target=cmd.target;local value=action(cmd.kind)
                    local ok,res=false,false
                    if value~=nil and logicHandler and type(logicHandler.SetAIForActor)=="function" then
                        diag.fallbackCalls=diag.fallbackCalls+1
                        ok,res=pcall(logicHandler.SetAIForActor,c,plan.record.uid,value,
                            target and target.pid,target and target.uid,cmd.x,cmd.y,cmd.z,0,0,false)
                    end
                    if not ok or res==false then success=false;break end
                end
                if success then result[plan.record.uid]={cell=name,authority=c.authority}
                else
                    local revoke={};runRemove53(plan.record.uid,revoke,pid);runFlush53(revoke)
                    diag.failures=diag.failures+1;diag.lastError="SetAIForActor failed"
                end
            end
        end
    end
    return result
end
local function sync(pid,s)
    if not player(pid) then return end
    local key=tostring(s.reset)..":"..tostring(s.mode)..":"..tostring(s.pending or 0)
    if s.syncKey==key then return end
    s.syncKey=key
    tes3mp.ClearClientGlobals()
    tes3mp.AddClientGlobalInteger("btw_n_protocol",2,1)
    tes3mp.AddClientGlobalInteger("btw_n_reset",s.reset,1)
    tes3mp.AddClientGlobalInteger("btw_n_mode",s.mode=="attack" and 2 or s.mode=="move" and 1 or 0,1)
    tes3mp.AddClientGlobalInteger("btw_n_pending",s.pending or 0,1)
    tes3mp.SendClientScriptGlobal(pid,false,false)
end
local function stopTimer(s)
    if s.timer~=0 then
        local runtime=rawget(_G,"BTWTimerCompat230")
        if runtime then runtime.Retire(s.timer) elseif tes3mp.StopTimer then pcall(tes3mp.StopTimer,s.timer) end
    end
    s.timer=0;s.leaseToken=0
end
local function armLease(pid,s)
    leaseSerial=leaseSerial%2000000000+1;s.leaseToken=leaseSerial
    local runtime=rawget(_G,"BTWTimerCompat230")
    if runtime and runtime.installed then
        s.timer=runtime.Once("BTWNecromancerLease44",500,"ii",pid,s.leaseToken)
    else
        s.timer=tes3mp.CreateTimerEx("BTWNecromancerLease44",500,"ii",pid,s.leaseToken)
        if type(s.timer)=="number" and s.timer>=0 then tes3mp.StartTimer(s.timer) end
    end
    if type(s.timer)~="number" or s.timer<0 then s.timer=0;s.leaseToken=0 end
end
function M.ResetAggression(pid,reason)
    local s=states[pid];if not s then s=state(pid) end
    local list=player(pid) and owned(pid) or {}
    -- Crossing a cell ends a local attack/move order, not ownership/follow.
    local resume=reason=="cell-change"
    local function resetCommand()return resume and aiCommand("FOLLOW",{pid=pid}) or aiCommand("CANCEL")end
    local seen={};local plans={}
    for _,r in ipairs(list or {}) do
        if not seen[r.cell..":"..r.uid] then plans[#plans+1]={record=r,commands={resetCommand()}};seen[r.cell..":"..r.uid]=true end
    end
    -- Also clear captured ownership after a summon was removed from the live
    -- map in the death/disconnect event; never command a newly reassigned UID.
    for _,r in ipairs(s.owned or {}) do
        local cell=LoadedCells and LoadedCells[r.cell]
        local obj=cell and cell.data and cell.data.objectData and cell.data.objectData[r.uid]
        local owner=objectOwner(r.uid,obj)
        if obj and (owner==pid or not resume and owner==nil) and not seen[r.cell..":"..r.uid] then plans[#plans+1]={record=r,commands={resetCommand()}} end
    end
    apply(pid,plans)
    runClearOwner53(pid)
    stopTimer(s);s.marker=nil;s.mode=nil;s.targets={};s.issuedAt=0;s.applied={};s.pending=0
    s.reset=s.reset%2000000000+1;s.reason=reason;sync(pid,s)
    return true
end
local function snapshot(pid,cell)
    local t=now();local old=snapshots[cell]
    if old and t>=old and t-old<M.Config.snapshotMs then return true end
    local ok,err=pcall(function()
        if cell.SaveActorPositions then cell:SaveActorPositions() end
        if cell.SaveActorStatsDynamic then cell:SaveActorStatsDynamic() end
    end)
    if ok then snapshots[cell]=t;state(pid).diagnostics.snapshotReads=state(pid).diagnostics.snapshotReads+1
    else state(pid).diagnostics.lastError=tostring(err):sub(1,160) end
    return ok
end
local function areaCells(cellName,x,y,radius)
    if not exterior(cellName) then return {cellName} end
    local out={}
    local loX,hiX=math.floor((x-radius)/8192),math.floor((x+radius)/8192)
    local loY,hiY=math.floor((y-radius)/8192),math.floor((y+radius)/8192)
    for name,c in pairs(LoadedCells or {}) do
        if c.isExterior and c.gridX and c.gridY and c.gridX>=loX and c.gridX<=hiX and
            c.gridY>=loY and c.gridY<=hiY then out[#out+1]=name end
    end
    table.sort(out);return out
end
local function targets(pid,cellName,x,y,z)
    local out={};local r2=M.Config.radius^2
    local function add(t,px,py,pz)
        if px and py and pz then
            t.distance=dist2(x,y,z,px,py,pz)
            if t.distance<=r2 then out[#out+1]=t end
        end
    end
    for other in pairs(Players or {}) do
        if alive(other) and not allies(pid,other) and sameWorld(cellOf(other),cellName) then
            add({pid=other,key="p:"..other},posOf(other))
        end
    end
    local seen={}
    for _,name in ipairs(areaCells(cellName,x,y,M.Config.radius)) do
    local cell=LoadedCells and LoadedCells[name]
    if cell and snapshot(pid,cell) then
        -- Ask CoreScripts to copy current received actor caches before using
        -- objectData; no client-supplied UID/type/ownership is accepted.
        for _,uid in pairs(cell.data and cell.data.packets and cell.data.packets.actorList or {}) do
            uid=tostring(uid)
            local obj=cell.data.objectData[uid]
            local hp=obj and obj.stats and finite(obj.stats.healthCurrent)
            local loc=obj and obj.location or {}
            local px,py,pz=finite(loc.posX),finite(loc.posY),finite(loc.posZ)
            if not seen[uid] and hp and not obj.cellChangeTo and not deadObject(obj) and px and py and pz and dist2(x,y,z,px,py,pz)<=r2 then
                local owner=objectOwner(uid,obj)
                if owner~=false and (owner==nil or not allies(pid,owner)) then
                    add({uid=uid,cell=name,key="a:"..name..":"..uid},px,py,pz);seen[uid]=true
                end
            end
        end
    end
    end
    table.sort(out,function(a,b)if a.distance==b.distance then return a.key<b.key end return a.distance<b.distance end)
    while #out>M.Config.maxTargets do table.remove(out) end
    return out
end
local function targetsKey(list)
    local keys={};for _,t in ipairs(list) do keys[#keys+1]=t.key or (t.cell..":"..t.uid) end
    table.sort(keys);return table.concat(keys,"|")
end
local function validPoint(pid,x,y,z)
    x,y,z=finite(x),finite(y),finite(z)
    if not x or not y or not z then return end
    local px,py,pz=posOf(pid);if not px or dist2(px,py,pz,x,y,z)>M.Config.range^2 then return end
    local c=cellOf(pid);if not c or not LoadedCells[c] then return end
    c=pointCell(c,x,y);if not c or not LoadedCells[c] then return end
    return c,x,y,z
end
local function commandable(pid,cellName)
    local out={};local px,py,pz=posOf(pid);if not px then return out end
    for _,r in ipairs(owned(pid)) do
        if sameWorld(r.cell,cellName) then
            local obj=LoadedCells[r.cell].data.objectData[r.uid];local p=obj.location or {}
            local x,y,z=finite(p.posX),finite(p.posY),finite(p.posZ)
            if (x and y and z and dist2(px,py,pz,x,y,z)<=M.Config.range^2) or r.cell==cellOf(pid) and not x then
                out[#out+1]=r
            end
        end
    end
    return out
end
local function movePlan(r,m,i)
    -- A camera ray proves the centre surface only. Blind XY formation
    -- offsets at the same Z can put a goal below a slope or inside a wall.
    -- Native AiTravel already finishes near actors within its 64-unit
    -- destination tolerance; do not invent unvalidated ground coordinates.
    return {record=r,commands={aiCommand("TRAVEL",nil,m.x,m.y,m.z)}}
end
local function attackPlan(r,enemies)
    local p={record=r,commands={aiCommand("CANCEL")}}
    for i=#enemies,1,-1 do p.commands[#p.commands+1]=aiCommand("COMBAT",enemies[i]) end
    return p
end
local function pending(s,list)
    local n=0;for _,r in ipairs(list) do if not s.applied[r.uid] then n=n+1 end end
    s.pending=n
end
local function mark(pid,x,y,z)
    local c;c,x,y,z=validPoint(pid,x,y,z);if not c then return false end
    local s=state(pid);local list=commandable(pid,c);if #list==0 then return false end
    stopTimer(s)
    local m={cell=c,x=x,y=y,z=z};local plans={}
    for i,r in ipairs(list) do
        plans[#plans+1]=movePlan(r,m,i)
    end
    s.applied=apply(pid,plans);pending(s,list)
    s.owned=list;s.marker=m;s.mode="move";s.reason="marker";s.targets={};s.issuedAt=now();s.moveUntil=now()+M.Config.moveMonitorMs
    if tes3mp.CreateTimerEx then armLease(pid,s) end
    sync(pid,s);return true
end
local targetDead
local function attack(pid,x,y,z)
    local c;c,x,y,z=validPoint(pid,x,y,z);if not c then return false end
    local s=state(pid);local m=s.marker
    if not m or m.cell~=c or dist2(m.x,m.y,m.z,x,y,z)>64^2 then return false end
    if s.mode=="attack" then
        for _,t in ipairs(s.targets) do
            if targetDead(t) then M.ResetAggression(pid,"target-death-before-keepalive");return false end
        end
    end
    local list=commandable(pid,c);if #list==0 then return false end
    local enemies=targets(pid,c,x,y,z)
    if #enemies==0 then
        if s.mode=="attack" then M.ResetAggression(pid,"empty-target-area") end
        return false
    end
    local key=targetsKey(enemies);local summonsKey=targetsKey(list)
    if s.mode~="attack" or key~=s.targetKey or summonsKey~=s.summonsKey then
        local plans={}
        for _,r in ipairs(list) do
                -- AiCombat options in engine 0.8.1 preserve existing combat
                -- packages. Enqueue every validated target, nearest last so
                -- it gets the active package first. No repeated stack growth.
                plans[#plans+1]=attackPlan(r,enemies)
        end
        s.applied=apply(pid,plans);pending(s,list)
    end
    s.owned=list;s.targets=enemies;s.mode="attack";s.reason="attack";s.targetKey=key;s.summonsKey=summonsKey;s.issuedAt=now()
    if s.timer==0 and tes3mp.CreateTimerEx then
        armLease(pid,s)
    end
    sync(pid,s);return true
end
targetDead=function(t)
    if t.pid~=nil then return not alive(t.pid) end
    local c=LoadedCells and LoadedCells[t.cell]
    local o=c and c.data and c.data.objectData and c.data.objectData[t.uid]
    return deadObject(o)
end
function BTWNecromancerLease44(pid,token)
    local s=states[pid];if not s or s.mode~="attack" and s.mode~="move" then return end
    if token~=s.leaseToken then return end
    s.timer=0
    local px,py,pz=posOf(pid)
    if not alive(pid) or not M.IsNecromancer(pid) or not s.marker or not sameWorld(cellOf(pid),s.marker.cell) or
       not px or dist2(px,py,pz,s.marker.x,s.marker.y,s.marker.z)>M.Config.range^2 or
       s.mode=="attack" and now()-s.issuedAt>M.Config.attackLeaseMs then M.ResetAggression(pid,"lease-or-owner");return end
    for _,t in ipairs(s.targets) do
        local owner=t.uid and objectOwner(t.uid,LoadedCells[t.cell] and LoadedCells[t.cell].data.objectData[t.uid])
        if targetDead(t) or t.pid~=nil and allies(pid,t.pid) or owner~=nil and (owner==false or allies(pid,owner)) then
            M.ResetAggression(pid,"target-death-or-party");return
        end
    end
    -- The command remains a run order until arrival/cancel. Renew the bounded
    -- monitoring window after the owner/world/range checks above; stopping
    -- refresh at 30s would silently turn a long/stuck order back into walking.
    if s.mode=="move" and now()>s.moveUntil then s.moveUntil=now()+M.Config.moveMonitorMs end
    local list=commandable(pid,s.marker.cell);local plans={};local allNear=s.mode=="move" and #list>0
    if #list==0 then M.ResetAggression(pid,"no-owned-summons");return end
    for i,r in ipairs(list) do
        local c=LoadedCells[r.cell];local old=s.applied[r.uid]
        local authority=c and c.authority
        local grant=runGrants53[r.uid]
        if not old or old.cell~=r.cell or old.authority~=authority or not readyCell(r) or
           s.mode=="move" and (not grant or grant.owner~=pid or grant.authority~=authority or grant.cell~=r.cell) then
            if old then s.diagnostics.authorityRepairs=s.diagnostics.authorityRepairs+1 end
            plans[#plans+1]=s.mode=="attack" and attackPlan(r,s.targets) or movePlan(r,s.marker,i)
        end
        if allNear then
            snapshot(pid,c)
            local obj=c.data.objectData[r.uid];local p=obj and obj.location or {}
            local x,y,z=finite(p.posX),finite(p.posY),finite(p.posZ)
            if not x or not y or not z or dist2(x,y,z,s.marker.x,s.marker.y,s.marker.z)>96^2 then allNear=false end
        end
    end
    local issued=apply(pid,plans)
    local current={};for _,r in ipairs(list) do
        current[r.uid]=issued[r.uid] or s.applied[r.uid]
        local c=LoadedCells[r.cell]
        if current[r.uid] and (current[r.uid].cell~=r.cell or current[r.uid].authority~=c.authority or not readyCell(r)) then current[r.uid]=nil end
    end
    s.applied=current;s.owned=list;pending(s,list);sync(pid,s)
    if #list==0 or allNear and s.pending==0 then runClearOwner53(pid);return end
    if s.mode=="move" then runRefresh53(pid,s,list) end
    armLease(pid,s)
end
local function parse(command)
    if type(command)=="table" then return command end
    local t={};for word in tostring(command or ""):gmatch("%S+") do t[#t+1]=word end
    return t
end
function M.Command(pid,command)
    if not alive(pid) or not M.IsNecromancer(pid) then return false end
    local args=parse(command);local op=args[2];local seq=finite(args[3]);local s=state(pid)
    if not seq or seq~=math.floor(seq) or seq<=s.sequence or seq>2000000000 then return false end
    if (op=="marker" or op=="attack") and #args~=6 or op=="clear" and #args~=3 then return false end
    if op~="marker" and op~="attack" and op~="clear" then return false end
    local t=now();if t-s.rateAt>=1000 or t<s.rateAt then s.rateAt=t;s.rateCount=0 end
    if s.rateCount>=M.Config.commandRate then return false end
    s.sequence=seq;s.rateCount=s.rateCount+1
    if op=="clear" then return M.ResetAggression(pid,"input-release") end
    if op=="marker" then
        local accepted=mark(pid,args[4],args[5],args[6])
        if not accepted then
            if s.marker or s.mode then M.ResetAggression(pid,"marker-rejected")
            else s.reset=s.reset%2000000000+1;s.reason="marker-rejected";sync(pid,s) end
        end
        return accepted
    end
    return attack(pid,args[4],args[5],args[6])
end
function M.LegacyOrder(pid,command)
    if not alive(pid) or not M.IsNecromancer(pid) then return false end
    local s=state(pid)
    if command=="hold" then return M.ResetAggression(pid,"hold-skill") end
    if command=="follow" then
        M.ResetAggression(pid,"follow-skill");s.owned=owned(pid)
        local plans={};for _,r in ipairs(s.owned) do plans[#plans+1]={record=r,commands={aiCommand("FOLLOW",{pid=pid})}} end
        apply(pid,plans)
        return true
    end
    if command=="attack" and s.marker then
        local m=s.marker;return attack(pid,m.x,m.y,m.z)
    end
    return false
end
local function validEvent(e)return not e or e.validDefaultHandler~=false end
function M.OnPlayerDeath(pid)
    if states[pid] then M.ResetAggression(pid,"owner-death") end
    for owner,s in pairs(states) do
        if owner~=pid then for _,t in ipairs(s.targets) do
            if t.pid==pid then M.ResetAggression(owner,"player-target-death");break end
        end end
    end
end
function M.OnActorDeath(cell,actors)
    local queue={}
    for uid in pairs(actors or {}) do
        local g=runGrants53[tostring(uid)]
        if g and g.cell==cell then runRemove53(tostring(uid),queue) end
    end
    runFlush53(queue)
    for owner,s in pairs(states) do
        for uid in pairs(actors or {}) do
            for _,t in ipairs(s.targets) do
                if t.cell==cell and t.uid==tostring(uid) then M.ResetAggression(owner,"actor-target-death");break end
            end
        end
    end
end
if customCommandHooks and customCommandHooks.registerCommand then customCommandHooks.registerCommand("btwnec",M.Command) end
if customEventHooks and customEventHooks.registerHandler then
    customEventHooks.registerHandler("OnActorDeath",function(e,_,cell,actors)if validEvent(e) then M.OnActorDeath(cell,actors) end end)
    customEventHooks.registerHandler("OnPlayerDeath",function(e,pid)if validEvent(e) then M.OnPlayerDeath(pid) end end)
    customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid)
        M.OnPlayerDeath(pid);if states[pid] then stopTimer(states[pid]);states[pid]=nil end
        local queue={};local remove={}
        for uid,g in pairs(runGrants53) do if g.authority==pid then remove[#remove+1]=uid end end
        for _,uid in ipairs(remove) do runRemove53(uid,queue) end
        runFlush53(queue);runSessions53[pid]=nil
    end)
    customEventHooks.registerHandler("OnPlayerCellChange",function(e,pid)
        local s=states[pid]
        if validEvent(e) and s and (not s.marker or not sameWorld(cellOf(pid),s.marker.cell)) then M.ResetAggression(pid,"cell-change") end
    end)
    customEventHooks.registerHandler("OnPlayerAuthentified",function(_,pid)
        if states[pid] then stopTimer(states[pid]);states[pid]=nil end
        runClearOwner53(pid);runSessions53[pid]=runToken53()
        local queue={};local remove={}
        for uid,g in pairs(runGrants53) do if g.authority==pid then remove[#remove+1]=uid end end
        for _,uid in ipairs(remove) do runRemove53(uid,queue) end
        runQueue53(queue,pid,"btw_n_count53",0);runFlush53(queue)
        sync(pid,state(pid))
    end)
end
function M.GetDiagnostics(pid)
    local s=states[pid];if not s then return nil end
    local out={mode=s.mode,pending=s.pending or 0,reason=s.reason}
    for k,v in pairs(s.diagnostics) do out[k]=v end
    return out
end
M._test={state=function(pid)return states[pid] end,targets=targets,owned=owned,
    setClock=function(fn)clockOverride=fn end,
    runGrants53=function()return runGrants53 end}
return M
