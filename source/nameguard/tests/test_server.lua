-- texlua source/tests/test_server.lua PROJECT_ROOT [BASELINE_SCRIPTS]
local root = assert(arg[1])
table.insert(package.searchers or package.loaders, 1, function(name)
 if name:sub(1,7)=="custom." then return loadfile(root.."/server/"..name:sub(8)..".lua") end
end)
local clock = 1000
os.time = function() return clock end
config = { dataPath = "/server/data", databaseType = "json" }
local fold = require("custom.btwNameGuardCasefold")
local files, writes, kicks = {}, {}, {}
local snapshot = {version=1,updated=clock,entries={},conflicts={}}
local heartbeat={version=1,updated=clock,revision=string.rep("a",32)}
local revisionNumber=0
local function publish()
    revisionNumber=revisionNumber+1
    heartbeat.revision=string.format("%032x",revisionNumber)
    heartbeat.updated=snapshot.updated;snapshot.revision=heartbeat.revision
end
local function add(name)
    files[name..".json"] = "ORIGINAL_PASSWORD_AND_DATA"
    snapshot.entries[fold(name)] = name..".json"
end
add("Арранус"); add("Alice"); add("Ёж")
publish()
jsonInterface = {
    load = function(file)
        if file == "custom/nameguard/index.json" then return snapshot end
        if file == "custom/nameguard/status.json" then return heartbeat end
        local data=files[file:sub(8)]
        return data and {login={passwordHash=data}} or nil
    end,
    ioLibrary = { open = function(path)
        local name=path:match("/player/(.+)$")
        if files[name] then return {close=function() end} end
        return nil
    end }
}
jsonInterface.save=function(file,data)
    local name=file:sub(8);writes[#writes+1]=name;files[name]=type(data)=="table" and "NEW" or data;return true
end
jsonInterface.quicksave=jsonInterface.save
tes3mp = {
    GetCaseInsensitiveFilename=function(_,name)
        -- Reproduce buggy native resolver: ASCII lower, Cyrillic case untouched.
        for f in pairs(files) do if f:lower()==name:lower() then return f end end
        return "invalid"
    end,
    Kick=function(pid) kicks[pid]=true end,
    SendMessage=function() end,
    LogMessage=function() end
}
local validators, handlers = {}, {}
customEventHooks = {
    registerValidator=function(event,fn) validators[event]=validators[event] or {};table.insert(validators[event],fn) end,
    registerHandler=function(event,fn) handlers[event]=handlers[event] or {};table.insert(handlers[event],fn) end,
    makeEventStatus=function(a,b)return {validDefaultHandler=a,validCustomHandlers=b}end
}
Players = {}
local prototype = {
    Register=function(self) self.loggedIn=true;self.registered=true end,
    CreateAccount=function(self)self.hasAccount=jsonInterface.save("player/"..self.accountFile,"NEW");end,
    SaveToDrive=function(self) if self.hasAccount then jsonInterface.save("player/"..self.accountFile,"SAVE") end end,
    QuicksaveToDrive=function(self) if self.hasAccount then jsonInterface.quicksave("player/"..self.accountFile,"SAVE") end end,
    LoadFromDrive=function(self) self.data=jsonInterface.load("player/"..self.accountFile) end,
    IsLoggedIn=function(self)return self.loggedIn==true end
}
-- Optional integration with actual baseline constructor/CreateAccount (unmodified).
if arg[2] then
    local baseline=arg[2]
    package.preload.config=function()return config end
    package.preload.fileHelper=function()return {fixFilename=function(s)return s end}end
    package.preload.tableHelper=function()return {fixNumericalKeys=function()end}end
    package.preload["player.base"]=function()return {__init=function(self,pid,name)self.pid=pid;self.accountName=name;self.data={login={}}end,Register=prototype.Register}end
    class=function(_,base)return setmetatable({}, {__index=base})end
    enumerations={log={INFO=1,ERROR=2}}
    logicHandler={GetChatName=function(pid)return tostring(pid)end}
    local real=dofile(baseline.."/player/json.lua")
    -- Keep Load/Save real too: mocks provide storage; ensure table-shaped data.
    prototype=real
end
Player=prototype
if arg[3] == "--with-legacy" then
    package.preload["custom.btwCasefold"]=function()return fold end
    local legacy=dofile(assert(arg[2]).."/custom/btwAccountNames.lua")
    assert(legacy.install())
end
local guard=require("custom.btwNameGuard")
assert(guard.install())
local function make(pid,name)
    local p=setmetatable({pid=pid,accountName=name,accountFile=name..".json",hasAccount=false,data={login={}}},{__index=Player})
    if Player.__init then Player.__init(p,pid,name) end
    Players[pid]=p;return p
end
local function connect(p)
    local status={validDefaultHandler=true,validCustomHandlers=true}
    for _,v in ipairs(validators.OnPlayerConnect)do status=v(status,p.pid) end
    return status.validDefaultHandler
end
local count=0
local function test(label,fn)fn();count=count+1;print("PASS "..label)end
test("Existing alias loads original password data without auto-authentication",function()
    local p=make(100,"арраНус");assert(connect(p));p:LoadFromDrive()
    assert(p.data.login.passwordHash=="ORIGINAL_PASSWORD_AND_DATA" and not p.loggedIn and #writes==0)
    Players[100]=nil
end)
test("Cyrillic mixed case binds original, registration and creation rejected",function()
    local p=make(1,"арраНус");assert(connect(p));assert(p.hasAccount and p.accountFile=="Арранус.json")
    assert(p:Register()==false);assert(p:CreateAccount()==false)
    assert(files["Арранус.json"]=="ORIGINAL_PASSWORD_AND_DATA" and #writes==0)
    Players[1]=nil
end)
test("ASCII mixed case binds original",function()
    local p=make(2,"aLiCe");assert(connect(p) and p.hasAccount and p.accountFile=="Alice.json")
    assert(p:Register()==false and #writes==0);Players[2]=nil
end)
test("Yo case maps correctly and E stays distinct",function()
    assert(guard.key("ЁЖ")==guard.key("ёж"));assert(guard.key("Ёж")~=guard.key("Еж"))
    local p=make(3,"ёЖ");assert(connect(p) and p.accountFile=="Ёж.json");Players[3]=nil
end)
test("New name reserved, simultaneous case variant blocked",function()
    local p=make(4,"Новый");assert(connect(p));p:Register();assert(p.registered)
    local other=make(5,"ноВый");assert(not connect(other));assert(other:CreateAccount()==false)
    p:CreateAccount();assert(p.hasAccount and files["Новый.json"]=="NEW")
    assert(#writes==1);Players[4]=nil;Players[5]=nil
end)
test("Created account protected before next Python scan",function()
    local p=make(6,"ноВЫй");assert(connect(p) and p.hasAccount and p.accountFile=="Новый.json")
    assert(p:Register()==false and #writes==1);Players[6]=nil
end)
test("No reservation means no direct CreateAccount",function()
    local p=make(7,"Bypass");assert(p:CreateAccount()==false);assert(not files["Bypass.json"]);Players[7]=nil
end)
test("Name changed during chargen cannot overwrite",function()
    local p=make(8,"FreeName");assert(connect(p));p:Register();p.accountName="Арранус";p.accountFile="Арранус.json"
    assert(p:CreateAccount()==false);assert(files["Арранус.json"]=="ORIGINAL_PASSWORD_AND_DATA");Players[8]=nil
end)
test("Direct NTFS-style case hit blocks before snapshot update",function()
    files["justAdded.json"]="ORIGINAL"
    local p=make(9,"justAdded");assert(connect(p) and p.hasAccount);assert(p:Register()==false);Players[9]=nil
end)
test("Stale service snapshot rejects new accounts, existing still resolves",function()
    clock=clock+10;local p=make(10,"LateNew");assert(not connect(p));assert(p:CreateAccount()==false)
    local q=make(11,"АРРАНУС");assert(connect(q) and q.hasAccount);Players[10]=nil;Players[11]=nil
end)
test("Conflicting account files fail closed",function()
    clock=clock+1;snapshot.updated=clock;snapshot.conflicts[guard.key("Арранус")]=true
    publish()
    local p=make(12,"Арранус");assert(not connect(p));Players[12]=nil
    snapshot.conflicts={};clock=clock+1;snapshot.updated=clock
    publish()
end)
test("Invalid names rejected consistently",function()
    for _,name in ipairs({"", " leading", "trailing ", "../evil", "CON", "lpt9",string.rep("А",32),"bad\0name",string.char(208)})do
        assert(not guard.valid(name),name)
    end
    assert(guard.valid(string.rep("Я",31)))
end)
test("Save filename cannot be rebound",function()
    local p=make(13,"Alice");assert(connect(p));p.accountFile="Арранус.json";assert(p:SaveToDrive()==false)
    assert(files["Арранус.json"]=="ORIGINAL_PASSWORD_AND_DATA");Players[13]=nil
end)
test("Disconnect releases pending reservation",function()
    local p=make(14,"Release");assert(connect(p));
    for _,fn in ipairs(handlers.OnPlayerDisconnect)do fn({},14)end
    Players[14]=nil;local q=make(15,"reLEASE");assert(connect(q));Players[15]=nil
end)
assert(files["Арранус.json"]=="ORIGINAL_PASSWORD_AND_DATA")
print("PASS "..count.." server integration scenarios")
