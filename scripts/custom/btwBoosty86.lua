-- RC86. Server-only IPC with the local owner backend. No client payment assertions.
local M={};local FILE='custom/btw_boosty86/requests.json';local REPLY='custom/btw_boosty86/responses.json'
local GUI={menu=25180,email=25181,code=25182,target=25183,box=25184}
local flows,requests,recent={},{},{};local serial=0;local epoch=tostring(os.time())..':'..math.random(1000000,9999999)..':'..math.random(1000000,9999999);local timer
local queueDirty=false
local backendSeen,lastEchoWrite,nextIdleCheck=0,0,0

-- ============================================================
-- Настройки: ID предмета-коробки и звуки при открытии
-- ============================================================
local GIFT_ID = 'gift'              -- ← поменяй на свой refId; тот же должен быть в service.py (Engine.snapshot)
local SOUNDS = {                    -- пути без .wav; если файлы в подпапке Sound/... — допиши путь
    'Sound/Безделушка',
    'Sound/Время-одолеть',
    'Sound/Всем сыру',
    'Sound/Замечательно',
    'Sound/Пополнение',
    'Sound/Пора вынуть кота',
}

local function playRandomSound(pid)
    if type(tes3mp)~='table' or type(tes3mp.PlaySound)~='function' then return end
    local pick=SOUNDS[math.random(#SOUNDS)]
    local ok=pcall(tes3mp.PlaySound,pid,pick)
    if not ok and tes3mp.LogMessage then
        tes3mp.LogMessage(3,'[Boosty] Не удалось воспроизвести '..pick)
    end
end

local function rollAmount(base,percent)
    percent=percent or 35
    local maxAdd=math.ceil(base*percent/100)
    if maxAdd<1 then maxAdd=1 end
    return base+math.random(0,maxAdd)
end
-- ============================================================

local function load(path)local ok,v=pcall(jsonInterface.load,path);if ok and type(v)=='table'then return v end;return {}end
local function save(path,v)local fn=jsonInterface.quicksave or jsonInterface.save;local ok,res=pcall(fn,path,v);return ok and res~=false end
local function player(pid)local p=Players and Players[pid];return p and p.IsLoggedIn and p:IsLoggedIn()and p end
local function owner(pid)local p=player(pid);return p and p.accountFile end
local function message(pid,text)tes3mp.MessageBox(pid,-1,text)end
local function marker(pid,f,open)if f and f.token then tes3mp.SendMessage(pid,'[[BTWSHOP:'..(open and'OPEN:'or'CANCEL:')..f.token..']]\n',false);f.token=nil end end
local function close(pid)
 local f=flows[pid];marker(pid,f,false);flows[pid]=nil
 if f and f.request and requests[f.request]then requests[f.request]=nil;queueDirty=true end
end
local function cleanText(s)return tostring(s or''):gsub('[;\r\n]',' ')end
local function stable(pid,f)return f and player(pid)==f.player and owner(pid)==f.owner and f.expires>=os.time()end
local function flush(excludePid)
 local out,online,now={},{},os.time();for _,r in pairs(requests)do if r.expires>=now then out[#out+1]=r end end
 for pid in pairs(Players or{})do local name=owner(pid);if name and pid~=excludePid then online[#online+1]=name end end
 queueDirty=not save(FILE,{schema=86,requests=out,online=online,backendSeen=backendSeen})
 return not queueDirty
end
local function enqueue(pid,action,fields,deferred)
 local p=player(pid);if not p or not owner(pid)then return end
 local count=0;for _ in pairs(requests)do count=count+1 end;if count>=100 then if action~='ack'then message(pid,'Сервис занят. Повторите позже.')end;return end
 serial=serial+1
 local rid='game86:'..epoch..':'..tostring(pid)..':'..serial
 local r={id=rid,character=owner(pid),name=p.accountName or owner(pid),action=action,created=os.time(),expires=os.time()+600}
 for k,v in pairs(fields or{})do r[k]=v end
 requests[rid]=r;queueDirty=true
 if not deferred and not flush()then requests[rid]=nil;message(pid,'Не удалось отправить запрос Boosty. Повторите позже.');return end
 return rid
end
local function waitFor(pid,f,action,fields)
 f.stage='waiting';f.request=enqueue(pid,action,fields)
 if not f.request then close(pid);return false end
 return true
end
local function countBox(pid)
 local n=0;local p=player(pid);for _,it in pairs(p and p.data.inventory or{})do
  if type(it.refId)=='string'and it.refId:lower()==GIFT_ID:lower()and type(it.count)=='number'and it.count>0 then n=n+it.count end
 end;return n
end
local function auction()return package.loaded['custom.btwAuction']or _G.BTWAuction end
local function apply(pid,id,deltas)
 local a=auction();local d=package.loaded['custom.btwDropConfirm'];if d and d.pending and d.pending[pid]then return false end
 return a and a.ApplyBoosty86 and a.ApplyBoosty86(pid,id,deltas)==true
end
local function item(ref,count)return {item={refId=ref,charge=-1,enchantmentCharge=-1,soul=''},count=count}end
local function show(pid,r)
 local f=flows[pid];if not stable(pid,f)then close(pid);return end
 f.reply=r;f.stage='menu';f.request=nil
 local text='Boosty Morrowind BTW\n'
 if r.state=='linked'then
  text=text..'Почта: '..tostring(r.email)..'\n'
  local chosen='не выбран';for _,c in ipairs(r.characters or{})do if c.character==r.target then chosen=c.name end end
  text=text..'Получатель новых платежей: '..chosen..'\n'
 else text=text..'Привяжите почту Boosty и подтвердите код из письма.\n'end
 local pricing=type(r.pricing)=='table'and r.pricing or{};local unit=tonumber(pricing.unitRub)or 500
 text=text..'Коробок Gift: '..countBox(pid)..'\n'..tostring(pricing.label or'249/499 руб. - 1, 990 руб. - 2, 1990 руб. - 4, 3990 руб. - 8')..'. Округление номинала до ближайших '..unit..' руб.\nВ каждой коробке по 10 единиц каждого ресурса + случайная надбавка до 35%.'
 tes3mp.CustomMessageBox(pid,GUI.menu,text,'Выбрать персонажа;Привязать почту;Открыть коробку;Перейти на Boosty;Закрыть')
end
local function offlineMenu(pid,f)
 f.stage='site'
 tes3mp.CustomMessageBox(pid,GUI.menu,'Пока нет ответа от сервиса покупок. Страницу проекта можно открыть сейчас.','Перейти на Boosty;Проверить покупки;Закрыть')
end
function M.command(pid,cmd)
 local p=player(pid);local token=cmd and cmd[2]
 if not p or type(token)~='string'or not token:match('^[a-fA-F0-9]+$')or #token~=64 then return end
 if flows[pid]then marker(pid,{token=token},false);return end
 if recent[pid]and os.time()-recent[pid]<2 then marker(pid,{token=token},false);return end;recent[pid]=os.time()
 flows[pid]={owner=owner(pid),player=p,token=token,expires=os.time()+600,stage='waiting'}
 local f=flows[pid]
 f.request=enqueue(pid,'status')
 if not f.request or os.time()-backendSeen>180 then offlineMenu(pid,f)
 else message(pid,'Проверяем привязку Boosty…')end
end
function M.emailCommand(pid)
 if not player(pid)then return end
 close(pid);flows[pid]={owner=owner(pid),player=player(pid),expires=os.time()+600,stage='email'}
 tes3mp.InputDialog(pid,GUI.email,'Почта Boosty','Введите почту аккаунта Boosty. На неё придёт код подтверждения.')
end
local function targets(pid,f)
 local rows=f.reply and f.reply.characters or{}
 if #rows==0 then message(pid,'Сначала подтвердите почту на этом персонаже.');return end
 local names={};f.targets={};for i=1,math.min(#rows,100)do names[i]=cleanText(rows[i].name);f.targets[i]=rows[i].character end
 f.stage='target';tes3mp.ListBox(pid,GUI.target,'Выберите получателя награды (связанные подтверждённой почтой персонажи)',table.concat(names,'\n'))
end
local function askBox(pid,f)
 if countBox(pid)<1 then message(pid,'У вас нет коробки Gift.');return end
 f.stage='box';f.rolls=nil
 local n=0;for key in pairs(player(pid).data.customVariables and player(pid).data.customVariables.btwAuctionReceipts or{})do local x=tonumber(key:match('^boosty86|open:(%d+)$'));if x then n=math.max(n,x)end end
 f.boxReceipt='open:'..(n+1)
 tes3mp.CustomMessageBox(pid,GUI.box,'Открыть одну коробку Gift?\nВнутри по 10 единиц каждого ресурса (Дрейки, Обрывки двемеров, Золотые сферы, Кристаллы магии, Сферы испытаний) + случайная надбавка до 35% на каждый ресурс.','Открыть;Отмена')
end
local function gui(status,pid,id,data)
 if status and(status.validDefaultHandler==false or status.btwSecurityBlocked)then return end
 local f=flows[pid];if not stable(pid,f)then close(pid);return end
 if id==GUI.menu and f.stage=='site'then
  if tonumber(data)==1 then
   f.stage='waiting'
   f.request=f.request or enqueue(pid,'status')
   if f.request then message(pid,'Проверяем привязку Boosty…')else offlineMenu(pid,f)end
  else
   if tonumber(data)==0 then marker(pid,f,true)end
   close(pid)
  end
 elseif id==GUI.menu and f.stage=='menu'then
  local n=tonumber(data)
  if n==0 then targets(pid,f)
  elseif n==1 then f.stage='email';tes3mp.InputDialog(pid,GUI.email,'Почта Boosty','Введите почту аккаунта Boosty. На неё придёт код подтверждения.')
  elseif n==2 then askBox(pid,f)
  elseif n==3 then
   if f.token then marker(pid,f,true);flows[pid]=nil
   else message(pid,'Для открытия сайта нажмите «Поддержать» в инвентаре.');close(pid)end
  else close(pid)end
 elseif id==GUI.email and f.stage=='email'then
  if not data or data==''or data=='-1'then close(pid);return end
  local email=tostring(data)
  if #email>254 or not email:match('^[^%s%c@]+@[^%s%c@]+%.[^%s%c@]+$')then
   tes3mp.InputDialog(pid,GUI.email,'Почта Boosty','Проверьте адрес и введите его повторно.');return
  end
  waitFor(pid,f,'begin',{email=email})
 elseif id==GUI.code and f.stage=='code'then
  if not data or data==''or data=='-1'then close(pid);return end
  local code=tostring(data)
  if #code~=6 or not code:match('^%d+$')then
   tes3mp.InputDialog(pid,GUI.code,'Подтверждение почты','Введите шесть цифр из письма.');return
  end
  waitFor(pid,f,'verify',{code=code})
 elseif id==GUI.target and f.stage=='target'then
  local n=tonumber(data);local target=n and f.targets[n+1]
  if not target then close(pid);return end
  waitFor(pid,f,'select',{target=target})
 elseif id==GUI.box and f.stage=='box'then
  if tonumber(data)~=0 then show(pid,f.reply or{});return end
  if not f.rolls then
   f.rolls={item(GIFT_ID,-1)}
   for _,ref in ipairs({'gold_001','clas_pieces','w_wave_orb','arm_orb','aaa_nerevar_fallen_39_2'})do
    f.rolls[#f.rolls+1]=item(ref,rollAmount(10))
   end
  end
  if apply(pid,f.boxReceipt,f.rolls)then
   playRandomSound(pid)
   marker(pid,f,false);flows[pid]=nil;message(pid,'Коробка Gift открыта. Все пять видов ресурсов выданы.')
  else message(pid,'Ожидайте синхронизации инвентаря и повторите открытие.');tes3mp.CustomMessageBox(pid,GUI.box,'Содержимое уже определено; повтор не меняет результат.','Повторить;Отмена')end
 end
end
local function reply(pid,f,r)
 if not r.ok then
  message(pid,tostring(r.message or'Ошибка Boosty.'))
  if r.action=='verify'then f.stage='code';tes3mp.InputDialog(pid,GUI.code,'Подтверждение почты','Введите шестизначный код из письма.');f.request=nil
  else f.request=nil;show(pid,f.reply or{})end
 elseif r.state=='code_sent'then f.stage='code';f.request=nil;tes3mp.InputDialog(pid,GUI.code,'Подтверждение почты','Введите шестизначный код из письма (10 минут).')
 else show(pid,r)end
end
function M.Tick()
 local now=os.time()
 local pids,waiters,acknowledging={},{},{}
 for pid in pairs(Players or{})do local key=owner(pid);if key then pids[key]=pid end end
 local active=next(pids)~=nil or next(requests)~=nil
 local data={}
 if active or now>=nextIdleCheck then data=load(REPLY);nextIdleCheck=now+60 end
 if data.schema~=86 then data={}end
 if type(data.updated)=='number'and data.updated>backendSeen and data.updated<=now and now-data.updated<=180 then
  backendSeen=data.updated
  if now-lastEchoWrite>=60 then lastEchoWrite=now;queueDirty=true end
 end
 for pid,f in pairs(flows)do if f.request then waiters[f.request]=pid end end
 local replies=type(data.responses)=='table'and data.responses or{}
 for i=1,math.min(#replies,100)do
  local r=replies[i]
  local req=type(r)=='table'and type(r.id)=='string'and requests[r.id]
  if req and r.character==req.character and r.action==req.action and type(r.ok)=='boolean'then
   local pid=waiters[r.id];local f=pid and flows[pid]
   if f and stable(pid,f)then
    -- Preserve the indices in an open fallback menu, even if status arrives late.
    if f.stage=='site'then f.request=nil else reply(pid,f,r)end
   end
   requests[r.id]=nil;queueDirty=true
  end
 end
 for pid,f in pairs(flows)do
  if not stable(pid,f)then close(pid)
  elseif f.stage=='waiting'and f.request and requests[f.request]and now-requests[f.request].created>25 then
   if f.token and requests[f.request].action=='status'then
    requests[f.request]=nil;queueDirty=true;f.request=nil;offlineMenu(pid,f)
   else message(pid,'Сервис Boosty временно недоступен. Повторите позже.');close(pid)end
  end
 end
 for id,r in pairs(requests)do
  if r.expires<now then requests[id]=nil;queueDirty=true
  elseif r.action=='ack'then acknowledging[r.payment]=true end
 end
 local grants=type(data.grants)=='table'and data.grants or{}
 for i=1,math.min(#grants,500)do
  local g=grants[i]
  local pid=type(g)=='table'and type(g.character)=='string'and pids[g.character]
  if pid and type(g.id)=='string'and #g.id<=160 and g.refId==GIFT_ID and type(g.count)=='number'and g.count%1==0 and g.count>0 and g.count<=20000 then
   local cv=player(pid).data.customVariables or{};local seen=(cv.btwAuctionReceipts or{})['boosty86|payment:'..g.id]
   if apply(pid,'payment:'..g.id,{item(GIFT_ID,g.count)})then
    if not seen then tes3mp.SendMessage(pid,'[Boosty] Получено коробок Gift: '..g.count..'. Откройте их через Boosty или /btwgift.\n',false)end
    if not acknowledging[g.id]and enqueue(pid,'ack',{payment=g.id},true)then acknowledging[g.id]=true end
   end
  end
 end
 if queueDirty then flush()end
end
local lastError
local function tick()
 local ok=pcall(M.Tick)
 if timer then tes3mp.StartTimer(timer)end
 local now=os.time()
 if not ok and tes3mp.LogMessage and(not lastError or now-lastError>=60)then
  lastError=now;tes3mp.LogMessage(enumerations.log.ERROR,'[Boosty] Ошибка синхронизации. Следующая попытка запланирована.')
 end
end
_G.BTWBoostyTick86=tick
customCommandHooks.registerCommand('btwshop',M.command)
customCommandHooks.registerCommand('btwemail',M.emailCommand)
customCommandHooks.registerCommand('btwboosty',function(pid)
 if player(pid)then close(pid);flows[pid]={owner=owner(pid),player=player(pid),expires=os.time()+600};waitFor(pid,flows[pid],'status')end
end)
customCommandHooks.registerCommand('btwgift',function(pid)
 if not player(pid)then return end;close(pid);flows[pid]={owner=owner(pid),player=player(pid),expires=os.time()+600};askBox(pid,flows[pid])
end)
customEventHooks.registerValidator('OnPlayerItemUse',function(status,pid,ref)
 if status and(status.validDefaultHandler==false or status.btwSecurityBlocked)then return status end
 if type(ref)=='string'and ref:lower()==GIFT_ID:lower()and countBox(pid)>0 then
  close(pid);flows[pid]={owner=owner(pid),player=player(pid),expires=os.time()+600};askBox(pid,flows[pid]);return customEventHooks.makeEventStatus(false,false)
 end;return status
end)
customEventHooks.registerHandler('OnGUIAction',gui)
customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)close(pid);recent[pid]=nil;flush(pid)end)
customEventHooks.registerHandler('OnPlayerAuthentified',function()flush()end)
customEventHooks.registerHandler('OnPlayerFinishLogin',function()flush()end)
customEventHooks.registerHandler('OnServerPostInit',function()
 -- Old process requests are discarded: OTP responses cannot enter another login.
 requests={};flush();timer=tes3mp.CreateTimer('BTWBoostyTick86',2000);tes3mp.StartTimer(timer)
end)
return M