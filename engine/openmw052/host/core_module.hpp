#pragma once

#include <skills/btwcore142.h>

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
    bool skillSnapshot(Btw142State& snapshot);
    bool skillNode(int classId, int nodeId, Btw142Node& node);
    bool requestSkill(int action, int nonce, int classId, int nodeId);
    }
}
