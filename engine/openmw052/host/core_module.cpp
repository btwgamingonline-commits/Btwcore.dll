#include "core_module.hpp"
#include "legacy_session.hpp"

#include <components/debug/debuglog.hpp>

#ifdef _WIN32
#include <components/misc/windows.hpp>

#include <nameguard/nameguard_host154.h>
#include <oblivion/oblivion_host152.h>

#include <array>
#include <stdexcept>
#endif

namespace BTW::Online::Core
{
#ifdef _WIN32
    namespace
    {
        using Attach = void (*)(int, void*);
        HMODULE module = nullptr;
        Session* online = nullptr;
        BtwNameGuardHost154 names{};
        BtwOblivionHost152 oblivion{};
        Btw142Bridge skills{};
        bool smoothRemoteMovement = true;

        int getGlobal(const char* key, int* value)
        {
            return online && key && value && online->global(key, *value);
        }

        int sendCommand(const char* command)
        {
            return online && command && online->sendChat(command);
        }

        int connected()
        {
            return online && online->state() == Session::State::Connected;
        }

        // As in the existing desktop host, the native game owns inventory
        // widgets. The DLL must never look them up at offsets from ClassicGrid.
        int inventoryClosed() { return 0; }
        void inventoryView(int, int, int, int) {}
        void inventoryClose() {}
        ClockView clockView;

        int updateClock(const char* text, int visible, int gap, int x, int y, int font)
        {
            clockView = { text ? text : "", x, y, font, gap, visible != 0 };
            return 1;
        }
    }

    const ClockView& clock() { return clockView; }

    void initialize(const std::filesystem::path& directory, const std::filesystem::path& configDirectory)
    {
        detach();
        const auto ini = std::filesystem::absolute(configDirectory / "BTWCore.ini");
        smoothRemoteMovement = GetPrivateProfileIntW(L"Modules", L"NetSync", 1, ini.c_str()) != 0;
        if (!module)
        {
            const auto path = std::filesystem::absolute(directory / "BTWCore.dll");
            module = LoadLibraryExW(
                path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        }
        if (!module)
            throw std::runtime_error("Could not load BTWCore.dll from the game directory");
        const auto dispatch = reinterpret_cast<Attach>(GetProcAddress(module, "BTWSkills_Load"));
        if (!dispatch)
            throw std::runtime_error("BTWCore.dll does not export BTWSkills_Load");

        names.size = sizeof(names);
        names.abi = BTW_NAMEGUARD154_ABI;
        dispatch(BTW_NAMEGUARD154_ATTACH, &names);

        oblivion.size = sizeof(oblivion);
        oblivion.abi = BTW_OBLIVION152_ABI;
        oblivion.global = getGlobal;
        oblivion.send = sendCommand;
        oblivion.connected = connected;
        oblivion.inventoryOpen = inventoryClosed;
        oblivion.view = inventoryView;
        oblivion.closeView = inventoryClose;
        oblivion.viewReady = inventoryClosed;
        oblivion.clockView = updateClock;
        dispatch(BTW_OBLIVION152_ATTACH, &oblivion);

        skills.size = sizeof(skills);
        skills.abi = BTW142_ABI;
        skills.global = getGlobal;
        skills.send = sendCommand;
        dispatch(BTW142_ATTACH, &skills);

        if (!names.check || !oblivion.tick || !skills.snapshot || !skills.request || !skills.node)
        {
            detach();
            throw std::runtime_error("BTWCore.dll did not provide the native NameGuard, Oblivion and skills interfaces");
        }
        Log(Debug::Info) << "BTWCore native interfaces attached to OpenMW 0.52";
    }

    void connect(Session& session) { online = &session; }

    NameCheck checkName(std::string& name)
    {
        if (!names.check)
            return NameCheck::Unavailable;
        std::array<char, BTW_NAMEGUARD154_NAME_CAPACITY> canonical{};
        switch (names.check(name.c_str(), canonical.data(), canonical.size()))
        {
            case 0:
                return NameCheck::Pending;
            case 1:
                return NameCheck::Accepted;
            case 2:
                if (canonical.front() && !canonical.back())
                {
                    name = canonical.data();
                    return NameCheck::Accepted;
                }
                return NameCheck::Unavailable;
            case 3:
                return NameCheck::Invalid;
            case 4:
                return NameCheck::Conflict;
            default:
                return NameCheck::Unavailable;
        }
    }

    void detach()
    {
        if (oblivion.shutdown)
            oblivion.shutdown();
        if (names.shutdown)
            names.shutdown();
        skills = {};
        names = {};
        oblivion = {};
        clockView = {};
        online = nullptr;
    }

    void frame()
    {
        if (oblivion.tick)
            oblivion.tick();
    }

    bool remoteMovementEnabled() { return smoothRemoteMovement; }

    bool skillsAvailable() { return skills.snapshot && skills.request; }

    bool skillSnapshot(Btw142State& snapshot)
    {
        return skills.snapshot && connected() && skills.snapshot(&snapshot);
    }

    bool skillNode(int classId, int nodeId, Btw142Node& node)
    {
        return skills.node && skills.node(classId, nodeId, &node);
    }

    bool requestSkill(int action, int nonce, int classId, int nodeId)
    {
        return skills.request && connected() && skills.request(action, nonce, classId, nodeId);
    }
#else
    const ClockView& clock() { static const ClockView view; return view; }
    void initialize(const std::filesystem::path&, const std::filesystem::path&) {}
    void connect(Session&) {}
    void detach() {}
    NameCheck checkName(std::string&) { return NameCheck::Unavailable; }
    void frame() {}
    bool remoteMovementEnabled() { return true; }
    bool skillsAvailable() { return false; }
    bool skillSnapshot(Btw142State&) { return false; }
    bool skillNode(int, int, Btw142Node&) { return false; }
    bool requestSkill(int, int, int, int) { return false; }
#endif
}
