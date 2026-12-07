#include "core_module.hpp"
#include "legacy_session.hpp"

#include <components/debug/debuglog.hpp>

#ifdef _WIN32
#include <components/misc/windows.hpp>

#include <nameguard/nameguard_host154.h>
#include <oblivion/oblivion_host152.h>
#include <skills/btwcore142.h>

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

    void attach(const std::filesystem::path& directory, Session& session)
    {
        detach();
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

        online = &session;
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

    bool skillsAvailable() { return skills.snapshot && skills.request; }

    bool syncSkills(int nonce)
    {
        return skills.request && connected() && skills.request(BTW142_SYNC, nonce, 0, 0);
    }
#else
    const ClockView& clock() { static const ClockView view; return view; }
    void attach(const std::filesystem::path&, Session&) {}
    void detach() {}
    void frame() {}
    bool skillsAvailable() { return false; }
    bool syncSkills(int) { return false; }
#endif
}
