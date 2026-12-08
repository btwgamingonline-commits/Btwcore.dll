#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace Files
{
    class Collections;
    struct ConfigurationManager;
}

namespace MWWorld
{
    class Ptr;
}

namespace ESM
{
    class RefId;
}

namespace BTW::Online::Game
{
    void configure(std::string endpoint, std::string password, std::string name,
        std::filesystem::path protocolVersion, const Files::ConfigurationManager& paths);
    bool enabled();
    void start(const Files::Collections& files, const std::filesystem::path& resources,
        const std::vector<std::string>& content);
    void worldLoaded();
    void frame();
    void present();
    bool isRemoteAvatar(const MWWorld::Ptr& actor);
    bool isLocalPair(const MWWorld::Ptr& actor, std::string_view group);
    void sendAttackAnimation(std::string_view attackType, const MWWorld::Ptr& weapon, bool ranged, bool pressed);
    void sendSpellAnimation(const ESM::RefId& spell, bool pressed);
    void sendClinchAnimation();
    void sendFinisherAnimation();
    bool chatPressed();
    bool skillsPressed(bool forge);
    bool boostyPressed();
    bool auctionPressed();
    void shutdown();
}
