#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace Files
{
    class Collections;
}

namespace BTW::Online::Game
{
    void configure(std::string endpoint, std::string password, std::string name,
        std::filesystem::path protocolVersion, std::filesystem::path gameDirectory);
    bool enabled();
    void start(const Files::Collections& files, const std::filesystem::path& resources,
        const std::vector<std::string>& content);
    void worldLoaded();
    void frame();
    bool chatPressed();
    void shutdown();
}
