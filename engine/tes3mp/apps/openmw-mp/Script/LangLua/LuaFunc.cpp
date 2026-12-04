#include <iostream>
#include <cmath>
#include <limits>
#include <utility>
#include "LangLua.hpp"
#include <Script/API/TimerAPI.hpp>
#include <Script/API/PublicFnAPI.hpp>

inline std::vector<boost::any> DefToVec(lua_State *lua, std::string types, int args_begin, int args_n)
{
    std::vector<boost::any> args;

    for (int i = args_begin; i < args_n + args_begin; i++)
    {
        switch (types[i - args_begin])
        {
            case 'i':
            {
                args.emplace_back(luabridge::Stack<unsigned int>::get(lua, i));
                break;
            }

            case 'q':
            {
                args.emplace_back(luabridge::Stack<signed int>::get(lua, i));
                break;
            }

                /*case 'l':
                {
                    args.emplace_back(luabridge::Stack<unsigned long long>::get(lua, i));
                    break;
                }

                case 'w':
                {
                    args.emplace_back(luabridge::Stack<signed long long>::get(lua, i));
                    break;
                }*/

            case 'f':
            {
                args.emplace_back(luabridge::Stack<double>::get(lua, i));
                break;
            }

            case 's':
            {
                args.emplace_back(luabridge::Stack<const char*>::get(lua, i));
                break;
            }

            default:
            {
                std::stringstream ssErr;
                ssErr << "Lua: Unknown argument identifier" << "\"" << types[i] << "\"" << std::endl;
                throw std::runtime_error(ssErr.str());
            }
        }
    }
    return args;
}

int LangLua::MakePublic(lua_State *lua) noexcept
{
    const char * callback = luabridge::Stack<const char*>::get(lua, 1);
    const char * name = luabridge::Stack<const char*>::get(lua, 2);
    char ret_type = luabridge::Stack<char>::get(lua, 3);
    const char * def = luabridge::Stack<const char*>::get(lua, 4);

    Public::MakePublic(callback, lua, name, ret_type, def);
    return 0;

}

int LangLua::CallPublic(lua_State *lua)
{
    const char * name = luabridge::Stack<const char*>::get(lua, 1);

    int args_n = lua_gettop(lua) - 1;

    std::string types = Public::GetDefinition(name);

    if (args_n  != (long)types.size())
        throw std::invalid_argument("Script call: Number of arguments does not match definition");

    std::vector<boost::any> args = DefToVec(lua, types, 2, args_n);

    boost::any result = Public::Call(&name[0], args);
    if (result.empty())
        return 0;

    if (result.type().hash_code() == typeid(signed int).hash_code())
        luabridge::Stack<signed int>::push(lua, boost::any_cast<signed int>(result));
    else if (result.type().hash_code() == typeid(unsigned int).hash_code())
        luabridge::Stack<unsigned int>::push(lua, boost::any_cast<unsigned int>(result));
    else if (result.type().hash_code() == typeid(double).hash_code())
        luabridge::Stack<double>::push(lua, boost::any_cast<double>(result));
    else if (result.type().hash_code() == typeid(const char*).hash_code())
        luabridge::Stack<const char*>::push(lua, boost::any_cast<const char*>(result));
    return 1;
}

namespace
{
    int timerFailure(lua_State* lua)
    {
        // Preserve the native integer result contract. Reject a malformed
        // scheduler request without throwing through the Lua C boundary.
        std::cerr << "[timer] refused an invalid timer request" << std::endl;
        lua_pushinteger(lua,-1);
        return 1;
    }
    bool timerNumber(lua_State* lua,int index,double low,double high,double& value,bool integral)
    {
        if(lua_type(lua,index)!=LUA_TNUMBER)return false;
        value=lua_tonumber(lua,index);
        return std::isfinite(value)&&value>=low&&value<=high&&(!integral||std::floor(value)==value);
    }
    bool timerHeader(lua_State* lua,std::string& callback,int& interval)
    {
        if(lua_type(lua,1)!=LUA_TSTRING)return false;
        std::size_t size=0;
        const char* name=lua_tolstring(lua,1,&size);
        if(!name||size==0||size>256)return false;
        callback.assign(name,size);
        if(callback.find('\0')!=std::string::npos)return false;
        double msec=0;
        if(!timerNumber(lua,2,0,std::numeric_limits<int>::max(),msec,false))return false;
        interval=static_cast<int>(msec);
        return true;
    }
}

int LangLua::CreateTimer(lua_State *lua) noexcept
{
    try
    {
        std::string callback;int interval=0;
        if(lua_gettop(lua)!=2||!timerHeader(lua,callback,interval))return timerFailure(lua);
        const int id=mwmp::TimerAPI::CreateTimerLua(lua,callback,interval,"",{});
        lua_pushinteger(lua,id);
        return 1;
    }
    catch (...) { return timerFailure(lua); }
}

int LangLua::CreateTimerEx(lua_State *lua)
{
    try
    {
        std::string callback;int interval=0;
        if(lua_gettop(lua)<3||!timerHeader(lua,callback,interval)||lua_type(lua,3)!=LUA_TSTRING)
            return timerFailure(lua);
        std::size_t size=0;
        const char* typeData=lua_tolstring(lua,3,&size);
        if(!typeData||size>64||lua_gettop(lua)!=static_cast<int>(size)+3)return timerFailure(lua);
        const std::string types(typeData,size);
        std::vector<boost::any> args;args.reserve(size);
        for(std::size_t n=0;n<size;++n)
        {
            const int i=static_cast<int>(n)+4;
            double value=0;
            switch(types[n])
            {
                case 'i':
                    if(!timerNumber(lua,i,0,std::numeric_limits<unsigned int>::max(),value,true))
                        return timerFailure(lua);
                    args.emplace_back(static_cast<unsigned int>(value));break;
                case 'q':
                    if(!timerNumber(lua,i,std::numeric_limits<int>::min(),std::numeric_limits<int>::max(),value,true))
                        return timerFailure(lua);
                    args.emplace_back(static_cast<int>(value));break;
                case 'f':
                    if(!timerNumber(lua,i,-std::numeric_limits<double>::max(),std::numeric_limits<double>::max(),value,false))
                        return timerFailure(lua);
                    args.emplace_back(value);break;
                case 's':
                {
                    if(lua_type(lua,i)!=LUA_TSTRING)return timerFailure(lua);
                    std::size_t length=0;
                    const char* str=lua_tolstring(lua,i,&length);
                    if(!str)return timerFailure(lua);
                    args.emplace_back(std::string(str,length));break;
                }
                case 'b':
                    if(lua_type(lua,i)!=LUA_TBOOLEAN)return timerFailure(lua);
                    args.emplace_back(lua_toboolean(lua,i)!=0);break;
                default:return timerFailure(lua);
            }
        }
        const int id=mwmp::TimerAPI::CreateTimerLua(lua,callback,interval,types,std::move(args));
        lua_pushinteger(lua,id);
        return 1;
    }
    catch (...) { return timerFailure(lua); }
}
