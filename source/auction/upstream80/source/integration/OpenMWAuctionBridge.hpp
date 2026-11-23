#ifndef BTW_OPENMW_AUCTION_BRIDGE_HPP
#define BTW_OPENMW_AUCTION_BRIDGE_HPP
#include <cstddef>
namespace osg { class Group; }
namespace Resource { class ResourceSystem; }
namespace MyGUI { class Widget; }
namespace BTWAuctionBridge {
// Compile the adapter into the SAME TES3MP/BTW client target as MyGUI/OSG.
// The C-only DLL does not exchange STL objects with a different CRT/compiler.
bool start(osg::Group* rttParent,Resource::ResourceSystem*,
           bool (*sendCommand)(const char*),bool (*isLoggedIn)(),
           MyGUI::Widget* boostyAnchor=nullptr,const char* library="BTWAuction.dll");
void frame(float dt);
bool nativeSend(const char*);
bool nativeLogged();
void nativeFrame(float dt,osg::Group*,Resource::ResourceSystem*);
bool serverMessage(const char*,std::size_t);
// Only call after stripping the matching token from the actual inventory SET
// packet and applying that SET. The integration tool adds this processor hook.
void inventoryApplied(unsigned token);
bool inventoryRecordAvailable(const char* refId);
void setBoostyAnchor(MyGUI::Widget*);
void stop();
}
#endif
