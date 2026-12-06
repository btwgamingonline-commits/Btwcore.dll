-- Exercise the deployed exclusive reservation rule using the original auction scenarios.
local root=assert(arg[1])
package.preload["custom.btwAuctionCore"]=function()return dofile(root.."/server/btwAuctionCore.lua")end
local file=assert(io.open(root.."/source/auction/upstream80/tests/test_timed_core.lua","rb"))
local source=file:read("*a");file:close()
local start=assert(source:find("\ntest('timed sell stores",1,true))
local getScenario=assert((loadstring or load)(source:sub(1,start).."\nreturn scenario","@auction_test_fixture"))
local scenario=getScenario()
local t=scenario()
local lot=t.list()
t.open(1);t.open(2)
t.open(3);t.players.Fred={}
assert(not t.m:quote(3,"bid",lot.id,lot.version,0,250,0))
local first=assert(t.m:quote(1,"bid",lot.id,lot.version,0,250,0))
local second,reason=t.m:quote(2,"bid",lot.id,lot.version,0,300,0)
assert(not second and type(reason)=="string")
assert(t.amount("Bob","gold_001")==1500 and not lot.bidder)
t.m:cancelQuote(1,first.token)
local nextBid=assert(t.m:quote(2,"bid",lot.id,lot.version,0,300,0))
assert(t.m:confirm(2,nextBid.token));local balance=t.amount("Eve","gold_001")
assert(lot.bidder=="Eve" and lot.price==300 and lot.bidCount==1)
assert(not t.m:confirm(1,first.token));assert(t.amount("Eve","gold_001")==balance)
print("PASS concurrent bidders, release, superseded confirmation, one escrow debit")

local trade=scenario()
local fixed=trade.list(0)
trade.open(1)
local sold=assert(trade.m:quote(1,"buy",fixed.id,fixed.version))
assert(trade.m:confirm(1,sold.token))
trade.m:snapshot(0,0,0)
assert(not trade.m:quote(0,"cancel",fixed.id,fixed.version))
local C=require("custom.btwAuctionCore")
-- A stale pending return for a closed lot can survive on an older server.
trade.disk.transactions["stale-return"]={
    id="stale-return",op="cancel",owner="Alice",listing=fixed.id,item=C.copy(fixed.item),
    status="pending",sequence=100,time=trade.clock
}
trade.restart()
local applied=trade.applyCount
for _=1,4 do trade.m:tick()end
assert(trade.m.state.transactions["stale-return"].status=="aborted")
assert(trade.applyCount==applied and trade.amount("Alice","iron_sword")==2)
assert(trade.amount("Bob","iron_sword")==1 and not trade.m:busy("Alice"))
print("PASS bought lot cannot return its item to the seller, including recovery")
