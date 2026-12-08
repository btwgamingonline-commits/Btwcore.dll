#pragma once

#include <filesystem>
#include <string>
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
    bool chatPressed();
    bool skillsPressed(bool forge);
    bool boostyPressed();
    void shutdown();
}
