//
// Created by Tony Horrobin on 27/04/2025.
//

#pragma once

#include "config/DagBaseExport.h"

#include "core/Colour.h"
#include "core/Vec2.h"
#include "core/Value.h"

#include <optional>
#include <variant>
#include <cstdint>
#include <string>
#include <iosfwd>

namespace dagbase
{
    class Function;
    class OutputStream;
    class InputStream;
    class Lua;

    class DAGBASE_API Variant
    {
    public:
        using ValueType = std::optional<std::variant<std::int64_t, double, bool, std::string, Colour, Vec2, std::uint32_t, Function*, Value>>;
        using InnerType = ValueType::value_type;

        enum Index : std::uint32_t
        {
            TYPE_INTEGER,
            TYPE_DOUBLE,
            TYPE_BOOL,
            TYPE_STRING,
            TYPE_COLOUR,
            TYPE_VEC2,
            TYPE_UINT,
            TYPE_FUNCTION,
            TYPE_VALUE,
            TYPE_UNKNOWN
        };
    public:
        Variant() = default;

        ~Variant();

        explicit Variant(std::int64_t intValue);

        explicit Variant(double value);

        explicit Variant(const std::string& strValue);

        explicit Variant(bool value);

        explicit Variant(const Colour& value);

        explicit Variant(const Vec2& value);

        explicit Variant(std::uint32_t value);

        explicit Variant(Function* value, bool own=false);

        explicit Variant(const Value& value);

        //! Reject conversion from const char* to bool using SFINAE
        template <typename T,
                typename = std::enable_if_t<std::is_convertible_v<T, std::string> &&
                                            !std::is_same_v<std::remove_cv_t<std::remove_reference_t<T>>, bool>>>
        Variant(T&& val) : _value(std::string(std::forward<T>(val))) {}

        //! Get a Variant from a given valid index on the Lua stack
        void fromLua(Lua& lua, int index);

        //! Push a Lua value for this Variant onto the top of the Lua stack.
        void toLua(Lua& lua);

        bool operator==(const Variant& other) const;

        bool operator<(const Variant& other) const
        {
            return _value < other._value;
        }

        int64_t asInteger(std::int64_t defaultValue=0) const
        {
            if (_value.has_value() && _value->index() == TYPE_INTEGER)
                return std::get<TYPE_INTEGER>(_value.value());
            else
                return defaultValue;
        }

        double asDouble(double defaultValue=0.0) const
        {
            if (_value.has_value() && _value->index() == TYPE_DOUBLE)
                return std::get<TYPE_DOUBLE>(_value.value());
            else
                return defaultValue;
        }

        bool asBool(bool defaultValue=false) const
        {
            if (_value.has_value() && _value->index() == TYPE_BOOL)
                return std::get<TYPE_BOOL>(_value.value());
            else
                return defaultValue;
        }

        std::string asString(std::string defaultValue="") const
        {
            if (_value.has_value() && _value->index() == TYPE_STRING)
                return std::get<TYPE_STRING>(_value.value());
            else
                return defaultValue;
        }

        Colour asColour(dagbase::Colour defaultValue=Colour()) const
        {
            if (_value.has_value() && _value->index() == TYPE_COLOUR)
                return std::get<TYPE_COLOUR>(_value.value());
            else
                return defaultValue;
        }

        Vec2 asVec2(Vec2 defaultValue=Vec2()) const
        {
            if (_value.has_value() && _value->index() == TYPE_VEC2)
                return std::get<TYPE_VEC2>(_value.value());
            else
                return defaultValue;
        }

        std::uint32_t asUint32(std::uint32_t defaultValue=0) const
        {
            if (_value.has_value() && _value->index() == TYPE_UINT)
                return std::get<TYPE_UINT>(_value.value());
            else
                return defaultValue;
        }

        Function* asFunction(Function* defaultValue) const
        {
            if (_value.has_value() && _value->index() == TYPE_FUNCTION)
                return std::get<TYPE_FUNCTION>(_value.value());
            else
                return defaultValue;
        }

        template<typename T>
        T as() const
        {
            if (_value.has_value())
            {
                return std::get<T>(_value.value());
            }
            else
            {
                return T();
            }
        }

        Value asValueInteger(Value::Type type, Value defaultValue) const;

        Variant cast(Index type) const;

        bool has_value() const
        {
            return _value.has_value();
        }

        Index index() const
        {
            if (has_value())
            {
                return Index(_value->index());
            }

            return TYPE_UNKNOWN;
        }

        ValueType& value()
        {
            return _value;
        }

        const ValueType& value() const
        {
            return _value;
        }

        ValueType::value_type& operator->()
        {
            return _value.value();
        }

        bool operator!=(const Variant& other) const;

        OutputStream& write(OutputStream& str) const;

        InputStream& read(InputStream& str, Lua &lua);

        Variant find(std::string_view path) const;

        std::string toString() const;

        std::ostream& log(std::ostream& str) const;

        static const char* indexToString(Index value);

        static Index parseIndex(const char* str);
    private:
        ValueType _value;
        bool _own{false};
    };

    std::ostream DAGBASE_API & operator<<(std::ostream& str, const dagbase::Variant& value);
    void DAGBASE_API toLog(std::ostream& str, const Variant& value);
}

//std::string to_string(dagbase::Variant value);