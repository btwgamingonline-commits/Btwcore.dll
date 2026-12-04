-- Catalog publisher regression: use real 220/221 module and complete catalog.
local root=assert(arg[1])
package.preload['custom.btwSkillCatalog']=function()return dofile(root..'/server/btwSkillCatalog.lua')end
Players={[1]={},[2]={},[3]={}}
local all,packets,buffer={},0,0
local row,eff={},{}
tes3mp={ClearRecords=function()row={} eff={} buffer=0 end,
 SetRecordType=function(n)assert(n==22)end,
 SendRecordDynamic=function()assert(buffer<=1000);packets=packets+1 end}
for _,k in ipairs({'Id','Name','Subtype','Cost','Flags'})do tes3mp['SetRecord'..k]=function(v)row[k]=v end end
for _,k in ipairs({'Id','Attribute','Skill','RangeType','Area','Duration','MagnitudeMin','MagnitudeMax'})do
 tes3mp['SetRecordEffect'..k]=function(v)eff[k]=v end
end
tes3mp.AddRecordEffect=function()row.effects=row.effects or {};row.effects[#row.effects+1]=eff;eff={}end
tes3mp.AddRecord=function()
 assert(row.Id and row.Subtype~=nil and row.effects and #row.effects>0,row.Id)
 if row.Subtype==1 then
  assert(row.Cost==0 and row.Flags==0,row.Id)
  for _,e in ipairs(row.effects)do assert(e.Duration==0 and e.RangeType==0,row.Id)end
 end
 assert(not all[row.Id:lower()],row.Id);all[row.Id:lower()]=row;row={};eff={};buffer=buffer+1
end
local E=dofile(root..'/server/btwSkillEffects.lua')
E.SendRecords(1)
local count,abilities=0,0
for _,r in pairs(all)do count=count+1;if r.Subtype==1 then abilities=abilities+1 end end
local hasRift=E.catalog[4][28] and E.catalog[4][28].gladiatorSlow or false
local masteryRanks={};local extraMasteryRanks=0
for _,d in ipairs(E.catalog[2])do if d.elementMasteryLevels224 then
 assert(d.maxLevel==10 and #d.elementMasteryLevels224==10)
 masteryRanks[#masteryRanks+1]=d;extraMasteryRanks=extraMasteryRanks+9
end end
assert(#masteryRanks==3 and extraMasteryRanks==27)
assert(count==(hasRift and 4241 or 4221)+extraMasteryRanks and abilities==(hasRift and 2319 or 2309)+extraMasteryRanks and packets==5)
assert(all['btw_skill_5_11_i'].effects[1].Id==82)
assert(all['btw_skill_5_11_i'].Subtype==1)
assert(all['btw_arrow87'].Subtype==0)
local function reset()all={};packets=0;buffer=0 end
config={enforceDataFiles=true}
clientDataFiles={'Morrowind.esm','addon.esp'}
tes3mp.GetDataFileEnforcementState=function()return true end
local crc='0x9CC5DC4A'
jsonInterface={load=function()return {{['Morrowind.esm']={'0xE51A367F'}},{['addon.esp']={crc}}}end}
reset();E=dofile(root..'/server/btwSkillEffects.lua');E.SendRecords(2)
assert(packets==(hasRift and 1 or 0))
assert((next(all)~=nil)==hasRift)
if hasRift then
 assert(all.btw_cast_4_28_i and all.btw_skill_4_28_x and not all.btw_cast_8_8_iii)
end
local expected=hasRift and 20 or 0
for _,d in ipairs(masteryRanks)do
 assert(not all[(d.id..'_I'):lower()]) -- the original static rank stays static
 for _,rank in ipairs({'II','III','IV','V','VI','VII','VIII','IX','X'})do
  local id=(d.id..'_'..rank):lower()
  assert(all[id]and all[id].Subtype==1 and E.WasPublished(2,id),id)
 end
 expected=expected+9
end
local overlayCount=0;for _ in pairs(all)do overlayCount=overlayCount+1 end
assert(overlayCount==expected and overlayCount==47)
assert(E.WasPublished(2,'btw_skill_5_11_I'))
crc='0x00000000';reset();E=dofile(root..'/server/btwSkillEffects.lua')
E.SendRecords(3,{['btw_skill_5_11_i']=true})
assert(packets==1 and all['btw_skill_5_11_i'].effects[1].Duration==0)
E.SendRecords(3,{['btw_skill_5_11_i']=true});assert(packets==1)
print('PASS Spellforge 224: 4268 definitions in bounded batches; 47 new overlay records, including all 27 elemental mastery ranks')
