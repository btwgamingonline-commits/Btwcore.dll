local root=assert(arg[1]);local directory=assert(arg[2])
package.path=root.."/source/tests/vendor/?.lua;"..root.."/server/scripts/?.lua;"..package.path
local json=require("dkjson")
local writes,reads={},{}
local function write(name,value)
 writes[#writes+1]=name
 local f=assert(io.open(directory.."/"..name,"wb"));assert(f:write(assert(json.encode(value))));assert(f:close());return true
end
jsonInterface={quicksave=write,load=function(name)
 reads[#reads+1]=name;assert(name=="player/Тест.json",'no alternate JSON is ever read')
 local f=io.open(directory.."/"..name,"rb");if not f then return nil end
 local raw=f:read("*a");f:close();local v,_,err=json.decode(raw);if err then error(err)end;return v
end}
local S=require("custom.btwQuestStore")
local p={accountFile="Тест.json",data={login={name="Тест"},inventory={{refId="gold_001",count=333}},equipment={[0]={refId="helm",count=1},[17]={refId="shield",count=1}},journal={{quest="русский_id",index=77,type=0}},topics={"Ёж, руины и заклинания"},customVariables={btwQuestTransport={profile="profile",generation=1,streams={}}}}}
assert(S.restore==nil and S.recover==nil)
assert(S.commit(p,"profile"));assert(#writes==1 and writes[1]=="player/Тест.json" and #reads==1)
local saved=jsonInterface.load("player/Тест.json");assert(saved.inventory[1].count==333 and saved.journal[1].index==77 and saved.equipment["17"].refId=="shield")
-- Old, corrupt or arbitrarily newer sidecars cannot replace current data.
local f=assert(io.open(directory.."/player/Тест.json.btwquest0.json","wb"));f:write('{"generation":999999,"inventory":[]}');f:close()
p.data.inventory[1].count=444;p.data.customVariables.btwQuestTransport.generation=2
assert(S.commit(p,"profile") and #writes==2 and p.data.inventory[1].count==444)
local writer=jsonInterface.quicksave;jsonInterface.quicksave=function()return false end
assert(not S.commit(p,"profile"));jsonInterface.quicksave=writer
assert(jsonInterface.load("player/Тест.json").inventory[1].count==444)
p.data.location={posX=1894.9285888671875,posY=7563.39208984375,posZ=19.976310729980469}
assert(S.commit(p,"profile"))
assert(p.data.location.posX==1894.9285888671875)
local read=jsonInterface.load
jsonInterface.load=function(n)local a=read(n);a.inventory[1].count=443;return a end
assert(not S.commit(p,"profile")) -- an altered count still fails read-back
print("PASS current UTF-8 account save only: zero-based equipment, no sidecar reads/writes/restore, current inventory/journal retained and failures rejected")
