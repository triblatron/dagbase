//
// Created by Tony Horrobin on 27/04/2025.
//

#include "config/config.h"

#include "core/Variant.h"
#include "io/OutputStream.h"
#include "io/InputStream.h"
#include "util/Searchable.h"
#include "util/enums.h"
#include "core/Function.h"
#include "core/LuaInterface.h"

#include <iostream>

#include "util/Base64.h"

namespace dagbase
{

    std::string Variant::toString() const
    {
        if (_value.has_value())
        {
            switch (_value->index())
            {
                case TYPE_INTEGER:
                    return std::to_string(std::get<TYPE_INTEGER>(_value.value()));
                case TYPE_DOUBLE:
                    return std::to_string(std::get<TYPE_DOUBLE>(_value.value()));
                case TYPE_BOOL:
                    return std::to_string(std::get<TYPE_BOOL>(_value.value()));
                case TYPE_STRING:
                    return std::get<TYPE_STRING>(_value.value());
                case TYPE_COLOUR:
                    return to_string(std::get<TYPE_COLOUR>(_value.value()));
                case TYPE_VEC2:
                    return to_string(std::get<TYPE_VEC2>(_value.value()));
                case TYPE_UINT:
                    return std::to_string(std::get<TYPE_UINT>(_value.value()));
            }
        }

        return {};
    }

    std::ostream & Variant::log(std::ostream &str) const
    {
        if (_value.has_value())
            switch (index())
            {
                case TYPE_INTEGER:
                    str << asInteger();
                    break;
                case TYPE_BOOL:
                    str << asBool();
                    break;
                case TYPE_DOUBLE:
                    str << asDouble();
                    break;
                case TYPE_STRING:
                    str << '"' << asString() << '"';
                    break;
                case TYPE_COLOUR:
                    str << dagbase::to_string(asColour());
                    break;
                case TYPE_VEC2:
                    str << dagbase::to_string(asVec2());
                    break;
                case TYPE_UINT:
                    str << asUint32();
                    break;
                case TYPE_FUNCTION:
                    str << "<function>";
                    break;
                case TYPE_VALUE:
                    str << '{';
                    str << "typeIndex=\"" << indexToString(index()) << "\",";
                    std::get<Value>(_value.value()).log(str);
                    str << '}';
                    break;
                default:
                    str << "<unknown>";
                    break;
            }

        return str;
    }

    Variant::Variant(const std::string &strValue)
    :
    _value(strValue)
    {
        // Do nothing.
    }

    Variant::~Variant()
    {
        if (_own && has_value())
        {
            switch (_value->index())
            {
            case TYPE_FUNCTION:
                delete std::get<Function *>(_value.value());
                break;
            default:
                // Nothing else allocates.
                break;
            }
        }
    }

    Variant::Variant(std::int64_t intValue)
    :
    _value(intValue)
    {
        // Do nothing.
    }

    Variant::Variant(double value)
    :
    _value(value)
    {
        // Do nothing.
    }

    Variant::Variant(bool value)
    :
    _value(value)
    {
        // Do nothing.
    }

    Variant::Variant(const Colour &value)
    :
    _value(value)
    {
        // Do nothing.
    }

    Variant::Variant(const Vec2 &value)
    :
    _value(value)
    {
        // Do nothing.
    }

    Variant::Variant(std::uint32_t value)
    :
    _value(value)
    {
        // Do nothing.
    }

    OutputStream &Variant::write(OutputStream &str) const
    {
        str.writeHeader("Variant");
        str.writeField("hasValue");
        str.writeBool(has_value());
        if (has_value())
        {
            str.writeField("type");
            str.writeUInt8(std::uint8_t(_value->index()));
            str.writeField("value");
            switch (_value->index())
            {
                case Variant::TYPE_DOUBLE:
                    str.writeDouble(asDouble());
                    break;
                case Variant::TYPE_STRING:
                    str.writeString(asString(),true);
                    break;
                case Variant::TYPE_BOOL:
                    str.writeBool(asBool());
                    break;
                case Variant::TYPE_INTEGER:
                    str.writeInt64(asInteger());
                    break;
                case Variant::TYPE_UINT:
                    str.writeUInt32(asUint32());
                    break;
                case Variant::TYPE_FUNCTION:
                    std::get<TYPE_FUNCTION>(_value.value())->write(str);
                    break;
                case Variant::TYPE_VEC2:
                    std::get<TYPE_VEC2>(_value.value()).write(str);
                    break;
                case Variant::TYPE_COLOUR:
                    std::get<TYPE_COLOUR>(_value.value()).write(str);
                    break;
            }

        }

        str.writeFooter();

        return str;
    }

    Value Variant::asValueInteger(Value::Type type, Value defaultValue) const
    {
        switch (index())
        {
            case TYPE_INTEGER:
            case TYPE_UINT:
                switch (type)
                {
                    case Value::TYPE_INT8:
                        return Value(static_cast<std::int8_t>(asInteger(0)));
                    case Value::TYPE_UINT8:
                        return Value(static_cast<std::uint8_t>(asInteger(0)));
                    case Value::TYPE_INT16:
                        return Value(static_cast<std::int16_t>(asInteger(0)));
                    case Value::TYPE_UINT16:
                        return Value(static_cast<std::uint16_t>(asInteger(0)));
                    case Value::TYPE_INT32:
                        return Value(static_cast<std::int32_t>(asInteger(0)));
                    case Value::TYPE_UINT32:
                        return Value(static_cast<std::uint32_t>(asInteger(0)));
                    case Value::TYPE_INT64:
                        return Value(static_cast<std::int64_t>(asInteger(0)));
                    case Value::TYPE_UINT64:
                        return Value(static_cast<std::uint64_t>(asInteger(0)));
                    default:
                        return defaultValue;
                }
            default:
                return defaultValue;
        }
    }

    Variant Variant::cast(Index type) const
    {
        if (has_value())
        {
            switch (type)
            {
                case TYPE_UINT:
                    switch (index())
                    {
                        case TYPE_INTEGER:
                            return Variant(std::uint32_t(as<std::int64_t>()));
                        default:
                            return *this;
                    }
                    break;
                case TYPE_VALUE:
                {
                    switch (index())
                    {
                        case TYPE_DOUBLE:
                            return Variant(Value(asDouble()));
                        case TYPE_BOOL:
                            return Variant(Value(asBool()));
                        case TYPE_INTEGER:
                            return Variant(Value(asInteger()));
                        case TYPE_UINT:
                            return Variant(Value(asUint32()));
                        default:
                            return *this;
                    }
                    break;
                }
                default:
                    return *this;
            }
        }
        return {};
    }

    bool Variant::operator!=(const Variant& other) const
    {
        if (has_value())
        {
            if (index() == other.index())
            {
                if (index() != TYPE_FUNCTION)
                {
                    switch (index())
                    {
                        case TYPE_VALUE:
                            return as<Value>() != other.as<Value>();
                        default:
                            return _value != other._value;
                    }
                }
                return !std::get<TYPE_FUNCTION>(_value.value())->equals(*std::get<TYPE_FUNCTION>(other._value.value()));
            }

            if (index() == TYPE_VALUE && other.has_value())
            {
                auto value = as<Value>();

                switch (value.type())
                {
                    case Value::TYPE_DOUBLE:
                        return double(value) != other.as<double>();
                }
            }
            return true;
        }
        return other.has_value();
    }

    InputStream &Variant::read(InputStream &str, Lua &lua)
    {
        std::string name;
        str.readHeader(&name);
        bool hasValue{false};
        str.readField(&name);
        str.readBool(&hasValue);
        if (hasValue)
        {
            std::uint8_t type{0};
            str.readField(&name);
            str.readUInt8(&type);
            str.readField(&name);
            switch (type)
            {
                case Variant::TYPE_DOUBLE:
                {
                    double doubleValue{0.0};
                    str.readDouble(&doubleValue);
                    _value = doubleValue;
                    break;
                }
                case Variant::TYPE_STRING:
                {
                    std::string stringValue;
                    str.readString(&stringValue, true);
                    _value = stringValue;
                    break;
                }
                case Variant::TYPE_BOOL:
                {
                    bool boolValue{false};
                    str.readBool(&boolValue);
                    _value = boolValue;
                    break;
                }
                case Variant::TYPE_INTEGER:
                {
                    int64_t int64Value{0};
                    str.readInt64(&int64Value);
                    _value = int64Value;
                    break;
                }
                case Variant::TYPE_UINT:
                {
                    std::uint32_t uint32Value{0};
                    str.readUInt32(&uint32Value);
                    _value = uint32Value;
                    break;
                }
                case Variant::TYPE_FUNCTION:
                {
                    _value = new Function(str, lua);
                    _own = true;
                    break;
                }
                case Variant::TYPE_VEC2:
                {
                    Vec2 value;
                    value.read(str);
                    _value = value;
                    break;
                }
                case Variant::TYPE_COLOUR:
                {
                    Colour value;
                    value.read(str);
                    _value = value;
                    break;
                }
                default:
                    break;
            }

        }
        else
        {
            *this = Variant();
        }
        str.readFooter();
        return str;
    }

    Variant Variant::find(std::string_view path) const
    {
        Variant retval;

        retval = findEndpoint(path, "value", *this);
        if (retval.has_value())
            return retval;

        return {};
    }

    const char *Variant::indexToString(Variant::Index value)
    {
        switch (value)
        {
            ENUM_NAME(TYPE_INTEGER)
            ENUM_NAME(TYPE_DOUBLE)
            ENUM_NAME(TYPE_BOOL)
            ENUM_NAME(TYPE_STRING)
            ENUM_NAME(TYPE_COLOUR)
            ENUM_NAME(TYPE_VEC2)
            ENUM_NAME(TYPE_UINT)
            ENUM_NAME(TYPE_FUNCTION)
            ENUM_NAME(TYPE_VALUE)
            ENUM_NAME(TYPE_UNKNOWN)
        }

        return "<error>";
    }

    Variant::Index Variant::parseIndex(const char *str)
    {
        TEST_ENUM(TYPE_INTEGER, str)
        TEST_ENUM(TYPE_DOUBLE, str)
        TEST_ENUM(TYPE_BOOL, str)
        TEST_ENUM(TYPE_STRING, str)
        TEST_ENUM(TYPE_COLOUR, str)
        TEST_ENUM(TYPE_VEC2, str)
        TEST_ENUM(TYPE_UINT, str)
        TEST_ENUM(TYPE_FUNCTION, str)
        TEST_ENUM(TYPE_VALUE, str)

        return Variant::TYPE_UNKNOWN;
    }

    Variant::Variant(Function *value, bool own)
    :
    _value(value),
    _own(own)
    {
        // Do nothing.
    }

    Variant::Variant(const Value &value)
        :
    _value(value),
    _own(true)
    {
        // Do nothing.
    }

    void Variant::fromLua(Lua &lua, int index)
    {
        if (lua.top()>=index)
        {
            if (lua_isinteger(lua.get(), index))
            {
                _value.emplace(lua_tointeger(lua.get(), index));
            }
            else if (lua_isnumber(lua.get(), index))
            {
                _value.emplace(lua_tonumber(lua.get(), index));
            }
            else if (lua_isstring(lua.get(), index))
            {
                _value.emplace(lua_tostring(lua.get(), index));
            }
            else if (lua_isboolean(lua.get(), index))
            {
                _value.emplace(lua_toboolean(lua.get(), index));
            }
            else if (lua_istable(lua.get(), index))
            {
                // Decode the compound type:could be a vector or an enum.
                auto t = lua.tableAtIndex(index);
                auto typeIndexStr = t.stringForNameOrDefault("typeIndex", "TYPE_UNKNOWN");
                Index typeIndex = parseIndex(typeIndexStr.c_str());
                switch (typeIndex)
                {
                    case TYPE_VALUE:
                    {
                        Value value;
                        value.fromLua(lua, t, index);
                        _value.emplace(value);
                        break;
                    }
                }
            }
            else
                std::cerr << "Variant::fromLua():Warning team:Unsupported type " << lua_typename(lua.get(), lua_type(lua.get(), index)) << '\n';
        }
    }

    void Variant::toLua(Lua &lua)
    {
        switch (index())
        {
            case TYPE_UINT:
                lua_pushinteger(lua.get(), asUint32());
                break;
            case TYPE_INTEGER:
                lua_pushinteger(lua.get(), asInteger());
                break;
            case TYPE_DOUBLE:
                lua_pushnumber(lua.get(), asDouble());
                break;
            case TYPE_STRING:
                lua_pushstring(lua.get(), asString().c_str());
                break;
            case TYPE_BOOL:
                lua_pushboolean(lua.get(), asBool());
                break;
            case TYPE_VALUE:
            {
                auto value = std::get<Value>(_value.value());
                value.toLua(lua);
                break;
            }
        }
    }

    bool Variant::operator==(const Variant &other) const
    {
        if (has_value() && other.has_value() && _value->index() == other._value->index())
            return _value == other._value;

        if (has_value() && other.has_value())
        {
            if (_value->index() == TYPE_INTEGER && other._value->index() == TYPE_UINT)
            {
                return std::get<TYPE_INTEGER>(_value.value()) == static_cast<std::int64_t>(std::get<TYPE_UINT>(other._value.value()));
            }
            else if (_value->index() == TYPE_UINT && other._value->index() == TYPE_INTEGER)
            {
                return static_cast<std::int64_t>(std::get<TYPE_UINT>(_value.value())) == std::get<TYPE_INTEGER>(other._value.value());
            }
        }

        if (!has_value() && !other.has_value())
            return true;

        return false;
    }

    std::ostream &operator<<(std::ostream &str, const dagbase::Variant& value)
    {
        if (value.has_value())
            switch (value.index())
            {
                case dagbase::Variant::TYPE_INTEGER:
                    str << value.asInteger();
                    break;
                case dagbase::Variant::TYPE_BOOL:
                    str << bool(value.asBool());
                    break;
                case dagbase::Variant::TYPE_DOUBLE:
                    str << value.asDouble();
                    break;
                case dagbase::Variant::TYPE_STRING:
                    str << value.asString();
                    break;
                case dagbase::Variant::TYPE_COLOUR:
                    str << dagbase::to_string(value.asColour());
                    break;
                case dagbase::Variant::TYPE_VEC2:
                    str << dagbase::to_string(value.asVec2());
                    break;
                case dagbase::Variant::TYPE_UINT:
                    str << value.asUint32();
                    break;
                case dagbase::Variant::TYPE_FUNCTION:
                    str << "<function>";
                    break;
                case dagbase::Variant::TYPE_VALUE:
                    str << std::get<dagbase::Value>(value.value().value());
                    break;
                default:
                    str << "<unknown>";
            }
        return str;
    }

    void toLog(std::ostream &str, const Variant &value)
    {
        value.log(str);
    }
}

