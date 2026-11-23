"""Adapter tests with Lua 5.1, saved receipts, real packet-shaped fences and fake clock.

This exercises the server side of the contract. The C/native observer is tested
separately: the simulated ACK below is only emitted when a test applies a SET.
"""
from pathlib import Path
import json
import unittest
from lupa.lua51 import LuaRuntime

ROOT = Path(__file__).resolve().parents[1]

class Server:
    def __init__(self):
        self.lua = LuaRuntime(unpack_returned_tuples=True)
        self.lua.execute('package.path=' + json.dumps(str(ROOT/'server/scripts/?.lua;')) + '..package.path')
        self.lua.execute(r'''
            clock=1000;millis=0;handlers={};validators={};commands={};memory={};sent={};packets={};drafts={};kicked={};timers={};loads={};online={[0]=true,[1]=true,[2]=true}
            os.time=function()return clock end
            function cp(x)if type(x)~='table'then return x end;local y={}for k,v in pairs(x)do y[k]=cp(v)end return y end
            memory['custom/quests_items.json']={{refId='quest_sword'}}
            jsonInterface={load=function(p)return cp(memory[p])end,save=function(p,v)memory[p]=cp(v);return true end}
            enumerations={log={WARN=2},inventory={SET=0}}
            customEventHooks={registerHandler=function(n,f)handlers[n]=f end,
                registerValidator=function(n,f)validators[n]=validators[n]or{};table.insert(validators[n],f)end,
                makeEventStatus=function(a,b)return{validDefaultHandler=a,validCustomHandlers=b}end}
            function validate(n,pid,packet)local e={validDefaultHandler=true,validCustomHandlers=true};for _,f in ipairs(validators[n]or{})do e=f(e,pid,packet)or e end;return e end
            customCommandHooks={registerCommand=function(n,f)commands[n]=f end}
            tes3mp={GetModDir=function()return '/nonexistent/btw-test'end,LogMessage=function()end,
                GetCell=function()return 'Balmora, Dralasa Nithryon: Pawnbroker'end,
                GetMillisecondsSinceServerStart=function()return millis%4294967296 end,
                SendMessage=function(pid,s)table.insert(sent,{pid=pid,text=s})end,Kick=function(pid)kicked[pid]=true end,
                CreateTimerEx=function(name,ms,sig)assert(sig=='');table.insert(timers,{name=name,ms=ms});return #timers end,
                StartTimer=function(id)timers[id].started=(timers[id].started or 0)+1 end,
                StopTimer=function(id)timers[id].stopped=true end,
                ClearInventoryChanges=function(pid)drafts[pid]={}end,
                SetInventoryChangesAction=function(pid,action)assert(action==0)end,
                SendInventoryChanges=function(pid)table.insert(packets,{pid=pid,items=cp(drafts[pid])})end}
            packetBuilder={AddPlayerInventoryItemChange=function(pid,it)table.insert(drafts[pid],cp(it))end}
            Players={}
            for pid,name in pairs({[0]='Alice.json',[1]='Bob.json',[2]='Eve.json'})do
                Players[pid]={accountFile=name,data={inventory={},spellbook={'trade_tier_10'},equipment={},customVariables={}},
                    IsLoggedIn=function()return online[pid]end,LoadInventory=function()error('unguarded inventory push')end,
                    LoadEquipment=function()end}
            end
            Players[0].data.inventory={{refId='iron_sword',count=2,charge=73,enchantmentCharge=12.5,soul='winged twilight'}}
            Players[1].data.inventory={{refId='gold_001',count=600},{refId='gold_001',count=400}}
            Players[2].data.inventory={{refId='gold_001',count=1000}}
            function total(pid,ref)local n=0;for _,v in pairs(Players[pid].data.inventory)do if v.refId==ref then n=n+v.count end end;return n end
            cfg=require('custom.btwAuctionConfig');cfg.auctionDurations={10,900,3600,21600,86400}
            adapter=require('custom.btwAuction');adapter.OnServerPostInit()
        ''')
        self.g = self.lua.globals()
        self.req = {0:0,1:0,2:0}
        self.sid = {}

    def rows(self, pid, start=0):
        return [v.text.strip().split('|') for _,v in self.g.sent.items() if v.pid==pid and v.text.startswith('@BA2|')][start:]

    def command(self,pid,op,*args,req=None):
        if req is None:
            self.req[pid]+=1;req=self.req[pid]
        before=len(self.g.sent)
        cmd=['btwauction',str(self.sid.get(pid,0)),str(req),op]+[str(x)for x in args]
        self.g.adapter.command(pid,self.lua.table_from(cmd))
        rows=[v.text.strip().split('|')for i,v in self.g.sent.items()if i>before and v.pid==pid and v.text.startswith('@BA2|')]
        for r in rows:
            if r[3]=='B':self.sid[pid]=int(r[1])
        return rows

    def ready(self,pid):
        self.g.adapter.ready(pid,self.lua.table_from(['btwauctionready','2']))

    def open(self,pid):
        rows=self.command(pid,'hello2')
        assert any(r[3]=='B'for r in rows),rows
        return rows

    def quote(self,pid,op,id,version=0,count=0,price=0,currency=0,mode=0,duration=0):
        rows=self.command(pid,'quote',op,id,version,count,price,currency,mode,duration)
        return next((r for r in rows if r[3]=='Q'),None)

    def confirm(self,pid,q):
        return self.command(pid,'confirm',q[4])

    def ack(self,pid,token=None,role=None):
        if token is None:token=self.g.Players[pid].data.customVariables.btwAuctionSync.token
        for r in ([role]if role else ['p','o','w','s']):
            self.g.adapter.syncAck(pid,self.lua.table_from(['btwauctionack',str(token),r]))

    def advance(self,seconds,ack=True):
        if ack:
            for pid in [0,1,2]:
                if self.g.online[pid] and self.g.Players[pid].data.customVariables.btwAuctionSync is not None:self.ack(pid)
        self.g.clock+=seconds;self.g.millis+=int(seconds*1000)
        self.g.BTWAuction_Tick_v2()

    def market(self):
        states=[v for k,v in self.g.memory.items() if k.startswith('custom/MarketPlace/BTWAuction') and v.state is not None]
        return max(states,key=lambda v:v.generation).state

    def lot(self):
        return next(v for _,v in self.market().listings.items())

    def sell(self,mode=0,duration=0):
        self.open(0)
        q=self.quote(0,'sell',1,0,1,250,1,mode,duration)
        assert q,q
        rows=self.confirm(0,q)
        assert any(r[3]=='D'for r in rows),rows
        return self.lot()

    def total(self,pid,ref='gold_001'):
        return self.g.total(pid,ref)

class SyncTests(unittest.TestCase):
    def test_wire_v2_and_fixed_packet_contract(self):
        s=Server();lot=s.sell();r=s.command(0,'page',0,0)
        b=next(v for v in r if v[3]=='B');m=next(v for v in r if v[3]=='M')
        self.assertEqual(len(b),17);self.assertEqual(len(m),23)
        self.assertEqual(m[17:],['0','0','0','0','0','0'])
        self.assertGreater(int(b[16]),0)
        p=s.g.packets[len(s.g.packets)];sentinel=p['items'][len(p['items'])]
        self.assertEqual(sentinel.refId,'__btwauction_sync_v2');self.assertEqual(sentinel.count,0)
        self.assertEqual(sentinel.charge,s.g.Players[0].data.customVariables.btwAuctionSync.token)
        self.assertEqual(s.total(0,'iron_sword'),1)
        self.assertTrue(all(v.refId!='__btwauction_sync_v2'for _,v in s.g.memory['player/Alice.json'].inventory.items()))

    def test_ack_and_minimum_time_both_required(self):
        s=Server();lot=s.sell();s.open(1)
        s.ack(0);s.advance(1,ack=False)
        self.assertIsNone(s.quote(0,'sell',1,0,1,100,1))
        s.advance(1,ack=False)
        self.assertIsNotNone(s.quote(0,'sell',1,0,1,100,1))

    def test_both_inventory_and_world_channel_ack_are_required(self):
        s=Server();s.sell();s.ack(0,role='p');s.advance(5,ack=False)
        self.assertIsNone(s.quote(0,'sell',1,0,1,100,1))
        self.assertIsNotNone(s.g.Players[0].data.customVariables.btwAuctionSync)
        s.ack(0,role='o');s.ack(0,role='w');s.advance(1,ack=False)
        self.assertIsNotNone(s.g.Players[0].data.customVariables.btwAuctionSync)
        s.ack(0,role='s');s.advance(1,ack=False)
        self.assertIsNone(s.g.Players[0].data.customVariables.btwAuctionSync)
        self.assertIsNotNone(s.quote(0,'sell',1,0,1,100,1))

    def test_missing_wrong_and_foreign_ack_never_unlock(self):
        s=Server();s.sell();token=s.g.Players[0].data.customVariables.btwAuctionSync.token
        s.ack(0,token+1);s.ack(1,token);s.advance(30,ack=False)
        self.assertIsNone(s.quote(0,'sell',1,0,1,100,1))
        self.assertIsNotNone(s.g.Players[0].data.customVariables.btwAuctionSync)
        self.assertGreaterEqual(len(s.g.packets),2)
        s.ack(0,token);s.advance(1,ack=False)
        self.assertIsNone(s.g.Players[0].data.customVariables.btwAuctionSync)

    def test_all_inventory_transfer_paths_are_fenced(self):
        s=Server();s.sell()
        for event in ['OnPlayerInventory','OnPlayerEquipment','OnContainer','OnObjectPlace','OnObjectSpawn','OnObjectDelete','OnObjectActivate','OnPlayerItemUse','OnRecordDynamic','OnGUIAction']:
            e=s.g.validate(event,0,s.lua.table_from({'inventory':s.lua.table_from([{'refId':'iron_sword','count':2}])}))
            self.assertFalse(e.validDefaultHandler,event);self.assertFalse(e.validCustomHandlers,event)
        self.assertEqual(s.total(0,'iron_sword'),1)
        s.advance(2)
        self.assertTrue(s.g.validate('OnPlayerInventory',0,s.lua.table_from({})).validDefaultHandler)

    def test_close_and_reconnect_cannot_evade_guard(self):
        s=Server();s.sell();old=s.g.Players[0].data.customVariables.btwAuctionSync.token
        s.command(0,'close');s.open(0)
        self.assertIsNone(s.quote(0,'sell',1,0,1,100,1))
        s.g.adapter.OnPlayerDisconnect(None,0);s.g.adapter.OnPlayerAuthentified(None,0)
        s.ready(0);new=s.g.Players[0].data.customVariables.btwAuctionSync.token
        self.assertGreater(new,old);s.ack(0,old);s.advance(5,ack=False)
        s.open(0);self.assertIsNone(s.quote(0,'sell',1,0,1,100,1))
        s.ack(0,new);s.advance(1,ack=False)
        self.assertIsNotNone(s.quote(0,'sell',1,0,1,100,1))

    def test_conflicting_request_is_rejected_without_cache_poisoning(self):
        s=Server();s.open(0);q=s.quote(0,'sell',1,0,1,250,1);req=s.req[0]
        bad=s.command(0,'quote','sell',1,0,1,999,1,0,0,req=req)
        self.assertTrue(any(r[3]=='E'for r in bad))
        replay=s.command(0,'quote','sell',1,0,1,250,1,0,0,req=req)
        self.assertEqual(next(r for r in replay if r[3]=='Q'),q)
        self.assertFalse(any(r[3]=='E'for r in replay));self.assertEqual(s.total(0,'iron_sword'),2)

    def test_refund_updates_token_and_old_ack_does_not_release(self):
        s=Server();lot=s.sell(1,10);s.advance(2);s.open(1);s.open(2)
        q=s.quote(1,'bid',lot.id,lot.version,0,250);self.assertIsNotNone(q);s.confirm(1,q)
        old=s.g.Players[1].data.customVariables.btwAuctionSync.token
        s.advance(2);lot=s.lot();q=s.quote(2,'bid',lot.id,lot.version,0,300);s.confirm(2,q)
        self.assertEqual(s.total(1),1000);new=s.g.Players[1].data.customVariables.btwAuctionSync.token
        self.assertGreater(new,old);s.ack(1,old);s.advance(2,ack=False)
        s.command(1,'page',0,0)
        self.assertIsNone(s.quote(1,'bid',lot.id,s.lot().version,0,350))
        self.assertTrue(any('перебили' in v.text for _,v in s.g.sent.items() if v.pid==1))

    def test_timer_settles_while_no_gui_is_open(self):
        s=Server();lot=s.sell(1,10);s.advance(2);s.open(1)
        q=s.quote(1,'bid',lot.id,lot.version,0,250);s.confirm(1,q)
        s.command(0,'close');s.command(1,'close');s.advance(10)
        self.assertEqual(s.lot().status,'sold')
        self.assertEqual(s.total(1,'iron_sword'),1);self.assertEqual(s.total(0),250)
        self.assertGreater(s.g.timers[1].started,1)

    def test_offline_outbid_refund_waits_for_native_ready_after_login(self):
        s=Server();lot=s.sell(1,10);s.advance(2);s.open(1);s.open(2)
        q=s.quote(1,'bid',lot.id,lot.version,0,250);s.confirm(1,q)
        s.g.adapter.OnPlayerDisconnect(None,1);s.g.online[1]=False
        lot=s.lot();q=s.quote(2,'bid',lot.id,lot.version,0,300);s.confirm(2,q)
        self.assertEqual(s.total(1),750)
        s.g.online[1]=True;s.g.adapter.OnPlayerAuthentified(None,1);s.advance(1,ack=False)
        self.assertEqual(s.total(1),750)
        s.ready(1);self.assertEqual(s.total(1),1000)
        s.ready(1);s.advance(1);self.assertEqual(s.total(1),1000)

    def test_buy_then_immediate_resell_is_blocked_until_set_ack(self):
        s=Server();lot=s.sell();s.advance(2);s.open(1)
        q=s.quote(1,'buy',lot.id,lot.version);s.confirm(1,q)
        self.assertEqual(s.total(1,'iron_sword'),1)
        rows=s.command(1,'page',0,0)
        sword=next(r for r in rows if r[3]=='I'and bytes.fromhex(r[7]).decode()=='iron_sword')
        self.assertIsNone(s.quote(1,'sell',int(sword[5]),0,1,300,1))
        s.advance(30,ack=False)
        self.assertIsNone(s.quote(1,'sell',int(sword[5]),0,1,300,1))
        s.ack(1);s.advance(1,ack=False)
        q=s.quote(1,'sell',int(sword[5]),0,1,300,1);self.assertIsNotNone(q);s.confirm(1,q)
        self.assertEqual(s.total(1,'iron_sword'),0)
        self.assertEqual(sum(v.item.count for _,v in s.market().listings.items()if v.status=='open'),1)

    def test_saved_fence_survives_adapter_restart(self):
        s=Server();s.sell();old=s.g.Players[0].data.customVariables.btwAuctionSync.token
        s.lua.execute("package.loaded['custom.btwAuction']=nil;adapter=require('custom.btwAuction');adapter.OnServerPostInit()")
        s.advance(10,ack=False)
        self.assertIsNotNone(s.g.Players[0].data.customVariables.btwAuctionSync)
        s.g.adapter.OnPlayerAuthentified(None,0);s.ready(0)
        new=s.g.Players[0].data.customVariables.btwAuctionSync.token
        self.assertGreater(new,old);s.ack(0,old);s.advance(3,ack=False)
        s.open(0);self.assertIsNone(s.quote(0,'sell',1,0,1,300,1))
        s.ack(0,new);s.advance(1,ack=False)
        self.assertIsNotNone(s.quote(0,'sell',1,0,1,300,1))

    def test_expiry_offline_winner_is_delivered_once_only_after_ready(self):
        s=Server();lot=s.sell(1,10);s.advance(2);s.open(1)
        q=s.quote(1,'bid',lot.id,lot.version,0,250);s.confirm(1,q)
        s.g.adapter.OnPlayerDisconnect(None,1);s.g.online[1]=False;s.advance(15)
        self.assertEqual(s.lot().status,'processing');self.assertEqual(s.total(1,'iron_sword'),0)
        self.assertEqual(s.total(0),0)
        s.g.online[1]=True;s.g.adapter.OnPlayerAuthentified(None,1);s.advance(1)
        self.assertEqual(s.total(1,'iron_sword'),0)
        s.ready(1);self.assertEqual(s.total(1,'iron_sword'),1);self.assertEqual(s.total(0),250)
        s.ready(1);s.advance(1);self.assertEqual(s.total(1,'iron_sword'),1)
        self.assertEqual(s.total(0),250)

    def test_confiscation_of_another_guarded_player_is_blocked(self):
        s=Server();s.sell()
        s.g.Players[1].confiscationTargetName='Alice'
        s.lua.execute("logicHandler={GetPlayerByName=function(name)if name=='Alice'then return Players[0]end end}")
        self.assertFalse(s.g.validate('OnGUIAction',1,1).validDefaultHandler)
        self.assertTrue(s.g.adapter.isSynchronizing(0));self.assertFalse(s.g.adapter.isSynchronizing(1))
        s.advance(2)
        self.assertTrue(s.g.validate('OnGUIAction',1,1).validDefaultHandler)

    def test_deferred_seller_credit_does_not_fence_before_delivery(self):
        s=Server();lot=s.sell();s.advance(2)
        s.g.adapter.OnPlayerDisconnect(None,0);s.g.online[0]=False;s.open(1)
        q=s.quote(1,'buy',lot.id,lot.version);s.confirm(1,q)
        self.assertEqual(s.total(0),0)
        s.g.online[0]=True;s.g.adapter.OnPlayerAuthentified(None,0)
        self.assertFalse(s.g.adapter.isSynchronizing(0))
        s.ready(0);self.assertEqual(s.total(0),250)
        self.assertTrue(s.g.adapter.isSynchronizing(0))

    def test_unresolved_wal_before_pin_fences_inventory_and_custom_writers(self):
        s=Server()
        s.lua.execute("Players[0].data.inventory[1].refId='$dynamic_missing';logicHandler={IsGeneratedRecord=function(ref)return ref=='$dynamic_missing'end,GetRecordStoreByRecordId=function()return nil end,GetPlayerByName=function(name)if name=='Alice'then return Players[0]end end}")
        s.open(0);q=s.quote(0,'sell',1,0,1,250,1);self.assertIsNotNone(q)
        rows=s.confirm(0,q);self.assertTrue(any(r[3]=='E'for r in rows))
        self.assertIsNone(s.g.Players[0].data.customVariables.btwAuctionSync)
        self.assertEqual(len(s.g.packets),0)
        self.assertEqual(s.total(0,'$dynamic_missing'),2)
        self.assertTrue(s.g.adapter.isSynchronizing(0))
        for event in ['OnPlayerInventory','OnPlayerEquipment','OnContainer','OnObjectPlace','OnObjectSpawn','OnObjectDelete','OnObjectActivate','OnPlayerItemUse','OnRecordDynamic','OnGUIAction']:
            self.assertFalse(s.g.validate(event,0,s.lua.table_from({})).validDefaultHandler,event)
        s.g.Players[1].confiscationTargetName='Alice'
        self.assertFalse(s.g.validate('OnGUIAction',1,1).validDefaultHandler)
        s.ack(0,1);s.advance(30,ack=False)
        self.assertTrue(s.g.adapter.isSynchronizing(0))
        self.assertEqual(s.total(0,'$dynamic_missing'),2)

    def test_reserved_fence_marker_is_never_accepted_from_client(self):
        s=Server();s.open(0)
        packet=s.lua.eval("{inventory={{refId='__btwauction_sync_v2',count=0,charge=1}}}")
        self.assertFalse(s.g.validate('OnPlayerInventory',0,packet).validDefaultHandler)

    def test_player_write_uncertainty_never_republishes_item(self):
        s=Server();s.open(0);q=s.quote(0,'sell',1,0,1,250,1)
        s.lua.execute("local real=jsonInterface.save;jsonInterface.save=function(path,value)if path=='player/Alice.json'then return false end;return real(path,value)end")
        rows=s.confirm(0,q)
        self.assertFalse(any(r[3]=='D'for r in rows));self.assertTrue(s.g.kicked[0])
        self.assertEqual(s.total(0,'iron_sword'),2)
        self.assertFalse(any(v.status=='open'for _,v in s.market().listings.items()))
        self.assertFalse(s.g.validate('OnPlayerInventory',0,s.lua.table_from({})).validDefaultHandler)

    def test_sync_clear_write_failure_stays_fenced(self):
        s=Server();s.sell();s.ack(0)
        s.lua.execute("local real=jsonInterface.save;jsonInterface.save=function(path,value)if path=='player/Alice.json'then return false end;return real(path,value)end")
        s.advance(2,ack=False)
        self.assertTrue(s.g.kicked[0]);self.assertIsNotNone(s.g.Players[0].data.customVariables.btwAuctionSync)
        self.assertFalse(s.g.validate('OnPlayerInventory',0,s.lua.table_from({})).validDefaultHandler)

    def test_owner_can_cancel_only_before_first_bid(self):
        s=Server();lot=s.sell(1,10);s.advance(2)
        q=s.quote(0,'cancel',lot.id,lot.version);self.assertIsNotNone(q)
        s.command(0,'cancel',q[4]);s.open(1)
        q=s.quote(1,'bid',lot.id,lot.version,0,250);s.confirm(1,q)
        self.assertIsNone(s.quote(0,'cancel',lot.id,s.lot().version))
        self.assertEqual(s.total(0,'iron_sword'),1)

if __name__=='__main__':unittest.main(verbosity=2)
