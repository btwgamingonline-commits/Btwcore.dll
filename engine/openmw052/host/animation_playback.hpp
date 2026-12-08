#pragma once

#include "legacy_session.hpp"

#include <chrono>
#include <string>
#include <string_view>

namespace MWWorld
{
    class Ptr;
}

namespace BTW::Online
{
    class AnimationPlayback
    {
    public:
        void play(const MWWorld::Ptr& actor, const AnimationPlay& command, const Session& session);
        void update(const MWWorld::Ptr& actor, const Session& session);
        void stop(const MWWorld::Ptr& actor);
        bool isPairGroup(std::string_view group) const { return !mGroup.empty() && mGroup == group; }

    private:
        std::string mGroup;
        std::uint32_t mGeneration = 0;
        std::chrono::steady_clock::time_point mDeadline{};
    };
}
