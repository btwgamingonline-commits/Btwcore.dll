local root=assert(arg[1]);local tmp=assert(arg[2]);package.path=root..'/server/scripts/?.lua;'..root..'/source/tests/vendor/?.lua;'..package.path
local json=require('dkjson');local writes={};local fail=false
local function cp(x)if type(x)~='table'then return x end;local o={};for k,v in pairs(x)do o[k]=cp(v)end;return o end
jsonInterface={quicksave=function(n,x)assert(n=='player/Тест.json');if fail then return false end;writes[#writes+1]=n;local f=assert(io.open(tmp..'/'..n,'wb'));f:write(json.encode(x));f:close();return true end,
 load=function(n)assert(n=='player/Тест.json');local f=io.open(tmp..'/'..n,'rb');if not f then return nil end;local v=json.decode(f:read('*a'));f:close();return v end}
Player={__init=function()end,LoadFromDrive=function()end};local init,load=Player.__init,Player.LoadFromDrive
local S=require('custom.btwAdventureStore');assert(S.install==nil and S.recover==nil and Player.__init==init and Player.LoadFromDrive==load)
local p={accountFile='Тест.json',data={login={name='Тест',passwordHash='abc'},inventory={{refId='gold_001',count=10}},customVariables={},attributes={[0]={base=40}}}}
local c=cp(p.data);c.customVariables.btwAdventures={generation=1};c.inventory[1].count=70
assert(S.commit(p,c));p.data=c;assert(jsonInterface.load('player/Тест.json').inventory[1].count==70)
assert(not S.commit(p,c),'same generation cannot repeat a reward')
local bad=cp(c);bad.login.passwordHash='CHANGED';bad.customVariables.btwAdventures.generation=2;assert(not S.commit(p,bad))
local next=cp(c);next.customVariables.btwAdventures.generation=2;next.inventory[1].count=130
fail=true;assert(not S.commit(p,next));fail=false;assert(p.data.inventory[1].count==70 and jsonInterface.load('player/Тест.json').inventory[1].count==70)
assert(S.commit(p,next));p.data=next
assert(#writes==2 and Player.__init==init and Player.LoadFromDrive==load)
print('PASS adventure current-account saves: no Player hooks/alternate files, reward generations, credential guard and failed-save retry')
