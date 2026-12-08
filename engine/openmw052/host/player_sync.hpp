#pragma once

#include "legacy_session.hpp"
#include "remote_players.hpp"

#include <chrono>
#include <map>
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
        void receive(const PlayerStats& stats);
        void receive(const PlayerEquipment& equipment);
        void receive(const PlayerAnimation& animation);
        void receive(const AnimationPlay& animation);
        void receive(const RemotePlayer& player);
        bool isRemoteAvatar(const MWWorld::Ptr& actor) const;
        bool isLocalPair(const MWWorld::Ptr& actor, std::string_view group) const;
        void clearRemote();
        void frame();
        void present();

    private:
        void sendState(bool forcePosition, bool forceCell);
        void sendCellStates();
        void sendStats(bool force);
        void sendEquipment(bool force);
        void sendAnimation(bool force);

        Session& mSession;
        RemotePlayers mRemotePlayers;
        AnimationPlayback mLocalPlayback;
        std::optional<PlayerPose> mLastPose;
        std::optional<PlayerCell> mLastCell;
        std::map<ESM::RefId, PlayerCell> mLoadedCells;
        PlayerStats mLastStats;
        PlayerEquipment mLastEquipment;
        std::optional<PlayerAnimation> mLastAnimation;
        std::chrono::steady_clock::time_point mNextUpdate{};
        bool mHasCharacter = false;
        bool mIgnorePosition = false;
    };
}
