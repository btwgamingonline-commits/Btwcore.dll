-- Adversarial behavior and process-crash recovery tests. Run with Lua 5.1+
-- or texlua: texlua tests/test_drop_authority.lua scripts/custom/btwDropConfirm.lua
local modulePath = assert(arg[1], "pass the new btwDropConfirm.lua path")
local count = 0
local function deep(value)
    if type(value) ~= "table" then return value end
    local result = {}; for key, item in pairs(value) do result[deep(key)] = deep(item) end; return result
end
local function row(quantity, changes)
    local item = {refId="iron_ingot",count=quantity,charge=-1,enchantmentCharge=-1,soul=""}
    for key, value in pairs(changes or {}) do item[key] = value end
    return item
end
local function selector(changes) return row(1, changes) end
local function countInventory(player)
    local total=0; for _, item in pairs(player.data.inventory) do total=total+item.count end; return total
end
local function countWorld(cell)
    local total=0; for _, item in pairs(cell.data.objectData or {}) do total=total+(item.count or 1) end; return total
end
local function fresh(durable)
    local server=modulePath:match('^(.*[/\\])')
    for _,n in ipairs({'btwQuestDropPolicy78','btwQuestPolicyProfile','btwQuestStore'})do
      package.preload['custom.'..n]=function()return dofile(server..n..'.lua')end
    end
    _G.BTWDropConfirm = nil
    _G.BTWInventoryAuthority = {config={mode="enforce"}}
    local env={db=deep(durable or {}),events={},boxes={},globals={},broadcasts=0,writes=0,now=0}
    enumerations={inventory={SET=0,ADD=1,REMOVE=2},log={WARN=2},variableType={LONG=1}}
    config={databaseType="json"}
    customEventHooks={validators={},handlers={},makeEventStatus=function(a,b)return{validDefaultHandler=a,validCustomHandlers=b}end}
    function customEventHooks.registerValidator(event, callback)
        customEventHooks.validators[event]=callback
    end
    function customEventHooks.registerHandler(event, callback)
        customEventHooks.handlers[event]=customEventHooks.handlers[event] or {}
        table.insert(customEventHooks.handlers[event], callback)
    end
    jsonInterface={quicksave=function(path,data)
        env.writes=env.writes+1
        env.events[#env.events+1]="write:"..path
        if env.failPath==path and (not env.failAt or env.failAt==env.writes) then return false end
        env.db[path]=deep(data)
        if env.crashAt==env.writes then error("injected process crash after durable write "..path) end
        return true
    end}
    local player={pid=1,accountName="Tester",accountFile="Tester.json",hasAccount=true,loggedIn=true,
        data=deep(env.db["player/Tester.json"] or {inventory={row(5)},customVariables={},equipment={},
        location={cell="Balmora",posX=10,posY=20,posZ=30,rotX=0,rotZ=0}})}
    function player:IsLoggedIn()return self.loggedIn end
    function player:LoadInventory()
        if env.failSendInventory then error("injected inventory network failure") end
        self.loads=(self.loads or 0)+1; env.events[#env.events+1]="inventorySET"
        env.clientInventory=deep(self.data.inventory);env.clientEquipment={}
    end
    function player:LoadEquipment()
        env.events[#env.events+1]="equipment"
        env.clientEquipment=deep(self.data.equipment or {})
        for _,equipped in pairs(env.clientEquipment)do
            local found=false
            for _,item in pairs(env.clientInventory or {})do if item.refId==equipped.refId then found=true end end
            if not found then env.clientInventory[#env.clientInventory+1]=deep(equipped) end
        end
    end
    Players={[1]=player}
    local cell={description="Balmora",entryFile="Balmora.json",hasEntry=true,visitors={1},
        data=deep(env.db["cell/Balmora.json"] or {objectData={},packets={place={}}})}
    function cell:ContainsPosition(x,y)return x>=0 and y>=0 end
    function cell:LoadObjectsByPacketType(kind,pid,objects,indexes,everyone)
        assert(kind=="ObjectPlace" and everyone==true)
        assert(player.data.customVariables.btwOblivionDrop==nil,"broadcast before player journal cleared")
        assert(env.db["cell/Balmora.json"].objectData[indexes[1]],"broadcast before cell was durable")
        if env.failBroadcast then error("injected world network failure") end
        env.broadcasts=env.broadcasts+1
        env.events[#env.events+1]="broadcast:"..indexes[1]
    end
    LoadedCells={Balmora=cell}
    logicHandler={IsGeneratedRecord=function()return false end,LoadCell=function(name)assert(name=="Balmora")end}
    WorldInstance={coreVariables=deep(env.db["world/coreVariables.json"] or {currentMpNum=0}),coreVariablesFile="coreVariables.json"}
    tes3mp={
        LogMessage=function()end,
        SendMessage=function(_,text)env.events[#env.events+1]="message:"..text end,
        ClearClientGlobals=function()env.outgoingGlobals={}end,
        AddClientGlobalInteger=function(name,value,kind)assert(kind==1);env.outgoingGlobals[name]=value end,
        SendClientScriptGlobal=function(pid,others,skip)
            assert(pid==1 and others==false and skip==false)
            env.globals=deep(env.outgoingGlobals);env.events[#env.events+1]="globals"
        end,
        CustomMessageBox=function(pid,id,text,buttons)
            env.boxes[#env.boxes+1]={id=id,text=text,buttons=buttons};env.events[#env.events+1]="box:"..buttons
        end,
        SetCurrentMpNum=function(number)env.mpNum=number end,
        GetMillisecondsSinceServerStart=function()return env.now end,
        GetPosX=function()return 10 end,GetPosY=function()return 20 end,GetPosZ=function()return 30 end,
        GetRotX=function()return 0 end,GetRotZ=function()return 0 end,
        CreateTimerEx=function()error("drop module must not create timers")end,
        CreateTimer=function()error("drop module must not create timers")end,
        StartTimer=function()error("drop module must not start timers")end,
    }
    env.module=dofile(modulePath);env.player=player;env.cell=cell
    function env:request(sequence, requested, selected, marker)
        return self.module.Request(1,marker or 0,sequence or 1,requested or 99,selected or selector())
    end
    function env:ready()
        local pending=assert(self.module.pending[1]);assert(self.module.Ready(1,pending.sequence,pending.nonce));return pending
    end
    function env:yes()
        local pending=assert(self.module.pending[1]);assert(self.module.Gui(1,pending.confirmGui,"0"));return pending
    end
    return env
end
local function test(name, callback)
    local ok, why=pcall(callback)
    if not ok then io.stderr:write("FAIL ",name,": ",tostring(why),"\n");os.exit(1)end
    count=count+1;print("PASS "..name)
end
if arg[2] == "--fixture" then return fresh end

test("server count waits for applied-client readiness before confirmation",function()
    local e=fresh();assert(e:request(1,999999));assert(countInventory(e.player)==5 and countWorld(e.cell)==0)
    assert(e.globals.btw_ob_dropcount==5 and e.module.pending[1].quantity==5)
    assert(e.events[2]=="inventorySET" and e.events[3]=="equipment" and e.globals.btw_ob_dropready==0 and #e.boxes==0)
    e.now=600000000;assert(e.module.pending[1] and countInventory(e.player)==5)
    local wait=e.module.pending[1].waitGui
    assert(e.module.pending[1].phase=="waiting" and e.globals.btw_ob_dropready==0)
    assert(not e.module.Gui(1,e.module.pending[1].confirmGui,"0"),"Yes accepted before count synchronization")
    local p=e:ready();assert(p.confirmGui~=wait)
    e:yes();assert(countInventory(e.player)==0 and countWorld(e.cell)==5 and e.broadcasts==1)
    assert(e.globals.btw_ob_dropdone==1 and e.globals.btw_ob_dropseq==0)
end)
test("partial stack intent, zero meaning all and negative meaning all",function()
    local e=fresh();assert(e:request(1,2));e:ready();e:yes()
    assert(countInventory(e.player)==3 and countWorld(e.cell)==2)
    assert(e:request(2,0));e:ready();e:yes()
    assert(countInventory(e.player)==0 and countWorld(e.cell)==5)
    local f=fresh();assert(f:request(1,-1));f:ready();f:yes();assert(countWorld(f.cell)==5)
end)
test("No and waiting Cancel perform no debit or spawn",function()
    local e=fresh();assert(e:request());local waiting=e.module.pending[1];assert(e.module.Gui(1,waiting.waitGui,"0"))
    assert(e.writes==0 and countInventory(e.player)==5 and countWorld(e.cell)==0)
    assert(e:request(2));e:ready();local pending=e.module.pending[1];e.module.Gui(1,pending.confirmGui,"1")
    assert(e.writes==0 and countInventory(e.player)==5 and e.module.pending[1]==nil)
end)
test("forged readiness and duplicate Yes cannot debit",function()
    local e=fresh();assert(e:request());local first=e.module.pending[1]
    assert(not e.module.Ready(1,2,first.nonce) and not e.module.Ready(1,1,first.nonce+1))
    e:ready()
    e:yes();assert(not e.module.Gui(1,first.confirmGui,"0"))
    assert(not e.module.Ready(1,1,first.nonce) and not e:request(1))
    assert(countWorld(e.cell)==5 and e.broadcasts==1)
end)
test("old GUI never confirms a different drop",function()
    local e=fresh();assert(e:request(1,2));local first=e:ready();e.module.Gui(1,first.confirmGui,"1")
    assert(e:request(2,3));local second=e:ready();assert(second.confirmGui~=first.confirmGui)
    assert(not e.module.Gui(1,first.confirmGui,"0"));assert(countInventory(e.player)==5)
    e:yes();assert(countInventory(e.player)==2 and countWorld(e.cell)==3)
end)
test("pid reuse without Disconnect discards another Player object request",function()
    local e=fresh();assert(e:request());local old=e:ready()
    local replacement=shallow and shallow(e.player) or {}
    for key,value in pairs(e.player)do replacement[key]=value end
    replacement.accountName="Other";replacement.accountFile="Other.json";replacement.data=deep(e.player.data)
    Players[1]=replacement
    assert(not e.module.Gui(1,old.confirmGui,"0") and not e.module.Ready(1,old.sequence,old.nonce))
    assert(countInventory(replacement)==5 and countWorld(e.cell)==0 and e.writes==0)
end)
test("fresh recount at Yes clamps consumption and never mints an absent item",function()
    local e=fresh();assert(e:request());e:ready();e.player.data.inventory[1].count=2;e:yes()
    assert(countInventory(e.player)==0 and countWorld(e.cell)==2)
    local f=fresh();assert(f:request());f:ready();f.player.data.inventory={};f:yes()
    assert(countWorld(f.cell)==0 and f.writes==0)
end)
test("same ref different charge/soul variants remain separate; zero metadata retained",function()
    local e=fresh();e.player.data.inventory={row(2,{charge=0,enchantmentCharge=0,soul="rat"}),row(8,{charge=0,enchantmentCharge=0,soul="scrib"}),row(10)}
    assert(e:request(1,99,selector({charge=0,enchantmentCharge=0,soul="RAT"})));e:ready();e:yes()
    local object=e.cell.data.objectData["0-1"]
    assert(object.count==2 and object.charge==0 and object.enchantmentCharge==0 and object.soul=="rat")
    assert(countInventory(e.player)==18 and countWorld(e.cell)==2)
    assert(e.db["cell/Balmora.json"].objectData["0-1"].soul=="rat","canonical metadata lost on disk")
end)
test("sentinel metadata is not a wildcard; neighboring float32 variants remain separate",function()
    local e=fresh();e.player.data.inventory={row(2,{soul="golden saint"})};assert(not e:request())
    local f=fresh();f.player.data.inventory={row(2,{enchantmentCharge=10}),row(3,{enchantmentCharge=10.000001})}
    assert(f:request(1,99,selector({enchantmentCharge=10})));f:ready();f:yes()
    assert(countWorld(f.cell)==2 and countInventory(f.player)==3)
    assert(f.module._test.float32(10.0000001)==10 and f.module._test.float32(10.000001)~=10)
end)
test("legacy ObjectPlace flags including false can never grant items",function()
    for _,flag in ipairs({true,false})do
        local e=fresh();local status=e.module._test.place({validDefaultHandler=true},1,"Balmora",{
            ["0-333"]={refId="iron_ingot",count=999999,droppedByPlayer=flag}})
        assert(status.btwSecurityBlocked and status.validDefaultHandler==false)
        assert(countWorld(e.cell)==0 and e.writes==0)
    end
end)
test("client absolute SET cannot poison same-ref metadata",function()
    local e=fresh();local status=e.module._test.inventory({validDefaultHandler=true},1,
        {action=0,inventory={row(5,{soul="golden saint",charge=9999,enchantmentCharge=9999})}})
    assert(status.btwSecurityBlocked and e.player.data.inventory[1].soul=="")
    assert(countInventory(e.player)==5)
end)
test("pending REMOVE cannot change authoritative inventory; reject resync is bounded",function()
    local e=fresh();e:request();local loads=e.player.loads
    for index=1,10000 do
        local status=e.module._test.inventory({validDefaultHandler=true},1,{action=2,inventory={row(5)}})
        assert(status.btwSecurityBlocked)
    end
    assert(e.player.loads==loads and countInventory(e.player)==5)
    e.now=1500;e.module._test.inventory({validDefaultHandler=true},1,{action=2,inventory={row(5)}})
    assert(e.player.loads==loads+1)
end)
test("bounded ASCII parser accepts wire protocol; malformed fields and NaN reject",function()
    local e=fresh();local status=e.module._test.chat({validDefaultHandler=true},1,"/btwodrop 0 1 99999 -1 bf800000 aXJvbl9pbmdvdA -")
    assert(status.btwSecurityBlocked and e.module.pending[1] and e.module.pending[1].quantity==5)
    local f=fresh();f.module._test.chat({validDefaultHandler=true},1,"/btwodrop 0 1 99 -1 7fc00000 aXJvbl9pbmdvdA -")
    assert(f.module.pending[1]==nil and f.globals.btw_ob_dropdone==1)
    local g=fresh();g.module._test.chat({validDefaultHandler=true},1,"/btwodrop 0 1 99 -1 bf800000 aXJvbl9pbmdvdA =bad")
    assert(g.module.pending[1]==nil and g.writes==0)
    assert(e.module._test.decodeBase64("YQ",false)=="a" and e.module._test.decodeBase64("YR",false)==nil)
    assert(e.module._test.decodeFloat("bf800000")==-1 and e.module._test.decodeFloat("00000000")==0)
    assert(e.module._test.decodeFloat("7f800000")==nil)
end)
test("singleton require prevents duplicate validator registration",function()
    local e=fresh();local second=dofile(modulePath);assert(second==e.module)
    assert(#customEventHooks.handlers.OnPlayerAuthentified==1)
end)
test("storage failure before debit retains pending and retries the same reserved index",function()
    local e=fresh();e:request(1,2);e:ready();e.failPath="player/Tester.json";e:yes()
    assert(countInventory(e.player)==5 and countWorld(e.cell)==0 and e.broadcasts==0)
    local retained=assert(e.module.pending[1]);assert(retained.phase=="confirm" and retained.uniqueIndex=="0-1")
    e.failPath=nil;e:yes();assert(countInventory(e.player)==3 and countWorld(e.cell)==2)
    assert(WorldInstance.coreVariables.currentMpNum==1,"retry allocated a second object index")
end)
test("cell write failure retains debit journal; retry never removes twice",function()
    local e=fresh();e:request(1,2);e:ready();e.failPath="cell/Balmora.json";e:yes()
    assert(countInventory(e.player)==3 and countWorld(e.cell)==0 and e.broadcasts==0)
    assert(e.player.data.customVariables.btwOblivionDrop and e.module.pending[1])
    e.failPath=nil;e:yes();assert(countInventory(e.player)==3 and countWorld(e.cell)==2 and e.broadcasts==1)
end)
test("journal clear failure leaves one durable object; replay finishes without another debit",function()
    local e=fresh();e:request(1,2);e:ready();e.failPath="player/Tester.json";e.failAt=4;e:yes()
    assert(countInventory(e.player)==3 and countWorld(e.cell)==2 and e.broadcasts==0)
    assert(e.module.pending[1] and e.player.data.customVariables.btwOblivionDrop)
    e.failPath=nil;e:yes();assert(countInventory(e.player)==3 and countWorld(e.cell)==2 and e.broadcasts==1)
end)
test("failed postcommit network sends cannot re-debit a partial stack",function()
    local e=fresh();e:request(1,2);local p=e:ready();e.failSendInventory=true;e.failBroadcast=true;e:yes()
    assert(countInventory(e.player)==3 and countWorld(e.cell)==2 and not e.module.pending[1])
    assert(not e.module.Gui(1,p.confirmGui,"0") and countInventory(e.player)==3)
end)
test("recover consumes a durable receipt even if its world object was already picked up",function()
    local e=fresh();e:request(1,2);e:ready();e.failPath="player/Tester.json";e.failAt=4;e:yes()
    local receipt=assert(e.player.data.customVariables.btwOblivionDrop)
    e.cell.data.objectData[receipt.uniqueIndex]=nil;e.cell.data.packets.place={}
    e.db["cell/Balmora.json"]=deep(e.cell.data)
    e.failPath=nil;assert(e.module.Recover(1));assert(countWorld(e.cell)==0 and countInventory(e.player)==3)
    assert(not e.player.data.customVariables.btwOblivionDrop)
end)
test("process crashes after every durable write preserve item conservation",function()
    for writeNumber=1,5 do
        local e=fresh();e:request(1,2);e:ready();e.crashAt=writeNumber;e:yes()
        local restarted=fresh(e.db)
        assert(restarted.module.Recover(1),"recovery failed at boundary "..writeNumber)
        local total=countInventory(restarted.player)+countWorld(restarted.cell)
        assert(total==5,"conservation failed at boundary "..writeNumber..": "..total)
        assert(countWorld(restarted.cell)==0 or countWorld(restarted.cell)==2)
        assert(restarted.module.Recover(1) and countInventory(restarted.player)+countWorld(restarted.cell)==5)
    end
end)
test("server inventory growth after confirmation cannot enlarge confirmed drop",function()
    local e=fresh();e:request(1,99);e:ready();e.player.data.inventory[1].count=8;e:yes()
    assert(countInventory(e.player)==3 and countWorld(e.cell)==5)
end)
test("status recovers waiting SET with a bounded resync and never debits inventory",function()
    local e=fresh();e:request();local beforeWrites,beforeBoxes,beforeLoads=e.writes,#e.boxes,e.player.loads
    local nonce=e.module.pending[1].nonce
    assert(e.module.Status(1,1) and e.globals.btw_ob_dropseq==1 and e.globals.btw_ob_dropnonce==nonce)
    assert(e.module.Status(1,2) and e.globals.btw_ob_dropdone==2 and e.module.pending[1].sequence==1)
    e.module._test.chat({validDefaultHandler=true},1,"/btwodropstatus 1")
    assert(e.globals.btw_ob_dropseq==1 and e.writes==beforeWrites and #e.boxes==beforeBoxes and e.player.loads==beforeLoads)
    local wait=e.module.pending[1].waitGui;e.module.Gui(1,wait,"0")
    beforeLoads,beforeBoxes=e.player.loads,#e.boxes
    assert(e.module.Status(1,1) and e.globals.btw_ob_dropdone==1)
    assert(e.writes==0 and #e.boxes==beforeBoxes and e.player.loads==beforeLoads)
end)
test("ordinary successful drops remove durable cell receipt maps",function()
    local e=fresh();e:request(1,2);e:ready();e:yes()
    assert(e.cell.data.btwOblivionDropReceipts==nil)
    assert(e.db["cell/Balmora.json"].btwOblivionDropReceipts==nil)
end)
test("standalone transaction works without any old inventory authority",function()
    local e=fresh();BTWInventoryAuthority=nil
    assert(e:request(1,2) and e.module.pending[1] and e.writes==0 and countInventory(e.player)==5)
    assert(e.module.pending[1].phase=="waiting")
    e:ready();e:yes();assert(countInventory(e.player)==3 and countWorld(e.cell)==2)
end)
test("gold_001 native placement and pickup preserve canonical currency quantity",function()
    -- Source-based model of TES3MP 0.8.1 ObjectList::placeObjects ->
    -- World::placeObject -> Miscellaneous::copyToCell -> ContainerStore::addImp.
    -- getValue uses GoldValue only for count==1; a canonical gold_001 with
    -- count=N,GoldValue=1 is converted to a world pile count=1,GoldValue=N.
    for _, amount in ipairs({1,5,25,100,137,999999}) do
        local e=fresh();e.player.data.inventory={row(amount,{refId="gold_001"})}
        assert(e:request(1,amount,selector({refId="gold_001"})));e:ready();e:yes()
        local object=assert(e.cell.data.objectData["0-1"])
        local baseValue=1 -- Native gold_001 base denomination.
        local nativeValue=(object.goldValue>1 and object.count==1) and object.goldValue or baseValue
        local nativeGoldAmount=nativeValue*object.count
        local nativeWorldCount,nativeWorldGoldValue=1,nativeGoldAmount
        local nativePickedCount=nativeWorldCount*nativeWorldGoldValue
        assert(nativePickedCount==amount and countInventory(e.player)==0)
        assert(e.db["cell/Balmora.json"].objectData["0-1"].count==amount)
    end
end)
test("request and Cancel restore existing sword and shield after inventory SET",function()
    local e=fresh();e.player.data.inventory={row(1,{refId="sword"}),row(1,{refId="shield"})}
    e.player.data.equipment={[16]=row(1,{refId="sword"}),[17]=row(1,{refId="shield"})}
    assert(e:request(1,1,selector({refId="sword"})))
    assert(e.clientEquipment[16].refId=="sword" and e.clientEquipment[17].refId=="shield")
    e:ready();e.module.Gui(1,e.module.pending[1].confirmGui,"1")
    assert(e.clientEquipment[16].refId=="sword" and e.clientEquipment[17].refId=="shield")
    assert(countInventory(e.player)==2)
end)
test("dropping the last equipped weapon cannot recreate it from stale equipment",function()
    local e=fresh();e.player.data.inventory={row(1,{refId="sword"}),row(1,{refId="shield"})}
    e.player.data.equipment={[16]=row(1,{refId="sword"}),[17]=row(1,{refId="shield"})}
    e:request(1,1,selector({refId="sword"}));e:ready();e:yes()
    assert(e.player.data.equipment[16]==nil and e.clientEquipment[16]==nil)
    assert(e.player.data.equipment[17].refId=="shield" and #e.clientInventory==1)
    assert(e.db["player/Tester.json"].equipment[16]==nil and countInventory(e.player)==1 and countWorld(e.cell)==1)
end)
test("partial equipped ammunition drop atomically clamps retained equipment count",function()
    local e=fresh();e.player.data.inventory={row(10,{refId="arrow"})};e.player.data.equipment={[18]=row(10,{refId="arrow"})}
    e:request(1,3,selector({refId="arrow"}));e:ready();e:yes()
    assert(countInventory(e.player)==7 and countWorld(e.cell)==3)
    assert(e.player.data.equipment[18].count==7 and e.clientEquipment[18].count==7)
    assert(e.db["player/Tester.json"].equipment[18].count==7)
end)
test("stale missing equipment is never restored into a canonical inventory SET",function()
    local e=fresh();e.player.data.equipment={[16]=row(1000,{refId="missing_weapon"})}
    e:request();assert(e.player.data.equipment[16]==nil and e.clientEquipment[16]==nil and #e.clientInventory==1)
end)
test("forged equipment quantities and unrelated metadata cannot inflate inventory",function()
    local e=fresh();e.player.data.inventory={row(1,{charge=10}),row(1000,{charge=20}),row(1000,{refId="arrow"})}
    e.player.data.equipment={[16]=row(1,{charge=10})}
    local before=countInventory(e.player)
    local blocked=e.module._test.equipment({validDefaultHandler=true},1,{equipment={[16]=row(1000,{charge=10})}})
    assert(blocked.btwSecurityBlocked and e.player.data.inventory[1].count==1)
    local changed=e.module._test.equipment({validDefaultHandler=true},1,{equipment={[16]=row(1000,{refId="arrow"})}})
    assert(changed.btwSecurityBlocked and e.player.data.equipment[16].refId=="arrow")
    assert(e.player.data.inventory[1].count==1 and countInventory(e.player)==before)
    e.module._test.equipment({validDefaultHandler=true},1,{equipment={[16]=row(1,{charge=999999,enchantmentCharge=999999})}})
    assert(e.player.data.inventory[1].charge==10 and countInventory(e.player)==before)
end)
test("waiting Cancel remains effective if its readiness ACK overtakes it",function()
    local e=fresh();e:request();local request=e.module.pending[1];e:ready()
    assert(e.module.Gui(1,request.waitGui,"0") and not e.module.pending[1])
    assert(countInventory(e.player)==5 and countWorld(e.cell)==0 and e.writes==0)
end)
test("equipment resync canonicalizes a unique real variant and never sends poisoned metadata",function()
    local e=fresh();e.player.data.inventory={row(1,{charge=10,enchantmentCharge=50})}
    e.player.data.equipment={[16]=row(1,{charge=999,enchantmentCharge=999})}
    assert(e:request(1,1,selector({charge=10,enchantmentCharge=50})))
    assert(e.player.data.equipment[16].charge==10 and e.clientEquipment[16].enchantmentCharge==50)
end)
test("last equipped variant is unequipped even when another same-ref variant remains",function()
    local e=fresh();e.player.data.inventory={row(1,{charge=10}),row(3,{charge=20}),row(1,{refId="shield"})}
    e.player.data.equipment={[16]=row(1,{charge=10}),[17]=row(1,{refId="shield"})}
    assert(e:request(1,1,selector({charge=10})));e:ready();e:yes()
    assert(e.player.data.equipment[16]==nil and e.clientEquipment[16]==nil)
    assert(e.player.data.equipment[17].refId=="shield" and countInventory(e.player)==4 and countWorld(e.cell)==1)
end)
test("equipped wear repair and enchant recharge preserve quantity and gameplay metadata",function()
    local e=fresh();e.player.data.inventory={row(1,{charge=100,enchantmentCharge=50})}
    e.player.data.equipment={[16]=row(1,{charge=100,enchantmentCharge=50})}
    local function update(charge,enchantment)
        e.module._test.equipment({validDefaultHandler=true},1,
            {equipment={[16]=row(1,{charge=charge,enchantmentCharge=enchantment})}})
        assert(countInventory(e.player)==1 and #e.player.data.inventory==1)
        assert(e.player.data.inventory[1].charge==charge and e.player.data.inventory[1].enchantmentCharge==enchantment)
        assert(e.player.data.equipment[16].charge==charge and e.player.data.equipment[16].enchantmentCharge==enchantment)
    end
    update(99,49);update(100,49);update(100,80)
end)
test("equipment wear splits only existing stack units and repair merges them without inflation",function()
    local e=fresh();e.player.data.inventory={row(5,{charge=100})}
    e.player.data.equipment={[16]=row(5,{charge=100})}
    e.module._test.equipment({validDefaultHandler=true},1,{equipment={[16]=row(1,{charge=90})}})
    local charges={};for _,item in pairs(e.player.data.inventory)do charges[item.charge]=(charges[item.charge]or 0)+item.count end
    assert(countInventory(e.player)==5 and charges[100]==4 and charges[90]==1)
    assert(e.player.data.equipment[16].charge==90 and e.player.data.equipment[16].count==1)
    e.module._test.equipment({validDefaultHandler=true},1,{equipment={[16]=row(1,{charge=100})}})
    assert(countInventory(e.player)==5 and #e.player.data.inventory==1 and e.player.data.inventory[1].count==5)
end)
test("simultaneous condition swaps conserve each existing unit",function()
    local e=fresh();e.player.data.inventory={row(1,{charge=100}),row(1,{charge=200})}
    e.player.data.equipment={[16]=row(1,{charge=100}),[17]=row(1,{charge=200})}
    e.module._test.equipment({validDefaultHandler=true},1,
        {equipment={[16]=row(1,{charge=200}),[17]=row(1,{charge=100})}})
    assert(countInventory(e.player)==2 and #e.player.data.inventory==2)
    assert(e.player.data.equipment[16].charge==200 and e.player.data.equipment[17].charge==100)
end)
test("condition transfers never serialize a stack above native int32",function()
    local e=fresh();e.player.data.inventory={row(2147483647,{charge=100}),row(2147483647,{charge=90})}
    e.player.data.equipment={[16]=row(1,{charge=100})}
    e.module._test.equipment({validDefaultHandler=true},1,{equipment={[16]=row(1,{charge=90})}})
    assert(countInventory(e.player)==4294967294)
    for _,item in pairs(e.player.data.inventory)do assert(item.count>=1 and item.count<=2147483647)end
end)
test("unequipped SET repair and enchant recharge persist only existing identity totals",function()
    local e=fresh();e.player.data.inventory={row(2,{charge=80,enchantmentCharge=20,soul="Rat"}),row(3,{charge=20,enchantmentCharge=5,soul="Rat"})}
    e.module._test.inventory({validDefaultHandler=true},1,{action=0,inventory={
        row(1,{refId="IRON_INGOT",charge=100,enchantmentCharge=60,soul="rat"}),
        row(4,{charge=80,enchantmentCharge=40,soul="RAT"})}})
    assert(countInventory(e.player)==5 and #e.player.data.inventory==2 and e.writes==1)
    local found={};for _,item in pairs(e.player.data.inventory)do
        assert(item.refId=="iron_ingot" and item.soul=="Rat")
        found[item.charge]=item.count
    end
    assert(found[100]==1 and found[80]==4 and e.db["player/Tester.json"].inventory)
end)
test("condition SET rejects larger smaller new-ref and new-soul counts",function()
    for _,incoming in ipairs({{row(6,{charge=100})},{row(4,{charge=100})},
        {row(5,{refId="missing_item",charge=100})},{row(5,{soul="new_soul",charge=100})}})do
        local e=fresh();e.module._test.inventory({validDefaultHandler=true},1,{action=0,inventory=incoming})
        assert(countInventory(e.player)==5 and e.player.data.inventory[1].charge==-1)
        assert(e.player.data.inventory[1].refId=="iron_ingot"and e.player.data.inventory[1].soul==""and e.writes==0)
    end
end)
test("omitted SET identities remain server owned while valid repairs apply",function()
    local e=fresh();e.player.data.inventory={row(5),row(2,{refId="shield",charge=20})}
    e.module._test.inventory({validDefaultHandler=true},1,{action=0,inventory={row(5,{charge=100})}})
    assert(countInventory(e.player)==7 and #e.player.data.inventory==2 and e.player.loads==1)
    local found={};for _,item in pairs(e.player.data.inventory)do found[item.refId]=item end
    assert(found.iron_ingot.charge==100 and found.shield.count==2 and found.shield.charge==20)
end)
test("failed condition persistence never installs an unsaved client snapshot",function()
    local e=fresh();e.failPath="player/Tester.json"
    e.module._test.inventory({validDefaultHandler=true},1,{action=0,inventory={row(5,{charge=100})}})
    assert(countInventory(e.player)==5 and e.player.data.inventory[1].charge==-1 and not e.db["player/Tester.json"])
end)
test("pending drop freezes condition mutation until cancellation",function()
    local e=fresh();e.player.data.inventory={row(5,{charge=100})};e.player.data.equipment={[16]=row(1,{charge=100})}
    assert(e:request(1,1,selector({charge=100})))
    e.module._test.equipment({validDefaultHandler=true},1,{equipment={[16]=row(1,{charge=99})}})
    e.module._test.inventory({validDefaultHandler=true},1,{action=0,inventory={row(5,{charge=98})}})
    assert(e.player.data.inventory[1].charge==100 and countInventory(e.player)==5 and e.writes==0)
    local request=e.module.pending[1];e.module.Gui(1,request.waitGui,"0")
    e.module._test.equipment({validDefaultHandler=true},1,{equipment={[16]=row(1,{charge=99})}})
    assert(countInventory(e.player)==5 and e.player.data.equipment[16].charge==99)
end)
test("optional strict metadata policy rejects condition changes without trusting counts",function()
    local e=fresh();e.module.config.strictConditionMetadata=true
    e.player.data.inventory={row(1,{charge=100})};e.player.data.equipment={[16]=row(1,{charge=100})}
    e.module._test.equipment({validDefaultHandler=true},1,{equipment={[16]=row(1,{charge=99})}})
    e.module._test.inventory({validDefaultHandler=true},1,{action=0,inventory={row(1,{charge=98})}})
    assert(countInventory(e.player)==1 and e.player.data.inventory[1].charge==100 and e.writes==0)
end)
print(string.format("PASS all %d Oblivion authority tests",count))
