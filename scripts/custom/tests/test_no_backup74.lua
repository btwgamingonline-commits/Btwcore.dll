local root=assert(arg[1])
table.insert(package.searchers or package.loaders,1,function(name)
 if name:sub(1,7)=='custom.'then return loadfile(root..'/server/'..name:sub(8)..'.lua')end
end)
local function cp(v)if type(v)~='table'then return v end;local o={};for k,w in pairs(v)do o[k]=cp(w)end;return o end
local writes,reads={},{};local db={};local fail=false
jsonInterface={quicksave=function(n,v)
 assert(n=='player/Арранус.json','only current character may be saved');if fail then return false end
 writes[#writes+1]=n;db[n]=cp(v);if db[n].equipment then for k,x in pairs(cp(db[n].equipment))do if type(k)=='number'then db[n].equipment[tostring(k)]=x;db[n].equipment[k]=nil end end end;return true
end,load=function(n)
 assert(n=='player/Арранус.json','backup reads are forbidden');reads[#reads+1]=n;return cp(db[n])
end}
Player={__init=function()end,LoadFromDrive=function()end};local ctor,load=Player.__init,Player.LoadFromDrive
local Q=require('custom.btwQuestStore');local A=require('custom.btwAdventureStore')
assert(Q.restore==nil and A.recover==nil and A.install==nil and Player.__init==ctor and Player.LoadFromDrive==load)
local p={accountFile='Арранус.json',data={login={passwordHash='secret'},inventory={{refId='gold_001',count=52}},equipment={[17]={refId='shield',count=1}},journal={{quest='latest',index=77}},stats={healthCurrent=123},customVariables={btwQuestTransport={profile='p',generation=1}}}}
db['player/Арранус.json.btwquest0.json']={version=2,generation=999999,body={inventory={}}}
db['player/Арранус.json.btwadv-next']={inventory={{refId='gold_001',count=0}}}
assert(Q.commit(p,'p'));assert(#writes==1 and #reads==1 and p.data.inventory[1].count==52 and p.data.equipment[17])
assert(db['player/Арранус.json'].journal[1].index==77 and db['player/Арранус.json'].stats.healthCurrent==123)
local candidate=cp(p.data);candidate.customVariables.btwAdventures={generation=1};candidate.inventory[1].count=99
assert(A.commit(p,candidate));p.data=candidate;assert(db['player/Арранус.json'].inventory[1].count==99)
assert(not A.commit(p,candidate));candidate=cp(p.data);candidate.customVariables.btwAdventures.generation=2;candidate.login.passwordHash='wrong';assert(not A.commit(p,candidate))
fail=true;assert(not Q.commit(p,'p'));fail=false;assert(p.data.inventory[1].count==99)
p.accountFile='../wrong.json';assert(not Q.commit(p,'p'));p.accountFile='Арранус.json'
assert(#writes==2 and #reads==2 and Player.__init==ctor and Player.LoadFromDrive==load)
print('PASS root server stores74: current account only, stale backups ignored, no Player hooks, Cyrillic, zero-based equipment, current stats/journal, generations, credentials and failed saves')
