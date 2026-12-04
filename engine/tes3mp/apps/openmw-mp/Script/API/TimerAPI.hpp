#ifndef OPENMW_TIMERAPI_HPP
#define OPENMW_TIMERAPI_HPP

#include <string>
#include <chrono>
#include <memory>
#include <set>
#include <unordered_map>

#include <Script/Script.hpp>
#include <Script/ScriptFunction.hpp>

namespace mwmp
{

    class TimerAPI;

    class Timer: public ScriptFunction
    {
        friend class TimerAPI;

    public:

        Timer(ScriptFunc callback, long msec, const std::string& def, std::vector<boost::any> args);
#if defined(ENABLE_LUA)
        Timer(lua_State *lua, ScriptFuncLua callback, long msec, const std::string& def, std::vector<boost::any> args);
#endif
        void Tick();

        bool IsEnded();
        void Stop();
        void Start();
        void Restart(int msec);
    private:
        std::chrono::steady_clock::time_point startTime{};
        long targetMsec;
        std::vector<boost::any> args;
        bool isEnded;
    };

    class TimerAPI
    {
    public:
#if defined(ENABLE_LUA)
        static int CreateTimerLua(lua_State *lua, ScriptFuncLua callback, long msec, const std::string& def, std::vector<boost::any> args);
#endif
        static int CreateTimer(ScriptFunc callback, long msec, const std::string& def, std::vector<boost::any> args);
        static void FreeTimer(int timerid);
        static void ResetTimer(int timerid, long msec);
        static void StartTimer(int timerid);
        static void StopTimer(int timerid);
        static bool IsTimerElapsed(int timerid);

        static void Terminate();

        static void Tick();
    private:
        static std::unordered_map<int, std::shared_ptr<Timer>> timers;
        static std::set<int> active;
        static int Insert(std::shared_ptr<Timer> timer);
        static std::shared_ptr<Timer> Find(int id);
        static int pointer;
    };
}

#endif //OPENMW_TIMERAPI_HPP
