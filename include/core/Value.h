#pragma once

#include "config/DagBaseExport.h"

#include "core/Vec2.h"
#include "util/EnumValue.h"

#include <cstdint>
#include <variant>
#include <string>
#include <vector>
#include <utility>
#include <iosfwd>
#include <memory>
#include <optional>

struct ImGuiContext;

namespace dagbase
{
    class ConfigurationElement;
    class InputStream;
    class Lua;
    class OutputStream;
    class Port;
    class Table;

    //! A value type to be used throughout the software, uses std::variant.
    //! Provides useful conversions and constructors.
    class DAGBASE_API Value
    {
    public:
        //! Typedef to improve readability when referencing the type of the variant.
        typedef std::variant<std::uint8_t, std::int8_t, std::uint16_t, std::int16_t, std::uint32_t, std::int32_t, std::uint64_t, std::int64_t, float, double, std::shared_ptr<std::string>, bool, Vec2, void*, std::shared_ptr<std::vector<Value>>, EnumValue, Port*> ValueType;
        //static_assert(std::is_standard_layout_v<std::variant<int, float>>);
        //static_assert(std::is_standard_layout_v<Vec2>);
        //static_assert(std::is_standard_layout_v<EnumValue>);
        //static_assert(std::is_standard_layout_v<Value::ValueType>);
        //static_assert(std::is_standard_layout_v<Name<Value>>);   // should pass
        enum Type
        {
            TYPE_UINT8,
            TYPE_INT8,
            TYPE_UINT16,
            TYPE_INT16,
            TYPE_UINT32,
            TYPE_INT32,
            TYPE_UINT64,
            //! A std::int64_t
            TYPE_INT64,
            TYPE_FLOAT,
            //! A double-precision floating point number.
            TYPE_DOUBLE,
            //! A std::string
            TYPE_STRING,
            //! A bool
            TYPE_BOOL,
            //! An Vec2
            TYPE_VEC2,
            //! An opaque pointer (void*).
            TYPE_OPAQUE,
            //! A std::vector of values.
            TYPE_VECTOR,
            //! An arbitrary enum based on any integer type.
            TYPE_ENUM,
            //! A Port
            TYPE_PORT,
            //! Initial or invalid type.
            TYPE_UNKNOWN
        };

    public:
        //! Default ctor, initialises variant member to its first choice, an int64_t.
        Value() = default;

        explicit Value(Type type);

        //! Increment operator for types that can be added.
        template<typename T>
        Value& operator+=(T const& op)
        {
            std::get<T>(_value) += op;
            
            return *this;
        }

        template<typename Enum>
        void assign(const Enum& value)
        {
            *this = static_cast<std::underlying_type_t<Enum>>(value);
        }

        template<typename Enum>
        bool equals(const Enum& value) const
        {
            static_assert(std::is_enum_v<Enum>, "Enum must be an enum type");
            if (std::holds_alternative<std::underlying_type_t<Enum>>(_value))
            {
                return std::get<std::underlying_type_t<Enum>>(_value) == value;
            }

            return false;
        }

        explicit Value(ValueType value);

        //! A constraint for the supported types.
        //! Certain template methods and operators can only be instantiated for types that satisfy it.
        template<typename T>
        using EnableIfSupported = std::enable_if_t<
            std::is_convertible_v<T, std::uint8_t> ||
            std::is_convertible_v<T, std::int8_t> ||
            std::is_convertible_v<T, std::uint16_t> ||
            std::is_convertible_v<T, std::int16_t> ||
            std::is_convertible_v<T, std::uint32_t> ||
            std::is_convertible_v<T, std::int32_t> ||
            std::is_convertible_v<T, std::uint64_t> ||
            std::is_convertible_v<T, std::int64_t> ||
            std::is_convertible_v<T, std::shared_ptr<std::string>> ||
            std::is_convertible_v<T, bool> ||
            std::is_convertible_v<T, float> ||
            std::is_convertible_v<T, double> ||
            std::is_convertible_v<T, Vec2> ||
            std::is_convertible_v<T, void*> ||
            std::is_convertible_v<T, std::shared_ptr<std::vector<Value>>> ||
            std::is_convertible_v<T, EnumValue>>;

        //! Perfect forwarding ctor for supported types.
        template<typename T,typename = EnableIfSupported<T>>
        explicit Value(T&& value)
            :
            _value(std::forward<T>(value))
        {
            // Do nothing.
        }

        //! Copy ctor.
        Value(const Value& other);

        //! Move ctor.
        Value(Value&& value) noexcept;

        ~Value();

        void configure(dagbase::ConfigurationElement& config, bool fromType=false);

        //! Assignment of another Value.
        Value& operator=(const Value& value);

        //! Perfect-forwarding assignment of supported types.
        template<typename T, typename = EnableIfSupported<T>>
        Value& operator=(T&& value)
        {
            _value = std::forward<T>(value);

            return *this;
        }

        //! Allow conversion to any type we can hold.
        //! Prevents throwing at runtime by causing a compile-time 
        //! error for unsupported types.
        template<typename T, typename = EnableIfSupported<T>>
        explicit operator T() const
        {
            return std::get<T>(_value);
        }

        const ValueType& value() const
        {
            return _value;
        }

        //! Convert to our variant, required for template ctor to compile.
        // operator ValueType() const
        // {
        //     return _value;
        // }

        Type type() const
        {
            return static_cast<Type>(_value.index());
        }

        bool empty() const
        {
            return type() == TYPE_VECTOR?std::get<TYPE_VECTOR>(_value)->empty():true;
        }

        std::optional<Value> operator[](std::size_t index) const
        {
            auto a = std::get<std::shared_ptr<std::vector<Value>>>(_value);

            if (_value.index()==TYPE_VECTOR && index < a->size())
            {
                return (*a)[index];
            }

            return std::nullopt;
        }

        //! Add a value, converting to an array type if necessary.
        //! \note The original value is put into the first element of the array.
        template<typename T>
        void push_back(T v)
        {
            // If we are currently a vector, append the value.
            if (_value.index()==TYPE_VECTOR)
            {
                std::get<std::shared_ptr<std::vector<Value>>>(_value)->push_back(Value(v));
            }
            else
            // If we are currently a scalar, convert to a vector with the original scalar and the new value.
            {
                Value oldValue = *this;
                auto vec = std::make_shared<std::vector<Value>>();//,Value(v)});
                vec->push_back(oldValue);
                vec->push_back(Value(v));
                _value = vec;
            }
        }

        std::size_t size() const
        {
            if (_value.index()==TYPE_VECTOR)
            {
                return std::get<std::shared_ptr<std::vector<Value>>>(_value)->size();
            }

            return 0;
        }

        void toLua(Lua& lua);

        bool operator<(const Value& other) const;

        bool operator<=(const Value& other) const;

        bool operator>(const Value& other) const
        {
            return _value > other._value;
        }

        bool operator>=(const Value& other) const
        {
            return _value >= other._value;
        }

        bool operator==(const Value& other) const
        {
            if (type() == TYPE_STRING && other.type() == TYPE_STRING)
            {
                auto op1 = this->operator std::shared_ptr<std::string>();
                auto op2 = other.operator std::shared_ptr<std::string>();

                return op1 && op2 && *op1 == *op2;
            }
            if (type() == TYPE_VECTOR && other.type() == TYPE_VECTOR)
            {
                auto op1 = this->operator std::shared_ptr<std::vector<Value>>();
                auto op2 = other.operator std::shared_ptr<std::vector<Value>>();

                return op1 && op2 && *op1 == *op2;
            }
            return _value == other._value;
        }

        bool operator!=(const Value& other) const
        {
            return _value != other._value;
        }

        Value zigzagEncode() const;

        Value zigzagDecode() const;

        //! Encode a 64-bit integer as a variable-length integer
        //! \param[in] moreBit : uint8 The bit number in [0,7] that controls whether there are more bytes
        //! \param[out] value : *vector<uint8> The output value, to be filled with bytes
        void varintEncode(std::uint8_t moreBit, std::pmr::vector<std::uint8_t>* varint);

        bool isUnsignedInteger() const
        {
            return type() == TYPE_UINT8 || type() == TYPE_UINT16 || type() == TYPE_UINT32 || type() == TYPE_UINT64;
        }

        bool isSignedInteger() const
        {
            return type() == TYPE_INT8 || type() == TYPE_INT16 || type() == TYPE_INT32 || type() == TYPE_INT64;
        }

        Value widen() const;

        std::ostream& log(std::ostream& str) const;

        void fromLua(Lua& lua, Table& t, int index);

        static Value fromVarint(std::uint8_t moreBit, const std::pmr::vector<std::uint8_t>& value, Type type=TYPE_UINT64);

        void edit(const char* label, ImGuiContext *context);

        OutputStream& writeToStream(OutputStream& str) const;

        InputStream& readFromStream(InputStream& str);

        static const char* typeString(Type value);

        static const char* className(Type value);

        static Type parseType(const char* str);

        static Type parseClass(const char* str);
    private:
        ValueType _value;
    };
    //static_assert(std::is_standard_layout_v<Value>);

    std::ostream DAGBASE_API & operator<<(std::ostream& str, const Value& value);
}
