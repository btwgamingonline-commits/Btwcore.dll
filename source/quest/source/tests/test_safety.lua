local root=assert(arg[1]);package.path=root..'/server/scripts/?.lua;'..package.path
local v,h={},{};local loads,journals=0,0
customEventHooks={registerValidator=function(n,f)v[n]=f end,registerHandler=function(n,f)h[n]=f end,makeEventStatus=function(a,b)return{validDefaultHandler=a,validCustomHandlers=b}end}
enumerations={faction={EXPULSION=1}}
Players={[1]={data={factionExpulsion={['mages guild']=true}},QuicksaveToDrive=function()end,LoadFactionExpulsion=function()loads=loads+1 end,LoadJournal=function()journals=journals+1 end}}
tes3mp={GetFactionChangesSize=function()return 1 end,GetFactionId=function()return 'fighters guild'end}
local m=require('custom.btwQuestSafety');assert(m.isFailure('MG_APPRENTICE',200));assert(not m.isFailure('mg_apprentice',100));assert(not m.isFailure('da_sheogorath',70));assert(not m.isFailure('bm_trial',100))
h.OnPlayerAuthentified({},1);assert(not Players[1].data.factionExpulsion['mages guild']and loads==1 and Players[1].data.factionExpulsion['fighters guild']==nil)
assert(v.OnPlayerFaction({},1,1).validDefaultHandler==false and not Players[1].data.factionExpulsion['fighters guild']and loads==2)
assert(not v.OnPlayerFaction({},1,0))
assert(v.OnPlayerJournal({},1,{journal={{quest='mg_apprentice',index=200}}}).validDefaultHandler==false and journals==1)
assert(not v.OnPlayerJournal({},1,{journal={{quest='da_sheogorath',index=70}}}))
Players[1].data.journal={{quest='mg_apprentice',index=10},{quest='mg_apprentice',index=200},{quest='da_sheogorath',index=70}};assert(m.cleanJournal(Players[1])and #Players[1].data.journal==2 and Players[1].data.journal[2].index==70);assert(not m.cleanJournal(Players[1]))
print('PASS Lua safety: exact failure stages, kill-success/NPC exile retained, existing/new expulsion cleared, login vector isolation')
