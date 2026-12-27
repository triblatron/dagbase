//
// Created by Tony Horrobin on 09/09/2026.
//

#include "config/config.h"

#include "core/Value.h"
#include "core/Editable.h"
#include "core/ConfigurationElement.h"
#include "io/InputStream.h"
#include "io/OutputStream.h"
#include "util/enums.h"
#include "util/Zigzag.h"
#include "core/LuaInterface.h"
#include "core/TypeRegistry.h"
#include <cassert>
#include <iostream>

#include "util/VariableLengthInteger.h"

namespace dagbase
{
    Value::Value(Type type)
    {
        switch (type)
        {
            case TYPE_UINT8:
                _value = (std::uint8_t{0});

                break;
            case TYPE_INT8:
                _value = std::int8_t{0};

                break;
            case TYPE_UINT16:
                _value = (std::uint16_t{0});

                break;
            case TYPE_INT16:
                _value = std::int16_t{0};

                break;
            case TYPE_UINT32:
                _value = (std::uint32_t{0});

                break;
            case TYPE_INT32:
                _value = std::int32_t{0};

                break;
            case TYPE_UINT64:
                _value = (std::uint64_t{0});

                break;
            case TYPE_INT64:
                _value = std::int64_t{0};

                break;
            case TYPE_BOOL:
                _value = false;

                break;
            case TYPE_STRING:
                _value = std::make_shared<std::string>();

                break;
            case TYPE_VEC2:
                _value = Vec2{0.0f,0.0f};

                break;
            case TYPE_FLOAT:
                _value = 0.0f;

                break;
            case TYPE_DOUBLE:
                _value = 0.0;

                break;
            case TYPE_OPAQUE:
                _value = (void*)nullptr;
                break;
            case TYPE_VECTOR:
                _value = std::make_shared<std::vector<Value>>();

                break;
            case TYPE_ENUM:
                _value = EnumValue();

                break;
            case TYPE_PORT:
                _value = (Port*)nullptr;

                break;
            case TYPE_UNKNOWN:
                //assert(false);
                break;
        }
    }

    Value::Value(ValueType value)
    {
        _value = std::move(value);
    }

    Value::Value(const Value &other)
    {
        if (other.type() == TYPE_STRING && other.operator std::shared_ptr<std::string>())
        {
            _value = other.operator std::shared_ptr<std::string>();
        }
        else if (other.type() == TYPE_VECTOR && other.operator std::shared_ptr<std::vector<Value>>())
        {
            _value = other.operator std::shared_ptr<std::vector<Value>>();
        }
        else
        {
            _value = other._value;
        }
    }

    Value::Value(Value &&value) noexcept
    {
        _value = value._value;
        value._value = (std::uint8_t)0;
    }

    Value::~Value()
    {
//        std::cerr << "Value::~Value()" << this << std::endl;
    }

    void Value::configure(dagbase::ConfigurationElement &config, bool fromType)
    {
        auto value = config.value();

        if (!fromType)
        {
            *this = value.cast(Variant::TYPE_VALUE).as<Value>();
        }
        else if (value.index() == Variant::TYPE_INTEGER)
        {
            switch (type())
            {
                case TYPE_UINT8:
                    _value = static_cast<std::uint8_t>(value.asInteger());
                    break;
                case TYPE_INT8:
                    _value = static_cast<std::int8_t>(value.asInteger());
                    break;
                case TYPE_UINT16:
                    _value = static_cast<std::uint16_t>(value.asInteger());
                    break;
                case TYPE_INT16:
                    _value = static_cast<std::int16_t>(value.asInteger());
                    break;
                case TYPE_UINT32:
                    _value = static_cast<std::uint32_t>(value.asInteger());
                    break;
                case TYPE_INT32:
                    _value = static_cast<std::int32_t>(value.asInteger());
                    break;
                case TYPE_UINT64:
                    _value = static_cast<std::uint64_t>(value.asInteger());
                    break;
                case TYPE_INT64:
                    _value = value.asInteger();
                    break;
                default:
                    break;
            }
        }
        else if (value.index() == Variant::TYPE_DOUBLE)
        {
            switch (type())
            {
                case TYPE_UINT64:
                    _value = static_cast<std::uint64_t>(value.asDouble());

                    break;
                case TYPE_FLOAT:
                    _value = (float)value.asDouble();

                    break;
                default:
                    _value = value.asDouble();

                    break;
            }
        }
        else if (value.index() == Variant::TYPE_BOOL)
        {
            switch (type())
            {
                case TYPE_BOOL:
                {
                    _value = value.asBool();

                    break;
                }
            }
        }
        else if (value.index() == Variant::TYPE_STRING)
        {
            switch (type())
            {
                case TYPE_STRING:
                {
                    _value = std::make_shared<std::string>(value.asString());

                    break;
                }
            }
        }
        else if (config.numChildren()>0)
        {
            switch (type())
            {
                case TYPE_VECTOR:
                {
                    for (std::size_t i = 0; i < config.numChildren(); ++i)
                    {
                        Variant childValue;
                        ConfigurationElement::readConfig(*config.child(i), "", &childValue, true);
                        push_back(childValue.cast(Variant::TYPE_VALUE).as<Value>());
                    }
                    break;
                }
                default:
                    break;
            }
        }
    }

    Value & Value::operator=(const Value &value)
    {
        if (this != &value)
        {
            _value = value._value;
        }

        return *this;
    }

    void Value::toLua(Lua &lua)
    {
        switch (type())
        {
            case TYPE_PORT:
            {
                lua.pushObj(std::get<Port*>(_value), lua.typeQuery("_p_dagbase__Port"), 0);
                break;
            }
            default:
                assert(false);
        }
    }

    bool Value::operator<(const Value &other) const
    {
        return _value < other._value;
    }

    bool Value::operator<=(const Value &other) const
    {
        return _value <= other._value;
    }

    bool Value::operator!=(const Value &other) const
    {
        if (type() == other.type())
        {
            switch (type())
            {
                case TYPE_STRING:
                    return *std::get<TYPE_STRING>(_value) != *std::get<TYPE_STRING>(other._value);
                case TYPE_VECTOR:
                    return *std::get<TYPE_VECTOR>(_value) != *std::get<TYPE_VECTOR>(other._value);
                default:
                    return _value != other._value;
            }
        }

        return true;
    }

    Value Value::zigzagEncode() const
    {
        switch (_value.index())
        {
            case TYPE_INT8:
                return Value(dagbase::zigzagEncode(std::get<TYPE_INT8>(_value)));
            case TYPE_INT16:
                return Value(dagbase::zigzagEncode(std::get<TYPE_INT16>(_value)));
            case TYPE_INT32:
                return Value(dagbase::zigzagEncode(std::get<TYPE_INT32>(_value)));
            case TYPE_INT64:
                return Value(dagbase::zigzagEncode(std::get<TYPE_INT64>(_value)));
            default:
                return Value(0);
        }
    }

    Value Value::zigzagDecode() const
    {
        switch (_value.index())
        {
            case TYPE_UINT8:
                return Value(dagbase::zigzagDecode(std::get<TYPE_UINT8>(_value)));
            case TYPE_UINT16:
                return Value(dagbase::zigzagDecode(std::get<TYPE_UINT16>(_value)));
            case TYPE_UINT32:
                return Value(dagbase::zigzagDecode(std::get<TYPE_UINT32>(_value)));
            case TYPE_UINT64:
                return Value(dagbase::zigzagDecode(std::get<TYPE_UINT64>(_value)));
            default:
                return Value(0);
        }
    }

    void Value::varintEncode(std::uint8_t moreBit, std::pmr::vector<std::uint8_t>* value)
    {
        std::uint64_t moreBitMask = 1ULL<<moreBit;
        if (value)
        {
            switch (type())
            {
                case TYPE_UINT8:
                {
                    auto extracted = std::get<std::uint8_t>(_value);
                    VariableLengthInteger<std::uint8_t> integer{extracted};
                    integer.encode(value, moreBit);
                    break;
                }
                case TYPE_INT8:
                {
                    auto extracted = std::get<std::int8_t>(_value);
                    VariableLengthInteger<std::int8_t> integer{extracted};
                    integer.encode(value, moreBit);
                    break;
                }
                case TYPE_UINT16:
                {
                    auto extracted = std::get<std::uint16_t>(_value);
                    VariableLengthInteger<std::uint16_t> integer{extracted};
                    integer.encode(value, moreBit);

                    break;
                }
                case TYPE_INT16:
                {
                    auto extracted = std::get<std::int16_t>(_value);
                    VariableLengthInteger<std::int16_t> integer{extracted};
                    integer.encode(value, moreBit);

                    break;
                }
                case TYPE_UINT32:
                {
                    auto extracted = std::get<std::uint32_t>(_value);
                    VariableLengthInteger<std::uint32_t> integer{extracted};
                    integer.encode(value, moreBit);

                    break;
                }
                case TYPE_INT32:
                {
                    auto extracted = std::get<std::int32_t>(_value);
                    VariableLengthInteger<std::int32_t> integer{extracted};
                    integer.encode(value, moreBit);

                    break;
                }
                case TYPE_UINT64:
                {
                    auto extracted = std::get<std::uint64_t>(_value);
                    VariableLengthInteger<std::uint64_t> integer{extracted};
                    integer.encode(value, moreBit);

                    break;
                }
                case TYPE_INT64:
                {
                    auto extracted = std::get<std::int64_t>(_value);
                    VariableLengthInteger<std::int64_t> integer{extracted};
                    integer.encode(value, moreBit);

                    break;
                }
                default:
                    value->emplace_back(0x0);
                    break;
            }
        }
    }

    // Value Value::cast(Type toType)
    // {
    //     switch (type())
    //     {
    //         case TYPE_UINT8:
    //             return cast<std::uint8_t,
    //     }
    // }

    Value Value::widen() const
    {
        Type toType{TYPE_UNKNOWN};
        if (isUnsignedInteger())
        {
            toType = TYPE_UINT64;
        }
        else if (isSignedInteger())
        {
            toType = TYPE_INT64;
        }
        else
        {
            // Not supported on types other than signed or unsigned integers.
            return {};
        }

        switch (toType)
        {
            case TYPE_UINT64:
            {
                Value retval(TYPE_UINT64);
                switch (type())
                {
                    case TYPE_UINT8:
                        retval._value.emplace<std::uint64_t>(std::get<std::uint8_t>(_value));
                        break;
                    case TYPE_UINT16:
                        retval._value.emplace<std::uint64_t>(std::get<std::uint16_t>(_value));
                        break;
                    case TYPE_UINT32:
                        retval._value.emplace<std::uint64_t>(std::get<std::uint32_t>(_value));
                        break;
                    case TYPE_UINT64:
                        retval._value.emplace<std::uint64_t>(std::get<std::uint64_t>(_value));
                        break;
                    default:
                        // We should not get into here because we rejected non-integer types above.
                        assert(false);

                        break;
                }
                return retval;
            }
            case TYPE_INT64:
            {
                Value retval(TYPE_INT64);
                switch (type())
                {
                    case TYPE_INT8:
                        retval._value.emplace<std::int64_t>(std::get<std::int8_t>(_value));
                        break;
                    case TYPE_INT16:
                        retval._value.emplace<std::int64_t>(std::get<std::int16_t>(_value));
                        break;
                    case TYPE_INT32:
                        retval._value.emplace<std::int64_t>(std::get<std::int32_t>(_value));
                        break;
                    case TYPE_INT64:
                        retval._value.emplace<std::int64_t>(std::get<std::int64_t>(_value));
                        break;
                    default:
                        // We should not get into here because we rejected non-integer types above.
                        assert(false);

                        break;
                }
                return retval;
            }
            default:
                assert(false);
                break;
        }

        return *this;
    }

    std::ostream & Value::log(std::ostream &str) const
    {
        str << "valueType=\"" << typeString(type()) << '"' << ',';
        // uint8/int8 need to be logged as integers to avoid unprintable characters which choke Lua.
        switch (type())
        {
            case TYPE_UINT8:
            {
                str << "value=" << (int)std::get<std::uint8_t>(_value);

                break;
            }
            case TYPE_INT8:
            {
                str << "value=" << (int)std::get<std::int8_t>(_value);

                break;
            }
            case TYPE_UINT16:
            {
                str << "value=" << std::get<std::uint16_t>(_value);

                break;
            }
            case TYPE_INT16:
            {
                str << "value=" << std::get<std::int16_t>(_value);

                break;
            }
            case TYPE_UINT32:
            {
                str << "value=" << std::get<std::uint32_t>(_value);

                break;
            }
            case TYPE_INT32:
            {
                str << "value=" << std::get<std::int32_t>(_value);

                break;
            }
            case TYPE_UINT64:
            {
                str << "value=" << std::get<std::uint64_t>(_value);

                break;
            }
            case TYPE_INT64:
            {
                str << "value=" << std::get<std::int64_t>(_value);

                break;
            }
            case TYPE_FLOAT:
            {
                str << "value=" << std::get<float>(_value);

                break;
            }
            case TYPE_DOUBLE:
            {
                str << "value=" << std::get<double>(_value);

                break;
            }
            case TYPE_BOOL:
            {
                str << "value=" << std::boolalpha << std::get<bool>(_value);

                break;
            }
            case TYPE_STRING:
            {
                str << "value=\"" << *std::get<std::shared_ptr<std::string>>(_value) << '"';

                break;
            }
            case TYPE_VECTOR:
            {
                const auto & a = std::get<std::shared_ptr<std::vector<Value>>>(_value);
                str << "value={";
                for (std::size_t i = 0; i < a->size(); ++i)
                {
                    str << '{';
                    str << "typeIndex=\"TYPE_VALUE\",";
                    (*a)[i].log(str);
                    str << '}';
                    if (i<a->size()-1)
                        str << ',';
                }
                str << "}";
                break;
            }
            case TYPE_ENUM:
            {
                auto e = std::get<TYPE_ENUM>(_value);
                str << "enumType=\"" << e.type()->name.toString() << "\",";
                str << "value=\"" << e.toString() << '"';
                break;
            }
            default:
                str << *this;

                break;
        }
        return str;
    }

    void Value::fromLua(Lua& lua, Table &t, int index)
    {
        auto valueTypeStr = t.stringForNameOrDefault("valueType", "TYPE_UNKNOWN");
        Type valueType = parseType(valueTypeStr.c_str());

        switch (valueType)
        {
            case TYPE_UINT8:
            {
                _value = (std::uint8_t)t.integerForNameOrDefault("value");

                break;
            }
            case TYPE_INT8:
            {
                _value = (std::int8_t)t.integerForNameOrDefault("value");

                break;
            }
            case TYPE_UINT16:
            {
                _value = (std::uint16_t)t.integerForNameOrDefault("value");

                break;
            }
            case TYPE_INT16:
            {
                _value = (std::int16_t)t.integerForNameOrDefault("value");

                break;
            }
            case TYPE_UINT32:
            {
                _value = (std::uint32_t)t.integerForNameOrDefault("value");

                break;
            }
            case TYPE_INT32:
            {
                _value = (std::int32_t)t.integerForNameOrDefault("value");

                break;
            }
            case TYPE_UINT64:
            {
                _value = (std::uint64_t)t.integerForNameOrDefault("value");

                break;
            }
            case TYPE_INT64:
            {
                _value = t.integerForNameOrDefault("value");

                break;
            }
            case TYPE_FLOAT:
            {
                _value = float(t.numberForNameOrDefault("value"));

                break;
            }
            case TYPE_DOUBLE:
            {
                _value = t.numberForNameOrDefault("value");

                break;
            }
            case TYPE_BOOL:
            {
                _value = t.booleanForNameOrDefault("value");

                break;
            }
            case TYPE_STRING:
            {
                _value = std::make_shared<std::string>(t.stringForNameOrDefault("value"));

                break;
            }
            case TYPE_ENUM:
            {
                std::string enumTypeName = t.stringForNameOrDefault("enumType");
                auto enumType = TypeRegistry::getTypeRegistry().findType(Atom::intern(enumTypeName));

                if (!enumType)
                {
                    luaL_error(lua.get(), "Value::fromLua():Unknown enumType %s", enumTypeName.c_str());
                }

                auto enumValue = t.stringForNameOrDefault("value");
                _value = EnumValue(enumType, enumValue.c_str());
                break;
            }
            case TYPE_VECTOR:
            {
                _value = std::make_shared<std::vector<Value>>();
                Table tv = t.tableForName("value");
                for (int i=1; i<=tv.length(); ++i)
                {
                    Variant v;
                    tv.rawgeti(i);
                    v.fromLua(lua, -1);
                    push_back(v.cast(Variant::TYPE_VALUE).as<Value>());
                    lua.pop(1);
                    assert(lua_istable(lua.get(),index));
                }
                break;
            }
            default:
                luaL_error(lua.get(), "Value::fromLua():Unsupported value type %s", typeString(valueType));
                break;
        }
    }

    Value Value::fromVarint(std::uint8_t moreBit, const std::pmr::vector<std::uint8_t> &varint, Type type)
    {
        if (!varint.empty())
        {
            Value value{type};
            switch (type)
            {
                case TYPE_UINT8:
                {
                    VariableLengthInteger<std::uint8_t> i{};
                    i.decode(varint, moreBit);
                    value._value.emplace<std::uint8_t>(i.value);
                    return value;
                }
                case TYPE_INT8:
                {
                    VariableLengthInteger<std::int8_t> i{};
                    i.decode(varint, moreBit);
                    value._value.emplace<std::int8_t>(i.value);
                    return value;
                }
                case TYPE_UINT16:
                {
                    VariableLengthInteger<std::uint16_t> i{};
                    i.decode(varint, moreBit);
                    value._value.emplace<std::uint16_t>(i.value);
                    return value;
                }
                case TYPE_INT16:
                {
                    VariableLengthInteger<std::int16_t> i{};
                    i.decode(varint, moreBit);
                    value._value.emplace<std::int16_t>(i.value);
                    return value;
                }
                case TYPE_UINT32:
                {
                    VariableLengthInteger<std::uint32_t> i{};
                    i.decode(varint, moreBit);
                    value._value.emplace<std::uint32_t>(i.value);
                    return value;
                }
                case TYPE_INT32:
                {
                    VariableLengthInteger<std::int32_t> i{};
                    i.decode(varint, moreBit);
                    value._value.emplace<std::int32_t>(i.value);
                    return value;
                }
                case TYPE_UINT64:
                {
                    VariableLengthInteger<std::uint64_t> i{};
                    i.decode(varint, moreBit);
                    value._value.emplace<std::uint64_t>(i.value);
                    return value;
                }
                case TYPE_INT64:
                {
                    VariableLengthInteger<std::int64_t> i{};
                    i.decode(varint, moreBit);
                    value._value.emplace<std::int64_t>(i.value);
                    return value;
                }
            }
            // std::uint8_t moreBitMask = 1<<moreBit;
            // auto decoded = static_cast<std::uint64_t>(varint[0] & ~moreBitMask);
            // std::uint8_t shift = moreBit;
            // for (std::size_t byteIndex=1; byteIndex<varint.size(); ++byteIndex)
            // {
            //     decoded |= (varint[byteIndex] & 127u) << shift;
            //     shift += 7;
            // }
            //
            // return Value(decoded);
        }

        return {};
    }

    void Value::edit(const char* label, ImGuiContext *context)
    {
        switch (type())
        {
            case TYPE_INT64:
                Editable::editType(label, &std::get<TYPE_INT64>(_value));
                break;
            case TYPE_STRING:
            {
                Editable::editType(label, std::get<TYPE_STRING>(_value).get());
                break;
            }
            case TYPE_DOUBLE:
                Editable::editType(label, &std::get<TYPE_DOUBLE>(_value));
                break;
            case TYPE_BOOL:
                Editable::editType(label, &std::get<TYPE_BOOL>(_value));
                break;
            case TYPE_ENUM:
                Editable::editType(label, &std::get<EnumValue>(_value));
                break;
            default:
                assert(false);
                break;
        }
    }

    OutputStream & Value::writeToStream(OutputStream &str) const
    {
        str.writeHeader("Value");
        str.writeField("type");
        str.writeUInt8(type());
        str.writeField("value");
        switch (type())
        {
            case TYPE_UINT8:
                str.writeUInt8(this->operator std::uint8_t());
                break;
            case TYPE_INT8:
                str.writeInt8(this->operator std::int8_t());
                break;
            case TYPE_UINT16:
                str.writeUInt16(this->operator std::uint16_t());
                break;
            case TYPE_INT16:
                str.writeInt16(this->operator std::int16_t());
                break;
            case TYPE_UINT32:
                str.writeUInt32(this->operator std::uint32_t());
                break;
            case TYPE_INT32:
                str.writeInt32(this->operator std::int32_t());
                break;
            case TYPE_UINT64:
                str.writeUInt64(this->operator std::uint64_t());
                break;
            case TYPE_INT64:
                str.writeInt64(this->operator std::int64_t());
                break;
            case TYPE_FLOAT:
                str.writeFloat(this->operator float());
                break;
            case TYPE_DOUBLE:
                str.writeDouble(this->operator double());
                break;
            case TYPE_STRING:
                str.writeString(*static_cast<std::shared_ptr<std::string>>(*this), false);
                break;
            case TYPE_BOOL:
                str.writeBool(this->operator bool());
                break;
            case TYPE_VEC2:
                this->operator Vec2().write(str);
                break;
            case TYPE_OPAQUE:
                assert(false);
                break;
            case TYPE_VECTOR:
            {
                const auto & vec = this->operator std::shared_ptr<std::vector<Value>>();
                std::size_t size{0};
                if (vec)
                    size = vec->size();
                str.writeUInt32(size);
                if (vec)
                    for (const auto& v : *vec)
                    {
                        v.writeToStream(str);
                    }
                break;
            }
            case TYPE_UNKNOWN:
                assert(false);
                break;
            case TYPE_ENUM:
            {
                auto e = this->operator EnumValue();
                e.writeToStream(str);

                break;
            }
        }
        str.writeFooter();
        
        return str;
    }

    InputStream & Value::readFromStream(InputStream &str)
    {
        std::string className;
        std::string fieldName;
        str.readHeader(&className);
        str.readField(&fieldName);
        std::uint8_t typeFromStream{};
        str.readUInt8(&typeFromStream);
        auto actualType = Type(typeFromStream);
        str.readField(&fieldName);
        switch (actualType)
        {
            case TYPE_UINT8:
            {
                std::uint8_t valueFromStream{};
                str.readUInt8(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_INT8:
            {
                std::int8_t valueFromStream{};
                str.readInt8(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_UINT16:
            {
                std::uint16_t valueFromStream{};
                str.readUInt16(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_INT16:
            {
                std::int16_t valueFromStream{};
                str.readInt16(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_UINT32:
            {
                std::uint32_t valueFromStream{};
                str.readUInt32(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_INT32:
            {
                std::int32_t valueFromStream{};
                str.readInt32(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_UINT64:
            {
                std::uint64_t valueFromStream{};
                str.readUInt64(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_INT64:
            {
                std::int64_t valueFromStream{};
                str.readInt64(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_FLOAT:
            {
                float valueFromStream{};
                str.readFloat(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_DOUBLE:
            {
                double valueFromStream{};
                str.readDouble(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_STRING:
            {
                std::shared_ptr<std::string> valueFromStream = std::make_shared<std::string>();
                str.readString(valueFromStream.get(), false);
                *this = valueFromStream;
                break;
            }
            case TYPE_BOOL:
            {
                bool valueFromStream{};
                str.readBool(&valueFromStream);
                *this = valueFromStream;
                break;
            }
            case TYPE_VEC2:
            {
                Vec2 v;
                v.read(str);
                *this = v;
                break;
            }
            case TYPE_OPAQUE:
                assert(false);
                break;
            case TYPE_VECTOR:
            {
                std::uint32_t size{};
                str.readUInt32(&size);
                (*this) = std::make_shared<std::vector<Value>>();
                for (std::size_t i=0; i<size; ++i)
                {
                    Value v;
                    v.readFromStream(str);
                    push_back(v);
                }
                break;
            }
            case TYPE_ENUM:
            {
                EnumValue value;
                value.readFromStream(str);
                _value.emplace<EnumValue>(value);
                break;
            }
            case TYPE_UNKNOWN:
                assert(false);
                break;
        }
        str.readFooter();
        
        return str;
    }

    Value::Type Value::parseType(const char* str)
	{
	    TEST_ENUM(TYPE_UINT8, str);
	    TEST_ENUM(TYPE_INT8, str);
	    TEST_ENUM(TYPE_UINT16, str);
	    TEST_ENUM(TYPE_INT16, str);
	    TEST_ENUM(TYPE_UINT32, str);
	    TEST_ENUM(TYPE_INT32, str);
	    TEST_ENUM(TYPE_UINT64, str);
	    TEST_ENUM(TYPE_INT64, str);
	    TEST_ENUM(TYPE_FLOAT, str);
	    TEST_ENUM(TYPE_DOUBLE, str);
	    TEST_ENUM(TYPE_STRING, str);
	    TEST_ENUM(TYPE_BOOL, str);
	    TEST_ENUM(TYPE_VEC2, str);
	    TEST_ENUM(TYPE_OPAQUE, str);
	    TEST_ENUM(TYPE_VECTOR, str);
        TEST_ENUM(TYPE_ENUM, str);
	    TEST_ENUM(TYPE_UNKNOWN, str);

		return TYPE_UNKNOWN;
	}

    Value::Type Value::parseClass(const char *str)
    {
	    TEST_ALT_ENUM("TypedPort<uint8_t>", TYPE_UINT8, str);
	    TEST_ALT_ENUM("TypedPort<int8_t>", TYPE_INT8, str);
	    TEST_ALT_ENUM("TypedPort<uint16_t>", TYPE_UINT16, str);
	    TEST_ALT_ENUM("TypedPort<int16_t>", TYPE_INT16, str);
	    TEST_ALT_ENUM("TypedPort<uint32_t>", TYPE_UINT32, str);
	    TEST_ALT_ENUM("TypedPort<int32_t>", TYPE_INT32, str);
	    TEST_ALT_ENUM("TypedPort<uint64_t>", TYPE_UINT64, str);
	    TEST_ALT_ENUM("TypedPort<int64_t>", TYPE_INT64, str);
	    TEST_ALT_ENUM("TypedPort<float>", TYPE_FLOAT, str);
	    TEST_ALT_ENUM("TypedPort<double>", TYPE_DOUBLE, str);
	    TEST_ALT_ENUM("TypedPort<string>", TYPE_STRING, str);
	    TEST_ALT_ENUM("TypedPort<bool>", TYPE_BOOL, str);
	    TEST_ALT_ENUM("TypedPort<Vec2>", TYPE_VEC2, str);
	    TEST_ALT_ENUM("TypedPort<void*>", TYPE_OPAQUE, str);
	    TEST_ALT_ENUM("TypedPort<vector<Value>>", TYPE_VECTOR, str);
        TEST_ALT_ENUM("TypedPort<EnumValue>", TYPE_ENUM, str);

        return TYPE_UNKNOWN;
    }

    std::ostream & operator<<(std::ostream &str, const Value &value)
    {
        str << "Value { ";
        str << Value::typeString(value.type()) << ':';

        switch (value.type())
        {
            case Value::TYPE_INT8:
                str << (int)std::get<std::int8_t>(value.value());
                break;
            case Value::TYPE_UINT8:
                str << (int)std::get<std::uint8_t>(value.value());
                break;
            case Value::TYPE_INT16:
                str << std::get<std::int16_t>(value.value());
                break;
            case Value::TYPE_UINT16:
                str << std::get<std::uint16_t>(value.value());
                break;
            case Value::TYPE_INT32:
                str << std::get<std::int32_t>(value.value());
                break;
            case Value::TYPE_UINT32:
                str << std::get<std::uint32_t>(value.value());
                break;
            case Value::TYPE_INT64:
                str << std::get<std::int64_t>(value.value());
                break;
            case Value::TYPE_UINT64:
                str << std::get<std::uint64_t>(value.value());
                break;
            case Value::TYPE_FLOAT:
                str << std::get<float>(value.value());
                break;
            case Value::TYPE_DOUBLE:
                str << std::get<double>(value.value());
                break;
            case Value::TYPE_STRING:
                str << *std::get<std::shared_ptr<std::string>>(value.value());
                break;
            case Value::TYPE_BOOL:
                str << std::get<bool>(value.value());
                break;
            default:
                break;
        }

        str << " }";

        return str;
    }

    const char *Value::typeString(Type type)
    {
        switch (type)
        {
            ENUM_NAME(TYPE_UINT8)
            ENUM_NAME(TYPE_INT8)
            ENUM_NAME(TYPE_UINT16)
            ENUM_NAME(TYPE_INT16)
            ENUM_NAME(TYPE_UINT32)
            ENUM_NAME(TYPE_INT32)
            ENUM_NAME(TYPE_UINT64)
            ENUM_NAME(TYPE_INT64)
            ENUM_NAME(TYPE_FLOAT)
            ENUM_NAME(TYPE_DOUBLE)
            ENUM_NAME(TYPE_STRING)
            ENUM_NAME(TYPE_BOOL)
            ENUM_NAME(TYPE_VEC2)
            ENUM_NAME(TYPE_OPAQUE)
            ENUM_NAME(TYPE_VECTOR)
            ENUM_NAME(TYPE_ENUM)
            ENUM_NAME(TYPE_UNKNOWN)
        }

        return "<error>";
    }

    const char* Value::className(Type type)
    {
        switch (type)
        {
            ENUM_ALT_NAME(TYPE_UINT8, "TypedPort<uint8_t>")
            ENUM_ALT_NAME(TYPE_INT8, "TypedPort<int8_t>")
            ENUM_ALT_NAME(TYPE_UINT16, "TypedPort<uint16_t>")
            ENUM_ALT_NAME(TYPE_INT16, "TypedPort<int16_t>")
            ENUM_ALT_NAME(TYPE_UINT32, "TypedPort<uint32_t>")
            ENUM_ALT_NAME(TYPE_INT32, "TypedPort<int32_t>")
            ENUM_ALT_NAME(TYPE_UINT64, "TypedPort<uint64_t>")
            ENUM_ALT_NAME(TYPE_INT64, "TypedPort<int64_t>")
            ENUM_ALT_NAME(TYPE_FLOAT, "TypedPort<float>")
            ENUM_ALT_NAME(TYPE_DOUBLE, "TypedPort<double>")
            ENUM_ALT_NAME(TYPE_STRING, "TypedPort<string>")
            ENUM_ALT_NAME(TYPE_BOOL, "TypedPort<bool>")
            ENUM_ALT_NAME(TYPE_OPAQUE, "TypedPort<void*>")
            ENUM_ALT_NAME(TYPE_VEC2, "TypedPort<Vec2>")
            ENUM_ALT_NAME(TYPE_VECTOR, "TypedPort<vector<Value>>")
            ENUM_ALT_NAME(TYPE_ENUM, "TypedPort<EnumValue>")
            ENUM_ALT_NAME(TYPE_UNKNOWN, "TypedPort<unknown>")
        }

        return "<error>";
    }

}
