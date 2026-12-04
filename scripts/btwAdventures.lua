-- Event-driven authored quests for TES3MP 0.8.1. No input or frame polling.
local catalog=require("custom.btwAdventureCatalog")
local store=require("custom.btwAdventureStore")
local M={catalog=catalog,sessions={},byId={},hiddenByCell={},givers={},chainQuests={},documentIds={}}
local options={maxActive=8,guiBase=640000,guiSpan=4096,commandsPerSecond=6,requireDLL=true,npcTTL=180000,npcRadius=512,documentCooldown=60000}
M.options=options
local serial=0
local function lower(s)return type(s)=="string"and(s:gsub("[A-Z]",string.lower))or""end
local function copy(a)
    if type(a)~="table"then return a end
    local b={};for k,v in pairs(a)do b[k]=copy(v)end;return b
end
local function player(pid)
    local p=Players and Players[pid]
    return p and p.IsLoggedIn and p:IsLoggedIn()and p or nil
end
local function state(p)
    local c=p.data.customVariables or{}
    local s=c.btwAdventures
    if s==nil then return{version=1,generation=0,quests={},choices={}}end
    if type(s)~="table"or s.version~=1 or type(s.quests)~="table"or type(s.generation)~="number"
        or s.generation<0 or s.generation~=math.floor(s.generation)
        or(s.choices~=nil and type(s.choices)~="table")then return{blocked=true,quests={},generation=-1}end
    return s
end
local function cell(pid)
    return lower(tes3mp.GetCell(pid))
end
local function finite(n)return type(n)=="number"and n==n and n~=math.huge and n~=-math.huge end
local function within(pid,position,radius)
    if type(position)~="table"then return false end
    local x,y,z=tes3mp.GetPosX(pid),tes3mp.GetPosY(pid),tes3mp.GetPosZ(pid)
    if not finite(x)or not finite(y)or not finite(z)or not finite(position[1])or not finite(position[2])or not finite(position[3])then return false end
    return(x-position[1])^2+(y-position[2])^2+(z-position[3])^2<=radius^2
end
local function near(pid,point)
    if not point then return false end
    if point.area and catalog.areas[point.area]and catalog.areas[point.area].cells[cell(pid)]then return true end
    if cell(pid)~=lower(point.cell)then return false end
    if not point.radius or point.radius<=0 then return true end
    return within(pid,point.position,point.radius)
end
local function listed(list,index)
    for k,v in pairs(list or{})do if v==index or(k==index and v==true)then return true end end
    return false
end
local gates
local function instance(pid,giver,index)
    if not giver or type(giver.uniqueIndex)~="string"or index~=giver.uniqueIndex then return false end
    if not gates(Players[pid],giver)then return false end
    local point=giver.point
    if not point or cell(pid)~=lower(point.cell)then return false end
    local loaded=LoadedCells and LoadedCells[point.cell]
    if not loaded then
        -- LoadedCells keys preserve native case, while GetCell may not.
        for name,c in pairs(LoadedCells or{})do if lower(name)==lower(point.cell)then loaded=c;break end end
    end
    if not loaded or not loaded.data then return false end
    local data=loaded.data;local object=data.objectData and data.objectData[index]
    if listed(data.packets and data.packets.delete,index)then return false end
    if object then
        if lower(object.refId)~=lower(giver.id)or object.summon or object.deleted or object.disabled
            or object.state==false or object.state==0 or(object.deathState~=nil and object.deathState~=0)then return false end
    end
    local position=point.position
    if object and type(object.location)=="table"then
        local l=object.location
        position={l.posX or l[1],l.posY or l[2],l.posZ or l[3]}
    end
    -- Read the current cell's actor snapshot only on dialogue/GUI actions.
    -- No SaveActorPositions, disk write, frame loop or client-provided position.
    if tes3mp.ReadCellActorList and tes3mp.GetActorListSize and tes3mp.GetActorRefNum
        and tes3mp.GetActorMpNum and tes3mp.DoesActorHavePosition
        and tes3mp.GetActorPosX and tes3mp.GetActorPosY and tes3mp.GetActorPosZ then
        local ok,result=pcall(function()
            tes3mp.ReadCellActorList(point.cell)
            local size=tes3mp.GetActorListSize()
            if not finite(size)or size<0 or size>8192 or size~=math.floor(size)then return false end
            for i=0,size-1 do
                local key=tostring(tes3mp.GetActorRefNum(i)).."-"..tostring(tes3mp.GetActorMpNum(i))
                if key==index and tes3mp.DoesActorHavePosition(i)then
                    position={tes3mp.GetActorPosX(i),tes3mp.GetActorPosY(i),tes3mp.GetActorPosZ(i)};return true
                end
            end
            return true
        end)
        if not ok or not result then return false end
    end
    return within(pid,position,math.min(point.radius or options.npcRadius,768))
end
local function permits(point,id)
    if lower(point and(point.giverId or point.contactId))==id then return true end
    for _,alias in pairs(point and point.aliases or{})do if lower(alias)==id then return true end end
    for _,alias in pairs(point and point.giverIds or{})do if lower(alias)==id then return true end end
    return false
end
local function context(pid,s,point)
    local n=s and s.npc
    if not n or not permits(point,n.id)then return false end
    local now=tes3mp.GetMillisecondsSinceServerStart()
    if now<n.stamp or now-n.stamp>options.npcTTL or n.owner~=s.owner then s.npc=nil;return false end
    if not instance(pid,M.givers[n.id],n.uniqueIndex)then s.npc=nil;return false end
    return true
end
local function journalIndex(p,id)
    local best=0 -- GetJournalIndex's native value before a quest starts.
    for _,entry in ipairs(p.data.journal or{})do
        if lower(entry.quest)==lower(id)and finite(entry.index)then
            -- SetJournalIndex can intentionally move a quest backwards. Older
            -- successful entries must not override a later reset/failure.
            if entry.type==enumerations.journal.INDEX then best=entry.index
            elseif entry.index>best then best=entry.index end
        end
    end
    return best
end
gates=function(p,q)
    if not p then return false end
    for _,gate in ipairs(q.gates or{})do
        local index=journalIndex(p,gate.journal)
        if gate.indices then
            local allowed=gate.indices[index]==true
            for _,v in ipairs(gate.indices)do if v==index then allowed=true end end
            if not allowed then return false end
        end
        if index<(gate.min or 0)or(gate.max~=nil and index>gate.max)then return false end
    end
    return true
end
local function plain(item)
    return type(item)=="table"and(item.soul==nil or item.soul=="")and type(item.count)=="number"
        and item.count>=1 and item.count<=2147483647 and item.count==math.floor(item.count)
end
local function count(inventory,id)
    local total=0
    for _,v in pairs(inventory or{})do if plain(v)and lower(v.refId)==lower(id)then total=total+v.count end end
    return total
end
local function has(inventory,items)
    for id,n in pairs(items or{})do if count(inventory,id)<n then return false end end
    return true
end
local function consume(inventory,items)
    for id,n in pairs(items or{})do
        for _,v in pairs(inventory)do
            if n>0 and plain(v)and lower(v.refId)==lower(id)then local take=math.min(n,v.count);v.count=v.count-take;n=n-take end
        end
        assert(n==0,"inventory changed during a serialized quest transaction")
    end
    local out={};for _,v in pairs(inventory)do if v.count and v.count>0 then out[#out+1]=v end end
    return out
end
local function add(inventory,id,n)
    for _,v in pairs(inventory)do if plain(v)and lower(v.refId)==lower(id)and(v.charge==nil or v.charge==-1)then
        if v.count+n>2147483647 then error("inventory count overflow")end
        v.count=v.count+n;return
    end end
    inventory[#inventory+1]={refId=id,count=n,charge=-1,enchantmentCharge=-1,soul=""}
end
local function tell(pid,s)tes3mp.SendMessage(pid,"[BTW] "..s.."\n",false)end
local function available(p,q,hidden)
    local s=state(p)
    if s.quests[q.id]then return false end
    if not gates(p,q)then return false end
    if q.prerequisite and(not s.quests[q.prerequisite]or s.quests[q.prerequisite].status~="complete")then return false end
    return not q.hidden or hidden==true
end
local function activeCount(s)local n=0;for _,v in pairs(s.quests)do if v.status=="active"then n=n+1 end end;return n end
local function journal(data,q,index)
    data.journal=data.journal or{}
    -- Only this module owns its journal. Keep one ordered native entry per
    -- reached stage; duplicate requests cannot append the same stage again.
    for _,v in ipairs(data.journal)do if lower(v.quest)==q.id and v.index==index then return end end
    data.journal[#data.journal+1]={type=enumerations.journal.ENTRY,quest=q.id,index=index,actorRefId="player"}
end
local function commit(p,candidate)
    local session=M.sessions[p.pid]
    local now=tes3mp.GetMillisecondsSinceServerStart()
    if session then
        if not session.writeStamp or now<session.writeStamp or now-session.writeStamp>=1000 then session.writeStamp=now;session.writes=0 end
        if session.writes>=8 then tell(p.pid,"Повторите действие через секунду.");return false end
        session.writes=session.writes+1
    end
    local s=candidate.customVariables.btwAdventures
    local inventoryChanged=not require("custom.btwQuestStore").same(p.data.inventory or{},candidate.inventory)
    local oldJournalCount=#(p.data.journal or{})
    s.version=1;s.catalog=catalog.digest;s.generation=state(p).generation+1
    local ok,reason=store.commit(p,candidate)
    if not ok then
        tell(p.pid,"Не удалось сохранить задание. Изменения не подтверждены.")
        return false
    end
    p.data.inventory=candidate.inventory;p.data.journal=candidate.journal
    p.data.customVariables=p.data.customVariables or{}
    p.data.customVariables.btwAdventures=s
    if inventoryChanged and p.LoadInventory then p:LoadInventory()end
    if #candidate.journal>oldJournalCount then
        tes3mp.ClearJournalChanges(p.pid)
        for i=oldJournalCount+1,#candidate.journal do
            local entry=candidate.journal[i]
            tes3mp.AddJournalEntry(p.pid,entry.quest,entry.index,entry.actorRefId or"player")
        end
        tes3mp.SendJournalChanges(p.pid,false,false)
    end
    return true
end
local function candidate(p)
    local c=copy(p.data);c.inventory=c.inventory or{};c.customVariables=c.customVariables or{}
    c.customVariables.btwAdventures=copy(state(p));c.customVariables.btwAdventures.choices=c.customVariables.btwAdventures.choices or{}
    return c,c.customVariables.btwAdventures
end
local function teach(pid,p,s,handshake)
    if not catalog.topic or s.taughtHandshake==handshake then return end
    if tes3mp.ClearTopicChanges and tes3mp.AddTopic and tes3mp.SendTopicChanges then
        tes3mp.ClearTopicChanges(pid);tes3mp.AddTopic(pid,catalog.topic);tes3mp.SendTopicChanges(pid)
        s.taughtHandshake=handshake
    end
end
local function ready(pid)
    local p=player(pid);if not p then return nil end
    if p.hasAccount==false then return nil end
    if state(p).blocked then tell(pid,"Состояние новых заданий повреждено; требуется восстановление серверной записи.");return nil end
    local s=M.sessions[pid]
    if not s or s.owner~=p then s={owner=p,rate=0,stamp=0};M.sessions[pid]=s end
    local saved=state(p)
    if s.validGeneration~=saved.generation then
        local active={}
        for id,v in pairs(saved.quests)do
            local q=M.byId[id]
            if type(v)~="table"or(v.status~="active"and v.status~="complete")or type(v.step)~="number"
                or v.step~=math.floor(v.step)or v.step<1 or(q and v.step>#q.steps+1)
                or type(v.kills)~="number"or v.kills<0 or v.kills>32
                or type(v.seen)~="table"or type(v.choices)~="table"then
                tell(pid,"Состояние поручения повреждено; требуется восстановление серверной записи.");return nil
            end
            if v.status=="active"then active[#active+1]=id end
        end
        s.active=active
        s.validGeneration=saved.generation
    end
    for key,value in pairs(saved.choices or{})do
        if type(key)~="string"or(value~=1 and value~=2)then tell(pid,"Состояние решений повреждено; требуется восстановление серверной записи.");return nil end
    end
    local handshake=true
    if options.requireDLL then
        local t=BTWQuest and BTWQuest.sessions[pid]
        if not t or t.owner~=p or not t.ready then tell(pid,"Дождитесь подключения квестового модуля.");return nil end
        handshake=t.nonce or t
    end
    teach(pid,p,s,handshake)
    return p,s
end
local function accept(pid,id,hidden)
    local p,session=ready(pid);local q=M.byId[id];if not p or not q then return false end
    local s=state(p)
    if not available(p,q,hidden)or activeCount(s)>=options.maxActive then return false end
    if not hidden and not context(pid,session,q.board)then tell(pid,"Обсудите поручение с его заказчиком.");return false end
    if hidden and(not near(pid,q.discovery)or not has(p.data.inventory,q.discoverItems))then return false end
    local c,cs=candidate(p);cs.quests[id]={status="active",step=1,kills=0,seen={},choices={}}
    for rid,n in pairs(q.grant or{})do add(c.inventory,rid,n)end
    journal(c,q,10)
    if commit(p,c)then tell(pid,"Начато: "..q.title);return true end
    return false
end
local function advance(pid,id,choice,automatic)
    local p,session=ready(pid);local q=M.byId[id];if not p or not q then return false end
    local v=state(p).quests[id];if not v or v.status~="active"then return false end
    local step=q.steps[v.step];local point=step.point
    if step.kind~="visit"and(automatic or not context(pid,session,point))then return false end
    if step.kind=="visit"then
        if not near(pid,point)then return false end
    elseif step.kind=="report"then
        -- The verified NPC conversation, including permitted delegates,
        -- identifies the report location more precisely than a town area.
    elseif step.kind=="handin"then
        if automatic or not has(p.data.inventory,step.items)then return false end
    elseif step.kind=="possess"then
        if not has(p.data.inventory,step.items)then return false end
    elseif step.kind=="hunt"then
        if automatic then return false end
        if v.kills<step.count and not has(p.data.inventory,step.alternative)then return false end
    elseif step.kind=="choice"then
        if automatic or not step.options[choice or 0]then return false end
    else return false end
    local c,cs=candidate(p);local cv=cs.quests[id]
    if step.kind=="handin"then c.inventory=consume(c.inventory,step.items)end
    if step.kind=="hunt"and cv.kills<step.count then c.inventory=consume(c.inventory,step.alternative)end
    if step.kind=="choice"then
        cv.choices[cv.step]=choice
        if step.choiceKey then cs.choices[step.choiceKey]=choice end
    end
    cv.step=cv.step+1;cv.kills=0
    if cv.step>#q.steps then
        if cv.rewarded then return false end
        cv.status="complete";cv.rewarded=true
        for rid,n in pairs(q.reward)do add(c.inventory,rid,n)end
        if q.branchReward then
            local branch=q.branchReward.rewards[cs.choices[q.branchReward.key]or 0]
            if branch then for rid,n in pairs(branch)do add(c.inventory,rid,n)end end
        end
        local endingChoice=step.kind=="choice"and choice or(q.branchText and cs.choices[q.branchText.key])
        journal(c,q,endingChoice and(100+endingChoice*10)or 100)
    else journal(c,q,cv.step*10)end
    if commit(p,c)then
        local ending=q.ending
        if step.kind=="choice"and q.choiceEndings then ending=q.choiceEndings[choice]end
        if step.kind~="choice"and q.branchText then
            local endingChoice=cs.choices[q.branchText.key]
            if endingChoice then ending=q.choiceEndings and q.choiceEndings[endingChoice]or(ending.." "..q.branchText.texts[endingChoice])end
        end
        if step.kind=="choice"and step.outcomes then tell(pid,step.outcomes[choice])end
        tell(pid,cv.status=="complete"and("Завершено: "..q.title..". "..ending)or("Новая цель: "..q.steps[cv.step].text))
        return true
    end
    return false
end
function M.recoverDocuments(pid,id)
    local p,session=ready(pid);local q=M.byId[id]
    if not p or not q or q.kind~="deep"or not M.chainQuests[q.chain]then return false end
    local saved=state(p);local v=saved.quests[id]
    if not v or v.status~="active"then return false end
    if not context(pid,session,q.board)and not context(pid,session,q.steps[v.step].point)then return false end
    local earned,used={},{}
    -- Reconstruct entitlement from authoritative quest receipts, not from any
    -- client count, text, menu payload or arbitrary inventory item list.
    for _,chapter in ipairs(M.chainQuests[q.chain])do
        local receipt=saved.quests[chapter.id]
        if receipt and(receipt.status=="active"or receipt.status=="complete")then
            for rid,n in pairs(chapter.grant or{})do
                local doc=M.documentIds[lower(rid)]
                if doc then earned[doc]=(earned[doc]or 0)+n end
            end
            for i,step in ipairs(chapter.steps)do
                if step.kind=="handin"and(receipt.status=="complete"or i<receipt.step)then
                    for rid,n in pairs(step.items or{})do
                        local doc=M.documentIds[lower(rid)]
                        if doc then used[doc]=(used[doc]or 0)+n end
                    end
                end
            end
        end
    end
    local missing,total={},0
    for rid,n in pairs(earned)do
        local needed=math.max(0,n-(used[rid]or 0)-count(p.data.inventory,rid))
        if needed>0 then missing[rid]=needed;total=total+needed end
    end
    if total==0 then tell(pid,"Копии у вас. Сданные документы повторно не выдаются.");return true end
    if total>18 then return false end
    local now=tes3mp.GetMillisecondsSinceServerStart();local last=session.documentsRestoredAt
    if last and now>=last and now-last<options.documentCooldown then
        tell(pid,"Следующие копии можно восстановить через минуту после предыдущей выдачи.");return false
    end
    local c=candidate(p)
    for rid,n in pairs(missing)do add(c.inventory,rid,n)end
    if not commit(p,c)then return false end
    session.documentsRestoredAt=now
    tell(pid,"Восстановлены личные копии документов: "..total..".")
    return true
end
local function discover(pid)
    local candidates=M.hiddenByCell[cell(pid)]
    if not candidates then return end
    local p=ready(pid);if not p then return end
    for _,q in ipairs(candidates)do
        if available(p,q,true)and has(p.data.inventory,q.discoverItems)then accept(pid,q.id,true)end
    end
end
local function gui(pid,title,entries,callback,npcMode)
    serial=serial+1;local id=options.guiBase+serial%options.guiSpan
    local p,s=ready(pid);if not p then return end
    s.menu={id=id,entries=entries,callback=callback,npcToken=npcMode and s.npc and s.npc.token}
    local names={};for _,entry in ipairs(entries)do names[#names+1]=entry.label end
    tes3mp.ListBox(pid,id,title,table.concat(names,"\n"))
end
local function locationText(point)
    if not point then return"Место не указано"end
    local area=point.area and catalog.areas[point.area]
    return(area and area.label.." — "or"")..(point.cell or"Место не указано")
end
local function contacts(point)
    local rows,seen={},{}
    local function include(id)
        id=lower(id)
        local giver=M.givers[id]
        if giver and not seen[id]then
            seen[id]=true;rows[#rows+1]=giver.name.." ("..locationText(giver.point)..")"
        end
    end
    include(point and(point.giverId or point.contactId))
    for _,id in ipairs(point and point.giverIds or{})do include(id)end
    for _,id in ipairs(point and point.aliases or{})do include(id)end
    if #rows==0 and point and point.contact then rows[1]=point.contact.." ("..locationText(point)..")"end
    return table.concat(rows,"\n")
end
local function details(pid,q,npcMode)
    local p,s=ready(pid);if not p then return end
    local v=state(p).quests[q.id];local step=v and v.status=="active"and q.steps[v.step]
    local expectedStep=step and v.step
    local function perform(choice)
        local current=state(p).quests[q.id]
        if not current or current.status~="active"or current.step~=expectedStep then tell(pid,"Цель изменилась. Откройте журнал заново.");return false end
        return advance(pid,q.id,choice)
    end
    local allowed=npcMode and context(pid,s,step and step.point or q.board)
    local canRecover=npcMode and step and q.kind=="deep"and(context(pid,s,q.board)or context(pid,s,step.point))
    local speaker=(allowed or canRecover)and s.npc and M.givers[s.npc.id]
    local message=(speaker and speaker.name..":\n\n"or"")..q.title.."\n\nЗаказчик:\n"..contacts(q.board)
        .."\n\n"..q.intro.."\n\n"..(step and step.text or q.summary)
    if step then
        local recipient=contacts(step.point)
        message=message.."\n\n"..(recipient~=""and("Адресат текущей цели:\n"..recipient)or("Место текущей цели: "..locationText(step.point)))
    end
    message=message.."\n\nНаграда: "..q.rewardText
    if q.branchText then
        local branch=q.branchText.texts[(state(p).choices or{})[q.branchText.key]or 0]
        if branch then message=message.."\n\n"..branch end
    end
    if q.branchReward and q.branchReward.texts then
        local rewardText=q.branchReward.texts[(state(p).choices or{})[q.branchReward.key]or 0]
        if rewardText then message=message.."\nДополнительная награда за принятое решение: "..rewardText end
    end
    if step and step.kind=="hunt"then message=message.."\nПодтверждённые цели: "..v.kills.."/"..step.count end
    local buttons,actions={},{}
    local function button(label,action)buttons[#buttons+1]=label;actions[#actions+1]=action end
    if not v and allowed then button("Принять",function()accept(pid,q.id,false)end)
    elseif step and allowed then
        if step.kind=="choice"then
            button(step.options[1],function()perform(1)end);button(step.options[2],function()perform(2)end)
        else button("Продолжить",function()if not perform()then tell(pid,"Условия цели пока не выполнены.")end end)end
    else
        message=message.."\n\n"..(v and"Для отчёта и передачи вещей поговорите с указанным NPC."or"Принять поручение можно в разговоре с его заказчиком.")
    end
    if canRecover then
        button("Восстановить копии",function()
            local current=state(p).quests[q.id]
            if not current or current.status~="active"or current.step~=expectedStep then tell(pid,"Цель изменилась. Откройте журнал заново.");return end
            if M.recoverDocuments(pid,q.id)then details(pid,q,true)end
        end)
    end
    button("Назад",function()if npcMode then M.npcBoard(pid)else M.board(pid,v~=nil)end end)
    serial=serial+1;local id=options.guiBase+serial%options.guiSpan
    s.menu={id=id,buttons=true,callback=function(n)if actions[n]then actions[n]()end end,count=#buttons,
        npcToken=npcMode and s.npc and s.npc.token}
    tes3mp.CustomMessageBox(pid,id,message,table.concat(buttons,";"))
end
function M.board(pid,mine)
    local p,s=ready(pid);if not p then return end
    -- Chat and the DLL journal button are always a preview, never an alternate
    -- way to accept a job or turn in supplies without speaking to the giver.
    s.npc=nil
    discover(pid)
    local entries={}
    for _,q in ipairs(catalog.quests)do
        local v=state(p).quests[q.id]
        if mine and v and v.status=="active"or not mine and available(p,q,false)and near(pid,q.board)then
            entries[#entries+1]={label=q.title,quest=q}
        end
    end
    if #entries==0 then tell(pid,mine and"Нет активных поручений."or"Здесь нет новых открытых поручений. Подойдите к отмеченному месту выдачи в поселении.");return end
    gui(pid,mine and"Мой журнал BTW"or"Местные поручения BTW",entries,function(n)details(pid,entries[n].quest,false)end,false)
end
local function budget(s)
    local now=tes3mp.GetMillisecondsSinceServerStart()
    if now<s.stamp or now-s.stamp>=1000 then s.stamp=now;s.rate=0 end
    s.rate=s.rate+1;return s.rate<=options.commandsPerSecond
end
function M.npcBoard(pid)
    local p,s=ready(pid);if not p or not s.npc then return false end
    local giver=M.givers[s.npc.id]
    if not giver or not context(pid,s,{giverId=giver.id})then return false end
    local entries={}
    for _,q in ipairs(catalog.quests)do
        local v=state(p).quests[q.id]
        local point=v and v.status=="active"and q.steps[v.step].point or q.board
        local issuerCanCopy=v and v.status=="active"and q.kind=="deep"and permits(q.board,s.npc.id)
        if(v and v.status=="active"or available(p,q,false))and(permits(point,s.npc.id)or issuerCanCopy)then
            entries[#entries+1]={label=(v and"[В работе] "or"")..q.title,quest=q}
        end
    end
    if #entries==0 then tell(pid,giver.name..": сейчас у меня нет новых поручений для вас.");return true end
    gui(pid,giver.name.." — поручения",entries,function(n)details(pid,entries[n].quest,true)end,true)
    return true
end
local function reservedTopic(topic)
    if type(topic)~="string"or not catalog.topic or #topic>512 then return false end
    local original,translated=topic:match("^([^|]+)|([^|]+)$")
    -- The translated suffix is never used as a permission or NPC identity.
    return lower(original or topic)==lower(catalog.topic)
end
function M.onDialogue(status,pid,description,objects,targetPlayers)
    local reserved=false;local n=0;local object;local unique
    for key,value in pairs(objects or{})do
        n=n+1;object=value;unique=key
        if type(value)=="table"and reservedTopic(value.dialogueTopic)then reserved=true end
    end
    if not reserved then return status end
    local denied=customEventHooks.makeEventStatus(false,false)
    local previous=M.sessions[pid]
    if previous then previous.npc=nil;previous.menu=nil end
    if not status.validDefaultHandler or n~=1 or type(object)~="table"
        or object.dialogueChoiceType~=0 or not reservedTopic(object.dialogueTopic)
        or(targetPlayers and next(targetPlayers))or type(unique)~="string"or object.uniqueIndex~=unique then return denied end
    local p,s=ready(pid);if not p or not budget(s)or lower(description)~=cell(pid)then return denied end
    local id=lower(object.refId);local giver=M.givers[id]
    if not instance(pid,giver,unique)then s.npc=nil;return denied end
    s.npcSerial=(s.npcSerial or 0)+1
    s.npc={id=id,uniqueIndex=unique,owner=p,stamp=tes3mp.GetMillisecondsSinceServerStart(),token=s.npcSerial}
    M.npcBoard(pid)
    return denied
end
function M.onReady(pid)
    return ready(pid)~=nil
end
function M.command(pid,message)
    if type(message)~="string"or not message:match("^/btwquests%f[%s%z]")then return false end
    local p,s=ready(pid);if not p then return true end
    if not budget(s)then return true end
    M.board(pid,message:match("^/btwquests%s+active%s*$")~=nil)
    return true
end
function M.onGUI(_,pid,id,data)
    if id<options.guiBase or id>=options.guiBase+options.guiSpan then return end
    local p,s=ready(pid);if not p or not s.menu or s.menu.id~=id then return end
    if not budget(s)then return end
    local menu=s.menu;s.menu=nil
    if menu.npcToken and(not s.npc or s.npc.token~=menu.npcToken)then return end
    local n=type(data)=="string"and data:match("^%d+$")and tonumber(data)
    local max=menu.buttons and menu.count or#menu.entries
    if not n or n<0 or n>=max then return end
    menu.callback(n+1)
end
function M.onCell(status,pid)
    if not status.validDefaultHandler then return end
    local p,s=ready(pid);if not p then return end
    s.npc=nil;s.menu=nil
    discover(pid)
    local _,session=ready(pid);if not session then return end
    local ids=copy(session.active or{})
    for _,id in ipairs(ids)do
        local q=M.byId[id];local v=state(p).quests[id]
        if q and q.steps[v.step].kind=="visit"then advance(pid,id,nil,true)end
    end
end
function M.onDeath(status,authority,description,actors)
    if not status.validDefaultHandler then return end
    for unique,a in pairs(actors or{})do
        local pid=a.killer and a.killer.pid
        local p=pid and ready(pid)
        if p and lower(description)==cell(pid)and LoadedCells and LoadedCells[description]then
            local loaded=LoadedCells[description]
            local object=loaded.data and loaded.data.objectData and loaded.data.objectData[unique]
            if object and lower(object.refId)==lower(a.refId)and not object.summon then
                local active=copy(M.sessions[pid].active or{})
                for _,id in ipairs(active)do
                    local v=state(p).quests[id]
                    local q=M.byId[id];local step=q and q.steps[v.step]
                    if v.status=="active"and step and step.kind=="hunt"and step.targets[lower(a.refId)]and step.cells[cell(pid)]then
                        local key=lower(description).."/"..tostring(unique)
                        if not v.seen[key]and v.kills<step.count then
                            local c,cs=candidate(p);local cv=cs.quests[id];cv.seen[key]=true;cv.kills=cv.kills+1
                            if not commit(p,c)then return end
                        end
                    end
                end
            end
        end
    end
end
function M.install()
    if M.installed then return end
    for id,giver in pairs(catalog.givers or{})do M.givers[lower(id)]=giver end
    for _,document in ipairs(catalog.documents or{})do M.documentIds[lower(document.id)]=document.id end
    for _,q in ipairs(catalog.quests)do
        M.byId[q.id]=q
        if q.chain then M.chainQuests[q.chain]=M.chainQuests[q.chain]or{};table.insert(M.chainQuests[q.chain],q)end
        if q.hidden then local k=lower(q.discovery.cell);M.hiddenByCell[k]=M.hiddenByCell[k]or{};table.insert(M.hiddenByCell[k],q)end
    end
    customEventHooks.registerValidator("OnPlayerSendMessage",function(status,pid,message)
        if status.validDefaultHandler and M.command(pid,message)then return customEventHooks.makeEventStatus(false,false)end
        return status
    end)
    customEventHooks.registerValidator("OnPlayerJournal",function(status,pid,packet)
        for _,v in pairs(packet.journal or{})do if M.byId[lower(v.quest)]then return customEventHooks.makeEventStatus(false,false)end end
        return status
    end)
    customEventHooks.registerValidator("OnObjectDialogueChoice",M.onDialogue)
    customEventHooks.registerHandler("OnGUIAction",M.onGUI)
    customEventHooks.registerHandler("OnPlayerCellChange",M.onCell)
    customEventHooks.registerHandler("OnActorDeath",M.onDeath)
    customEventHooks.registerHandler("OnPlayerInventory",function(status,pid)if status.validDefaultHandler then discover(pid)end end)
    customEventHooks.registerHandler("OnPlayerDisconnect",function(_,pid)M.sessions[pid]=nil end)
    local function reset(_,pid)local s=M.sessions[pid];if s then s.npc=nil;s.menu=nil end end
    customEventHooks.registerHandler("OnPlayerDeath",reset)
    customEventHooks.registerHandler("OnPlayerResurrect",reset)
    M.installed=true
end
M.accept=accept;M.advance=advance;M.near=near;M.count=count;M.state=state
M.available=available;M.gates=gates;M.instance=instance;M.details=details
return M
