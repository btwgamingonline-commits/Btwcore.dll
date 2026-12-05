-- Exercise the production grant publisher and registered server validator.
local root=assert(arg[1])
package.path=root..'/scripts/?.lua;'..package.path
unpack=unpack or table.unpack
local sent,validators={},{}
local function noop() end
customCommandHooks={registerCommand=noop}
customEventHooks={registerValidator=function(event,fn)
    validators[event]=validators[event] or {};table.insert(validators[event],fn)
end,registerHandler=noop,makeEventStatus=function(d,c)return {validDefaultHandler=d,validCustomHandlers=c}end}
tes3mp={ClearClientGlobals=function()sent={}end,AddClientGlobalInteger=function(n,v)sent[n]=v end,
    SendClientScriptGlobal=function(pid)assert(pid==1)end}
Players={[1]={IsLoggedIn=function()return true end,data={}}}
local session={id=11,challenge=21,coreVersion=0x0003066B}
package.loaded['custom.oblivion']={GetSession=function()return session end}
local skills=require('custom.btwSkills')
skills.SyncSpellforge=function()return true end
skills.SetOblivionSession(1,11,21)
local function refresh(native,movement)
    assert(skills.RefreshBrutalPermission225(1))
    assert((sent.btw_sf_nativeepoch227>0)==native)
    if native then assert(sent.btw_sf_nativeepoch227==sent.btw_sf_brutalepoch225)end
    assert((sent.btw_sf_moveepoch227>0)==(movement==true))
    if movement then assert(sent.btw_sf_moveepoch227==sent.btw_sf_nativeepoch227)end
end
assert(skills.config.nativeCombat227==false)
assert(skills.config.nativeBrutal44==false)
refresh(false)
session.verifiedAt=1900000000;refresh(false)
skills.config.nativeCombat227=true;refresh(true)
assert(sent.btw_sf_brutal44epoch==0)
skills.config.nativeBrutal44=true;refresh(true)
assert(sent.btw_sf_brutal44epoch==sent.btw_sf_nativeepoch227)
session.coreVersion=0x0003066A;refresh(false);assert(sent.btw_sf_brutalepoch225>0)
assert(sent.btw_sf_brutal44epoch==0)
session.coreVersion=0x0003066B;refresh(true)
skills.config.nativeMovement227=true;refresh(true,true)
skills.config.nativeCombat227=false;refresh(false)
skills.config.nativeMovement227=false;skills.config.nativeCombat227=true;refresh(true)
session.rejected=true;refresh(false)
session.rejected=nil;refresh(true)
session.challenge=72;refresh(false)
session.challenge=21;refresh(true)
skills.ClearOblivionSession99(1);refresh(false)
local rules=assert(validators.OnClientScriptGlobal)
local function validate(tableOfGlobals)
    for _,fn in ipairs(rules)do local status=fn({},1,tableOfGlobals);if status then return status end end
end
for _,id in ipairs({'btw_ob_session','btw_ob_challenge','btw_sf_oblivion','btw_sf_oblivionchallenge',
    'btw_sf_consumeepoch','btw_sf_brutalepoch225','BTW_SF_NATIVEEPOCH227','btw_sf_moveepoch227',
    'BTW_SF_BRUTAL44EPOCH','btw_sf_protocol'})do
    local status=assert(validate({[id]={}}));assert(status.btwSecurityBlocked and not status.validDefaultHandler and not status.validCustomHandlers)
end
assert(not validate({ordinaryQuestGlobal={}}))
assert(not validate({}));assert(not validate(nil))
print('PASS native opt-in from verified server, revocation, reserved globals and unchanged quest globals')
