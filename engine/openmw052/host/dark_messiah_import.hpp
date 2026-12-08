#pragma once

#include <filesystem>
#include <span>

namespace BTW::Online
{
    std::filesystem::path darkMessiahData(const std::filesystem::path& executableDir,
        const std::filesystem::path& profileDir, const std::filesystem::path& userData,
        std::span<const std::filesystem::path> dataDirs, const std::filesystem::path& localData,
        const std::filesystem::path& packedMorrowind = {});
}
