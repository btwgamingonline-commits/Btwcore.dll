#pragma once

namespace MWWorld
{
    class Ptr;
}

namespace BTW::Online
{
    class Session;
    struct AuctionInventoryUpdate;
    struct InventoryUpdate;
    struct PlayerEquipment;
    void applyInventory(const InventoryUpdate& update);
    void applyAuctionInventory(Session& session, const AuctionInventoryUpdate& update);
    void resetAuctionInventory();
    void applyEquipment(const MWWorld::Ptr& actor, const PlayerEquipment& equipment, bool remote);
}
