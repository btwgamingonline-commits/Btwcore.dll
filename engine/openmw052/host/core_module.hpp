#pragma once

#include <filesystem>
#include <string>

namespace BTW::Online
{
    class Session;

    namespace Core
    {
        struct ClockView
        {
            std::string text;
            int x = 0;
            int y = 0;
            int font = 0;
            int gap = 0;
            bool visible = false;
        };

        const ClockView& clock();
        void attach(const std::filesystem::path& directory, Session& session);
        void detach();
        void frame();
        bool skillsAvailable();
        bool syncSkills(int nonce);
    }
}
