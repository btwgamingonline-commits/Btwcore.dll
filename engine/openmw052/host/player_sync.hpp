#pragma once

#include "legacy_session.hpp"

#include <chrono>
#include <optional>

namespace BTW::Online
{
    class PlayerSync
    {
    public:
        explicit PlayerSync(Session& session);

        void loadedCharacter();
        void receive(const PlayerPose& pose);
        void receive(const PlayerCell& cell);
        void frame();

    private:
        void sendState(bool forcePosition, bool forceCell);

        Session& mSession;
        std::optional<PlayerPose> mLastPose;
        std::optional<PlayerCell> mLastCell;
        std::chrono::steady_clock::time_point mNextUpdate{};
        bool mHasCharacter = false;
        bool mIgnorePosition = false;
    };
}
