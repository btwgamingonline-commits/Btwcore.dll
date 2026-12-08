#pragma once

#include <string_view>

namespace BTW::Online
{
    class Session;

    namespace AuctionMenu
    {
        void initialize(Session& connection);
        bool toggle();
        bool visible();
        bool receive(std::string_view message);
        void update();
        void shutdown();
    }
}
