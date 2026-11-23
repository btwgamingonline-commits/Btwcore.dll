local root=assert(arg[1]);package.path=root.."/server/scripts/?.lua;"..package.path
local function cp(x)if type(x)~="table"then return x end;local t={};for k,v in pairs(x)do t[k]=cp(v)end;return t end
config={dataPath="/data"};enumerations={journal={ENTRY=0,INDEX=1},log={ERROR=3}}
local taught=0;local actorSnapshot=nil;local now=10000;local currentCell="";local position={0,0,0};local disk={};local messages={};local menus={};local writes=0;local canWrite=true
jsonInterface={quicksave=function(path,v)writes=writes+1;if not canWrite then return false end;disk[path]=cp(v);return true end,
 load=function(path)return disk[path]and cp(disk[path])end}
local rename=os.rename;local remove=os.remove
os.rename=function(a,b)
 a=a:gsub('^/data/','');b=b:gsub('^/data/','')
 if not disk[a]then return nil end;disk[b]=disk[a];disk[a]=nil;return true
end
os.remove=function(a)a=a:gsub('^/data/','');disk[a]=nil;return true end
Player={LoadFromDrive=function(p)p.data=cp(disk['player/'..p.accountFile])end}
local handlers,validators={},{}
customEventHooks={registerHandler=function(n,f)handlers[n]=f end,registerValidator=function(n,f)validators[n]=f end,
 makeEventStatus=function(a,b)return{validDefaultHandler=a,validCustomHandlers=b}end}
tes3mp={GetCell=function()return currentCell end,GetPosX=function()return position[1]end,GetPosY=function()return position[2]end,GetPosZ=function()return position[3]end,
 GetMillisecondsSinceServerStart=function()return now end,SendMessage=function(_,v)messages[#messages+1]=v end,
 ListBox=function(pid,id,title,items)menus[#menus+1]={id=id,title=title,items=items}end,
 CustomMessageBox=function(pid,id,title,buttons)menus[#menus+1]={id=id,title=title,buttons=buttons}end,
 Kick=function(pid)Players[pid].kicked=true end,LogMessage=function()end}
tes3mp.ClearTopicChanges=function()end;tes3mp.AddTopic=function(_,id)assert(type(id)=="string");taught=taught+1 end;tes3mp.SendTopicChanges=function()end
tes3mp.ClearJournalChanges=function()end;tes3mp.AddJournalEntry=function()end;tes3mp.SendJournalChanges=function()end
local function fresh()
 local p={pid=1,hasAccount=true,accountFile="Арранус.json",IsLoggedIn=function()return true end,
  LoadInventory=function()end,LoadJournal=function()end,
  data={login={name="Арранус",passwordHash="hash",passwordSalt="salt"},inventory={},journal={},customVariables={}}}
 disk['player/'..p.accountFile]=cp(p.data);Players={[1]=p};return p
end
local p=fresh();BTWQuest={sessions={[1]={owner=p,ready=true,nonce=123}}}
local M=require('custom.btwAdventures');M.install()
local function at(point)currentCell=point.cell;position=cp(point.position);now=now+1000 end
local function give(items)
 for id,n in pairs(items or{})do p.data.inventory[#p.data.inventory+1]={refId=id,count=n,charge=-1,enchantmentCharge=-1,soul=""}end
end
local valid={validDefaultHandler=true}
local function resetPlayer()
 p=fresh();M.sessions={};BTWQuest.sessions[1]={owner=p,ready=true,nonce=123};LoadedCells={};actorSnapshot=nil
end
local function meet(point)
 local id=point.giverId or point.contactId;assert(id,'point lacks giverId')
 local giver=assert(M.givers[id:gsub('[A-Z]',string.lower)],'unknown giver '..id)
 for _,gate in ipairs(giver.gates or{})do p.data.journal[#p.data.journal+1]={quest=gate.journal,index=gate.indices and gate.indices[1]or gate.min or 0,type=1}end
 at(giver.point)
 LoadedCells=LoadedCells or{};LoadedCells[giver.point.cell]=LoadedCells[giver.point.cell]or{data={objectData={},packets={}}}
 local data=LoadedCells[giver.point.cell].data
 data.objectData[giver.uniqueIndex]={refId=giver.id,deathState=0}
 local object={refId=giver.id,uniqueIndex=giver.uniqueIndex,dialogueChoiceType=0,dialogueTopic=M.catalog.topic}
 local status=M.onDialogue(valid,1,giver.point.cell,{[giver.uniqueIndex]=object})
 assert(status.validDefaultHandler==false);assert(M.sessions[1].npc,'NPC conversation was not authorized')
 return giver,object
end
local pass=0;local function test(n,f)f();pass=pass+1;print('PASS '..n)end
local q=M.catalog.quests[1]
test('accept requires a verified NPC, is private and one-shot',function()
 currentCell='unrelated';assert(not M.accept(1,q.id))
 meet(q.board);assert(M.accept(1,q.id));assert(not M.accept(1,q.id));assert(M.state(p).quests[q.id].step==1)
 assert(#p.data.journal==1 and M.state(p).generation==1)
end)
test('inventory requirements are checked at commit, not from GUI counts',function()
 local s=q.steps[1];meet(s.point);assert(not M.advance(1,q.id));give(s.items)
 local id=next(s.items);local before=M.count(p.data.inventory,id);assert(M.advance(1,q.id));assert(M.count(p.data.inventory,id)==before-s.items[id])
end)
test('reward and completion are committed together, retries grant nothing',function()
 meet(q.steps[2].point);assert(M.advance(1,q.id));assert(M.state(p).quests[q.id].rewarded)
 local gold=M.count(p.data.inventory,'gold_001');assert(not M.advance(1,q.id));assert(M.count(p.data.inventory,'gold_001')==gold)
 assert(disk['player/'..p.accountFile].customVariables.btwAdventures.quests[q.id].rewarded)
end)
test('failed prepare does not consume supplies or advance state',function()
 local t=M.catalog.quests[3];meet(t.board);assert(M.accept(1,t.id));give(t.steps[1].items)
 local before=cp(p.data);canWrite=false;assert(not M.advance(1,t.id));canWrite=true
 assert(require('custom.btwQuestStore').same(before,p.data))
end)
test('client-authored new journal entry is rejected',function()
 local status=validators.OnPlayerJournal(valid,1,{journal={{quest=q.id,index=100}}});assert(not status.validDefaultHandler)
 local allowed=validators.OnPlayerJournal(valid,1,{journal={{quest='vanilla',index=10}}});assert(allowed==valid)
end)
test('stale GUI and invalid indices perform no operation',function()
 at(q.board);M.board(1,true);local menu=menus[#menus];local before=writes
 M.onGUI(valid,1,menu.id-1,'0');M.onGUI(valid,1,menu.id,'99999');assert(writes==before)
end)
test('hidden quests require both discovery location and a book',function()
 local t;for _,x in ipairs(M.catalog.quests)do if x.hidden then t=x;break end end
 at(t.discovery);assert(not M.accept(1,t.id,true));give(t.discoverItems);assert(M.accept(1,t.id,true))
 assert(not M.accept(1,t.id,true))
end)
test('story episodes require completion of predecessor',function()
 local t=M.byId['btw_ad_s01_02'];meet(t.board);assert(not M.accept(1,t.id))
end)
test('filled soul gems cannot be consumed as empty gems',function()
 local inv={{refId='Misc_SoulGem_Petty',count=3,soul='rat'}};assert(M.count(inv,'misc_soulgem_petty')==0)
end)
test('kill credit belongs to the killer and duplicate packets do not count',function()
 local t
 for _,x in ipairs(M.catalog.quests)do if x.steps[1].kind=='hunt'and next(x.steps[1].targets)then t=x;break end end
 assert(t,'no verified hunting contract')
 meet(t.board);assert(M.accept(1,t.id));local s=t.steps[1];local ref=next(s.targets);local c=next(s.cells)
 currentCell=c;LoadedCells={[c]={data={objectData={['123-0']={refId=ref}}}}}
 local event={['123-0']={refId=ref,killer={pid=1}}}
 M.onDeath({validDefaultHandler=false},1,c,event);assert(M.state(p).quests[t.id].kills==0)
 M.onDeath(valid,2,c,event);assert(M.state(p).quests[t.id].kills==1)
 M.onDeath(valid,2,c,event);assert(M.state(p).quests[t.id].kills==1)
 event['123-0'].killer.pid=2;M.onDeath(valid,1,c,event);assert(M.state(p).quests[t.id].kills==1)
end)
test('active limit, rate limit and unrelated GUI preserve the account',function()
 local before=writes;M.onGUI(valid,1,45801,'0');assert(writes==before)
 local s=M.state(p);local n=0;for _,v in pairs(s.quests)do if v.status=='active'then n=n+1 end end
 local old=M.options.maxActive;M.options.maxActive=n
 local t=M.catalog.quests[8];meet(t.board);assert(not M.accept(1,t.id));M.options.maxActive=old
 local start=#menus;for _=1,100 do M.command(1,'/btwquests active')end;assert(#menus-start<=6)
end)
test('real GUI callbacks accept quests and reject a stale stage action',function()
 resetPlayer();meet(q.board)
 local list=menus[#menus];M.onGUI(valid,1,list.id,'0')
 local detail=menus[#menus];assert(detail.title:find(q.board.contact,1,true));assert(detail.title:find(q.board.cell,1,true));assert(detail.buttons:match('Принять'));M.onGUI(valid,1,detail.id,'0')
 assert(M.state(p).quests[q.id].status=='active')
 meet(q.steps[1].point);give(q.steps[1].items)
 list=menus[#menus];M.onGUI(valid,1,list.id,'0');detail=menus[#menus]
 now=now+1000;assert(M.advance(1,q.id));local before=writes
 M.onGUI(valid,1,detail.id,'0');assert(writes==before);assert(M.state(p).quests[q.id].step==2)
end)
test('topic teaching is once per ready handshake, preserving the player topics',function()
 resetPlayer();p.data.topics={'native topic'}
 local before=taught;assert(M.onReady(1));assert(M.onReady(1));assert(taught==before+1)
 BTWQuest.sessions[1].nonce=124;assert(M.onReady(1));assert(taught==before+2)
 assert(#p.data.topics==1 and p.data.topics[1]=='native topic')
end)
test('reserved NPC topic rejects clones, another cell, batches and target players',function()
 resetPlayer();local g,o=meet(q.board);local before=#menus
 local fake=cp(o);fake.refId='not_the_giver'
 M.onDialogue(valid,1,g.point.cell,{[g.uniqueIndex]=fake});assert(#menus==before)
 fake=cp(o);fake.uniqueIndex='999999-1'
 M.onDialogue(valid,1,g.point.cell,{['999999-1']=fake});assert(#menus==before)
 M.onDialogue(valid,1,'some other cell',{[g.uniqueIndex]=o});assert(#menus==before)
 M.onDialogue(valid,1,g.point.cell,{[g.uniqueIndex]=o,['duplicate']=cp(o)});assert(#menus==before)
 M.onDialogue(valid,1,g.point.cell,{[g.uniqueIndex]=o},{1});assert(#menus==before)
 assert(not M.accept(1,q.id))
end)
test('NPC distance and finite positions are checked at the GUI operation',function()
 resetPlayer();meet(q.board);position[1]=position[1]+50000;assert(not M.accept(1,q.id))
 meet(q.board);position[2]=math.huge;assert(not M.accept(1,q.id))
 meet(q.board);position[3]=0/0;assert(not M.accept(1,q.id))
end)
test('expired conversations and cell changes invalidate pending NPC menus',function()
 resetPlayer();meet(q.board);now=now+M.options.npcTTL+1;assert(not M.accept(1,q.id))
 meet(q.board);local menu=menus[#menus];currentCell='unrelated cell'
 M.onCell(valid,1);local before=writes;M.onGUI(valid,1,menu.id,'0');assert(writes==before)
 assert(not M.accept(1,q.id))
end)
test('dead, disabled, deleted or replaced NPCs cannot deliver rewards',function()
 local changes={function(d,i)d.objectData[i].deathState=1 end,
  function(d,i)d.objectData[i].state=false end,function(d,i)d.packets.delete={i}end,
  function(d,i)d.objectData[i].refId='other_actor'end,function(d,i)d.objectData[i].summon={}end}
 for _,change in ipairs(changes)do
  resetPlayer();local g=meet(q.board);local data=LoadedCells[g.point.cell].data;change(data,g.uniqueIndex)
  assert(not M.accept(1,q.id));assert(not M.state(p).quests[q.id])
 end
end)
test('current actor snapshot overrides the original NPC placement',function()
 resetPlayer();local g,o=meet(q.board);local moved={g.point.position[1]+2000,g.point.position[2],g.point.position[3]}
 local ref,mp=g.uniqueIndex:match('^(%d+)%-(%d+)$')
 tes3mp.ReadCellActorList=function(description)assert(description==g.point.cell)end
 tes3mp.GetActorListSize=function()return 1 end;tes3mp.GetActorRefNum=function()return tonumber(ref)end
 tes3mp.GetActorMpNum=function()return tonumber(mp)end;tes3mp.DoesActorHavePosition=function()return true end
 tes3mp.GetActorPosX=function()return moved[1]end;tes3mp.GetActorPosY=function()return moved[2]end;tes3mp.GetActorPosZ=function()return moved[3]end
 assert(not M.accept(1,q.id));position=cp(moved);now=now+1000
 M.onDialogue(valid,1,g.point.cell,{[g.uniqueIndex]=o});assert(M.accept(1,q.id))
 for _,id in ipairs({'ReadCellActorList','GetActorListSize','GetActorRefNum','GetActorMpNum','DoesActorHavePosition','GetActorPosX','GetActorPosY','GetActorPosZ'})do tes3mp[id]=nil end
end)
test('chat journal remains read-only even after a genuine NPC conversation',function()
 resetPlayer();meet(q.board);assert(M.command(1,'/btwquests'))
 local list=menus[#menus];M.onGUI(valid,1,list.id,'0');local detail=menus[#menus]
 assert(not detail.buttons:match('Принять'));assert(not detail.buttons:match('Продолжить'))
 assert(detail.title:find(q.board.contact,1,true));assert(detail.title:find(q.board.cell,1,true))
 assert(not M.accept(1,q.id));assert(not M.state(p).quests[q.id])
end)
test('translated and ASCII-case topic forms identify only the exact assigned NPC',function()
 resetPlayer();local g,o=meet(q.board);now=now+1000
 o.dialogueTopic=M.catalog.topic:gsub('[A-Z]',string.lower)..'|btw local jobs'
 local before=#menus;M.onDialogue(valid,1,g.point.cell,{[g.uniqueIndex]=o});assert(#menus==before+1)
 before=#menus;o.dialogueTopic='ordinary vanilla topic'
 assert(M.onDialogue(valid,1,g.point.cell,{[g.uniqueIndex]=o})==valid);assert(#menus==before)
 o.dialogueTopic=M.catalog.topic
 M.onDialogue({validDefaultHandler=false},1,g.point.cell,{[g.uniqueIndex]=o});assert(#menus==before)
end)
test('journal allowlists respect explicit index resets and reject later failure stages',function()
 resetPlayer();local t=cp(q);t.id='test_gated';t.gates={{journal='co_4',indices={100,110}}}
 assert(not M.available(p,t,false))
 p.data.journal={{quest='co_4',index=100,type=0}};assert(M.available(p,t,false))
 p.data.journal[#p.data.journal+1]={quest='co_4',index=300,type=0};assert(not M.available(p,t,false))
 p.data.journal[#p.data.journal+1]={quest='co_4',index=100,type=1};assert(M.available(p,t,false))
 p.data.journal[#p.data.journal+1]={quest='co_4',index=20,type=1};assert(not M.available(p,t,false))
 p.data.journal[#p.data.journal+1]={quest='co_4',index=110,type=0};assert(M.available(p,t,false))
 local g=meet(q.board);local old=g.gates;g.gates={{journal='co_4',indices={100}}}
 assert(not M.accept(1,q.id));g.gates=old
end)
test('personal documents are issued atomically once at quest acceptance',function()
 resetPlayer();local t=cp(q);t.id='test_grant';t.grant={p_restore_health_s=2};M.byId[t.id]=t
 meet(t.board);local before=cp(p.data);canWrite=false;assert(not M.accept(1,t.id));canWrite=true
 assert(require('custom.btwQuestStore').same(before,p.data));assert(M.count(p.data.inventory,'p_restore_health_s')==0)
 assert(M.accept(1,t.id));assert(M.count(p.data.inventory,'p_restore_health_s')==2)
 assert(not M.accept(1,t.id));assert(M.count(p.data.inventory,'p_restore_health_s')==2);M.byId[t.id]=nil
end)
test('persistent choices change later NPC speech and actual reward without duplication',function()
 local first={id='test_choice',title='Choice',intro='Intro',summary='Summary',board=q.board,kind='story',reward={},rewardText='',ending='End',
  steps={{kind='choice',text='Choose',point=q.board,choiceKey='test_truth',options={'Keep','Publish'},outcomes={'Kept','Published'}}}}
 local nextq={id='test_consequence',title='Consequence',intro='Intro',summary='Summary',board=q.board,kind='story',prerequisite=first.id,
  reward={gold_001=10},rewardText='10',ending='End',steps={{kind='report',text='Report',point=q.board}},
  branchText={key='test_truth',texts={'You kept the letter','You published the letter'}},
  branchReward={key='test_truth',rewards={{p_restore_health_s=1},{p_restore_magicka_s=2}}}}
 M.byId[first.id]=first;M.byId[nextq.id]=nextq
 for choice=1,2 do
  resetPlayer();meet(first.board);assert(M.accept(1,first.id));assert(M.advance(1,first.id,choice))
  assert(M.state(p).choices.test_truth==choice);assert(M.state(p).quests[first.id].choices[1]==choice)
  meet(nextq.board);assert(M.accept(1,nextq.id));M.details(1,nextq,true)
  assert(menus[#menus].title:find(nextq.branchText.texts[choice],1,true))
  assert(M.advance(1,nextq.id));assert(p.data.journal[#p.data.journal].index==100+choice*10);assert(M.count(p.data.inventory,'gold_001')==10)
  assert(M.count(p.data.inventory,'p_restore_health_s')==(choice==1 and 1 or 0))
  assert(M.count(p.data.inventory,'p_restore_magicka_s')==(choice==2 and 2 or 0))
  local before=cp(p.data);assert(not M.advance(1,nextq.id));assert(require('custom.btwQuestStore').same(before,p.data))
  assert(disk['player/'..p.accountFile].customVariables.btwAdventures.choices.test_truth==choice)
 end
 M.byId[first.id]=nil;M.byId[nextq.id]=nil
end)
test('death and replacement of the player object invalidate conversation callbacks',function()
 resetPlayer();meet(q.board);local menu=menus[#menus];handlers.OnPlayerDeath(valid,1)
 local before=writes;M.onGUI(valid,1,menu.id,'0');assert(writes==before)
 meet(q.board);menu=menus[#menus];p=fresh();BTWQuest.sessions[1]={owner=p,ready=true,nonce=999}
 M.onGUI(valid,1,menu.id,'0');assert(writes==before);assert(not M.accept(1,q.id))
end)
test('lost story documents restore once without advancing quests or paying rewards',function()
 resetPlayer();local t=assert(M.byId.btw_ad_d01_01);local doc=assert(next(t.grant))
 meet(t.board);assert(M.accept(1,t.id));assert(M.count(p.data.inventory,doc)==1)
 for _,item in pairs(p.data.inventory)do if item.refId==doc then item.count=0 end end
 local before=cp(M.state(p).quests[t.id]);local journalCount=#p.data.journal;local gold=M.count(p.data.inventory,'gold_001')
 assert(M.recoverDocuments(1,t.id));assert(M.count(p.data.inventory,doc)==1)
 assert(require('custom.btwQuestStore').same(before,M.state(p).quests[t.id]))
 assert(#p.data.journal==journalCount and M.count(p.data.inventory,'gold_001')==gold)
 assert(M.count(p.data.inventory,'btw_ad_d01_letter02')==0 and M.count(p.data.inventory,'btw_ad_d01_letter03')==0)
 local saved=writes;assert(M.recoverDocuments(1,t.id));assert(writes==saved)
 for _,item in pairs(p.data.inventory)do if item.refId==doc then item.count=0 end end
 assert(not M.recoverDocuments(1,t.id));assert(writes==saved and M.count(p.data.inventory,doc)==0)
 now=now+M.options.documentCooldown+1;assert(M.recoverDocuments(1,t.id));assert(M.count(p.data.inventory,doc)==1)
end)
test('copy recovery requires the right NPC and a successful atomic account save',function()
 resetPlayer();local t=M.byId.btw_ad_d01_01;local doc=next(t.grant)
 meet(t.board);assert(M.accept(1,t.id))
 for _,item in pairs(p.data.inventory)do if item.refId==doc then item.count=0 end end
 local stranger
 for _,giver in pairs(M.givers)do
  if giver.id~=t.board.giverId and giver.id~=t.steps[1].point.giverId then stranger=giver;break end
 end
 meet({giverId=stranger.id});local saved=writes;assert(not M.recoverDocuments(1,t.id));assert(writes==saved)
 meet(t.board);local before=cp(p.data);canWrite=false;assert(not M.recoverDocuments(1,t.id));canWrite=true
 assert(require('custom.btwQuestStore').same(before,p.data));assert(not M.sessions[1].documentsRestoredAt)
 M.details(1,t,true);local menu=menus[#menus];local index=0;local restoreIndex
 for label in(menu.buttons..';'):gmatch('(.-);')do if label=='Восстановить копии'then restoreIndex=index end;index=index+1 end
 assert(restoreIndex);M.onGUI(valid,1,menu.id,tostring(restoreIndex));assert(M.count(p.data.inventory,doc)==1)
 local writesAfter=writes;M.onGUI(valid,1,menu.id,tostring(restoreIndex));assert(writes==writesAfter)
end)
test('copies already surrendered in a finished objective are never reissued',function()
 resetPlayer();local chain=M.chainQuests.d01;local last=chain[#chain]
 local saved={version=1,generation=12,quests={},choices={}}
 for _,chapter in ipairs(chain)do saved.quests[chapter.id]={status='complete',step=#chapter.steps+1,kills=0,seen={},choices={},rewarded=true}end
 local handin
 for i,step in ipairs(last.steps)do if step.kind=='handin'and step.items.btw_ad_d01_letter01 then handin=i;break end end
 assert(handin and handin<#last.steps)
 saved.quests[last.id]={status='active',step=handin+1,kills=0,seen={},choices={}}
 p.data.customVariables.btwAdventures=saved;meet(last.steps[handin+1].point)
 local before=writes;assert(M.recoverDocuments(1,last.id));assert(writes==before)
 assert(M.count(p.data.inventory,'btw_ad_d01_letter01')==0)
 assert(M.count(p.data.inventory,'btw_ad_d01_letter02')==0)
 assert(M.count(p.data.inventory,'btw_ad_d01_letter03')==0)
end)
test('every generated quest can complete with its actual declared objectives',function()
 resetPlayer();local completed=0
 for _,t in ipairs(M.catalog.quests)do
  for _,gate in ipairs(t.gates or{})do p.data.journal[#p.data.journal+1]={quest=gate.journal,index=gate.indices and gate.indices[1]or gate.min or 0,type=1}end
  if t.hidden then at(t.discovery);give(t.discoverItems)else meet(t.board)end
  assert(M.accept(1,t.id,t.hidden),t.id..' accept')
  for _,s in ipairs(t.steps)do
   if s.kind=='visit'then at(s.point)else meet(s.point)end
   if s.kind=='handin'or s.kind=='possess'then give(s.items)end
   if s.kind=='hunt'then give(s.alternative)end
   assert(M.advance(1,t.id,s.kind=='choice'and 2 or nil),t.id..' '..s.kind)
  end
  assert(M.state(p).quests[t.id].status=='complete',t.id);completed=completed+1
 end
 assert(completed==#M.catalog.quests);assert(M.state(p).generation>1000)
 local saved=cp(disk['player/'..p.accountFile]);p.data=saved;M.sessions={}
 assert(M.state(p).quests['btw_ad_s18_08'].rewarded)
end)
os.rename=rename;os.remove=remove
print('PASS '..pass..' adventure scenarios; all '..#M.catalog.quests..' catalog quests executed in the Lua model')
