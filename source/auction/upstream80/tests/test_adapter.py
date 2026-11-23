"""Real compiled C DLL state <-> Lua5.1 adapter, with packet-shaped native ACK.
No Windows renderer is simulated: inventory packet processing is represented by
stripping the sentinel then calling the public InventoryApplied ABI function.
"""
from pathlib import Path
import ctypes as C
import json
import subprocess
import tempfile
import unittest
from test_server_sync import Server
ROOT=Path(__file__).resolve().parents[1]

class Item(C.Structure):
 _fields_=[(n,C.c_uint32)for n in ['id','version','count','price','currency','blocked','mine','busy']]+[('charge',C.c_int32),('enchantmentCharge',C.c_double)]+[(n,C.c_char*k)for n,k in [('refId',161),('soul',161),('owner',256),('name',256),('icon',256),('model',256),('stats',2048)]]+[(n,C.c_uint32)for n in ['mode','endsIn','hasBid','myBid','minBid','bidCount']]
class Frame(C.Structure):
 _fields_=[(n,C.c_uint32)for n in ['size','visible','ready','pending','marketPage','inventoryPage','marketTotal','inventoryTotal','marketCount','inventoryCount','selectionSource','selectionIndex','amount','price','currency','quoteToken','quoteSeconds','quoteCount','quotePrice','quoteCurrency','quoteKind']]+[('balances',C.c_uint64*5),('market',Item*14),('inventory',Item*14),('status',C.c_char*512),('quoteRef',C.c_char*161)]+[(n,C.c_uint32)for n in ['saleMode','durationSeconds','syncSeconds','quoteMode','quoteDuration','quoteDebit']]
Clock=C.CFUNCTYPE(C.c_uint64,C.c_void_p);Logged=C.CFUNCTYPE(C.c_int,C.c_void_p);Send=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_char_p)
Render=C.CFUNCTYPE(None,C.c_void_p,C.c_void_p);Modal=C.CFUNCTYPE(None,C.c_void_p,C.c_int);Resolve=C.CFUNCTYPE(C.c_int,C.c_void_p,C.POINTER(Item));Stop=C.CFUNCTYPE(None,C.c_void_p)
class Host(C.Structure):
 _fields_=[('size',C.c_uint32),('abi',C.c_uint32),('user',C.c_void_p),('clock',Clock),('logged',Logged),('send',Send),('render',Render),('modal',Modal),('resolve',Resolve),('stop',Stop)]

class Interop(unittest.TestCase):
 def setUp(self):
  self.tmp=tempfile.TemporaryDirectory();path=Path(self.tmp.name)/'auction.so'
  subprocess.run(['gcc','-shared','-fPIC','-std=c11','-O1',ROOT/'source/client/BTWAuction.c','-lm','-o',path],check=True)
  self.dll=C.CDLL(str(path));d=self.dll
  d.BTWAuction_GetFrame.restype=C.POINTER(Frame);d.BTWAuction_Initialize.argtypes=[C.POINTER(Host)]
  d.BTWAuction_ServerMessage.argtypes=[C.c_char_p,C.c_size_t];d.BTWAuction_Action.argtypes=[C.c_uint32,C.c_uint32]
  d.BTWAuction_InventoryApplied.argtypes=[C.c_uint32];d.BTWAuction_SetOffer.argtypes=[C.c_uint32]*3;d.BTWAuction_SetSale.argtypes=[C.c_uint32]*2
  self.s=Server();self.g=self.s.g;self.pid=0;self.logged=True;self.errors=[];self.clientInventories={};self.rows=[]
  # Realistic JSON roundtrip: numeric map keys become strings, decimal float
  # roundtrips retain core's intentional sub-float32 tolerance.
  def plain(v):
   if hasattr(v,'items'):
    entries=list(v.items());keys=[k for k,_ in entries]
    if keys and all(type(k)is int for k in keys)and set(keys)==set(range(1,len(keys)+1)):return[plain(v[i])for i in range(1,len(keys)+1)]
    return{str(k):plain(x)for k,x in entries}
   if isinstance(v,float):return float(format(v,'.14g'))
   return v
  def table(v):
   if isinstance(v,dict):return self.s.lua.table_from({k:table(x)for k,x in v.items()})
   if isinstance(v,list):return self.s.lua.table_from([table(x)for x in v])
   return v
  self.g.roundtrip_py=lambda v:table(json.loads(json.dumps(plain(v),ensure_ascii=False)))
  self.s.lua.execute("jsonInterface.save=function(p,v)memory[p]=roundtrip_py(v);return true end;Players[0].data.equipment[0]={refId='unrelated_armor',charge=34,enchantmentCharge=12.345678329467773,soul=''}")
  def emit(pid,text):
   self.rows.append((pid,text))
   if pid==self.pid and self.logged:
    raw=text.encode();d.BTWAuction_ServerMessage(raw,len(raw))
  def inventory(pid,items):
   # Mirrors the native source hook's ordering: remove reserved marker, apply
   # inventory, then ACK. Other clients' ACKs are explicitly advanced by Server.
   rows=[dict(v.items())for _,v in items.items()];sentinels=[v for v in rows if v['refId']=='__btwauction_sync_v2']
   self.clientInventories[pid]=[v for v in rows if v['refId']!='__btwauction_sync_v2']
   if pid==self.pid and self.logged:
    self.assertEqual(len(sentinels),1);self.assertEqual(sentinels[0]['count'],0)
    self.assertEqual(d.BTWAuction_InventoryApplied(sentinels[0]['charge']),1)
  self.g.emit_py=emit;self.g.inventory_py=inventory
  self.s.lua.execute('''
   tes3mp.SendMessage=function(pid,s)table.insert(sent,{pid=pid,text=s});emit_py(pid,s)end
   tes3mp.SendInventoryChanges=function(pid)table.insert(packets,{pid=pid,items=cp(drafts[pid])});inventory_py(pid,cp(drafts[pid]))end
  ''')
  def send(_,raw):
   try:
    cmd=raw.decode().lstrip('/').split();handler=self.g.commands[cmd[0]]
    if handler is None:raise ValueError('unknown command '+cmd[0])
    handler(self.pid,self.s.lua.table_from(cmd));return 1
   except Exception as e:self.errors.append(str(e));return 0
  def resolve(_,it):it.contents.name='Русское имя'.encode();return 1
  self.callbacks=[Clock(lambda _:int(self.g.millis)),Logged(lambda _:int(self.logged)),Send(send),Render(lambda *_:None),Modal(lambda *_:None),Resolve(resolve),Stop(lambda *_:None)]
  self.host=Host(C.sizeof(Host),0x20000,None,*self.callbacks);self.assertTrue(d.BTWAuction_Initialize(C.byref(self.host)));d.BTWAuction_Tick()
  self.assertEqual(d.BTWAuction_GetABI(),0x20000)

 def tearDown(self):
  self.dll.BTWAuction_Shutdown();self.tmp.cleanup();self.assertFalse(self.errors,self.errors)
 def f(self):return self.dll.BTWAuction_GetFrame().contents
 def action(self,a,v=0):return self.dll.BTWAuction_Action(a,v)
 def login(self,pid):
  if self.f().visible:self.action(2)
  self.logged=False;self.dll.BTWAuction_Tick();self.pid=pid;self.logged=True;self.dll.BTWAuction_Tick()
  self.assertTrue(self.action(1));self.assertTrue(self.f().ready,bytes(self.f().status));self.assertFalse(self.f().pending)
 def advance(self,n=2):
  self.s.advance(n);self.dll.BTWAuction_Tick()
  if self.f().visible and not self.f().pending:self.action(12)
 def choose(self,source,ref):
  rows=self.f().market if source==1 else self.f().inventory;count=self.f().marketCount if source==1 else self.f().inventoryCount
  index=next(i for i in range(count)if rows[i].refId==ref.encode())
  self.assertTrue(self.action(7 if source==1 else 8,index));return rows[index]
 def sell(self,mode=0,price=250,ref='iron_sword'):
  self.choose(2,ref);self.assertTrue(self.dll.BTWAuction_SetSale(mode,900));self.assertTrue(self.dll.BTWAuction_SetOffer(1,price,1));self.assertTrue(self.action(9))
  self.assertEqual(self.f().quoteKind,2);self.assertEqual(self.f().quoteMode,mode);self.assertTrue(self.action(10));self.assertGreater(self.f().syncSeconds,0)
  self.assertFalse(self.action(9));self.advance();self.assertEqual(self.f().syncSeconds,0)
 def bid(self,price):
  self.choose(1,'iron_sword');self.assertTrue(self.dll.BTWAuction_SetOffer(1,price,1));self.assertTrue(self.action(9));self.assertEqual(self.f().quoteKind,4)
  return self.f().quoteDebit

 def test_fixed_buy_state_receipts_sync_and_competitor(self):
  self.login(0);self.sell();self.assertEqual(self.s.total(0,'iron_sword'),1);self.login(1)
  lot=self.choose(1,'iron_sword');lotid,version=lot.id,lot.version
  self.assertEqual(lot.charge,73);self.assertEqual(lot.enchantmentCharge,12.5)
  self.assertTrue(self.action(9));self.assertEqual(self.f().quoteKind,1);self.assertEqual(self.s.total(1),1000)
  self.s.open(2);self.assertIsNone(self.s.quote(2,'buy',lotid,version))
  self.assertTrue(self.action(10));self.assertEqual(self.s.total(1),750);self.assertEqual(self.s.total(0),250);self.assertEqual(self.s.total(1,'iron_sword'),1)
  self.assertEqual(self.f().marketCount,0);self.assertGreater(self.f().syncSeconds,0)
  self.advance();self.assertEqual(self.f().syncSeconds,0)
  self.assertEqual(sum(1 for _ in self.g.memory['player/Bob.json'].customVariables.btwAuctionReceipts.items()),1)
  self.assertTrue(all(v['refId']!='__btwauction_sync_v2'for v in self.clientInventories[1]))

 def test_timed_bid_refund_own_raise_and_settlement(self):
  self.login(0);self.sell(1,100);self.login(1)
  self.assertEqual(self.bid(100),100);self.assertTrue(self.action(10));self.assertEqual(self.s.total(1),900);self.advance()
  self.assertEqual(self.f().market[0].hasBid,1);self.assertEqual(self.f().market[0].myBid,1)
  self.assertEqual(self.bid(120),20);self.assertTrue(self.action(10));self.assertEqual(self.s.total(1),880);self.advance()
  self.login(2);self.assertEqual(self.bid(150),150);self.assertTrue(self.action(10));self.assertEqual(self.s.total(2),850);self.assertEqual(self.s.total(1),1000);self.advance()
  self.assertTrue(any(pid==1 and 'перебили' in text for pid,text in self.rows))
  self.login(0);self.choose(1,'iron_sword');self.assertFalse(self.action(9));self.assertEqual(self.s.total(0,'iron_sword'),1)
  self.advance(900);self.assertEqual(self.f().marketCount,0);self.assertEqual(self.s.total(2,'iron_sword'),1);self.assertEqual(self.s.total(0),150)
  self.assertEqual(self.s.total(0)+self.s.total(1)+self.s.total(2),2000)

 def test_timed_owner_cancel_and_no_bid_return(self):
  self.login(0);self.sell(1,100);self.choose(1,'iron_sword');self.assertTrue(self.action(9));self.assertEqual(self.f().quoteKind,3);self.assertTrue(self.action(10));self.advance()
  self.assertEqual(self.s.total(0,'iron_sword'),2);self.assertEqual(self.f().marketCount,0)
  self.sell(1,100);self.action(2);self.advance(900)
  self.assertEqual(self.s.total(0,'iron_sword'),2)

 def test_generated_record_pin_and_native_ownership(self):
  self.s.lua.execute('''
   local ref='$dynamic_weapon_123'
   local store={storeType='weapon',recordstoreFile='weapon.json',loads=0,data={generatedRecords={[ref]={name='Generated weapon'}},recordLinks={[ref]={players={['Alice.json']=true},cells={}}}}}
   function store:AddLinkToCell(id,cell)self.data.recordLinks[id].cells={cell.description}end
   function store:RemoveLinkToCell(id,cell)self.data.recordLinks[id].cells={}end
   function store:LoadGeneratedRecords(pid,records,ids)self.loads=self.loads+1 end
   RecordStores={weapon=store}
   logicHandler={IsGeneratedRecord=function(id)return id==ref end,GetRecordStoreByRecordId=function(id)if id==ref then return store end end}
   for _,p in pairs(Players)do
    function p:AddLinkToRecord(kind,id)store.data.recordLinks[id].players[self.accountFile]=true end
    function p:RemoveLinkToRecord(kind,id)assert(#store.data.recordLinks[id].cells>0,'unprotected generated record');store.data.recordLinks[id].players[self.accountFile]=nil end
   end
   table.insert(Players[0].data.inventory,{refId=ref,count=1,charge=40,enchantmentCharge=7.25,soul=''})
  ''')
  self.login(0);self.sell(ref='$dynamic_weapon_123');store=self.g.RecordStores.weapon
  self.assertEqual(len(store.data.recordLinks['$dynamic_weapon_123'].cells),1)
  self.login(1);self.choose(1,'$dynamic_weapon_123');self.assertTrue(self.action(9));self.assertTrue(self.action(10))
  self.assertTrue(store.data.recordLinks['$dynamic_weapon_123'].players['Bob.json']);self.assertEqual(len(store.data.recordLinks['$dynamic_weapon_123'].cells),0);self.assertGreaterEqual(store.loads,2)

if __name__=='__main__':unittest.main(verbosity=2)
