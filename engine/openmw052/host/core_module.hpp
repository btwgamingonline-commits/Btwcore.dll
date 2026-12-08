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

    enum class NameCheck { Unavailable, Pending, Accepted, Invalid, Conflict };

        const ClockView& clock();
    void initialize(const std::filesystem::path& directory, const std::filesystem::path& configDirectory);
    void connect(Session& session);
        void detach();
    NameCheck checkName(std::string& name);
        void frame();
    bool remoteMovementEnabled();
        bool skillsAvailable();
    bool skillSnapshot(Btw142State& snapshot);
    bool skillNode(int classId, int nodeId, Btw142Node& node);
    bool requestSkill(int action, int nonce, int classId, int nodeId);
    }
}
