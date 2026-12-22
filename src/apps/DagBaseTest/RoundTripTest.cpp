//
// Created by Tony Horrobin on 27/09/2025.
//

#include "core/Variant.h"
#include "core/ConfigurationElement.h"
#include "core/MetaProperty.h"
#include "core/Node.h"
#include "core/Status.h"
#include "core/Unit.h"
#include "util/CharConv.h"
#include "core/TypeRegistry.h"
#include "core/Command.h"
#include "core/Schema.h"
#include "util/Zigzag.h"

#include <gtest/gtest.h>

#include <charconv>

#if defined(_MSC_VER)
#define _USE_MATH_DEFINES 1
#include <math.h>
#else
#include <cmath>
#endif

class VariantIndex_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Variant::Index>>
{

};

TEST_P(VariantIndex_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_STREQ(str, dagbase::Variant::indexToString(value));
    EXPECT_EQ(value, dagbase::Variant::parseIndex(str));
}
//TYPE_INTEGER,
//TYPE_DOUBLE,
//TYPE_BOOL,
//TYPE_STRING,
//TYPE_COLOUR,
//TYPE_VEC2,
//TYPE_UINT

INSTANTIATE_TEST_SUITE_P(Variant, VariantIndex_testRoundTrip, ::testing::Values(
        std::make_tuple("TYPE_INTEGER", dagbase::Variant::TYPE_INTEGER),
        std::make_tuple("TYPE_DOUBLE", dagbase::Variant::TYPE_DOUBLE),
        std::make_tuple("TYPE_BOOL", dagbase::Variant::TYPE_BOOL),
        std::make_tuple("TYPE_STRING", dagbase::Variant::TYPE_STRING),
        std::make_tuple("TYPE_COLOUR", dagbase::Variant::TYPE_COLOUR),
        std::make_tuple("TYPE_VEC2", dagbase::Variant::TYPE_VEC2),
        std::make_tuple("TYPE_UINT", dagbase::Variant::TYPE_UINT),
        std::make_tuple("TYPE_FUNCTION", dagbase::Variant::TYPE_FUNCTION),
        std::make_tuple("TYPE_VALUE", dagbase::Variant::TYPE_VALUE)
        ));

class ConfigurationElementRelOp_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::ConfigurationElement::RelOp>>
{

};

TEST_P(ConfigurationElementRelOp_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_STREQ(str, dagbase::ConfigurationElement::relOpToString(value));
    EXPECT_EQ(value, dagbase::ConfigurationElement::parseRelOp(str));
}

INSTANTIATE_TEST_SUITE_P(ConfigurationElement, ConfigurationElementRelOp_testRoundTrip, ::testing::Values(
        std::make_tuple("RELOP_UNKNOWN", dagbase::ConfigurationElement::RELOP_UNKNOWN),
        std::make_tuple("RELOP_EQ", dagbase::ConfigurationElement::RELOP_EQ),
        std::make_tuple("RELOP_NE", dagbase::ConfigurationElement::RELOP_NE),
        std::make_tuple("RELOP_LT", dagbase::ConfigurationElement::RELOP_LT),
        std::make_tuple("RELOP_LE", dagbase::ConfigurationElement::RELOP_LE),
        std::make_tuple("RELOP_GT", dagbase::ConfigurationElement::RELOP_GT),
        std::make_tuple("RELOP_GE", dagbase::ConfigurationElement::RELOP_GE),
        std::make_tuple("RELOP_NOT_NULL", dagbase::ConfigurationElement::RELOP_NOT_NULL)
        ));

class MetaPropertyFlags_testRoundTrip : public ::testing::TestWithParam<std::tuple<std::string, dagbase::MetaProperty::Flags>>
{

};

TEST_P(MetaPropertyFlags_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());
    EXPECT_EQ(str, dagbase::MetaProperty::flagsToString(value));
    EXPECT_EQ(value, dagbase::MetaProperty::parseFlags(str));
}

INSTANTIATE_TEST_SUITE_P(MetaPropertyFlags, MetaPropertyFlags_testRoundTrip, ::testing::Values(
    std::make_tuple("FLAGS_NONE", dagbase::MetaProperty::FLAGS_NONE),
    std::make_tuple("FLAGS_READ_BIT", dagbase::MetaProperty::FLAGS_READ_BIT),
    std::make_tuple("FLAGS_WRITE_BIT", dagbase::MetaProperty::FLAGS_WRITE_BIT),
    std::make_tuple("FLAGS_READ_BIT FLAGS_WRITE_BIT", static_cast<dagbase::MetaProperty::Flags>(dagbase::MetaProperty::FLAGS_READ_BIT | dagbase::MetaProperty::FLAGS_WRITE_BIT))
    ));

class NodeFlags_testRoundTrip : public ::testing::TestWithParam<std::tuple<std::string, dagbase::Node::NodeFlags>>
{

};

TEST_P(NodeFlags_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_EQ(str, dagbase::Node::flagsToString(value));
    EXPECT_EQ(value, dagbase::Node::parseFlags(str));
}

INSTANTIATE_TEST_SUITE_P(Node, NodeFlags_testRoundTrip, ::testing::Values(
    std::make_tuple("NODE_NONE", dagbase::Node::NODE_NONE),
    std::make_tuple("NODE_INPUT_BIT", dagbase::Node::NODE_INPUT_BIT),
    std::make_tuple("NODE_OUTPUT_BIT", dagbase::Node::NODE_OUTPUT_BIT),
    std::make_tuple("NODE_INTERNAL_BIT", dagbase::Node::NODE_INTERNAL_BIT),
    std::make_tuple("NODE_PROCESSED_BIT", dagbase::Node::NODE_PROCESSED_BIT),
    std::make_tuple("NODE_VISITED_BIT", dagbase::Node::NODE_VISITED_BIT)
));

class ValueType_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Value::Type, const char*>>
{

};

TEST_P(ValueType_testRoundTrip, testRoundTrip)
{
    auto typeStr = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());
    auto classStr = std::get<2>(GetParam());

    EXPECT_STREQ(typeStr, dagbase::Value::typeString(value));
    EXPECT_STREQ(classStr, dagbase::Value::className(value));
    EXPECT_EQ(value, dagbase::Value::parseType(typeStr));
    EXPECT_EQ(value, dagbase::Value::parseClass(classStr));
}

INSTANTIATE_TEST_SUITE_P(PortType, ValueType_testRoundTrip, ::testing::Values(
    std::make_tuple("TYPE_UINT8", dagbase::Value::Type::TYPE_UINT8, "TypedPort<uint8_t>"),
    std::make_tuple("TYPE_INT8", dagbase::Value::Type::TYPE_INT8, "TypedPort<int8_t>"),
    std::make_tuple("TYPE_UINT16", dagbase::Value::Type::TYPE_UINT16, "TypedPort<uint16_t>"),
    std::make_tuple("TYPE_INT16", dagbase::Value::Type::TYPE_INT16, "TypedPort<int16_t>"),
    std::make_tuple("TYPE_UINT32", dagbase::Value::Type::TYPE_UINT32, "TypedPort<uint32_t>"),
    std::make_tuple("TYPE_INT32", dagbase::Value::Type::TYPE_INT32, "TypedPort<int32_t>"),
    std::make_tuple("TYPE_UINT64", dagbase::Value::Type::TYPE_UINT64, "TypedPort<uint64_t>"),
    std::make_tuple("TYPE_INT64", dagbase::Value::Type::TYPE_INT64, "TypedPort<int64_t>"),
    std::make_tuple("TYPE_FLOAT", dagbase::Value::Type::TYPE_FLOAT, "TypedPort<float>"),
    std::make_tuple("TYPE_DOUBLE", dagbase::Value::Type::TYPE_DOUBLE, "TypedPort<double>"),
    std::make_tuple("TYPE_STRING", dagbase::Value::Type::TYPE_STRING, "TypedPort<string>"),
    std::make_tuple("TYPE_BOOL", dagbase::Value::Type::TYPE_BOOL, "TypedPort<bool>"),
    std::make_tuple("TYPE_OPAQUE", dagbase::Value::Type::TYPE_OPAQUE, "TypedPort<void*>"),
    std::make_tuple("TYPE_VECTOR", dagbase::Value::Type::TYPE_VECTOR, "TypedPort<vector<Value>>"),
    std::make_tuple("TYPE_ENUM", dagbase::Value::Type::TYPE_ENUM, "TypedPort<EnumValue>")
));

class StatusCode_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Status::StatusCode>>
{

};

TEST_P(StatusCode_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_STREQ(str, dagbase::Status::statusCodeToString(value));
    EXPECT_EQ(value, dagbase::Status::parseStatusCode(str));
}

INSTANTIATE_TEST_SUITE_P(Status, StatusCode_testRoundTrip, ::testing::Values(
    std::make_tuple("STATUS_OK", dagbase::Status::STATUS_OK),
    std::make_tuple("STATUS_FILE_NOT_FOUND", dagbase::Status::STATUS_FILE_NOT_FOUND),
    std::make_tuple("STATUS_OBJECT_NOT_FOUND", dagbase::Status::STATUS_OBJECT_NOT_FOUND),
    std::make_tuple("STATUS_INVALID_PORT", dagbase::Status::STATUS_INVALID_PORT),
    std::make_tuple("STATUS_INVALID_SELECTION", dagbase::Status::STATUS_INVALID_SELECTION),
    std::make_tuple("STATUS_CYCLE_DETECTED", dagbase::Status::STATUS_CYCLE_DETECTED),
    std::make_tuple("STATUS_SYNTAX_ERROR", dagbase::Status::STATUS_SYNTAX_ERROR),
    std::make_tuple("STATUS_FAILED_TO_CREATE_GRAPH", dagbase::Status::STATUS_FAILED_TO_CREATE_GRAPH),
    std::make_tuple("STATUS_INTERNAL_ERROR", dagbase::Status::STATUS_INTERNAL_ERROR),
    std::make_tuple("STATUS_NO_UPSTREAM_CONNECTION", dagbase::Status::STATUS_NO_UPSTREAM_CONNECTION),
    std::make_tuple("STATUS_DUPLICATE_FUNCTION", dagbase::Status::STATUS_DUPLICATE_FUNCTION),
    std::make_tuple("STATUS_DUPLICATE_OPCODE", dagbase::Status::STATUS_DUPLICATE_OPCODE),
    std::make_tuple("STATUS_UNKNOWN_OPCODE", dagbase::Status::STATUS_UNKNOWN_OPCODE),
    std::make_tuple("STATUS_EMPTY_STACK", dagbase::Status::STATUS_EMPTY_STACK),
    std::make_tuple("STATUS_ARGUMENT_OUT_OF_RANGE", dagbase::Status::STATUS_ARGUMENT_OUT_OF_RANGE),
    std::make_tuple("STATUS_ARGUMENT_NULL", dagbase::Status::STATUS_ARGUMENT_NULL),
    std::make_tuple("STATUS_NOT_IMPLEMENTED", dagbase::Status::STATUS_NOT_IMPLEMENTED),
    std::make_tuple("STATUS_UNKNOWN", dagbase::Status::STATUS_UNKNOWN)
));

class StatusWarning_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Status::Warning>>
{

};

TEST_P(StatusWarning_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_STREQ(str, dagbase::Status::warningToString(value));
    EXPECT_EQ(value, dagbase::Status::parseWarning(str));
}

INSTANTIATE_TEST_SUITE_P(Status, StatusWarning_testRoundTrip, ::testing::Values(
    std::make_tuple("WARNING_NONE", dagbase::Status::WARNING_NONE),
    std::make_tuple("WARNING_CANNOT_UNDO", dagbase::Status::WARNING_CANNOT_UNDO),
    std::make_tuple("WARNING_UNKNOWN", dagbase::Status::WARNING_UNKNOWN)
    ));

class ResultType_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Status::ResultType>>
{

};

TEST_P(ResultType_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_STREQ(str, dagbase::Status::resultTypeToString(value));
    EXPECT_EQ(value, dagbase::Status::parseResultType(str));
}

INSTANTIATE_TEST_SUITE_P(Status, ResultType_testRoundTrip, ::testing::Values(
    std::make_tuple("RESULT_NONE", dagbase::Status::RESULT_NONE),
    std::make_tuple("RESULT_NODE_ID", dagbase::Status::RESULT_NODE_ID),
    std::make_tuple("RESULT_PORT_ID", dagbase::Status::RESULT_PORT_ID),
    std::make_tuple("RESULT_SIGNAL_PATH_ID", dagbase::Status::RESULT_SIGNAL_PATH_ID)
));

class PortFlags_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Port::PortFlags>>
{

};

TEST_P(PortFlags_testRoundTrip, testRoundTrip)
{
    std::string str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_EQ(str, dagbase::Port::portFlagsToString(value));
    EXPECT_EQ(value, dagbase::Port::parsePortFlags(str));
}

INSTANTIATE_TEST_SUITE_P(PortFlags, PortFlags_testRoundTrip, ::testing::Values(
    std::make_tuple("FLAGS_NONE", dagbase::Port::FLAGS_NONE),
    std::make_tuple("OWN_META_PORT_BIT", dagbase::Port::OWN_META_PORT_BIT),
    std::make_tuple("OWN_INPUTS_BIT", dagbase::Port::OWN_INPUTS_BIT),
    std::make_tuple("OWN_OUTPUTS_BIT", dagbase::Port::OWN_OUTPUTS_BIT),
    std::make_tuple("REMOVED_BIT", dagbase::Port::REMOVED_BIT),
    std::make_tuple("OWN_INPUTS_BIT OWN_OUTPUTS_BIT", static_cast<dagbase::Port::PortFlags>(dagbase::Port::OWN_INPUTS_BIT | dagbase::Port::OWN_OUTPUTS_BIT))
    ));

class NodeCategory_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::NodeCategory::Category>>
{

};

TEST_P(NodeCategory_testRoundTrip, testRoundTrip)
{
    const char* categoryString = std::get<0>(GetParam());
    dagbase::NodeCategory::Category category = std::get<1>(GetParam());
    EXPECT_STREQ(categoryString, dagbase::NodeCategory::toString(category));
    EXPECT_EQ(category, dagbase::NodeCategory::parse(categoryString));
}

INSTANTIATE_TEST_SUITE_P(NodeCategory, NodeCategory_testRoundTrip, ::testing::Values(
    std::make_tuple("None",dagbase::NodeCategory::CAT_NONE),
    std::make_tuple("Source",dagbase::NodeCategory::CAT_SOURCE),
    std::make_tuple("Sink",dagbase::NodeCategory::CAT_SINK),
    std::make_tuple("Condition",dagbase::NodeCategory::CAT_CONDITION),
    std::make_tuple("Action",dagbase::NodeCategory::CAT_ACTION),
    std::make_tuple("Group",dagbase::NodeCategory::CAT_GROUP),
    std::make_tuple("Unknown",dagbase::NodeCategory::CAT_UNKNOWN)
));

class MetaPortFlags_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char *, dagbase::MetaPort::Flags>>
{

};

TEST_P(MetaPortFlags_testRoundTrip, testRoundTrip)
{
    std::string str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_EQ(str, dagbase::MetaPort::flagsToString(value));
    EXPECT_EQ(value, dagbase::MetaPort::parseFlags(str));
}

INSTANTIATE_TEST_SUITE_P(MetaPort, MetaPortFlags_testRoundTrip, ::testing::Values(
    std::make_tuple("FLAGS_NONE", dagbase::MetaPort::FLAGS_NONE),
    std::make_tuple("FLAGS_OWN_BIT", dagbase::MetaPort::FLAGS_OWN_BIT)
    ));

class ComparisonFlags_testRoundTrip : public ::testing::TestWithParam<std::tuple<std::string, dagbase::ComparisonFlags>>
{

};

TEST_P(ComparisonFlags_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_EQ(str, dagbase::comparisonFlagsToString(value));
    EXPECT_EQ(value, dagbase::parseComparisonFlags(str));
}

INSTANTIATE_TEST_SUITE_P(ComparisonFlags, ComparisonFlags_testRoundTrip, ::testing::Values(
    std::make_tuple("CMP_NONE", dagbase::ComparisonFlags::CMP_NONE),
    std::make_tuple("CMP_IDENT_BIT", dagbase::ComparisonFlags::CMP_IDENT_BIT),
    std::make_tuple("CMP_NAME_BIT", dagbase::ComparisonFlags::CMP_NAME_BIT),
    std::make_tuple("CMP_CONNECTIONS_BIT", dagbase::ComparisonFlags::CMP_CONNECTIONS_BIT),
    std::make_tuple("CMP_CONNECTIONS_COUNT_BIT", dagbase::ComparisonFlags::CMP_CONNECTIONS_COUNT_BIT),
    std::make_tuple("CMP_CONNECTIONS_IDENT_BIT", dagbase::ComparisonFlags::CMP_CONNECTIONS_IDENT_BIT)
    ));


class CopyOp_testRoundTrip : public ::testing::TestWithParam<std::tuple<std::string, dagbase::CopyOp>>
{

};

TEST_P(CopyOp_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_EQ(str, dagbase::copyOpToString(value));
    EXPECT_EQ(value, dagbase::parseCopyOp(str));
}

INSTANTIATE_TEST_SUITE_P(CopyOp, CopyOp_testRoundTrip, ::testing::Values(
    std::make_tuple("DEEP_COPY_NONE", dagbase::DEEP_COPY_NONE),
    std::make_tuple("DEEP_COPY_NODES_BIT", dagbase::DEEP_COPY_NODES_BIT),
    std::make_tuple("DEEP_COPY_INPUTS_BIT", dagbase::DEEP_COPY_INPUTS_BIT),
    std::make_tuple("DEEP_COPY_OUTPUTS_BIT", dagbase::DEEP_COPY_OUTPUTS_BIT),
    std::make_tuple("GENERATE_UNIQUE_ID_BIT", dagbase::GENERATE_UNIQUE_ID_BIT),
    std::make_tuple("DEEP_COPY_PARENT_BIT", dagbase::DEEP_COPY_PARENT_BIT),
    std::make_tuple("ADD_CHILD_GRAPHS_BIT", dagbase::ADD_CHILD_GRAPHS_BIT),
    std::make_tuple("DEEP_COPY_NODES_BIT DEEP_COPY_INPUTS_BIT DEEP_COPY_OUTPUTS_BIT", static_cast<dagbase::CopyOp>(dagbase::DEEP_COPY_NODES_BIT | dagbase::DEEP_COPY_INPUTS_BIT | dagbase::DEEP_COPY_OUTPUTS_BIT))
));

class Unit_testWrapPolicy : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Unit::WrapPolicy>>
{

};

TEST_P(Unit_testWrapPolicy, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_STREQ(str, dagbase::Unit::wrapPolicyToString(value));
    EXPECT_EQ(value, dagbase::Unit::parseWrapPolicy(str));
}

INSTANTIATE_TEST_SUITE_P(Unit, Unit_testWrapPolicy, ::testing::Values(
    std::make_tuple("WRAP_UNKNOWN", dagbase::Unit::WRAP_UNKNOWN),
    std::make_tuple("WRAP_NONE", dagbase::Unit::WRAP_NONE),
    std::make_tuple("WRAP_DISCARD", dagbase::Unit::WRAP_DISCARD),
    std::make_tuple("WRAP_SATURATE", dagbase::Unit::WRAP_SATURATE),
    std::make_tuple("WRAP_CYCLE", dagbase::Unit::WRAP_CYCLE)
    ));

class CharConv_testRoundTrip : public ::testing::TestWithParam<std::tuple<double>>
{

};

TEST_P(CharConv_testRoundTrip, testRoundTrip)
{
    auto value = std::get<0>(GetParam());
    constexpr int bufLen=50;
    char buf[bufLen]{};
    std::to_chars(buf, buf+bufLen, value);
    auto actual = 0.0;
    std::from_chars(buf, buf+bufLen, actual);
    EXPECT_EQ(value, actual);
    dagbase::convertToChar(buf, buf+bufLen, value);
    std::from_chars(buf, buf+bufLen, actual);
    EXPECT_EQ(value, actual);
}

INSTANTIATE_TEST_SUITE_P(CharConv, CharConv_testRoundTrip, ::testing::Values(
    std::make_tuple(1.0),
    std::make_tuple(1.5),
    std::make_tuple(1.23456),
    std::make_tuple(1000.0),
    std::make_tuple(M_PI)
    ));

TEST(CharConv, testInsufficientSpace)
{
    double value = M_PI;
    char buf[10]{};
    dagbase::convertToChar(buf, buf+10, value);
    for (char i : buf)
        EXPECT_EQ(0, i);
}

class ZigZag_testRoundTrip : public ::testing::TestWithParam<std::tuple<std::int32_t, std::uint32_t>>
{

};

TEST_P(ZigZag_testRoundTrip, testRoundTrip)
{
    auto input = std::get<0>(GetParam());
    auto output = std::get<1>(GetParam());

    EXPECT_EQ(output, dagbase::zigzagEncode(input));
    EXPECT_EQ(input, dagbase::zigzagDecode(output));
}

INSTANTIATE_TEST_SUITE_P(ZigZag, ZigZag_testRoundTrip, ::testing::Values(
    std::make_tuple(-1,1),
    std::make_tuple(std::numeric_limits<int32_t>::min(),std::numeric_limits<uint32_t>::max()),
    std::make_tuple(-12345,24689)
    ));

struct ZigZagCase
{
    void configure(dagbase::ConfigurationElement& config)
    {
        dagbase::ConfigurationElement::readConfig<dagbase::Value::Type>(config, "inputType", &dagbase::Value::parseType, &inputType);
        dagbase::ConfigurationElement::readConfig<dagbase::Value::Type>(config, "outputType", &dagbase::Value::parseType, &outputType);
        dagbase::ConfigurationElement::readConfig(config, "input", &input);
        dagbase::ConfigurationElement::readConfig(config, "output", &output);
    }

    void makeItSo() const
    {
        EXPECT_EQ(output.asValueInteger(outputType,dagbase::Value(0)), input.asValueInteger(inputType, dagbase::Value(0)).zigzagEncode());
        auto encoded = input.asValueInteger(inputType,dagbase::Value(0)).zigzagEncode();
        auto decoded = encoded.zigzagDecode();
        EXPECT_EQ(input.asValueInteger(inputType, dagbase::Value(0)), decoded);
    }

    dagbase::Value::Type inputType{dagbase::Value::TYPE_UNKNOWN};
    dagbase::Value::Type outputType{dagbase::Value::TYPE_UNKNOWN};
    dagbase::Variant input;
    dagbase::Variant output;
};

class ZigZag_testScripted : public ::testing::TestWithParam<std::tuple<const char*>>
{
public:
    void configure(dagbase::ConfigurationElement& config)
    {
        if (auto element = config.findElement("cases"); element)
        {
            element->eachChild([this](dagbase::ConfigurationElement& child) {
                ZigZagCase entry;
                entry.configure(child);
                _cases.emplace_back(entry);

                return true;
            });
        }
    }

    void makeItSo() const
    {
        for (auto testCase : _cases)
        {
            testCase.makeItSo();
        }
    }
private:
    using CaseArray = std::vector<ZigZagCase>;
    CaseArray _cases;
};

TEST_P(ZigZag_testScripted, testExpectedValue)
{
    auto configFilename = std::get<0>(GetParam());
    dagbase::Lua lua;
    auto config = dagbase::ConfigurationElement::fromFile(lua, configFilename);
    ASSERT_NE(nullptr, config);
    configure(*config);
    makeItSo();
}

INSTANTIATE_TEST_SUITE_P(ZigZag, ZigZag_testScripted, ::testing::Values(
    std::make_tuple("data/tests/ZigZag/Ints.lua")
    ));

class NodeComment_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Node::Active>>
{

};

TEST_P(NodeComment_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_STREQ(str, dagbase::Node::activeToString(value));
    EXPECT_EQ(value, dagbase::Node::parseActive(str));
}

INSTANTIATE_TEST_SUITE_P(NodeComment, NodeComment_testRoundTrip, ::testing::Values(
    std::make_tuple("ACTIVE_ON", dagbase::Node::ACTIVE_ON),
    std::make_tuple("ACTIVE_OFF", dagbase::Node::ACTIVE_OFF),
    std::make_tuple("ACTIVE_PASS_THROUGH", dagbase::Node::ACTIVE_PASS_THROUGH)
    ));

class ClassError_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Class::Error>>
{

};

TEST_P(ClassError_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_STREQ(str, dagbase::Class::errorToString(value));
    EXPECT_EQ(value, dagbase::Class::parseError(str));
}

INSTANTIATE_TEST_SUITE_P(Class, ClassError_testRoundTrip, ::testing::Values(
    std::make_tuple("ERROR_NONE", dagbase::Class::ERROR_NONE),
    std::make_tuple("ERROR_TYPE_NOT_FOUND", dagbase::Class::ERROR_TYPE_NOT_FOUND),
    std::make_tuple("WARNING_MISMATCHED_IO", dagbase::Class::WARNING_MISMATCHED_IO)
    ));

class ClassSeverity_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Class::Severity>>
{

};

TEST_P(ClassSeverity_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_STREQ(str, dagbase::Class::severityToString(value));
    EXPECT_EQ(value, dagbase::Class::parseSeverity(str));
}

INSTANTIATE_TEST_SUITE_P(Class, ClassSeverity_testRoundTrip, ::testing::Values(
    std::make_tuple("SEVERITY_NONE", dagbase::Class::SEVERITY_NONE),
    std::make_tuple("SEVERITY_WARNING", dagbase::Class::SEVERITY_WARNING),
    std::make_tuple("SEVERITY_ERROR", dagbase::Class::SEVERITY_ERROR)
));

class TypeFlags_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Type::Flags>>
{

};

TEST_P(TypeFlags_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_EQ(str, dagbase::Type::flagsToString(value));
    EXPECT_EQ(value, dagbase::Type::parseFlags(str));
}

INSTANTIATE_TEST_SUITE_P(Type, TypeFlags_testRoundTrip, ::testing::Values(
    std::make_tuple("FLAGS_NONE", dagbase::Type::FLAGS_NONE),
    std::make_tuple("BITMASK_BIT", dagbase::Type::BITMASK_BIT),
    std::make_tuple("SUBFIELD_BIT", dagbase::Type::SUBFIELD_BIT)
    ));

class SchemaVersionFlags_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::SchemaVersionFlags>>
{

};

TEST_P(SchemaVersionFlags_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());

    EXPECT_STREQ(str, dagbase::schemaVersionFlagsToString(value));
    EXPECT_EQ(value, dagbase::parseSchemaVersionFlags(str));
}

INSTANTIATE_TEST_SUITE_P(SchemaVersionFlags, SchemaVersionFlags_testRoundTrip, ::testing::Values(
    std::make_tuple("VERSION_NONE", dagbase::VERSION_NONE),
    std::make_tuple("VERSION_ALPHA", dagbase::VERSION_ALPHA),
    std::make_tuple("VERSION_BETA", dagbase::VERSION_BETA),
    std::make_tuple("VERSION_RC", dagbase::VERSION_RC)
    ));

class CommandFlags_testRoundTrip : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Command::Flags>>
{

};

TEST_P(CommandFlags_testRoundTrip, testRoundTrip)
{
    auto str = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());
    EXPECT_EQ(str, dagbase::Command::flagsToString(value));
    EXPECT_EQ(value, dagbase::Command::parseFlags(str));
}

INSTANTIATE_TEST_SUITE_P(Command, CommandFlags_testRoundTrip, ::testing::Values(
    std::make_tuple("CMD_NONE", dagbase::Command::CMD_NONE),
    std::make_tuple("CMD_COMPLETE_BIT", dagbase::Command::CMD_COMPLETE_BIT),
    std::make_tuple("CMD_UNDOABLE_BIT", dagbase::Command::CMD_UNDOABLE_BIT),
    std::make_tuple("CMD_LONG_RUNNING_BIT", dagbase::Command::CMD_LONG_RUNNING_BIT)
    ));