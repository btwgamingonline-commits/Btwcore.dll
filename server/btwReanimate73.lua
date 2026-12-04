-- RC92: this module emits no runtime diagnostics.
local tes3mp=setmetatable({LogMessage=function()end},{__index=tes3mp})
-- TES3MP 0.8.1 adaptation of the supplied ReanimateDead resource.
-- Server owns duration, corpse claim, inventory, ownership and progression.
-- The DLL only identifies a nearby dead NPC and renders the reverse death/aura.
local M={MAX_ACTORS=64,RANGE=660}
-- local Ash77=require("custom.BTWAshRemains")
local pending,live,installed={}, {},false
local disconnected=setmetatable({},{__mode="v"})
local diagnostics={errors=0,lastError=nil}
local classOf,levelOf,applyBuffs,refreshCombat
local epoch=math.random(1,8388607)
local serial,revision,timer=0,0,nil
local function copy(t)
    if type(t)~="table" then return t end
    local out={};for k,v in pairs(t) do out[k]=copy(v) end;return out
end
local function logged(pid)
    local p=Players and Players[pid]
    return p and p~=disconnected[pid] and p.IsLoggedIn and p:IsLoggedIn() and p or nil
end
local function eligible(pid)
    local p=logged(pid)
    return p and p.data and p.data.stats and (p.data.stats.healthCurrent or 0)>0
        and classOf(pid)==3 and (tonumber(levelOf(pid,3,26)) or 0)>0 and p or nil
end
function M.Duration(level) return 20+10*(math.max(1,math.min(10,math.floor(tonumber(level) or 1)))-1) end
local function nextToken() serial=serial%8388607+1;return serial end
local function uint(v,max)
    if type(v)~="string" or #v>10 or not v:match("^%d+$") then return nil end
    local n=tonumber(v);return n and n<=max and n or nil
end
local function split(uid)
    if type(uid)~="string" then return end
    local r,m=uid:match("^(%d+)%-(%d+)$");r,m=tonumber(r),tonumber(m)
    if r and m and r<=4294967295 and m<=4294967295 and r+m>0 then return r,m end
end
local function resolve(entry,load)
    local cell=LoadedCells[entry.cell];local o=cell and cell.data and cell.data.objectData and cell.data.objectData[entry.uid]
    if o and not o.cellChangeTo then return cell,o end
    if o and type(o.cellChangeTo)=="string" then
        entry.cell=o.cellChangeTo
        if load and not LoadedCells[entry.cell] and logicHandler.LoadCell then logicHandler.LoadCell(entry.cell) end
        local moved=LoadedCells[entry.cell];local a=moved and moved.data and moved.data.objectData and moved.data.objectData[entry.uid]
        if a and not a.cellChangeTo then return moved,a end
    end
    for name,c in pairs(LoadedCells or {}) do
        local a=c.data and c.data.objectData and c.data.objectData[entry.uid]
        if a and not a.cellChangeTo then entry.cell=name;return c,a end
    end
    if o and o.cellChangeTo then return nil,nil end
    return cell,nil
end
local function object(cell,uid) return cell and cell.data and cell.data.objectData and cell.data.objectData[uid] end
local function dead(o)
    if not o then return false end
    local health=o.stats and tonumber(o.stats.healthCurrent)
    return (health and health<=0) or (tonumber(o.deathState) or 0)>0
end
local function authority(cell,pid)
    local a=cell.GetAuthority and cell:GetAuthority() or cell.authority
    return logged(a) and a or pid
end
local function save(cell)
    if not cell.hasEntry or type(cell.entryFile)~="string" or not jsonInterface or not jsonInterface.quicksave then return false end
    local ok,result=pcall(jsonInterface.quicksave,"cell/"..cell.entryFile,cell.data)
    return ok and result==true
end
local function mutate(cell,fn)
    local old=cell.data;cell.data=copy(old)
    local ok=pcall(fn,cell.data)
    if ok and save(cell) then return true end
    cell.data=old;return false
end
local function packet(data,name,uid)
    data.packets=data.packets or {};local a=data.packets[name] or {};data.packets[name]=a
    for _,v in pairs(a) do if v==uid then return end end;a[#a+1]=uid
end
local function notify(pid,msg) if logged(pid) then tes3mp.SendMessage(pid,"[Воскрешение] "..msg.."\n",false) end end
local function eachVisitor(cell,fn)
    -- All logged-in clients get the dynamic record before any spawn broadcast.
    -- A single engine container SET is addressed separately to each cell visitor.
    for pid,p in pairs(Players or {}) do
        if logged(pid) then
            local present=tes3mp.GetCell(pid)==cell.description
            for _,name in pairs(p.cellsLoaded or {}) do if name==cell.description then present=true end end
            if present then fn(pid) end
        end
    end
end
local function sendState(cell,uid,pid)
    if not cell.LoadObjectStates then return end
    cell:LoadObjectStates(authority(cell,pid),cell.data.objectData,{uid},true)
end
local function sendContainers(cell,uids)
    eachVisitor(cell,function(pid) cell:LoadContainers(pid,cell.data.objectData,uids) end)
end
local function ai(cell,uid,pid,follow)
    local action=enumerations.ai[follow and "FOLLOW" or "CANCEL"]
    logicHandler.SetAIForActor(cell,uid,action,follow and pid or nil,nil,nil,nil,nil,0,0,false)
end
local function publish(only)
    revision=revision%8388607+1
    local slots={};for _,entry in pairs(live) do slots[#slots+1]=entry end
    table.sort(slots,function(a,b)return a.token<b.token end)
    local function send(pid)
        tes3mp.ClearClientGlobals()
        local function g(n,v) tes3mp.AddClientGlobalInteger("btw_r73_"..n,v,1) end
        g("epoch",epoch);g("rev",revision);g("self",pid);g("count",#slots)
        g("probe",pending[pid] and pending[pid].token or 0)
        --[=[ BTWAshRemains synchronization disabled.
        local ashes=pending[pid] and pending[pid].ashes or {}
        g("ac",#ashes)
        for i,a in ipairs(ashes) do
            local r,m=split(a.uid);local k="a"..i
            g(k.."rl",r%65536);g(k.."rh",math.floor(r/65536));g(k.."ml",m%65536);g(k.."mh",math.floor(m/65536))
            g(k.."ds",a.distance);g(k.."len",#a.id)
            for j=1,math.ceil(#a.id/3) do
                local offset=(j-1)*3
                g(k.."b"..j,(a.id:byte(offset+1)or 0)+(a.id:byte(offset+2)or 0)*256+(a.id:byte(offset+3)or 0)*65536)
            end
        end
        ]=]
        for i,e in ipairs(slots) do
            local r,m=split(e.uid);local cell,o=resolve(e)
            local d=type(o)=="table" and type(o.btwReanimate73)=="table" and o.btwReanimate73
            g(i.."t",e.token);g(i.."rl",r%65536);g(i.."rh",math.floor(r/65536))
            g(i.."ml",m%65536);g(i.."mh",math.floor(m/65536))
            g(i.."s",d and d.phase=="raising" and 1 or 2)
            g(i.."d",d and d.death or 38);g(i.."a",authority(cell or {},e.pid))
        end
        tes3mp.SendClientScriptGlobal(pid,false,false)
    end
    if only~=nil then if logged(only) then send(only) end
    else for pid in pairs(Players or {}) do if logged(pid) then send(pid) end end end
end
local function near(pid,o,cellName)
    local p=logged(pid);if not p or not o or not o.location then return false end
    local current=tes3mp.GetCell(pid);local c=LoadedCells[current];local target=LoadedCells[cellName]
    if current~=cellName and not(c and target and c.isExterior and target.isExterior) then return false end
    local l=o.location;local x,y,z=tes3mp.GetPosX(pid),tes3mp.GetPosY(pid),tes3mp.GetPosZ(pid)
    return type(l.posX)=="number" and type(l.posY)=="number" and type(l.posZ)=="number"
        and (x-l.posX)^2+(y-l.posY)^2+(z-l.posZ)^2<=M.RANGE^2
end
local function locate(pid,uid)
    local p=logged(pid);if not p then return end
    for name,cell in pairs(LoadedCells or {}) do local o=object(cell,uid)
        if o and near(pid,o,name) then return cell,o end
    end
end
local function donor77(cell,uid,o)
    -- Already saved ash containers and their retired actors are historical.
    if o and o.btwAsh and (o.btwAsh.isAsh or o.btwAsh.phase=="converted" or o.btwAsh.phase=="deleted") then return nil end
    return o
end
local function corpseIdentity(pid,cell,o,uid)
    local source=donor77(cell,uid,o)
    return cell and eligible(pid) and source and type(source.refId)=="string" and #source.refId<=192
        and not source.refId:lower():find("_btw_reanimate73",1,true)
        and not o.cellChangeTo and not o.btwReanimate73 and not o.btwReanimateSource73
        and not o.summon and not o.isPlayer and o.playerName==nil and o.pid==nil and source.refId:lower()~="player"
        and near(pid,o,cell.description)
end
local function corpseValid(pid,cell,o,uid)
    return dead(o) and corpseIdentity(pid,cell,o,uid)
end
--[=[ The old ash candidate scan is kept for reference.
local function ashSource77(cell,uid)
    return Ash77.ReanimateSource77(cell,uid)
end
local function ashes77(pid)
    local list={}
    for name,c in pairs(LoadedCells or {}) do
        for uid,o in pairs(c.data and c.data.objectData or {}) do
            local r,m=split(uid)
            if r and ashSource77(c,uid) and corpseValid(pid,c,o,uid) then
                local l=o.location
                local d=(tes3mp.GetPosX(pid)-l.posX)^2+(tes3mp.GetPosY(pid)-l.posY)^2+(tes3mp.GetPosZ(pid)-l.posZ)^2
                list[#list+1]={uid=uid,id=ashSource77(c,uid).refId,distance=math.floor(d)}
            end
        end
    end
    table.sort(list,function(a,b) if a.distance==b.distance then return a.uid<b.uid end;return a.distance<b.distance end)
    while #list>16 do table.remove(list) end
    return list
end
]=]
local function reserveIndex()
    local w=WorldInstance;local n=w and w.coreVariables and w.coreVariables.currentMpNum
    if type(n)~="number" or n<0 or n>=2147483646 then return end
    local core=copy(w.coreVariables);core.currentMpNum=n+1
    if jsonInterface.quicksave("world/"..(w.coreVariablesFile or "coreVariables.json"),core)~=true then return end
    w.coreVariables=core;tes3mp.SetCurrentMpNum(n+1);return "0-"..(n+1)
end
local function prototype(o,flags)
    local store=RecordStores and RecordStores.npc
    if not store or type(store.data)~="table" or type(store.data.generatedRecords)~="table"
        or type(store.GenerateRecordId)~="function" or type(store.QuicksaveToDrive)~="function" then return end
    -- Persist one prototype per base record (original script also caches these).
    store.data.btwReanimateCache73=store.data.btwReanimateCache73 or {}
    local key=o.refId:lower();local id=store.data.btwReanimateCache73[key]
    if id and store.data.generatedRecords[id] then return id end
    local generated=store:GenerateRecordId();if type(generated)~="string" or generated=="" then return end
    id=generated.."_btw_reanimate73"
    local cleaned=flags-flags%8+flags%2 -- clear Essential(2) and Respawn(4), preserve Female(1), others
    store.data.generatedRecords[id]={baseId=o.refId,flags=cleaned,script="",faction="",
        aiFight=0,aiFlee=0,aiAlarm=0,aiServices=0,btwReanimate73=true,
        -- An empty array does NOT set hasInventory in TES3MP. Zero gold forces
        -- an explicit empty inventory override, preventing duplicated base gear.
        items={{id="gold_001",count=0}}}
    store.data.btwReanimateCache73[key]=id
    local ok,result=pcall(store.QuicksaveToDrive,store)
    if not ok or result==false then store.data.generatedRecords[id]=nil;store.data.btwReanimateCache73[key]=nil;return end
    return id
end
local function sendRecord(id)
    local store=RecordStores.npc
    for pid in pairs(Players or {}) do if logged(pid) then store:LoadGeneratedRecords(pid,store.data.generatedRecords,{id},false) end end
end
local function rollback(entry,reason)
    local cell,o=resolve(entry);local d=type(o)=="table" and type(o.btwReanimate73)=="table" and o.btwReanimate73
    if not d or d.phase~="raising" then return false end
    local sourceCell=cell
    if d.sourceCell and d.sourceCell~=cell.description then
        if not LoadedCells[d.sourceCell] and logicHandler.LoadCell then logicHandler.LoadCell(d.sourceCell) end
        sourceCell=LoadedCells[d.sourceCell];if not sourceCell then return false end
        if not mutate(sourceCell,function(data)
            local src=data.objectData[d.source];local claim=src and src.btwReanimateSource73
            if claim and claim.token==entry.token then src.state=claim.state;src.btwReanimateSource73=nil end
        end) then return false end
        sendState(sourceCell,d.source,entry.pid)
    end
    if not mutate(cell,function(data)
        local source=data.objectData[d.source]
        if source and source.btwReanimateSource73 and source.btwReanimateSource73.token==entry.token then
            source.state=source.btwReanimateSource73.state;source.btwReanimateSource73=nil
        end
        data.objectData[entry.uid]=nil
        for _,list in pairs(data.packets or {}) do
            for k,uid in pairs(list) do if uid==entry.uid then list[k]=nil end end
        end
    end) then return false end
    live[entry.uid]=nil
    if sourceCell==cell then sendState(cell,d.source,entry.pid) end
    -- if Ash77.ResumeReanimate77 then Ash77.ResumeReanimate77(sourceCell,d.source) end
    if cell.LoadObjectsDeleted then cell:LoadObjectsDeleted(authority(cell,entry.pid),{[entry.uid]=o},{entry.uid},true) end
    if cell.RemoveLinkToRecord then cell:RemoveLinkToRecord("npc",o.refId,entry.uid) end
    notify(entry.pid,reason or "Подъём отменён; исходный NPC и его вещи сохранены.");publish();return true
end
local function release(entry)
    if not LoadedCells[entry.cell] and logicHandler.LoadCell then logicHandler.LoadCell(entry.cell) end
    local cell,o=resolve(entry,true);if not cell then return false end;local d=type(o)=="table" and type(o.btwReanimate73)=="table" and o.btwReanimate73
    if not d then live[entry.uid]=nil;publish();return true end
    if d.phase=="raising" then return rollback(entry) end
    if d.phase~="active" then live[entry.uid]=nil;publish();return true end
    if not mutate(cell,function(data)
        local a=data.objectData[entry.uid];a.btwReanimate73.phase="expired";a.summon=nil
        a.stats=a.stats or {};a.stats.healthCurrent=0;a.deathState=38
        packet(data,"death",entry.uid)
    end) then return false end
    live[entry.uid]=nil
    for pid,p in pairs(Players or {}) do if p.summons then p.summons[entry.uid]=nil;if refreshCombat then refreshCombat(pid) end end end
    if logged(authority(cell,entry.pid)) then
        cell:LoadActorDeath(authority(cell,entry.pid),cell.data.objectData,{entry.uid})
        cell:RequestContainers(authority(cell,entry.pid),{entry.uid})
    end
    publish();return true
end
local function begin(pid,q,cell,source)
    local donor=donor77(cell,q.uid,source)
    if not corpseValid(pid,cell,source,q.uid) or not donor or type(donor.inventory)~="table" then return false end
    local count=0;for _ in pairs(live) do count=count+1 end;if count>=M.MAX_ACTORS then return false end
    local id=prototype(donor,q.flags);if not id then return false end
    local uid=reserveIndex();if not uid then return false end
    local p=eligible(pid);local duration=M.Duration(levelOf(pid,3,26))
    local token=q.token;local entry={uid=uid,cell=cell.description,pid=pid,account=p.accountName,token=token,deadline=os.time()+12}
    if not mutate(cell,function(data)
        local original=data.objectData[q.uid]
        original.btwReanimateSource73={token=token,uid=uid,state=original.state~=false}
        original.state=false;packet(data,"state",q.uid)
        data.objectData[uid]={refId=id,originalRefId=donor.refId,location=copy(original.location),inventory={},equipment={},
            btwReanimate73={phase="raising",token=token,owner=p.accountName,source=q.uid,sourceCell=cell.description,
                death=tonumber(donor.deathState) or 38,duration=duration,deadline=os.time()+12}}
        packet(data,"spawn",uid);packet(data,"container",uid);packet(data,"equipment",uid)
    end) then return false end
    pending[pid]=nil;live[uid]=entry
    cell:AddLinkToRecord("npc",id,uid)
    sendRecord(id);sendState(cell,q.uid,pid)
    cell:LoadObjectsSpawned(authority(cell,pid),cell.data.objectData,{uid},true)
    ai(cell,uid,pid,false);publish();return true
end
local function finishProbe(pid,q,cell,o)
    if not corpseValid(pid,cell,o,q.uid) then return false end
    local donor=donor77(cell,q.uid,o)
    if type(donor.inventory)~="table" then
        if not q.requested then q.requested=true;cell:RequestContainers(authority(cell,pid),{q.uid}) end
        return true
    end
    if type(donor.equipment)~="table" then
        -- ActorList REQUEST returns identities only in 0.8.1. An NPC that
        -- never changed gear can have a complete inventory but no slot state.
        if not q.inventoryReadyAt then q.inventoryReadyAt=os.time() end
        if os.time()-q.inventoryReadyAt<2 then return true end
    end
    if begin(pid,q,cell,o) then return true end
    pending[pid]=nil;publish(pid)
    notify(pid,"Не удалось сохранить подъём. Вещи NPC сохранены.")
    return false
end
function M.Cast(pid)
    local p=eligible(pid);if not p then return false,"Нужно изучить Воскрешение мёртвых и выбрать класс Колдуна." end
    if pending[pid] then return false,"Поиск NPC уже выполняется." end
    for _,e in pairs(live) do local c=LoadedCells[e.cell];local o=object(c,e.uid)
        if e.pid==pid and o and type(o.btwReanimate73)=="table" and o.btwReanimate73.phase=="raising" then return false,"NPC ещё поднимается." end
    end
    pending[pid]={player=p,account=p.accountName,token=nextToken(),deadline=os.time()+12}
    publish(pid);return true,"Поиск ближайшего погибшего NPC..."
end
local function report(pid,cmd)
    if type(cmd)~="table" or cmd[1]~="btwreanimate73" or #cmd<4 or uint(cmd[2],8388607)~=epoch then return false end
    local token=uint(cmd[3],8388607);if not token then return false end
    if cmd[4]=="probe" and #cmd==7 then
        local q=pending[pid];local p=eligible(pid)
        if not q or not p or q.player~=p or q.account~=p.accountName or token~=q.token or os.time()>q.deadline then return false end
        local r,m,flags=uint(cmd[5],4294967295),uint(cmd[6],4294967295),uint(cmd[7],255)
        if not r or not m or not flags then return false end
        if r+m==0 then
            q.empty=(q.empty or 0)+1
            if q.empty>=3 and not q.uid then pending[pid]=nil;publish(pid);notify(pid,"Рядом нет подходящего погибшего NPC.") end
            return true
        end
        local uid=string.format("%.0f-%.0f",r,m);local cell,o=locate(pid,uid)
        if q.uid and q.uid~=uid then return false end
        if not corpseIdentity(pid,cell,o,uid) then pending[pid]=nil;publish(pid);return false end
        q.uid,q.flags,q.cell=uid,flags,cell.description
        -- Death and the book-cast activation can arrive on different frames.
        -- Keep the identified nearby NPC until the server receives its death.
        return finishProbe(pid,q,cell,o)
    elseif cmd[4]=="born" and #cmd==6 then
        local r,m=uint(cmd[5],4294967295),uint(cmd[6],4294967295);if not r or not m then return false end
        local uid=string.format("%.0f-%.0f",r,m);local e=live[uid]
        local cell=e and LoadedCells[e.cell];local o=object(cell,uid);local d=type(o)=="table" and type(o.btwReanimate73)=="table" and o.btwReanimate73
        local p=e and eligible(e.pid)
        if not e or e.token~=token or not d or d.phase~="raising" or not p or p.accountName~=e.account
            or pid~=authority(cell,e.pid) or type(d.deadline)~="number" or type(d.duration)~="number" or os.time()>d.deadline then return false end
        if d.sourceCell and d.sourceCell~=cell.description then rollback(e);return false end
        local source=object(cell,d.source);local claim=source and source.btwReanimateSource73
        if not claim or claim.token~=token or type(source.inventory)~="table" then return false end
        if not mutate(cell,function(data)
            local a=data.objectData[uid];local src=data.objectData[d.source]
            -- Single-cell durable commit: exactly one copy of the actual loot.
            a.inventory=copy(src.inventory);a.equipment={}
            for slot,item in pairs(src.equipment or {}) do
                local id=type(item)=="table" and item.refId
                if id then for _,stack in pairs(src.inventory) do
                    if type(stack)=="table" and type(stack.refId)=="string" and stack.refId:lower()==id:lower() and (tonumber(stack.count)or 0)>0 then a.equipment[slot]=copy(item);break end
                end end
            end
            src.inventory={};src.equipment={}
            a.btwReanimate73.phase="active";a.btwReanimate73.expires=os.time()+d.duration
            -- Ownership metadata for existing orders/buffs. Packet wrapper below
            -- omits native summon state, so expiry leaves a lootable corpse.
            a.summon={summoner={playerName=e.account},duration=315360000,startTime=os.time(),effectId=107,spellId="btw_cast_3_26"}
            packet(data,"container",d.source);packet(data,"container",uid);packet(data,"equipment",uid)
        end) then return false end
        e.expires=os.time()+d.duration;e.deadline=nil
        p.summons=p.summons or {};p.summons[uid]=o.refId
        sendContainers(cell,{d.source,uid})
        eachVisitor(cell,function(v) cell:LoadActorEquipment(v,cell.data.objectData,{uid}) end)
        if applyBuffs then applyBuffs(e.pid) end
        if refreshCombat then refreshCombat(e.pid) end
        ai(cell,uid,e.pid,true);publish()
        notify(e.pid,"NPC поднят на "..d.duration.." с.; усиления и управление приспешниками включены.")
        return true
    end
    return false
end
function M.GetDiagnostics()
    return {errors=diagnostics.errors,lastError=diagnostics.lastError}
end
function M.Report(pid,cmd)
    local ok,result=pcall(report,pid,cmd)
    if ok then return result end
    diagnostics.errors=diagnostics.errors+1;diagnostics.lastError=tostring(result):sub(1,512)
    pending[pid]=nil
    for _,e in pairs(live)do
        if e.pid==pid then local c,o=resolve(e);local d=type(o)=="table" and type(o.btwReanimate73)=="table" and o.btwReanimate73
            if type(d)=="table" and d.phase=="raising" then pcall(rollback,e)end
        end
    end
    pcall(notify,pid,"Подъём не завершён: данные NPC сохранены; повторите попытку.")
    return false
end
local function repair(entry,cell,o)
    local d=type(o)=="table" and o.btwReanimate73;local p=eligible(entry.pid)
    if not p or p.accountName~=entry.account or type(d)~="table" or d.phase~="active"
        or d.owner~=entry.account or d.token~=entry.token then return false end
    local owner=type(o.summon)=="table" and o.summon.summoner
    local changed=type(owner)~="table" or owner.playerName~=entry.account or owner.pid~=nil
    p.summons=p.summons or {}
    if p.summons[entry.uid]~=o.refId then p.summons[entry.uid]=o.refId;changed=true end
    for pid,q in pairs(Players or {})do if pid~=entry.pid and q.summons and q.summons[entry.uid]then q.summons[entry.uid]=nil;changed=true end end
    local a=authority(cell,entry.pid)
    if changed or entry.followCell~=cell.description or entry.followAuthority~=a then
        o.summon={summoner={playerName=entry.account},duration=315360000,startTime=os.time(),effectId=107,spellId="btw_cast_3_26"}
        ai(cell,entry.uid,entry.pid,true)
        entry.followCell=cell.description;entry.followAuthority=a
    end
    return true
end
function M.Poll()
    local now=os.time();local changed=false
    for pid,q in pairs(pending) do
        if not eligible(pid) or logged(pid)~=q.player then pending[pid]=nil;changed=true
        elseif now>q.deadline then
            pending[pid]=nil;changed=true
            notify(pid,q.uid and "Не получены данные о смерти или вещах NPC. Повторите заклинание." or "Рядом нет подходящего погибшего NPC.")
        elseif q.cell then
            local cell=LoadedCells[q.cell]
            finishProbe(pid,q,cell,object(cell,q.uid))
        end
    end
    for _,e in pairs(live) do
        local c,o=resolve(e);local d=type(o)=="table" and type(o.btwReanimate73)=="table" and o.btwReanimate73
        local p=eligible(e.pid)
        if not c and (not p or now>=(e.expires or e.deadline or now+1)) then release(e)
        elseif c and (not d or not p or p.accountName~=e.account or d.phase=="raising" and ((type(d.deadline)~="number" or now>d.deadline) or dead(o) or d.sourceCell and d.sourceCell~=c.description)
            or d.phase=="active" and ((type(d.expires)~="number" or now>=d.expires) or dead(o))) then release(e)
        elseif c then repair(e,c,o);local a=authority(c,e.pid);if e.authority~=a then e.authority=a;changed=true end end
    end
    if changed then publish() end
end
function M.Recover(cell)
    if not cell or not cell.data or not cell.data.objectData then return end
    for uid,o in pairs(cell.data.objectData) do
        local d=o.btwReanimate73
        if type(d)=="table" and split(uid) and (d.phase=="raising" or d.phase=="active") and not live[uid] then
            local pid;for id,p in pairs(Players or {}) do if logged(id) and p.accountName==d.owner then pid=id end end
            local e={uid=uid,cell=cell.description,pid=pid,account=d.owner,token=type(d.token)=="number" and d.token>=1 and d.token<=8388607 and d.token%1==0 and d.token or nextToken(),deadline=d.deadline,expires=d.expires}
            local count=0;for _ in pairs(live) do count=count+1 end
            if count>=M.MAX_ACTORS then release(e) else live[uid]=e end
            serial=math.max(serial,e.token)
            if not live[uid] or d.phase=="raising" or not pid or d.token~=e.token or type(d.expires)~="number" or os.time()>=d.expires then release(e)
            else repair(e,cell,o)
                if applyBuffs then applyBuffs(pid) end;if refreshCombat then refreshCombat(pid) end
            end
        end
    end
    publish()
end
local function protected(name,objects)
    local cell=LoadedCells and LoadedCells[name]
    for uid,o in pairs(objects or {}) do
        uid=type(uid)=="string" and uid or type(o)=="table" and o.uniqueIndex or nil
        local a=uid and object(cell,uid);local d=a and a.btwReanimate73
        if a and (a.btwReanimateSource73 or d and (d.phase=="raising" or d.phase=="active")) then return true end
    end
    return false
end
function M.WrapCellClass(class)
    if class.btwReanimate73Wrapped or type(class.LoadInitialCellData)~="function" then return end
    class.btwReanimate73Wrapped=true
    local original=class.LoadInitialCellData
    class.LoadInitialCellData=function(cell,pid)
        -- Recover BEFORE CoreScripts tests summon.summoner online / sends
        -- spawn+inventory+death. A post-load death alone cannot create a corpse
        -- that was skipped because its owner was offline after a crash.
        M.Recover(cell)
        return original(cell,pid)
    end
    if type(class.MoveObjectData)=="function" then
        local move=class.MoveObjectData
        class.MoveObjectData=function(cell,uid,destination)
            local result=move(cell,uid,destination)
            local e=live[uid];local o=destination and object(destination,uid)
            if e and o then e.cell=destination.description;repair(e,destination,o)end
            return result
        end
    end
end

function M.Install(current,levels,buffs,combat)
    if installed then return M end;installed=true
    classOf,levelOf,applyBuffs,refreshCombat=current,levels,buffs,combat
    -- NPC flags are supported natively but omitted by CoreScripts 0.8.1 builder.
    local builder=packetBuilder or require("packetBuilder")
    local oldNpc=builder.AddNpcRecord
    builder.AddNpcRecord=function(id,r)
        if r.btwReanimate73 then
            -- Older persisted prototypes used the container key. The native
            -- record builder requires a string ID, even for a zero-count item.
            local placeholder=r.items and r.items[1]
            if placeholder and placeholder.id==nil and placeholder.refId=="gold_001" and placeholder.count==0 then
                placeholder.id=placeholder.refId
                placeholder.refId=nil
            end
            tes3mp.SetRecordFlags(r.flags)
        end
        return oldNpc(id,r)
    end
    local oldSpawn=builder.AddObjectSpawn
    builder.AddObjectSpawn=function(uid,o)
        if not o.btwReanimate73 then return oldSpawn(uid,o) end
        local safe=copy(o);safe.summon=nil;return oldSpawn(uid,safe)
    end
    customEventHooks.registerHandler("OnServerPostInit",function()M.WrapCellClass(require("cell.base"))end)
    customCommandHooks.registerCommand("btwreanimate73",function(pid,cmd) M.Report(pid,cmd) end)
    customEventHooks.registerHandler("OnPlayerAuthentified",function(_,pid)
        disconnected[pid]=nil
        for _,c in pairs(LoadedCells or {}) do M.Recover(c) end;publish(pid)
    end)
    customEventHooks.registerHandler("OnCellLoad",function(_,pid,name) M.Recover(LoadedCells[name]) end)
    customEventHooks.registerHandler("OnActorCellChange",function(status)if not status or status.validDefaultHandler~=false then M.Poll()end end)
    customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid)
        disconnected[pid]=Players[pid];pending[pid]=nil
        for _,e in pairs(live) do if e.pid==pid then release(e) end end;publish()
    end)
    for _,event in ipairs({"OnContainer","OnObjectActivate","OnObjectDelete"}) do
        customEventHooks.registerValidator(event,function(status,pid,name,objects)
            if status.validDefaultHandler==false then return end
            if protected(name,objects) then return customEventHooks.makeEventStatus(false,false) end
        end)
    end
    -- A single reusable timer handles every lease, including during UI closure.
    _G.BTWReanimate73Timer=function()
        local ok,err=pcall(M.Poll)
        if not ok and tes3mp.LogMessage then tes3mp.LogMessage(3,"[Reanimate73] "..tostring(err):sub(1,256)) end
        if type(timer)=='number' and timer>=0 then tes3mp.RestartTimer(timer,500)end
    end
    timer=tes3mp.CreateTimerEx("BTWReanimate73Timer",500,"")
    if type(timer)=='number' and timer>=0 then tes3mp.StartTimer(timer) end
    return M
end
return M
