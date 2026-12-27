#include "config/config.h"

#include "core/LuaInterface.h"
#include "util/dbc.h"
#include "lua_runtime.h"

namespace dagbase
{
    void
        printStack(lua_State* L)
    {
        for (int i = 1; i <= lua_gettop(L); ++i)
        {
            std::cerr << i << ":type=" << lua_typename(L, lua_type(L, i));
            switch (lua_type(L, i))
            {
            case LUA_TNIL:
                std::cerr << "(nil)";
                break;
            case LUA_TNUMBER:
                std::cerr << lua_tonumber(L, i);

                break;
            case LUA_TBOOLEAN:
                std::cerr << lua_toboolean(L, i);

                break;
            case LUA_TSTRING:
                std::cerr << lua_tostring(L, i);

                break;
            case LUA_TTABLE:
                break;
            case LUA_TFUNCTION:
                std::cerr << "Function";
                break;
            case LUA_TUSERDATA:
                std::cerr << "UserData" << lua_touserdata(L, i);
                break;
            case LUA_TTHREAD:
                std::cerr << "Thread";
                break;
            case LUA_TLIGHTUSERDATA:
                std::cerr << "LightUserData:" << lua_touserdata(L, i);

                break;
            default:
                std::cerr << "unknown" << std::endl;

                break;
            }
            std::cerr << std::endl;
        }
    }

    void Lua::pushObj(void *obj, swig_type_info *type, int own)
    {
        SWIG_NewPointerObj(_thread, obj, type, own);
        // std::cerr << "Lua::pushObj():After pushing, Lua stack is:\n";
        // printStack(_thread);
    }

    void Lua::convertObj(void **obj, swig_type_info *type, int flags, int index)
    {
        SWIG_ConvertPtr(_thread, index, obj, type, flags);
    }

    swig_type_info * Lua::typeQuery(const char *typeName)
    {
        return SWIG_TypeQuery(_thread, typeName);
    }

    const ErrorDescriptor Lua::_errors[Lua::NumErrors+1]=
    {
        {
                NoError,
                "NoError",
                "The operation was successful"
          },
        {
                ScriptNotFound,
                "ScriptNotFound",
                "The specified script was not found:"
          },
        {
                FailedToExecute,
                "FailedToExecute",
                "The script failed to execute with error:"
        },
        {
              InvalidArgument,
                "InvalidArgument",
                "An invalid argument was supplied:"
        },
        {
            ResumeError,
            "ResumeError",
            "An error occurred executing a coroutine:"
        },
      {
            FailedToSetMainFunction,
          "FailedToSetMainFunction",
            "An error occurred set the main function of a coroutine, typically because it does not exist:"
        },
      {
            NumErrors,
            "UnknownError",
            "An unknown error"
        }
    };

    Coroutine::Coroutine(lua_State* lua, const char* function)
        :
        Lua()
    {
        SIM_REQUIRE("lua exists", lua != 0);
        SIM_REQUIRE("function name exists", function != nullptr);
        SIM_ENSURE("Thread created", lua_isthread(lua, -1));
    }

    Coroutine::Coroutine(const Coroutine &other, Lua& lua)
    {
        _thread = lua_newthread(lua.get());
    }

    Coroutine* Coroutine::fromExistingThread(lua_State* existingThread)
    {
        SIM_REQUIRE("existingThread is valid", existingThread != 0);

        return new Coroutine(existingThread);
    }

    Coroutine* Coroutine::fromFunction(lua_State* lua)
    {
        if (lua != nullptr && lua_gettop(lua) >= 1 && lua_isfunction(lua,-1))
        {
            int ref = luaL_ref(lua, LUA_REGISTRYINDEX);
            lua_State* thread = lua_newthread(lua);
            // We are not going to use the thread straight away.
            lua_pop(lua, 1);
//            lua_rawgeti(thread, LUA_REGISTRYINDEX, ref);
            return new Coroutine(thread, ref, true);
        }
        else
        {
            std::cerr << "Coroutine::fromFunction: function: " << lua_isfunction(lua, -1) << ", top: " << lua_gettop(lua) << '\n';
            printStack(lua);
        }

        return nullptr;
    }

    Coroutine* Coroutine::fromNamedFunction(lua_State* lua, const char* function)
    {
        lua_State* thread = lua_newthread(lua);
        lua_getglobal(thread, function);
        bool isFunction = lua_isfunction(thread, -1);
        if (isFunction == false)
        {
            // Clean up the nil.
            lua_pop(thread, 1);
            return nullptr;
        }

        return new Coroutine(thread, true);
    }

    Coroutine::Coroutine(lua_State* existingThread, bool own)
        :
        Lua(existingThread,own)
    {
        SIM_ENSURE("Valid reference to existing thread", _thread == existingThread);
    }
    
    Coroutine::Coroutine(lua_State* existingThread, int ref, bool own)
        :
        Lua(existingThread,own),
        _funcRef(ref)
    {
        SIM_ENSURE("Valid reference to existing thread", _thread == existingThread);
    }

    Coroutine::~Coroutine()
    {
        if (_own)
        {
#if LUA_VERSION_RELEASE_NUM>=50406
            lua_closethread(_thread, nullptr);
#else
            lua_resetthread(_thread);
#endif			
            _thread = nullptr;
        }
    }

    void Coroutine::setMainFunction(const char *mainName)
    {
        if (mainName)
        {
            lua_getglobal(_thread, mainName);
            bool isFunction = lua_isfunction(_thread, -1);
            if (isFunction == false)
            {
                raiseError(FailedToSetMainFunction) << mainName;
                // Clean up the nil.
                lua_pop(_thread, 1);
                //printStack(_thread);
            }
        }
    }

    int Coroutine::resume(int numArgs, int* numResults)
    {
#if LUA_VERSION_NUM == 501
        int reasonCode = lua_resume(_thread, numArgs);
#elif LUA_VERSION_NUM == 503
        int reasonCode = lua_resume(_thread, NULL, numArgs);
#elif LUA_VERSION_NUM == 504 || LUA_VERSION_NUM == 505
        int reasonCode = lua_resume(_thread, nullptr, numArgs, numResults);
#else
#error "Unknown Lua version"
#endif

        if (reasonCode != LUA_OK && reasonCode != LUA_YIELD)
        {
            //printStack(_thread);
            raiseError(Lua::ResumeError) << lua_tostring(_thread,-1);
            // Restore balance to the stack:Pop the error object.
            lua_pop(_thread, top());
        }
        // std::cerr << "resume():After lua_resume(), Lua stack is:\n";
        // printStack(_thread);
        return reasonCode;
    }

    int Coroutine::reset()
    {
        int retval =  lua_closethread(_thread, nullptr);
        // std::cerr << "Coroutine::reset():After stack is:\n";
        // printStack(_thread);
        clearError();

        return retval;
    }

    Coroutine * Coroutine::clone(Lua& lua) const
    {
        // 1. Create a new thread
        return new Coroutine(*this, lua);
        // 2. Copy the function, if it is present on the stack, meaning that we have not yet completed.
    }

    BalancedStackGuard::BalancedStackGuard(lua_State* lua)
        :
        _lua(lua)
    {
        _oldTop = lua_gettop(_lua);
    }

    BalancedStackGuard::~BalancedStackGuard()
    {
        if (lua_gettop(_lua) != _oldTop)
        {
            std::cerr << "Warning team:BalancedStackGuard::dtor:Expected " << _oldTop << " items, got:\n";
            printStack(_lua);
        }
    }

    double Table::numberForIndexOrDefault(int i, double defaultValue)
    {
        lua_pushinteger(_lua, i);
        lua_rawget(_lua, tableIndex());
        if (lua_isnumber(_lua, -1))
        {
            double value = lua_tonumber(_lua, -1);
            lua_pop(_lua, 1);

            return value;
        }
        else
        {
            lua_pop(_lua, 1);
            return defaultValue;
        }
    }

    double Table::numberForNameOrDefault(const char *key, double defaultValue)
    {
        assert(lua_istable(_lua, _existingIndex));
        lua_pushstring(_lua, key);
        lua_rawget(_lua, tableIndex());
        if (lua_isnumber(_lua, -1))
        {
            double value = lua_tonumber(_lua, -1);
            lua_pop(_lua, 1);

            return value;
        }
        else
        {
            luaL_error(_lua, "numberForNameOrDefault():Expected a number for %s, got a %s", key, lua_typename(_lua, lua_type(_lua, -1)));
            printStack(_lua);
            lua_pop(_lua, 1);

            return defaultValue;
        }
    }

    lua_Integer Table::integerForIndexOrDefault(int i, lua_Integer defaultValue)
    {
        lua_pushinteger(_lua, i);
        lua_rawget(_lua, tableIndex());
        if (lua_isinteger(_lua, -1))
        {
            lua_Integer val = lua_tointeger(_lua, -1);
            lua_pop(_lua, 1);
            return val;
        }
        else
        {
            lua_pop(_lua, 1);
            return defaultValue;
        }
    }

    lua_Integer Table::integerForNameOrDefault(const char *key, lua_Integer defaultValue)
    {
        lua_pushstring(_lua, key);
        lua_rawget(_lua, tableIndex());
        if ( lua_isinteger(_lua, -1))
        {
            lua_Integer val = lua_tointeger(_lua, -1);

            lua_pop(_lua, 1);
            return val;
        }
        else
        {
            lua_pop(_lua, 1);

            return defaultValue;
        }
    }

    std::string Table::stringForIndexOrDefault(int i, const char *defaultValue)
    {
        lua_pushinteger(_lua, i);
        lua_rawget(_lua, tableIndex());
        if (lua_isstring(_lua, -1))
        {
            std::string value = lua_tostring(_lua, -1);
            lua_pop(_lua, 1);

            return value;
        }
        else
        {
            lua_pop(_lua, 1);

            return defaultValue;
        }
    }

    //! \return the index of the table for use in lookup queries
    //! \retval The index passed to the constructor if it is greater or equal to zero
    //! \retval The index passed to the constructor minus one otherwise
    //! \note This resolves a bad access in *for*() because the key is pushed
    //!  and the index of the table thus moves down the Lua stack.
    int Table::tableIndex() const
    {
        if (_existingIndex<0)
            return _existingIndex-1;
        else
            return _existingIndex;
    }

    std::string Table::stringForNameOrDefault(const char *key, const char *defaultValue)
    {
        lua_pushstring(_lua, key);
        lua_rawget(_lua, tableIndex());
        if (lua_isstring(_lua, -1))
        {
            std::string value = lua_tostring(_lua, -1);
            lua_pop(_lua, 1);

            return value;
        }
        else
        {
            lua_pop(_lua, 1);

            return defaultValue;
        }
    }

    bool Table::booleanForIndexOrDefault(int i, bool defaultValue)
    {
        lua_pushinteger(_lua, i);
        lua_rawget(_lua, tableIndex());

        if ( lua_isboolean(_lua,-1) )
        {
            bool b = lua_toboolean(_lua, -1);

            lua_pop(_lua, 1);

            return b;
        }
        else
        {
            lua_pop(_lua,1);

            return defaultValue;
        }
    }

    bool Table::booleanForNameOrDefault(const char *key, bool defaultValue)
    {
        lua_pushstring(_lua, key);
        lua_rawget(_lua, tableIndex());

        if ( lua_isboolean(_lua,-1) )
        {
            bool b = lua_toboolean(_lua, -1);

            lua_pop(_lua, 1);

            return b;
        }
        else
        {
            lua_pop(_lua,1);

            return defaultValue;
        }
    }
}
