#pragma once

namespace BTW::Online
{
    class Session;
    struct AuctionInventoryUpdate;
    struct InventoryUpdate;
    void applyInventory(const InventoryUpdate& update);
    void applyAuctionInventory(Session& session, const AuctionInventoryUpdate& update);
    void resetAuctionInventory();
}
