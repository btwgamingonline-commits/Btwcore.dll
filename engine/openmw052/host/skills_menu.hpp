#pragma once

#include <filesystem>

namespace BTW::Online
{
    class Session;

    namespace SkillMenu
    {
        enum class Page { Skills, Forge };

        void initialize(Session& connection, const std::filesystem::path& gameDirectory);
        void frame();
        bool toggle(Page page);
        void shutdown();
    }
}
