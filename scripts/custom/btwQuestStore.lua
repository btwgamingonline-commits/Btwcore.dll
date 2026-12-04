-- RC74: save only the CURRENT authoritative account. No sidecars, backup
-- promotion, login hooks or restoration of an older character snapshot.
local M={}
local function same(a,b)
    if type(a)~=type(b)then return false end
    if type(a)~="table"then return a==b end
    for k,v in pairs(a)do if not same(v,b[k])then return false end end
    for k in pairs(b)do if a[k]==nil then return false end end
    return true
end
local function accountPath(p)
    local n=p and p.accountFile
    if type(n)~="string"or n==""or n:find("[/\\%z]")or n=="."or n==".."then return nil end
    return "player/"..n
end
-- JSON object keys (e.g. zero-based equipment slots) may read as strings.
-- Compare their serialized meaning without changing the player's tables.
local function canonical(t)
    -- CoreScripts can round fractional position/condition values to 14
    -- significant digits during JSON serialization. Keep integer counts,
    -- journal indices and all other fields exact during read-back.
    if type(t)=="number"and t==t and math.abs(t)<math.huge and t~=math.floor(t)then
        return tonumber(string.format("%.14g",t)),true
    end
    if type(t)~="table"then return t end
    local out={}
    for k,v in pairs(t)do
        local key=type(k)=="number"and tostring(k)or k
        if out[key]~=nil then return nil,false end
        local child,ok=canonical(v);if ok==false then return nil,false end
        out[key]=child
    end
    return out,true
end
function M.saveAccount(p,data)
    local n=accountPath(p)
    local writer=jsonInterface and (jsonInterface.quicksave or jsonInterface.save)
    if not n or not writer or type(data)~="table"then return false end
    local ok,result=pcall(writer,n,data)
    if not ok or result~=true then return false end
    -- Do not read or promote any alternate file. A failed verification never
    -- authorizes an ACK, reward, inventory change or an automatic file rewrite.
    if not jsonInterface.load then return false end
    local readok,value=pcall(jsonInterface.load,n)
    if not readok or type(value)~="table"then return false end
    local expected,good=canonical(data);local actual,valid=canonical(value)
    return good~=false and valid~=false and same(expected,actual)
end
function M.commit(p,profile)
    local c=p and p.data and p.data.customVariables
    local t=c and c.btwQuestTransport
    if not t or t.profile~=profile then return false end
    return M.saveAccount(p,p.data)
end
M.same=same
return M
