local root=assert(arg[1])
local setup=assert(io.open(root..'/server/tests/test_best_attack82.lua')):read('*a'):match('^(.-)local S=dofile')
local scenario=[[
local live,changes,packetsSent={},{},{}
local changeAction
function tes3mp.ClearSpellbookChanges(pid)assert(pid==1);changes={} end
function tes3mp.SetSpellbookChangesAction(pid,action)assert(pid==1);changeAction=action end
function tes3mp.AddSpell(pid,id)assert(pid==1);changes[#changes+1]=id end
function tes3mp.SendSpellbookChanges(pid)
    assert(pid==1)
    packetsSent[#packetsSent+1]=changeAction
    if changeAction==enumerations.spellbook.REMOVE then
        for _,id in ipairs(changes)do live[id:lower()]=nil end
    else
        -- The client SET path preserves abilities and powers.
        for _,id in ipairs(changes)do live[id:lower()]=true end
    end
end
function p:LoadSpellbook()
    tes3mp.ClearSpellbookChanges(1)
    tes3mp.SetSpellbookChangesAction(1,enumerations.spellbook.SET)
    for _,id in ipairs(p.data.spellbook)do tes3mp.AddSpell(1,id) end
    tes3mp.SendSpellbookChanges(1)
end
local S=dofile(root..'/server/btwSkills.lua')
local c,n=4
for i,d in ipairs(S.Effects.catalog[c])do
    if not d.disabled and not d.active and S.GetSkillSpellId(c,i,3) then n=i;break end
end
assert(n)
local first=S.GetSkillSpellId(c,n,1):lower()
local second=S.GetSkillSpellId(c,n,2):lower()
local third=S.GetSkillSpellId(c,n,3):lower()
p.data.spellbook={S.classes[c].first,first,'unrelated_ability'}
p.data.btwSkills.points=100
live[first]=true;live.unrelated_ability=true
local nonce=0
local function learn()
    now=now+1;nonce=nonce+1
    assert(commands.btwskills(1,{'btwskills','learn',tostring(nonce),tostring(c),tostring(n)}))
    fire('OnGUIAction',1,9275,'0')
end
learn()
assert(not live[first] and live[second] and live.unrelated_ability)
assert(packetsSent[#packetsSent-1]==2 and packetsSent[#packetsSent]==0)
p.failSave=true
local before=#packetsSent
learn()
assert(#packetsSent==before and live[second] and not live[third])
p.failSave=false;live[first]=true
learn()
assert(not live[first] and not live[second] and live[third] and live.unrelated_ability)
assert(S.GetSkillLevel(1,c,n)==3)
print('PASS immediate passive I -> II -> III, stale lower rank, save rollback, unrelated ability preserved')
]]
assert(load(setup..scenario,'Spellforge passive ranks'))()
