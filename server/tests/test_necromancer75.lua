local root=assert(arg[1]);package.path=root..'/server/?.lua;'..package.path
package.preload['custom.btwNecroConfig75']=function()return dofile(root..'/server/btwNecroConfig75.lua')end
local now,ms=1000,0;os.time=function()return now end
local function copy(t)if type(t)~='table'then return t end;local o={};for k,v in pairs(t)do o[k]=copy(v)end;return o end
local levels,classes={},{[1]=3,[2]=4};for n=1,31 do levels[n]=0 end
local function player(name)return {accountName=name,pid=1,IsLoggedIn=function()return true end,
 data={spellbook={},stats={healthCurrent=100},skills={Conjuration={base=0}}},cellsLoaded={'A'},summons={}}end
Players={[1]=player('Некромант'),[2]=player('Наблюдатель')}
local saves,deletes,spawned,buffs,crit,timers,ai=0,0,0,0,0,0,0
local cells={};local function cell(name)
 local c={description=name,data={objectData={},packets={}},GetAuthority=function()return 2 end}
 function c:QuicksaveToDrive()saves=saves+1 end
 function c:DeleteObjectData(uid)self.data.objectData[uid]=nil end
 cells[name]=c;return c
end
local a,b=cell('A'),cell('B');LoadedCells=cells
local handlers,validators,commands={},{},{}
customEventHooks={registerHandler=function(n,f)handlers[n]=handlers[n]or {};table.insert(handlers[n],f)end}
customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
local function fire(event,...)for _,f in ipairs(handlers[event]or {})do f({},...)end end
local globals,tmp={},{}
tes3mp={GetCell=function()return 'A'end,GetPosX=function()return 0 end,GetPosY=function()return 0 end,GetPosZ=function()return 0 end,
 GetRotZ=function()return 0 end,ClearClientGlobals=function()tmp={}end,AddClientGlobalInteger=function(k,v)assert(v>=0 and v<=8388607,k);tmp[k]=v end,
 SendClientScriptGlobal=function(pid)globals[pid]=copy(tmp)end,GetMillisecondsSinceServerStart=function()return ms end,
 CreateTimerEx=function()timers=timers+1;return 0 end,StartTimer=function(t)assert(t==0)end,RestartTimer=function(t,delay)assert(t==0 and delay==1000)end}
enumerations={ai={FOLLOW=4},spellbook={ADD=1,REMOVE=2}}
packetBuilder={AddObjectSpawn=function(uid,o)assert(o.summon==nil,'native same-key auto-summon must be stripped');spawned=spawned+1 end}
local failDelete=false;local failCreate=false;local serial=0
logicHandler={LoadCell=function(name)LoadedCells[name]=cells[name]end,
 CreateObjectAtLocation=function(name,location,obj,kind)
  if failCreate then return end;assert(kind=='spawn');serial=serial+1;local uid='0-'..serial
  -- Match real CoreScripts: CreateObjectAtLocation discards custom keys.
  local o={refId=obj.refId,location=copy(location)};LoadedCells[name].data.objectData[uid]=o
  packetBuilder.AddObjectSpawn(uid,o);return uid
 end,
 DeleteObjectForEveryone=function(name,uid)if failDelete then error('retry')end;assert(LoadedCells[name].data.objectData[uid]);deletes=deletes+1;LoadedCells[name]:DeleteObjectData(uid)end,
 SetAIForActor=function(c,uid,action,pid)assert(action==4 and pid==1);ai=ai+1;c.data.objectData[uid].ai={owner=pid}end}
local M=dofile(root..'/server/btwNecroSummons75.lua').Install(function(pid)return classes[pid]end,function(pid,c,n)return levels[n]end,
 function(pid)assert(pid==1);buffs=buffs+1 end,function(pid)assert(pid==1);crit=crit+1 end)
assert(timers==1);M.Install();assert(timers==1)
for l=1,10 do assert(M.Count(l)==1+math.floor(l/2))end;assert(M.Count(0)==0)
assert(M.Limit(1)==1)
Players[1].data.spellbook={'O_s_blood_SPEED_X'};assert(M.Limit(1)==6);Players[1].data.spellbook={}
local C=M.Config;for id in pairs(C.summonTierBonuses)do table.insert(Players[1].data.spellbook,id:upper())end;assert(M.Limit(1)==16)
-- Existing saved nodes remain and four separate spell aliases map to ten levels.
local cat=dofile(root..'/server/btwSkillCatalog.lua');assert(#cat[3]==31 and cat[3][26].reanimate73)
for n,spell in pairs(C.summonNodes)do assert(cat[3][n].summon75==spell and cat[3][n].maxLevel==10 and cat[3][n].mechanicOnly)end
-- Highest owned tier, not additive stacking; no unlearned passive leaks.
assert(next(M.Effects(1))==nil)
levels[13]=10;local e=M.Effects(1).Class_Necro_Speed[1].effects[1];assert(e.id==79 and e.arg==4 and e.magnitude==250)
levels[13]=0;table.insert(Players[1].data.spellbook,'O_S_SUMMON_SPEED_2');e=M.Effects(1).Class_Necro_Speed[1].effects[1];assert(e.magnitude==50)
levels[13]=1;e=M.Effects(1).Class_Necro_Speed[1].effects[1];assert(e.magnitude==50)
for _,g in ipairs(C.groups)do
 local ids={};for id,d in pairs(g.spells)do local suffix=tonumber(id:match('_(%d+)$'));assert(suffix==d.tier);assert(not ids[d.tier]);ids[d.tier]=true end
 levels[g.node]=10
end
local all=M.Effects(1);assert(all.Class_Necro_Light[1].effects[1].id==41 and all.Class_Necro_Shock[1].effects[1].id==92)
assert(all.Class_Necro_Sanctuary[1].effects[1].magnitude==280 and all.Class_Necro_Magic[1].effects[1].magnitude==80)
for _,arr in pairs(all)do for _,fx in ipairs(arr[1].effects)do assert(fx.id~=10 and fx.id~=5 and fx.id~=130)end end
for skill,ref in pairs({[0]='skeleton',[200]='skeleton_warrior_4',[1600]='skeleton_warrior_15',[2000]='skeleton_warrior_15',[3000]='skeleton_warrior_15'})do
 Players[1].data.skills.Conjuration.base=skill;assert(M.RefId(1,'warrior')==ref)
end
local spell='summon_necr_skelet';levels[1]=0;assert(not M.Cast(1,spell));levels[1]=10
assert(not M.Cast(2,spell));assert(M.Cast(1,spell));assert(spawned==6 and buffs==1 and crit==1)
local function count()local n=0;for _ in pairs(Players[1].summons)do n=n+1 end;return n end
assert(count()==6);local first='0-1';local o=a.data.objectData[first];assert(o.btwSummon75.expires==1600)
-- Initial spawn is normal, and reloading strips native summon while preserving durable owner metadata.
packetBuilder.AddObjectSpawn(first,o);assert(spawned==7 and o.summon)
local g=globals[1];assert(g.btw_ns75_count==6 and g.btw_ns75_1left==600)
local cmd={'btwsummons75',tostring(g.btw_ns75_epoch),tostring(g.btw_ns75_session),'expire',tostring(o.btwSummon75.token)}
ms=1000;assert(M.Report(1,cmd));assert(count()==6,'fast client cannot shorten lifetime')
cmd[2]='1';assert(not M.Report(1,cmd));cmd[2]=tostring(g.btw_ns75_epoch);assert(not M.Report(2,cmd))
-- Repair server-owner/list loss without granting ownership from a reporting player.
o.summon=nil;Players[1].summons[first]=nil;Players[2].summons[first]=o.refId
M.Poll();assert(o.summon.summoner.playerName=='Некромант'and Players[1].summons[first]and not Players[2].summons[first])
-- Repair preserves hold/attack AI when owner did not change; no writes/sends for 1000 idle polls.
local saved,aiBefore,rev=saves,ai,globals[1].btw_ns75_rev
local scans=0;local recover=M.Recover;M.Recover=function(c)scans=scans+1;return recover(c)end
for i=1,1000 do M.Poll()end;assert(saves==saved and ai==aiBefore and globals[1].btw_ns75_rev==rev and scans==0)
-- Moves across cells are followed by UID; no source-cell duplicates counted.
b.data.objectData[first]=o;a.data.objectData[first]=nil;M.Poll();assert(count()==6)
-- Recast replaces a whole type, never leaks old instances; full limit evicts oldest managed summons.
assert(not M.Cast(1,spell));now=1015;assert(M.Cast(1,spell));assert(count()==6 and not b.data.objectData[first])
levels[2]=10;levels[3]=10;levels[27]=10
assert(M.Cast(1,'summon_necr_archer'));assert(count()==12)
assert(M.Cast(1,'summon_necr_mage'));assert(count()==16)
assert(M.Cast(1,'summon_necr_spirit'));assert(count()==16)
-- Limit downgrades remove extras. Non-managed vanilla summons and raised corpses untouched.
a.data.objectData['77-0']={refId='npc',btwReanimate73={phase='active'}}
a.data.objectData['78-0']={refId='rat',summon={spellId='other',summoner={uniqueIndex='9-0'}}}
Players[1].data.spellbook={};M.Poll();assert(count()==1 and a.data.objectData['77-0']and a.data.objectData['78-0'])
-- Disconnect works even when host's IsLoggedIn still returns true.
fire('OnPlayerDisconnect',1);assert(count()==0)
M.Poll();assert(count()==0)
fire('OnPlayerAuthentified',1);now=1030;assert(M.Cast(1,spell));assert(count()==1)
now=1630;M.Poll();assert(count()==0,'server deadline works without a DLL/report')
-- Retry failed deletion; no lost ledger. Cell load cleanup runs before native spawn.
now=1700;assert(M.Cast(1,spell));failDelete=true;now=2300;M.Poll();assert(count()==1);failDelete=false;M.Poll();assert(count()==0)
local stale={owner='Некромант',session=1,epoch=0,token=88,expires=99999,spell=spell}
a.data.objectData['99-1']={refId='skeleton',btwSummon75=stale}
local called=false;local class={LoadInitialCellData=function(c,pid)assert(not c.data.objectData['99-1']);called=true end}
M.WrapCellClass(class);class.LoadInitialCellData(a,1);assert(called)
-- Old attached script's summons removed, unrelated vanilla NPC summons retained.
a.data.objectData['99-2']={refId='skeleton',summon={spellId=spell,summoner={playerName='offline'}}};M.Recover(a);assert(not a.data.objectData['99-2'])
now=2400;assert(M.Cast(1,spell));local missing;for uid in pairs(Players[1].summons)do missing=uid end;a.data.objectData[missing]=nil;M.Poll();assert(count()==0,'missing actors must leave no stale owner/HUD entry')
failCreate=true;now=2500;assert(not M.Cast(1,spell));assert(count()==0)
failCreate=false;now=2600;assert(M.Cast(1,spell));local uid;for k in pairs(Players[1].summons)do uid=k end
local oldPlayers=Players;Players={};fire('OnPlayerDisconnect',1);assert(not a.data.objectData[uid],'last-player logout must clear durable object even without a broadcast pid');Players=oldPlayers
print('PASS necromancer75: 4 summons/10 levels,13 supplied buff families,correct effect IDs,Conjuration tiers,16 army cap,1000 idle polls,owner repair,cell moves,expiry,disconnect,retry,restart cleanup')
