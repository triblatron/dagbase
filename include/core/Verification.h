//
// Created by Tony Horrobin on 12/12/2026.
//

#pragma once

#include "config/DagBaseExport.h"

#include "core/Status.h"

namespace dagbase
{
    class ConfigurationElement;

    class DAGBASE_API Verification
    {
    public:
        virtual ~Verification() = default;

        virtual void setVerificationValue(std::uint32_t assertionIndex, dagbase::Variant value) = 0;

        virtual void configure(dagbase::ConfigurationElement& config) = 0;

        virtual dagbase::Status makeItSo(const std::string& msg) = 0;
    };
}