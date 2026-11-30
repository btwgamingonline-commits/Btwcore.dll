local path=assert(arg[1])
local function trigger(name,args)
    local status=customEventHooks.triggerValidators(name,args)
    customEventHooks.triggerHandlers(name,status,args)
end
local cases={
    {name="before-start",beforeStart=true},
    {name="missing-json"},
    {name="empty-root",data={}},
    {name="wrong-root-type",data=true},
    {name="wrong-fractions-type",data={fractions=true}},
    {name="valid-leader",data={fractions={Legion={master="leader"}}},reward=true},
}
for _,case in ipairs(cases) do
    print("Faction case: "..case.name)
    customEventHooks=dofile("source/vendor/tes3mp_0_8_1/rc48_security/customEventHooks.lua")
    customCommandHooks={registerCommand=function()end}
    color={fractionToRus={Empire="Legion"},Vanilla="",Empire="",Warning="",Default=""}
    config={dataPath="test"}
    local record=case.data
    local mapSends,rewards,stats=0,0,0
    local function contains(t,needle)
        for _,v in pairs(t)do if v==needle then return true end end
        return false
    end
    tableHelper={containsValue=contains}
    jsonInterface={
        load=function(file)
            if file=="custom/RPGMap.json" then return {["0, -7"]="Empire"} end
            assert(file=="custom/RPGLeaders.json");return record
        end,
        save=function()error("Faction login must preserve the data files")end,
    }
    Players={[1]={accountName="LEADER",data={mapExplored={"0, -7"},settings={staffRank=0}}}}
    logicHandler={RunConsoleCommandOnPlayer=function(pid,cmd)
        assert(pid==1 and cmd=='additem "gold_001" 20000')
        rewards=rewards+1
    end}
    tes3mp={
        LoadMapTileImageFile=function(x,y,file)
            assert(x=="0" and y=="-7" and file=="test/map/EmpireMain/0, -7.png")
        end,
        SendWorldMap=function(pid,others,skip)
            assert(pid==1 and others==false and skip==false)
            mapSends=mapSends+1
        end,
        MessageBox=function()end,
        GetExteriorX=function()return 0 end,
        GetExteriorY=function()return -7 end,
        GetObjectRefId=function()return "o_war" end,
        CustomMessageBox=function(_,id,message)
            assert(id==1339 and message:find("Legion",1,true));stats=stats+1
        end,
    }
    dofile(path)
    if not case.beforeStart then trigger("OnServerPostInit",{}) end
    trigger("OnPlayerAuthentified",{1})
    trigger("OnPlayerAuthentified",{1})
    trigger("OnPlayerCellChange",{1})
    assert(mapSends==2 and rewards==(case.reward and 1 or 0))
    record={}
    trigger("OnObjectActivate",{1})
    trigger("OnPlayerAuthentified",{1})
    assert(stats==1 and mapSends==3 and rewards==(case.reward and 1 or 0))
end
print("PASS faction login, map, reload, no JSON writes and one unchanged leader payout")
