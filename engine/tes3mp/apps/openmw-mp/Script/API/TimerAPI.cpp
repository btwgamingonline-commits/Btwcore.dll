#include "TimerAPI.hpp"

#include <chrono>
#include <iostream>
#include <limits>
#include <utility>
using namespace mwmp;

namespace
{
    bool validInterval(long msec)
    {
        return msec >= 0 && msec <= std::numeric_limits<int>::max();
    }
}

Timer::Timer(ScriptFunc callback, long msec, const std::string& def, std::vector<boost::any> values)
    : ScriptFunction(callback, 'v', def), targetMsec(msec), args(std::move(values)), isEnded(true)
{
}

#if defined(ENABLE_LUA)
Timer::Timer(lua_State *lua, ScriptFuncLua callback, long msec, const std::string& def, std::vector<boost::any> values)
    : ScriptFunction(callback, lua, 'v', def), targetMsec(msec), args(std::move(values)), isEnded(true)
{
}
#endif

void Timer::Tick()
{
    if (!isEnded && std::chrono::steady_clock::now() - startTime >= std::chrono::milliseconds(targetMsec))
    {
        isEnded = true;
        Call(args);
    }
}
bool Timer::IsEnded() { return isEnded; }
void Timer::Stop() { isEnded = true; }
void Timer::Restart(int msec) { targetMsec = msec; Start(); }
void Timer::Start()
{
    startTime = std::chrono::steady_clock::now();
    isEnded = false;
}

// Timer operations and callbacks are on the original server thread. IDs are
// not recycled: a delayed cleanup for an old task cannot address a new task.
int TimerAPI::pointer = 0;
std::unordered_map<int,std::shared_ptr<Timer>> TimerAPI::timers;
std::set<int> TimerAPI::active;

int TimerAPI::Insert(std::shared_ptr<Timer> timer)
{
    if (!timer || pointer == std::numeric_limits<int>::max())
        return -1;
    const int id = pointer;
    if (!timers.emplace(id, std::move(timer)).second)
        return -1;
    ++pointer;
    return id;
}

std::shared_ptr<Timer> TimerAPI::Find(int id)
{
    const auto found = timers.find(id);
    return found == timers.end() ? std::shared_ptr<Timer>{} : found->second;
}

#if defined(ENABLE_LUA)
int TimerAPI::CreateTimerLua(lua_State *lua, ScriptFuncLua callback, long msec, const std::string& def, std::vector<boost::any> args)
{
    if (!lua || callback.empty() || !validInterval(msec) || def.size()!=args.size())
        return -1;
    try
    {
        // Delayed arguments must own their bytes, independent of the Lua
        // caller's stack lifetime and garbage collector.
        for (std::size_t n=0; n<def.size(); ++n)
            if (def[n]=='s' && args[n].type()==typeid(const char*))
            {
                const char* value=boost::any_cast<const char*>(args[n]);
                args[n]=std::string(value ? value : "");
            }
        return Insert(std::make_shared<Timer>(lua, std::move(callback), msec, def, std::move(args)));
    }
    catch (...)
    {
        std::cerr << "[timer] unable to create Lua timer" << std::endl;
        return -1;
    }
}
#endif

int TimerAPI::CreateTimer(ScriptFunc callback, long msec, const std::string& def, std::vector<boost::any> args)
{
    if (!callback || !validInterval(msec) || def.size()!=args.size())
        return -1;
    try
    {
        return Insert(std::make_shared<Timer>(callback,msec,def,std::move(args)));
    }
    catch (...)
    {
        std::cerr << "[timer] unable to create native timer" << std::endl;
        return -1;
    }
}

void TimerAPI::FreeTimer(int id)
{
    const auto timer=Find(id);
    if(timer)timer->Stop();
    active.erase(id);
    timers.erase(id);
}
void TimerAPI::StartTimer(int id)
{
    const auto timer=Find(id);
    if(!timer)return;
    try { active.insert(id); timer->Start(); }
    catch (...) { timer->Stop(); active.erase(id); }
}
void TimerAPI::ResetTimer(int id,long msec)
{
    const auto timer=Find(id);
    if(!timer || !validInterval(msec))return;
    try { active.insert(id); timer->Restart(static_cast<int>(msec)); }
    catch (...) { timer->Stop(); active.erase(id); }
}
void TimerAPI::StopTimer(int id)
{
    const auto timer=Find(id);
    if(timer)timer->Stop();
    active.erase(id);
}
bool TimerAPI::IsTimerElapsed(int id)
{
    const auto timer=Find(id);
    return timer && timer->IsEnded();
}
void TimerAPI::Terminate()
{
    for (const auto& entry:timers)entry.second->Stop();
    active.clear();
    timers.clear();
}
void TimerAPI::Tick()
{
    // The registry may change inside a callback. A stable ID snapshot and
    // shared ownership of the current timer preserve ordinary cancellation
    // and rescheduling semantics without visiting stopped timers.
    const std::vector<int> ready(active.begin(),active.end());
    for(const int id:ready)
    {
        const auto timer=Find(id);
        if(!timer || !active.count(id))continue;
        try { timer->Tick(); }
        catch (...)
        {
            timer->Stop();
            std::cerr << "[timer] isolated a failed callback; timer id " << id << std::endl;
        }
        if(timer->IsEnded())active.erase(id);
    }
}
