"""Guarded, resumable source integration for TES3MP 0.8.1 + BTWAuction ABI2.
Checks every source anchor before any write; backs up modified sources. Supports
upgrading the previous complete V1 integration without duplicating frame hooks.
"""
from pathlib import Path
import argparse, shutil
from datetime import datetime
ROOT=Path(__file__).resolve().parents[2]
MARKER='BTWAUCTION_NATIVE_INTEGRATION_V2'
OLD='BTWAUCTION_NATIVE_INTEGRATION_V1'
INCLUDE='#include "apps/openmw/btwauction/source/integration/OpenMWAuctionBridge.hpp"\n'
PATHS=['apps/openmw/engine.cpp','apps/openmw/mwmp/GUIController.cpp',
       'apps/openmw/mwmp/GUI/GUIChat.cpp','apps/openmw/CMakeLists.txt',
       'apps/openmw/mwmp/processors/player/ProcessorPlayerInventory.hpp',
       'components/openmw-mp/Packets/Player/PacketChatMessage.cpp']
TRANSPORT='''
namespace BTWAuctionBridge {
bool nativeLogged(){
    if(!mwmp::Main::isInitialized())return false;
    auto player=mwmp::Main::get().getLocalPlayer();
    return player&&player->isLoggedIn();
}
bool nativeSend(const char*command){
    if(!nativeLogged()||!command)return false;
    auto player=mwmp::Main::get().getLocalPlayer();
    auto network=mwmp::Main::get().getNetworking();
    if(!network)return false;
    player->chatMessage=command;
    auto packet=network->getPlayerPacket(ID_CHAT_MESSAGE);
    packet->setPlayer(player);packet->Send();return true;
}
}
'''
STRIP='''                // BTWAuction token travels in the SAME reliable inventory SET.
                // Strip it before record lookup; it is not an in-game item.
                unsigned btwAuctionToken = 0, btwAuctionMarkers = 0;
                bool btwAuctionValid = true;
                auto& btwAuctionItems = localPlayer.inventoryChanges.items;
                for (auto it = btwAuctionItems.begin(); it != btwAuctionItems.end(); )
                {
                    if (it->refId != "__btwauction_sync_v2") { ++it; continue; }
                    if (inventoryAction == InventoryChanges::SET && it->count == 0 &&
                        it->charge > 0 && it->enchantmentCharge == -1 && it->soul.empty())
                    { btwAuctionToken = static_cast<unsigned>(it->charge); ++btwAuctionMarkers; }
                    else btwAuctionValid = false;
                    it = btwAuctionItems.erase(it);
                }
                // Dynamic records arrive on another channel. A missing record
                // would otherwise be silently skipped by LocalPlayer::addItems.
                // Keep the previous inventory and wait for the server's retry.
                if (btwAuctionMarkers == 1 && btwAuctionValid)
                    for (const auto& item : btwAuctionItems)
                        if (item.count > 0 && !BTWAuctionBridge::inventoryRecordAvailable(item.refId.c_str()))
                            return;

'''
ACK='''
                // ACK is issued only after the actual inventory operation finished.
                if (btwAuctionValid && btwAuctionMarkers == 1)
                    BTWAuctionBridge::inventoryApplied(btwAuctionToken);'''
CHANNEL='''    // Inventory and object packets use separate RELIABLE_ORDERED channels.
    // Drain each outgoing channel before the server releases its sync guard.
    // Same packet ID and payload: no server binary change is required.
    if (send)
    {
        orderChannel = CHANNEL_SYSTEM;
        const auto& text = player->chatMessage;
        if (text.rfind("/btwauctionack ", 0) == 0 && text.size() >= 2)
        {
            if (text.compare(text.size()-2, 2, " p") == 0) orderChannel = CHANNEL_PLAYER;
            else if (text.compare(text.size()-2, 2, " o") == 0) orderChannel = CHANNEL_OBJECT;
            else if (text.compare(text.size()-2, 2, " w") == 0) orderChannel = CHANNEL_WORLDSTATE;
        }
    }

'''

def once(text,anchor,label):
 if text.count(anchor)!=1:raise ValueError('source differs at '+label+'; no files changed')

def integrate(root):
 root=root.resolve();files={name:(root/name).read_text()for name in PATHS};changes=dict(files)
 old=[OLD in files[name]for name in PATHS[:4]]
 new=[MARKER in files[name]for name in PATHS]
 if any(new)and not all(new):raise ValueError('partial ABI2 integration: restore source backup before retry')
 if not all(new):
  if any(old)and not all(old):raise ValueError('partial V1 integration: restore source backup before retry')
  if not all(old):
   e,c,g,cm=(files[x]for x in PATHS[:4])
   ea='        mwmp::Main::frame(frametime);';da='OMW::Engine::~Engine()\n{'
   ca='void mwmp::GUIController::printChatMessage(std::string &msg)\n{'
   once(e,ea,PATHS[0]);once(e,da,PATHS[0]);once(c,ca,PATHS[1]);once(g,'void GUIChat::send(const std::string &str)',PATHS[2])
   e=e.replace(ea,ea+'\n        BTWAuctionBridge::nativeFrame(frametime, dynamic_cast<osg::Group*>(mViewer->getSceneData()), mResourceSystem.get());')
   e=e.replace(da,da+'\n    if(mViewer)mViewer->stopThreading();\n    BTWAuctionBridge::stop();')
   c=c.replace(ca,ca+'\n    if(BTWAuctionBridge::serverMessage(msg.data(),msg.size()))return;')
   g+='\n'+TRANSPORT
   cm+='\n# '+MARKER+'\ntarget_sources(tes3mp PRIVATE btwauction/source/integration/OpenMWAuctionBridge.cpp)\nif(UNIX)\n    target_link_libraries(tes3mp ${CMAKE_DL_LIBS})\nendif()\n'
   for name,text in zip(PATHS[:3],[e,c,g]):changes[name]='// '+MARKER+'\n'+INCLUDE+text
   changes[PATHS[3]]=cm
  else:
   for name in PATHS[:4]:changes[name]=files[name].replace(OLD,MARKER)
  proc=files[PATHS[4]]
  anchor='                int inventoryAction = localPlayer.inventoryChanges.action;'
  tail='                localPlayer.avoidSendingInventoryPackets = false;'
  once(proc,anchor,PATHS[4]);once(proc,tail,PATHS[4])
  proc=proc.replace(anchor,anchor+'\n\n'+STRIP).replace(tail,tail+ACK)
  changes[PATHS[4]]='// '+MARKER+'\n'+INCLUDE+proc
  packet=files[PATHS[5]];anchor='    PlayerPacket::Packet(newBitstream, send);'
  once(packet,anchor,PATHS[5]);packet=packet.replace(anchor,CHANNEL+anchor)
  changes[PATHS[5]]='// '+MARKER+'\n'+packet
 # Even an already integrated project gets current adapter/header bytes.
 backup=None
 if changes!=files:
  backup=root/('btwauction_source_backup_'+datetime.now().strftime('%Y%m%d_%H%M%S_%f'))
  for name in PATHS:
   dest=backup/name;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(root/name,dest)
  for name,text in changes.items():(root/name).write_text(text)
 target=root/'apps/openmw/btwauction/source'
 for sub,names in [('integration',['OpenMWAuctionBridge.cpp','OpenMWAuctionBridge.hpp']),('client',['BTWAuction.h'])]:
  dest=target/sub;dest.mkdir(parents=True,exist_ok=True)
  for name in names:shutil.copy2(ROOT/'source'/sub/name,dest/name)
 return str(backup)if backup else'already integrated; adapter and ABI header refreshed'

if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--source',type=Path,required=True);a=p.parse_args();print(integrate(a.source))
