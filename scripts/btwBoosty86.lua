-- RC86. Server-only IPC with the local owner backend. No client payment assertions.
local M={};local FILE='custom/btw_boosty86/requests.json';local REPLY='custom/btw_boosty86/responses.json'
local inventoryCore=require('custom.btwAuctionCore')
local GUI={menu=25180,email=25181,code=25182,target=25183,box=25184}
local MENU_BUTTONS='Выбрать персонажа;Привязать почту;Открыть коробку;Перейти на Boosty;Закрыть'
function M.IsGui(id)id=tonumber(id);return id~=nil and id%1==0 and id>=GUI.menu and id<=GUI.box end
local flows,requests,recent,grantWait={},{},{},{};local serial=0;local epoch=tostring(os.time())..':'..math.random(1000000,9999999)..':'..math.random(1000000,9999999);local timer
local generation=1
local queueDirty=false
local backendSeen,lastEchoWrite,nextIdleCheck=0,0,0

-- ============================================================
-- ID предмета-коробки. Старый ID принимается только для ранее выданных коробок.
-- ============================================================
local GIFT_ID = 'gift'
local LEGACY_GIFT_ID = 'gift_01' -- IPC RC86 and boxes issued by earlier servers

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
local function report(text)
 if tes3mp.LogMessage then tes3mp.LogMessage(enumerations.log.ERROR,'[Boosty226] '..text)end
end
local function confirmGiftSound(pid,number)
 tes3mp.SendMessage(pid,'[Boosty] Коробка Gift №'..number..' открыта.\n',false)
 local oblivion=package.loaded['custom.oblivion']
 local session
 if type(oblivion)=='table'and type(oblivion.GetSession)=='function'then
  local ok,value=pcall(oblivion.GetSession,pid);if ok then session=value end
 end
 local native=type(session)=='table'and session.verifiedAt and not session.rejected and (tonumber(session.coreVersion)or 0)>=0x0003066A
 -- Stock 0.8.1 LocalPlayer::playSpeech uses Sound/ + filename. The
 -- packaged WAV is exported from the existing embedded confirmation clip.
 if not native and type(tes3mp.PlaySpeech)=='function'then
  pcall(tes3mp.PlaySpeech,pid,'btw_gift/confirm.wav')
 end
end
local function marker(pid,f,open)if f and f.token then tes3mp.SendMessage(pid,'[[BTWSHOP:'..(open and'OPEN:'or'CANCEL:')..f.token..']]\n',false);f.token=nil end end
local function close(pid)
 local f=flows[pid];marker(pid,f,false);flows[pid]=nil
 if f and f.request and requests[f.request]then requests[f.request]=nil;queueDirty=true end
end
local function cleanText(s)return tostring(s or''):gsub('[;%z\1-\31\127]',' ')end
local function stable(pid,f)return f and player(pid)==f.player and owner(pid)==f.owner and f.expires>=os.time()end
local function flush(excludePid)
 local out,online,now={},{},os.time();for _,r in pairs(requests)do if r.expires>=now then out[#out+1]=r end end
 for pid in pairs(Players or{})do local name=owner(pid);if name and pid~=excludePid then online[#online+1]=name end end
 queueDirty=not save(FILE,{schema=86,generation=generation,requests=out,online=online,backendSeen=backendSeen})
 return not queueDirty
end
local function enqueue(pid,action,fields,deferred)
 local p=player(pid);if not p or not owner(pid)then return end
 local count=0;for _ in pairs(requests)do count=count+1 end;if count>=100 then if action~='ack'then message(pid,'Сервис занят. Повторите позже.')end;return end
 serial=serial+1
 local rid='game86:'..epoch..':'..generation..':'..tostring(pid)..':'..serial
 local lifetime=(action=='begin'and 65 or action=='ack'and 600 or 30)
 local r={id=rid,character=owner(pid),name=p.accountName or owner(pid),action=action,created=os.time(),expires=os.time()+lifetime}
 for k,v in pairs(fields or{})do r[k]=v end
 requests[rid]=r;queueDirty=true
 if not deferred and not flush()then requests[rid]=nil;message(pid,'Не удалось отправить запрос Boosty. Повторите позже.');return end
 return rid
end
local function waitFor(pid,f,action,fields)
 f.stage='waiting';f.request=enqueue(pid,action,fields)
 if not f.request then close(pid);return false end
 f.waitAction=action
 f.waitUntil=os.time()+(action=='begin'and 60 or 25)
 if action=='select'then tes3mp.SendMessage(pid,'[Boosty] Сохраняем выбранного получателя…\n',false)end
 return true
end
local function giftRef(ref)
 if type(ref)~='string' then return end
 ref=ref:lower()
 if ref==GIFT_ID or ref==LEGACY_GIFT_ID then return ref end
end
local function countBox(pid,ref)
 local n,selected=0,nil
 local p=player(pid);for _,it in pairs(p and p.data.inventory or{})do
  local id=type(it)=='table'and giftRef(it.refId)
  local entry=id and inventoryCore.item(it)
  if entry and (not ref or id==ref) and not it.bound then
   n=n+entry.count
   if not selected or (giftRef(selected.refId)~=GIFT_ID and id==GIFT_ID) then selected=entry end
  end
 end
 return n,selected
end
local function auction()return package.loaded['custom.btwAuction']or _G.BTWAuction end
local function apply(pid,id,deltas)
 local a=auction();local d=package.loaded['custom.btwDropConfirm'];if d and d.pending and d.pending[pid]then return false end
 return a and a.ApplyBoosty86 and a.ApplyBoosty86(pid,id,deltas)==true
end
local function item(ref,count)return {item={refId=ref,charge=-1,enchantmentCharge=-1,soul=''},count=count}end
local function show(pid,r,selected,notice)
 local f=flows[pid];if not stable(pid,f)then close(pid);return end
 f.reply=r;f.stage='menu';f.request=nil
 local text='Boosty Morrowind BTW\n'
 if notice then text=text..cleanText(notice):sub(1,400)..'\n'end
 f.characters={}
 if r.state=='linked'then
  text=text..'Почта Boosty подтверждена.\n'
  local chosen='не выбран'
  local rows=type(r.characters)=='table'and r.characters or{}
  for _,c in ipairs(rows)do
   if type(c)=='table'and type(c.character)=='string'and #c.character>0 and #c.character<=255 then
    local name=cleanText(type(c.name)=='string'and c.name~='' and c.name or c.character)
    f.characters[#f.characters+1]={id=c.character,name=name}
    if c.character==r.target then chosen=name end
   end
  end
  local label=selected and 'Получатель сохранён: ' or 'Получатель новых платежей: '
  text=text..label..chosen..'\n'
  if type(r.pendingPayments)=='number'and r.pendingPayments>0 then
   text=text..'Покупок ожидает выдачи: '..r.pendingPayments..'\n'
  end
 else text=text..'Привяжите почту Boosty и подтвердите код из письма.\n'end
 local pricing=type(r.pricing)=='table'and r.pricing or{};local unit=tonumber(pricing.unitRub)or 500
 text=text..'Коробок Gift: '..countBox(pid)..'\n'..tostring(pricing.label or'249/499 руб. - 1, 990 руб. - 2, 1990 руб. - 4, 3990 руб. - 8')..'. Округление номинала до ближайших '..unit..' руб.\nВ каждой коробке по 10 единиц каждого ресурса + случайная надбавка до 35%.'
 tes3mp.CustomMessageBox(pid,GUI.menu,text,MENU_BUTTONS)
end
local function offlineMenu(pid,f)
 f.stage='site'
 tes3mp.CustomMessageBox(pid,GUI.menu,'Пока нет ответа от сервиса покупок. Страницу проекта можно открыть сейчас.','Перейти на Boosty;Проверить покупки;Закрыть')
end
function M.command(pid,cmd)
 local p=player(pid);local token=cmd and cmd[2]
 if not p or type(token)~='string'or not token:match('^[a-fA-F0-9]+$')or #token~=64 then return end
 if recent[pid]and os.time()-recent[pid]<2 then marker(pid,{token=token},false);return end;recent[pid]=os.time()
 -- A new deliberate shop click replaces a stale/abandoned flow.
 if flows[pid]then close(pid)end
 flows[pid]={owner=owner(pid),player=p,token=token,expires=os.time()+600,stage='waiting'}
 local f=flows[pid]
 f.request=enqueue(pid,'status');f.waitAction='status';f.waitUntil=os.time()+25
 if not f.request or os.time()-backendSeen>180 then offlineMenu(pid,f)
 else message(pid,'Проверяем привязку Boosty…')end
end
function M.emailCommand(pid)
 if not player(pid)then return end
 close(pid);flows[pid]={owner=owner(pid),player=player(pid),expires=os.time()+600,stage='email'}
 tes3mp.InputDialog(pid,GUI.email,'Почта Boosty','Введите почту аккаунта Boosty. На неё придёт код подтверждения.')
end
local TARGETS_PER_PAGE=3
local function targets(pid,f,page)
 local rows=f.characters
 if not rows or #rows==0 then
  f.stage='menu'
  tes3mp.CustomMessageBox(pid,GUI.menu,'Сначала подтвердите почту Boosty на этом персонаже.',MENU_BUTTONS)
  return
 end
 local pages=math.ceil(#rows/TARGETS_PER_PAGE)
 page=math.max(1,math.min(page or 1,pages))
 local buttons,choices={},{}
 local lines={'Выберите получателя награды Boosty.'}
 local first=(page-1)*TARGETS_PER_PAGE+1
 for i=first,math.min(#rows,first+TARGETS_PER_PAGE-1)do
  local n=tostring(#choices+1)
  buttons[#buttons+1]=n
  choices[#choices+1]={id=rows[i].id}
  lines[#lines+1]=n..'. '..rows[i].name
 end
 if page>1 then buttons[#buttons+1]='Назад';choices[#choices+1]={page=page-1} end
 if page<pages then buttons[#buttons+1]='Далее';choices[#choices+1]={page=page+1} end
 buttons[#buttons+1]='Отмена'
 lines[#lines+1]=string.format('Страница %d из %d',page,pages)
 f.stage='target';f.targets=choices
 tes3mp.CustomMessageBox(pid,GUI.target,table.concat(lines,'\n'),table.concat(buttons,';'))
end
local function askBox(pid,f,ref)
 local count,selected=countBox(pid,ref)
 if count<1 then message(pid,'Коробка Gift отсутствует в сохранённом инвентаре.');return end
 f.stage='box';f.rolls=nil;f.boxItem=selected
 local n=0;for key in pairs(player(pid).data.customVariables and player(pid).data.customVariables.btwAuctionReceipts or{})do
  local x=type(key)=='string'and tonumber(key:match('^boosty86|open:(%d+)$'))
  if x then n=math.max(n,x)end
 end
 f.boxNumber=n+1;f.boxReceipt='open:'..f.boxNumber
 tes3mp.CustomMessageBox(pid,GUI.box,'Открыть одну коробку Gift?\nВнутри по 10 единиц каждого ресурса (Дрейки, Обрывки двемеров, Золотые сферы, Кристаллы магии, Сферы испытаний) + случайная надбавка до 35% на каждый ресурс.','Открыть;Отмена')
end
local function gui(status,pid,id,data)
 if not M.IsGui(id)then return end
 id=tonumber(id)
 if status and(status.validCustomHandlers==false or status.btwSecurityBlocked)then return end
 local f=flows[pid];if not stable(pid,f)then close(pid);return end
 if id==GUI.menu and f.stage=='site'then
  if tonumber(data)==1 then
   if f.status then local r=f.status;f.status=nil;show(pid,r);return end
   f.stage='waiting'
   if not f.request or not requests[f.request]then f.request=enqueue(pid,'status')end
   f.waitAction='status';f.waitUntil=os.time()+25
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
  local email=tostring(data):match('^%s*(.-)%s*$')
  if #email>254 or not email:match('^[^%s%c@]+@[^%s%c@]+%.[^%s%c@]+$')then
   tes3mp.InputDialog(pid,GUI.email,'Почта Boosty','Проверьте адрес и введите его повторно.');return
  end
  if waitFor(pid,f,'begin',{email=email})then message(pid,'Запрашиваем код подтверждения почты…')end
 elseif id==GUI.code and f.stage=='code'then
  if not data or data==''or data=='-1'then close(pid);return end
  local code=tostring(data)
  if #code~=6 or not code:match('^%d+$')then
   tes3mp.InputDialog(pid,GUI.code,'Подтверждение почты','Введите шесть цифр из письма.');return
  end
  waitFor(pid,f,'verify',{code=code})
 elseif id==GUI.target and f.stage=='target'then
  local n=tonumber(data);local choice=n and f.targets[n+1]
  if not choice then show(pid,f.reply or{});return end
  if choice.page then targets(pid,f,choice.page);return end
  waitFor(pid,f,'select',{target=choice.id})
 elseif id==GUI.box and f.stage=='box'then
  if tonumber(data)~=0 then show(pid,f.reply or{});return end
  if not f.rolls then
   -- The saved stack's charge/enchantment/soul identify the box to consume.
   -- Do not assume the default fields if an old record used other values.
   f.rolls={{item=f.boxItem,count=-1}}
   for _,ref in ipairs({'gold_001','clas_pieces','w_wave_orb','arm_orb','aaa_nerevar_fallen_39_2'})do
    f.rolls[#f.rolls+1]=item(ref,rollAmount(10))
   end
  end
  local cv=player(pid).data.customVariables or{}
  local seen=(cv.btwAuctionReceipts or{})['boosty86|'..f.boxReceipt]
  if not seen then
   local available=false
   for _,it in pairs(player(pid).data.inventory or{})do
    local entry=inventoryCore.item(it)
    if entry and not it.bound and inventoryCore.same(entry,f.boxItem)then available=true;break end
   end
   if not available then close(pid);message(pid,'Коробка изменилась в сохранённом инвентаре. Откройте её заново.');return end
  end
  if apply(pid,f.boxReceipt,f.rolls)then
   -- Native main-thread audio is associated with a committed receipt, not
   -- with clicks, payment messages, or a nonexistent PlaySound Lua function.
   if not seen then confirmGiftSound(pid,f.boxNumber)end
   marker(pid,f,false);flows[pid]=nil;message(pid,'Коробка Gift открыта. Все пять видов ресурсов выданы.')
  else tes3mp.CustomMessageBox(pid,GUI.box,'Ожидайте синхронизации инвентаря. Содержимое уже определено; повтор не меняет результат.','Повторить;Отмена')end
 end
end
local function reply(pid,f,r)
 if not r.ok then
  local reason=tostring(r.message or'Ошибка Boosty.')
  if r.action=='verify'then f.stage='code';tes3mp.InputDialog(pid,GUI.code,'Подтверждение почты',cleanText(reason)..' Введите шестизначный код из письма.');f.request=nil
  elseif r.action=='begin'then
   f.request=nil;f.stage='email'
   tes3mp.InputDialog(pid,GUI.email,'Почта Boosty',cleanText(reason)..' Введите адрес, чтобы повторить запрос.')
  else f.request=nil;show(pid,f.reply or{},false,reason)end
 elseif r.state=='code_sent'then f.stage='code';f.request=nil;tes3mp.InputDialog(pid,GUI.code,'Подтверждение почты','Почтовый сервер принял письмо. Введите шестизначный код (10 минут). Если письма нет во входящих, проверьте «Спам».')
 else show(pid,r,r.action=='select')end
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
    if f.stage=='site'then
     f.request=nil
     if r.ok then f.status=r end
    else
     local ok=pcall(reply,pid,f,r)
     if not ok then
      report('Не удалось показать ответ сервиса ('..req.action..').')
      close(pid);message(pid,'Получен ответ Boosty, но меню не открылось. Откройте «Поддержать» повторно.')
     end
    end
   end
   requests[r.id]=nil;queueDirty=true
  end
 end
 for pid,f in pairs(flows)do
  if not stable(pid,f)then close(pid)
  elseif f.stage=='waiting'and f.request and (not requests[f.request]or now>=(f.waitUntil or now+1))then
   local action=f.waitAction
   if f.token and action=='status'then
    requests[f.request]=nil;queueDirty=true;f.request=nil;offlineMenu(pid,f)
   elseif action=='begin'then
    requests[f.request]=nil;queueDirty=true;f.request=nil;f.stage='email'
    tes3mp.InputDialog(pid,GUI.email,'Почта Boosty','Сервис не подтвердил отправку вовремя. Введите адрес, чтобы повторить запрос.')
   else
    -- A timed-out selection is resolved by a new status request. It is not
    -- assumed to have succeeded, nor are rewards fabricated by the game.
    message(pid,'Сервис Boosty не ответил вовремя. Повторно откройте «Поддержать» для проверки результата.');close(pid)
   end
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
  if pid and type(g.id)=='string'and #g.id>0 and #g.id<=160 and giftRef(g.refId) and type(g.count)=='number'and g.count%1==0 and g.count>0 and g.count<=20000 then
   local cv=player(pid).data.customVariables or{};local seen=(cv.btwAuctionReceipts or{})['boosty86|payment:'..g.id]
   local ok,committed=pcall(apply,pid,'payment:'..g.id,{item(GIFT_ID,g.count)})
   if not ok then report('Ошибка записи выдачи; чек сохранён для повторной безопасной обработки.')end
   if ok and committed then
    grantWait[pid]=nil
    if not seen then tes3mp.SendMessage(pid,'[Boosty] Получено коробок Gift: '..g.count..'. Откройте их через Boosty или /btwgift.\n',false)end
    if not acknowledging[g.id]and enqueue(pid,'ack',{payment=g.id},true)then acknowledging[g.id]=true end
   elseif not grantWait[pid]or now-grantWait[pid]>=60 then
    grantWait[pid]=now
    tes3mp.SendMessage(pid,'[Boosty] Выдача ожидает готовности синхронизации инвентаря. Подтверждённая покупка сохранена.\n',false)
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
  lastError=now;report('Ошибка синхронизации. Следующая попытка запланирована.')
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
 if status and(status.validDefaultHandler==false or status.validCustomHandlers==false or status.btwSecurityBlocked)then return status end
 local id=giftRef(ref)
 if id and player(pid)then
  close(pid);flows[pid]={owner=owner(pid),player=player(pid),expires=os.time()+600};askBox(pid,flows[pid],id);return customEventHooks.makeEventStatus(false,false)
 end;return status
end)
-- All validators still run before this handler. Put the owner of the
-- reserved dialog IDs before unrelated GUI handlers (including on upgrades
-- from a server with the old CombinedEvents script).
local guiRegistered=false
local function protectedGui(status,pid,id,data)
 if not M.IsGui(id)then return end
 local ok=pcall(gui,status,pid,id,data)
 if not ok then
  report('Ошибка обработки диалога; сессия меню закрыта.')
  close(pid);message(pid,'Операция Boosty прервана. Откройте меню для проверки результата.')
 end
end
local function installGui()
 local rows=customEventHooks.handlers and customEventHooks.handlers.OnGUIAction
 if type(rows)=='table'then
  for i=#rows,1,-1 do if rows[i]==protectedGui then table.remove(rows,i)end end
  table.insert(rows,1,protectedGui);guiRegistered=true
 elseif not guiRegistered then customEventHooks.registerHandler('OnGUIAction',protectedGui);guiRegistered=true end
end
installGui()
customEventHooks.registerHandler('OnPlayerDisconnect',function(_,pid)close(pid);recent[pid]=nil;grantWait[pid]=nil;flush(pid)end)
customEventHooks.registerHandler('OnPlayerAuthentified',function()flush()end)
customEventHooks.registerHandler('OnPlayerFinishLogin',function()flush()end)
customEventHooks.registerHandler('OnServerPostInit',function()
 installGui()
 -- Old process requests are discarded: OTP responses cannot enter another login.
 local previous=load(FILE).generation
 -- LuaJIT can repeat its initial PRNG sequence after a same-second restart.
 if type(previous)=='number' and previous%1==0 and previous>=1 and previous<2147483647 then generation=previous+1 end
 requests={};flush()
 if type(timer)~='number' or timer<0 then timer=tes3mp.CreateTimer('BTWBoostyTick86',2000)end
 assert(type(timer)=='number'and timer>=0,'Boosty timer allocation failed');tes3mp.StartTimer(timer)
end)
return M
