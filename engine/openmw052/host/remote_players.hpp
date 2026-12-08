#pragma once

#include "legacy_session.hpp"
#include "remote_motion.hpp"

#include <components/esm/refid.hpp>
#include <components/esm3/refnum.hpp>

#include <chrono>
#include <map>

namespace SceneUtil
{
    class PositionAttitudeTransform;
}

namespace BTW::Online
{
    class RemotePlayers
    {
    public:
        void receive(const RemotePlayer& event);
        void frame();
        void present();
        void clear();

    private:
        struct Player
        {
            Character profile;
            std::optional<PlayerPose> pose;
            std::optional<PlayerCell> cell;
            PlayerStats stats;
            PlayerEquipment equipment;
            std::optional<PlayerAnimation> animation;
            ESM::RefId record;
            std::optional<ESM::RefNum> reference;
            std::optional<NetSync::Snapshot> renderPose;
            NetSync::Motion motion;
            const SceneUtil::PositionAttitudeTransform* renderNode = nullptr;
            bool profileChanged = true;
            bool statsChanged = true;
            bool equipmentChanged = true;
        };

        static void removeAvatar(Player& player);
        std::map<std::uint64_t, Player> mPlayers;
        std::chrono::steady_clock::time_point mPreviousFrame{};
    };
}
