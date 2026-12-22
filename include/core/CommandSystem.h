//
// Created by Tony Horrobin on 07/11/2026.
//

#pragma once

#include "config/DagBaseExport.h"

#include "core/Variant.h"
#include "core/Status.h"
#include "util/VectorMap.h"
#include "util/SlotArray.h"
#include "core/LuaInterface.h"

#include <cstdint>
#include <vector>
#include <stack>
#include <iosfwd>

namespace dagbase
{
    class Command;

    struct DAGBASE_API OpcodeInterval
    {
        std::uint32_t lower{0};
        std::uint32_t upper{0};

        bool operator<(const OpcodeInterval& other) const;

        bool operator==(const OpcodeInterval& other) const;
    };

    class DAGBASE_API CommandSystem
    {
    public:
        using CommandMap = dagbase::VectorMap<std::uint32_t, Command*>;
        using CommandStack = std::stack<Command*>;
        using CommandArray = SlotArray<Command>;
        using DispatchFunc = void(*)(std::uint32_t, dagbase::Lua&);
    public:
        CommandSystem();

        ~CommandSystem();

        dagbase::Status registerCommand(std::uint32_t opcode, dagbase::Command* command);

        dagbase::Status registerOperation(const char* name, lua_CFunction function);

        dagbase::Status registerDispatch(std::uint32_t lower, std::uint32_t upper, DispatchFunc function);

        DispatchFunc lookupDispatch(std::uint32_t opcode);

        Command* instantiateCommand(std::uint32_t opcode);

        dagbase::Status makeItSo(std::uint32_t opcode, Command* cmd, const std::pmr::vector<dagbase::Variant>& args, std::pmr::vector<dagbase::Variant>* results, CommandArray::Ident* ident=nullptr);

        dagbase::Status step();

        Command* command(const CommandArray::Ident& ident)
        {
            auto item = _inFlightCommands.tryGet(ident);
            return item;
        }

        void free(const CommandArray::Ident& ident)
        {
            _inFlightCommands.free(&_inFlightCommands.get(ident));
        }

        dagbase::Status undo();

        dagbase::Status redo(std::pmr::vector<dagbase::Variant>* results);

        void setLog(std::ostream* logStr)
        {
            _logStr = logStr;
        }


        dagbase::Status playback(std::istream& str);

        dagbase::Variant find(std::string_view) const;
    private:
        dagbase::Status log(std::uint32_t opcode, const std::pmr::vector<dagbase::Variant>& args);
        CommandMap _commands;
        CommandStack _undoStack;
        CommandStack _redoStack;
        CommandArray _inFlightCommands;
        std::ostream* _logStr{nullptr};
        dagbase::Lua _lua;
        using DispatchFuncLookup = dagbase::VectorMap<OpcodeInterval, DispatchFunc>;
        DispatchFuncLookup _dispatchFuncLookup;
    };
}