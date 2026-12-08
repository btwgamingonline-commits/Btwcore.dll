#pragma once

#include <filesystem>

namespace BTW::Online
{
    inline void preparePortableConfig(const std::filesystem::path& executableDir, const std::filesystem::path& configDir)
    {
        namespace fs = std::filesystem;
        fs::create_directories(configDir);
        for (const auto* name : { "settings.cfg", "input_v3.xml", "input_v2.xml", "shaders.yaml", "gamecontrollerdb.txt",
                 "global_storage.bin", "player_storage.bin", "BTWCore.ini", "tes3mp-client.cfg",
                 "tes3mp-client-default.cfg", "tes3mp-protocol.version" })
        {
            const auto source = executableDir / name;
            if (fs::is_regular_file(source))
                fs::copy_file(source, configDir / name, fs::copy_options::skip_existing);
        }
    }
}
