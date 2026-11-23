"""Compile the actual pinned, patched inventory processor and chat routing.
The engine fixture sources retain upstream copyright/license in docs/.
"""
from pathlib import Path
import importlib.util
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('integrate',ROOT/'source/tools/integrate_client.py')
tool=importlib.util.module_from_spec(spec);spec.loader.exec_module(tool)

def seed(root):
 values={tool.PATHS[0]:'OMW::Engine::~Engine()\n{\n}\nvoid frame(){\n        mwmp::Main::frame(frametime);\n}\n',
 tool.PATHS[1]:'void mwmp::GUIController::printChatMessage(std::string &msg)\n{\n}\n',
 tool.PATHS[2]:'void GUIChat::send(const std::string &str){}\n',tool.PATHS[3]:'# upstream test target\n',
 tool.PATHS[4]:(ROOT/'tests/fixtures/ProcessorPlayerInventory.original.hpp').read_text(),
 tool.PATHS[5]:(ROOT/'tests/fixtures/PacketChatMessage.original.cpp').read_text()}
 for name,text in values.items():p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(text)
 return values

class Native(unittest.TestCase):
 def test_idempotent_upgrade_refresh_and_fail_before_write(self):
  with tempfile.TemporaryDirectory()as tmp:
   root=Path(tmp);original=seed(root);tool.integrate(root)
   first={p:(root/p).read_bytes()for p in tool.PATHS}
   self.assertIn('already integrated',tool.integrate(root));self.assertEqual(first,{p:(root/p).read_bytes()for p in tool.PATHS})
   copy=root/'apps/openmw/btwauction/source/client/BTWAuction.h';copy.write_text('old header')
   tool.integrate(root);self.assertEqual(copy.read_bytes(),(ROOT/'source/client/BTWAuction.h').read_bytes())
   # A complete V1 project upgrades in place; old frame hooks are not duplicated.
   for p in tool.PATHS[:4]:(root/p).write_text((root/p).read_text().replace(tool.MARKER,tool.OLD))
   for p in tool.PATHS[4:]:(root/p).write_text(original[p])
   tool.integrate(root);self.assertEqual((root/tool.PATHS[0]).read_text().count('BTWAuctionBridge::nativeFrame'),1)
  with tempfile.TemporaryDirectory()as tmp:
   root=Path(tmp);values=seed(root);(root/tool.PATHS[4]).write_text('changed custom engine')
   before={p:(root/p).read_bytes()for p in tool.PATHS}
   with self.assertRaises(ValueError):tool.integrate(root)
   self.assertEqual(before,{p:(root/p).read_bytes()for p in tool.PATHS})

 def test_actual_processor_and_packet_channel_logic(self):
  with tempfile.TemporaryDirectory()as tmp:
   root=Path(tmp);seed(root);tool.integrate(root)
   def strip(text):return '\n'.join(line for line in text.splitlines()if not line.startswith('#include'))
   proc=strip((root/tool.PATHS[4]).read_text());packet=strip((root/tool.PATHS[5]).read_text())
   pre=r'''
#include <cassert>
#include <string>
#include <vector>
#include <set>
#include <iostream>
#define BPP_INIT(x)
#define LOG_MESSAGE_SIMPLE(...)
namespace RakNet { struct RakPeerInterface{};struct BitStream{}; }
constexpr int ID_CHAT_MESSAGE=9,CHANNEL_PLAYER=1,CHANNEL_OBJECT=2,CHANNEL_WORLDSTATE=3,CHANNEL_SYSTEM=4;
namespace BTWAuctionBridge {
 unsigned ack=0;std::set<std::string>records={"iron_sword"};
 void inventoryApplied(unsigned token){ack=token;}
 bool inventoryRecordAvailable(const char*id){return records.count(id);}
}
namespace mwmp {
 struct Item{std::string refId;int count,charge;float enchantmentCharge;std::string soul;};
 struct InventoryChanges{enum{SET=0,ADD=1,REMOVE=2};int action=0;std::vector<Item>items;};
 struct BasePlayer{InventoryChanges inventoryChanges;std::string chatMessage;};
 struct LocalPlayer:BasePlayer{
  bool avoidSendingInventoryPackets=false;unsigned sets=0,adds=0,removes=0;
  void updateInventory(bool){};
  void setInventory(){for(auto&it:inventoryChanges.items)assert(it.refId!="__btwauction_sync_v2");++sets;}
  void addItems(){++adds;}void removeItems(){++removes;}
 };
 struct PlayerPacket{
  BasePlayer*player=nullptr;int orderChannel=CHANNEL_SYSTEM,packetID=0;
  PlayerPacket(RakNet::RakPeerInterface* =nullptr){};void Packet(RakNet::BitStream*,bool){}
  template<class T>void RW(T&,bool){}
 };
 struct PacketChatMessage:PlayerPacket{
  PacketChatMessage(RakNet::RakPeerInterface*);
  void Packet(RakNet::BitStream*,bool);
 };
 struct PlayerProcessor{bool local=true,request=false;bool isLocal(){return local;}bool isRequest(){return request;}};
}
'''
   main=r'''
int main(){
 mwmp::LocalPlayer p;mwmp::PlayerPacket net;mwmp::ProcessorPlayerInventory process;
 auto set=[&](std::string ref,unsigned token){p.inventoryChanges.action=0;p.inventoryChanges.items={{ref,1,73,12.5f,""},{"__btwauction_sync_v2",0,(int)token,-1.f,""}};};
 set("iron_sword",7);process.Do(net,&p);assert(p.sets==1&&BTWAuctionBridge::ack==7&&p.inventoryChanges.items.size()==1&&!p.avoidSendingInventoryPackets);
 set("$dynamic_weapon",8);process.Do(net,&p);assert(p.sets==1&&BTWAuctionBridge::ack==7&&!p.avoidSendingInventoryPackets);
 BTWAuctionBridge::records.insert("$dynamic_weapon");set("$dynamic_weapon",8);process.Do(net,&p);assert(p.sets==2&&BTWAuctionBridge::ack==8);
 set("iron_sword",9);p.inventoryChanges.items.back().count=1;process.Do(net,&p);assert(p.sets==3&&BTWAuctionBridge::ack==8&&p.inventoryChanges.items.size()==1);
 p.inventoryChanges.action=1;p.inventoryChanges.items={{"iron_sword",1,-1,-1,""}};process.Do(net,&p);assert(p.adds==1&&BTWAuctionBridge::ack==8);
 process.local=false;set("iron_sword",10);process.Do(net,&p);assert(p.sets==3&&BTWAuctionBridge::ack==8);
 mwmp::PacketChatMessage chat(nullptr);chat.player=&p;
 const char*roles[]={"p","o","w","s"};int expected[]={CHANNEL_PLAYER,CHANNEL_OBJECT,CHANNEL_WORLDSTATE,CHANNEL_SYSTEM};
 for(int i=0;i<4;++i){p.chatMessage=std::string("/btwauctionack 8 ")+roles[i];chat.Packet(nullptr,true);assert(chat.orderChannel==expected[i]);}
 p.chatMessage="ordinary message";chat.Packet(nullptr,true);assert(chat.orderChannel==CHANNEL_SYSTEM);
 std::cout<<"PASS actual pinned processor: sentinel stripped before apply, missing-record retry, post-SET ACK, malformed token, ordinary inventory, all four ordered channels\\n";
}
'''
   cpp=root/'native.cpp';cpp.write_text(pre+'\n'+proc+'\n'+packet+'\n'+main)
   exe=root/'native';subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Wno-unused-parameter',cpp,'-o',exe],check=True)
   subprocess.run([exe],check=True)

if __name__=='__main__':unittest.main(verbosity=2)
