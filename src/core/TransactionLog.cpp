//
// Created by Tony Horrobin on 23/12/2026.
//

#include "core/TransactionLog.h"

#include <iostream>

namespace dagbase
{
    void TransactionLog::beginEntry(std::uint32_t opcode)
    {
        (*_logStr) << "op(" << opcode;
    }

    dagbase::Variant TransactionLog::find(std::string_view path) const
    {
        return {};
    }

    void TransactionLog::endEntry()
    {
        (*_logStr) << ")\n" << std::flush;
    }
}
