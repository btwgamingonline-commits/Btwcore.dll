local root=assert(arg[1])
package.path=root..'/scripts/?.lua;'..package.path
unpack=unpack or table.unpack
local sent={}
local function noop()end
customCommandHooks={registerCommand=noop}
customEventHooks={registerValidator=noop,registerHandler=noop}
tes3mp={
 ClearClientGlobals=function()sent={}end,
 AddClientGlobalInteger=function(name,value)sent[name]=value end,
 SendClientScriptGlobal=function(pid)assert(pid==1)end
}
local online=true
Players={[1]={IsLoggedIn=function()return online end,data={}}}
local ss={id=11,challenge=22,coreVersion=0x00030669}
package.loaded['custom.oblivion']={GetSession=function()return ss end}
local skills=require('custom.btwSkills')
assert(skills.config.brutalCombat225==true)
skills.SyncSpellforge=function()return true end
skills.SetOblivionSession(1,11,22)
local function refresh(value)
 assert(skills.RefreshBrutalPermission225(1))
 assert((sent.btw_sf_brutalepoch225>0)==value)
end
refresh(false)
ss.verifiedAt=1900000000;refresh(true)
local epoch=sent.btw_sf_brutalepoch225
refresh(true);assert(sent.btw_sf_brutalepoch225==epoch)
ss.coreVersion=0x00030668;refresh(false)
ss.coreVersion=0x0003066A;refresh(true)
ss.challenge=23;refresh(false)
ss.challenge=22;ss.rejected=true;refresh(false)
ss.rejected=nil;skills.config.brutalCombat225=false;refresh(false)
skills.config.brutalCombat225=true;refresh(true)
skills.ClearOblivionSession99(1);refresh(false)
online=false;assert(not skills.RefreshBrutalPermission225(1))
print('PASS verified Brutal permission publication, stable epoch, older client and session rejection')
