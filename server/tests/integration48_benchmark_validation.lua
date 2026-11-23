-- CPU-only microbenchmark of the actual Lua module with mocked TES3MP I/O.
-- Does not measure network/disk latency, game FPS, or a running server.
-- texlua server/tests/benchmark_validation.lua server/scripts/custom/btwDropConfirm.lua
local modulePath=assert(arg[1])
local fixturePath=assert(arg[0]):gsub('benchmark_validation.lua$','test_drop_authority.lua')
local savedArg=arg;arg={modulePath,'--fixture'}
local fresh=dofile(fixturePath);arg=savedArg
local function row(id,n)return{refId=id,count=n,charge=-1,enchantmentCharge=-1,soul=''}end
print('CPU-only Lua mock benchmark; no disk/network/Windows game runtime')
for _,size in ipairs({128,1000,5000})do
    local e=fresh();local inventory={row('iron_ingot',5)}
    for i=2,size do inventory[i]=row('bench_item_'..tostring(i),1)end
    e.player.data.inventory=inventory
    local equipment={}
    for slot=0,18 do equipment[slot]=row('bench_item_'..tostring(size-slot),1)end
    e.player.data.equipment=equipment
    local sequence=0
    local function dropCancel()
        sequence=sequence+1
        assert(e:request(sequence,1))
        assert(e.module.Gui(1,e.module.pending[1].waitGui,'0'))
    end
    local function equip()
        e.module._test.equipment({validDefaultHandler=true,validCustomHandlers=true},1,{equipment=equipment})
    end
    for _=1,5 do dropCancel();equip()end
    local loops=100
    local started=os.clock();for _=1,loops do dropCancel()end
    local dropMs=(os.clock()-started)*1000/loops
    started=os.clock();for _=1,loops do equip()end
    local equipMs=(os.clock()-started)*1000/loops
    local total=0;for _,item in pairs(e.player.data.inventory)do total=total+item.count end
    assert(total==size+4 and e.writes==0)
    print(string.format('rows=%d loops=%d request+cancel_mean_ms=%.4f equipment19_mean_ms=%.4f writes=0',size,loops,dropMs,equipMs))
end
