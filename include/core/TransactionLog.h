//
// Created by Tony Horrobin on 23/12/2026.
//

#pragma once

#include "config/DagBaseExport.h"

#include "core/Variant.h"
#include "core/Types.h"

#include <iostream>
#include <cstdint>
#include <string>
#include <vector>

namespace dagbase
{
    class DAGBASE_API TransactionLog
    {
    public:
        TransactionLog() = default;

        void setStr(std::ostream* str)
        {
            _logStr = str;
        }

        void beginEntry(std::uint32_t opcode);

        template<typename T>
        void addArgument(const T& value)
        {
            (*_logStr) << ',';
            toLog(*_logStr, value);
        }

        dagbase::Variant find(std::string_view path) const;

        void endEntry();
    private:
        std::ostream* _logStr{nullptr};
    };
}