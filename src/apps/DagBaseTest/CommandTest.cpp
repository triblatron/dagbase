//
// Created by Tony Horrobin on 07/11/2026.
//

#include "core/CommandSystem.h"
#include "core/Command.h"
#include "core/LuaInterface.h"
#include "test/TestUtils.h"
#include "util/enums.h"
#include "core/Arguments.h"
#include "core/TransactionLog.h"

#include <gtest/gtest.h>

#include <fstream>
#include <numeric>

class TestSystem
{
public:
    TestSystem() = default;

    TestSystem(const TestSystem& other)
    {
        _i = other._i;
    }

    bool equals(const TestSystem& other) const
    {
        return _i == other._i;
    }

    void reset()
    {
        _i = 0;
    }

    void increment()
    {
        ++_i;
    }

    void decrement()
    {
        --_i;
    }

    void serialise(const std::string& filename, dagbase::PortDirection::Direction dir)
    {
        _serialiseFilename = filename;
        _serialiseDirection = dir;
    }

    void sum(const std::vector<int>& values)
    {
        for (auto value : values)
        {
            _i += value;
        }
    }
    TestSystem* clone()
    {
        return new TestSystem(*this);
    }

    dagbase::Variant find(std::string_view path) const
    {
        dagbase::Variant retval;

        retval = dagbase::findEndpoint(path, "i", _i);
        if (retval.has_value())
            return retval;

        retval = dagbase::findEndpoint(path, "serialiseFilename", _serialiseFilename);
        if (retval.has_value())
            return retval;

        retval = dagbase::findEndpoint(path, "serialiseDirection", _serialiseDirection);
        if (retval.has_value())
            return retval;

        return {};
    }
private:
    std::int64_t _i{0};
    std::string _serialiseFilename;
    dagbase::PortDirection::Direction _serialiseDirection{dagbase::PortDirection::DIR_UNKNOWN};
};

class TestCommand : public dagbase::Command
{
public:
    enum Command : std::uint32_t
    {
        CMD_UNKNOWN,
        CMD_INCREMENT,
        CMD_DECREMENT,
        CMD_SERIALISE,
        CMD_SUM
    };
public:
    explicit TestCommand(Command opcode, bool canUndo=true, bool instant=true)
        :
    _instant(instant)
    {
        if (!canUndo)
            clearFlag(CMD_UNDOABLE_BIT);

        if (!instant)
            setFlag(CMD_LONG_RUNNING_BIT);
        cmd = opcode;
    }

    TestCommand(const TestCommand& other)
        :
    dagbase::Command(other)
    {
        _sys = other._sys;
        _instant = other._instant;
        numCalls = other.numCalls;
        numUndos = other.numUndos;
        numResets = other.numResets;
        cmd = other.cmd;
        filename = other.filename;
        dir = other.dir;
        values = other.values;
    }

    void setSystem(TestSystem* sys)
    {
        _sys = sys;
    }

    void verify()
    {
        switch (cmd)
        {
            case CMD_SERIALISE:
                ASSERT_FALSE(filename.empty());
                ASSERT_NE(dagbase::PortDirection::DIR_UNKNOWN, dir);
                break;
        }
    }

    dagbase::Status makeItSo(dagbase::TransactionLog& log) override
    {
        dagbase::Status status;

        ++numCalls;

        switch (cmd)
        {
            case CMD_INCREMENT:
                if (_sys)
                {
                    _sys->increment();
                }
                ++value;
                markComplete();
                break;
            case CMD_DECREMENT:
                if (_sys)
                {
                    _sys->decrement();
                }

                --value;
                markComplete();
                break;
            case CMD_SERIALISE:
                if (_sys)
                {
                    _sys->serialise(filename, dir);
                }
                markComplete();
                break;
            case CMD_SUM:
            {
                if (_sys)
                {
                    _sys->sum(values);
                }
                markComplete();
                break;
            }
            default:
                return dagbase::Status{dagbase::Status::STATUS_UNKNOWN};
        }

        if (_instant || numCalls == 2)
        {
            status.status = dagbase::Status::STATUS_OK;
            markComplete();
        }

        return status;
    }

    void reset() override
    {
        dagbase::Command::reset();
        numCalls = 0;
        numUndos = 0;
        ++numResets;
    }

    dagbase::Status step() override
    {
        dagbase::Status status{dagbase::Status::STATUS_OK};

        markComplete();

        return status;
    }

    dagbase::Variant find(std::string_view path) const override
    {
        dagbase::Variant result;

        result = dagbase::findEndpoint(path, "numCalls", std::int64_t{numCalls});
        if (result.has_value())
            return result;

        result = dagbase::findEndpoint(path, "numUndos", std::int64_t{numUndos});
        if (result.has_value())
            return result;

        result = dagbase::findEndpoint(path, "numResets", std::int64_t{numResets});
        if (result.has_value())
            return result;

        if (_sys)
        {
            result = dagbase::findInternal(path, "sys", _sys);
            if (result.has_value())
                return result;
        }

        return {};
    }

    dagbase::Status undo() override
    {
        ++numUndos;
        return dagbase::Status{dagbase::Status::STATUS_OK};
    }

    dagbase::Status redo(dagbase::TransactionLog& log) override
    {
        return makeItSo(log);
    }

    [[nodiscard]]TestCommand* clone() const override
    {
        return new TestCommand(*this);
    }

    static void dispatch(dagbase::CommandSystem& cmdSys, std::uint32_t opcode, dagbase::Lua& lua);

    static const char* commandToString(Command value)
    {
        switch (value)
        {
            ENUM_NAME(CMD_UNKNOWN)
            ENUM_NAME(CMD_INCREMENT)
            ENUM_NAME(CMD_DECREMENT)
            ENUM_NAME(CMD_SERIALISE)
            ENUM_NAME(CMD_SUM)
        }

        return "<error>";
    }

    static Command parseCommand(const char* str)
    {
        TEST_ENUM(CMD_UNKNOWN, str)
        TEST_ENUM(CMD_INCREMENT, str)
        TEST_ENUM(CMD_DECREMENT, str)
        TEST_ENUM(CMD_SERIALISE, str)
        TEST_ENUM(CMD_SUM, str)

        return CMD_UNKNOWN;
    }
private:
    TestSystem* _sys{nullptr};
    bool _instant{true};
public:
    int numCalls{0};
    int numUndos{0};
    int numResets{0};
    Command cmd{CMD_UNKNOWN};
    int value{0};
    std::string filename;
    dagbase::PortDirection::Direction dir{dagbase::PortDirection::DIR_UNKNOWN};
    std::vector<int> values;
};

dagbase::Status increment(dagbase::CommandSystem& cmdSys)
{
    auto cmd = static_cast<TestCommand*>(cmdSys.instantiateCommand(TestCommand::CMD_INCREMENT));

    if (cmd)
    {
        return cmdSys.makeItSo(TestCommand::CMD_INCREMENT, cmd);
    }

    return dagbase::Status{dagbase::Status::STATUS_UNKNOWN_OPCODE};
}

dagbase::Status testSerialise(dagbase::CommandSystem& cmdSys, const std::string& filename, dagbase::PortDirection::Direction dir)
{
    auto cmd = static_cast<TestCommand*>(cmdSys.instantiateCommand(TestCommand::CMD_SERIALISE));

    if (cmd)
    {
        cmd->filename = filename;
        cmd->dir = dir;
        cmd->cmd = TestCommand::CMD_SERIALISE;
        auto status = cmdSys.makeItSo(cmd->cmd, cmd, nullptr);
        cmd->verify();
        return status;
    }

    return dagbase::Status{dagbase::Status::STATUS_INTERNAL_ERROR};
}

dagbase::Status testSum(dagbase::CommandSystem& cmdSys, const std::vector<int>& values)
{
    auto cmd = static_cast<TestCommand*>(cmdSys.instantiateCommand(TestCommand::CMD_SUM));

    if (cmd)
    {
        cmd->values = values;
        cmd->cmd = TestCommand::CMD_SUM;
        auto status = cmdSys.makeItSo(cmd->cmd, cmd, nullptr);
        cmd->verify();
        return status;
    }

    return dagbase::Status{dagbase::Status::STATUS_INTERNAL_ERROR};
}

void TestCommand::dispatch(dagbase::CommandSystem& cmdSys, std::uint32_t opcode, dagbase::Lua& lua)
{
    dagbase::Status status{dagbase::Status::STATUS_UNKNOWN};
    switch (opcode)
    {
        case TestCommand::CMD_INCREMENT:
        {
            status = increment(cmdSys);
            break;
        }
        case TestCommand::CMD_DECREMENT:
        {
            break;
        }
        case TestCommand::CMD_SERIALISE:
        {
            if (lua.top()<3)
            {
                luaL_error(lua.get(), "Expected 3 arguments, got %d", lua_gettop(lua.get()));
            }
            std::string filename;

            dagbase::PortDirection::Direction direction{dagbase::PortDirection::Direction::DIR_UNKNOWN};
            dagbase::Variant arg1;
            arg1.fromLua(lua, 2);
            if (arg1.has_value())
            {
                filename = arg1.asString();
            }
            dagbase::Variant arg2;
            arg2.fromLua(lua, 3);
            if (arg2.has_value())
            {
                direction = dagbase::PortDirection::parseFromString(arg2.asString().c_str());
            }
            status = testSerialise(cmdSys, filename, direction);
            break;
        }
        case TestCommand::CMD_SUM:
        {
            if (lua.top()<2)
            {
                luaL_error(lua.get(), "Expected 2 arguments, got %d", lua_gettop(lua.get()));
            }
            dagbase::Variant arg1;
            arg1.fromLua(lua, 2);
            std::vector<int> inputs;
            if (arg1.has_value() && arg1.index() == dagbase::Variant::TYPE_VALUE)
            {
                dagbase::Value val;
                val = arg1.as<dagbase::Value>();
                for (std::size_t i = 0; i < val.size(); ++i)
                {
                    auto v = val[i];
                    if (v.has_value())
                    {
                        inputs.emplace_back(std::get<std::int64_t>(v->value()));
                    }
                }
            }
            status = testSum(cmdSys, inputs);
            break;
        }
        default:
            luaL_error(lua.get(), "Unknown opcode %d", opcode);
            break;
    }
    if (status.status != dagbase::Status::STATUS_OK)
    {
        luaL_error(lua.get(), "Error from operation: %s", dagbase::Status::statusCodeToString(status.status));
    }
}

struct CommandSystemCase
{
    enum Command : std::uint32_t
    {
        CMD_UNKNOWN,
        CMD_REGISTER,
        CMD_EXECUTE,
        CMD_UNDO,
        CMD_REDO,
        CMD_STEP,
        CMD_RECORD,
        CMD_PLAYBACK
    };

    void configure(dagbase::ConfigurationElement& config)
    {
        dagbase::ConfigurationElement::readConfig<Command>(config, "cmd", &parseCommand, &cmd);
        dagbase::ConfigurationElement::readConfig<TestCommand::Command>(config, "opcode", &TestCommand::parseCommand, &opcode);
        dagbase::ConfigurationElement::readConfig(config, "canUndo", &canUndo);
        dagbase::ConfigurationElement::readConfig(config, "instant", &instant);
        dagbase::ConfigurationElement::readConfig(config, "status", &status);
        dagbase::ConfigurationElement::readConfigVector(config, "assertions", &assertions);
        dagbase::ConfigurationElement::readConfig<dagbase::ConfigurationElement::RelOp>(config, "identOp", &dagbase::ConfigurationElement::parseRelOp, &identOp);
    }

    void makeItSo(dagbase::CommandSystem& sut, dagbase::CommandSystem::CommandArray::Ident* ident, std::ostringstream** recordStr, std::istringstream** playbackStr, TestSystem* sys)
    {
        dagbase::Status actualStatus{dagbase::Status::STATUS_UNKNOWN};
        dagbase::CommandSystem::CommandArray::Ident actualIdent;
        switch (cmd)
        {
            case CMD_REGISTER:
            {
                command = new TestCommand(opcode, canUndo, instant);
                command->setSystem(sys);
                command->cmd = opcode;
                actualStatus = sut.registerCommand(opcode, command);
                break;
            }
            case CMD_EXECUTE:
            {
                command = dynamic_cast<TestCommand*>(sut.instantiateCommand(opcode));
                ASSERT_NE(nullptr, command);
                actualStatus = sut.makeItSo(opcode, command, &actualIdent);
                if (ident)
                {
                    switch (identOp)
                    {
                        case dagbase::ConfigurationElement::RELOP_EQ:
                            EXPECT_EQ(ident->index, actualIdent.index);
                            break;
                        case dagbase::ConfigurationElement::RELOP_NE:
                            EXPECT_NE(ident->index, actualIdent.index);
                            break;
                        case dagbase::ConfigurationElement::RELOP_UNKNOWN:
                            // NOP
                            break;
                        default:
                            FAIL() << "Unsupported identOp " << dagbase::ConfigurationElement::relOpToString(identOp);
                            break;
                    }
                    *ident = actualIdent;
                }
                break;
            }
            case CMD_UNDO:
            {
                actualStatus = sut.undo();
                break;
            }
            case CMD_REDO:
            {
                actualStatus = sut.redo(nullptr);
                break;
            }
            case CMD_STEP:
            {
                actualStatus = sut.step();
                auto actual = sut.command(*ident);
                ASSERT_NE(nullptr, actual);
                EXPECT_TRUE(actual->isComplete());
                sut.free(*ident);
                break;
            }
            case CMD_RECORD:
            {
                if (recordStr)
                {
                    auto log = new dagbase::TransactionLog();
                    *recordStr = new std::ostringstream();
                    log->setStr(*recordStr);
                    sut.setLog(log);
                }
                actualStatus.status = dagbase::Status::STATUS_OK;
                break;
            }
            case CMD_PLAYBACK:
            {
                if (recordStr && *recordStr && playbackStr && sys)
                {
                    *playbackStr = new std::istringstream((*recordStr)->str());
                    auto sysClone = sys->clone();
                    sys->reset();
                    actualStatus = sut.playback(**playbackStr);
                    EXPECT_TRUE(sysClone->equals(*sys));
                }
                break;
            }
            default:
                FAIL() << "Unhandled command " << commandToString(cmd);
                break;
        }
        EXPECT_EQ(status, actualStatus) << "Expected status " << status << ", got " << actualStatus << " for command " << commandToString(cmd);
        auto actualCommand = sut.command(actualIdent);

        if (actualCommand)
        {
            for (const auto& a : assertions)
            {
                a.makeItSo(*actualCommand, *sys, commandToString(cmd));
            }
        }

    }

    static const char* commandToString(Command cmd)
    {
        switch (cmd)
        {
            ENUM_NAME(CMD_UNKNOWN)
            ENUM_NAME(CMD_REGISTER)
            ENUM_NAME(CMD_EXECUTE)
            ENUM_NAME(CMD_UNDO)
            ENUM_NAME(CMD_REDO)
            ENUM_NAME(CMD_STEP)
            ENUM_NAME(CMD_RECORD)
            ENUM_NAME(CMD_PLAYBACK)
        }

        return "<error>";
    }

    static Command parseCommand(const char* str)
    {
        TEST_ENUM(CMD_REGISTER, str)
        TEST_ENUM(CMD_EXECUTE, str)
        TEST_ENUM(CMD_UNDO, str)
        TEST_ENUM(CMD_REDO, str)
        TEST_ENUM(CMD_STEP, str)
        TEST_ENUM(CMD_RECORD, str)
        TEST_ENUM(CMD_PLAYBACK, str)

        return CMD_UNKNOWN;
    }

    TestCommand *command{nullptr};
    dagbase::Status status{dagbase::Status::STATUS_OK};
    TestCommand::Command opcode{TestCommand::CMD_UNKNOWN};
    Command cmd{CMD_UNKNOWN};
    bool canUndo{true};
    bool instant{true};
    dagbase::ConfigurationElement::RelOp identOp{dagbase::ConfigurationElement::RELOP_UNKNOWN};
    using AssertionArray = std::vector<Assertion<dagbase::Command, TestSystem>>;
    AssertionArray assertions;
};

class CommandSystem_testScripted : public ::testing::TestWithParam<std::tuple<const char*>>
{
public:
    void configure(dagbase::ConfigurationElement& config)
    {
        dagbase::ConfigurationElement::readConfigVector(config, "cases", &_cases);
    }

    void makeItSo()
    {
        dagbase::CommandSystem::CommandArray::Ident ident;
        for (auto testCase : _cases)
        {
            testCase.makeItSo(_sut, &ident, &_recordStr, &playbackStr, &_sys);
        }
    }
protected:
    using CaseArray = std::vector<CommandSystemCase>;
    CaseArray _cases;
    dagbase::CommandSystem _sut;
    std::ostringstream* _recordStr{nullptr};
    std::istringstream* playbackStr{nullptr};
    TestSystem _sys;
};

int testOp(lua_State* L)
{
    std::uint32_t opcode = lua_tointeger(L,1);
    dagbase::Lua lua(L,false);
    lua_getglobal(L, "cmdsys");
    auto cmdSys = static_cast<dagbase::CommandSystem*>(lua_touserdata(L, -1));
    if (!cmdSys)
    {
        luaL_error(L, "op():Expected dagbase::CommandSystem got nullptr for cmdsys");
    }

    dagbase::Status status{dagbase::Status::STATUS_UNKNOWN};

    auto dispatch = cmdSys->lookupDispatch(opcode);

    if (!dispatch)
    {
        status.status = dagbase::Status::STATUS_UNKNOWN_OPCODE;

        luaL_error(L, "op():Unknown opcode %d in dispatch lookup", opcode);
    }

    dispatch(*cmdSys, opcode, lua);

    return 0;
}

TEST_P(CommandSystem_testScripted, testExpectedResult)
{
    auto configFilename = std::get<0>(GetParam());
    dagbase::Lua lua;
    auto config = dagbase::ConfigurationElement::fromFile(lua, configFilename);
    ASSERT_NE(nullptr, config);
    std::ostringstream logStr;
    dagbase::TransactionLog log;
    log.setStr(&logStr);
    _sut.setLog(&log);
    _sut.registerOperation("op", &testOp);
    _sut.registerDispatch(TestCommand::CMD_INCREMENT, TestCommand::CMD_SERIALISE+1, &TestCommand::dispatch);
    configure(*config);
    makeItSo();
}

INSTANTIATE_TEST_SUITE_P(CommandSystem, CommandSystem_testScripted, ::testing::Values(
    std::make_tuple("data/tests/CommandSystem/Register.lua"),
    std::make_tuple("data/tests/CommandSystem/RegisterDuplicateOpcode.lua"),
    std::make_tuple("data/tests/CommandSystem/ExecuteSuccessful.lua"),
    std::make_tuple("data/tests/CommandSystem/ExecuteWithSideEffects.lua"),
    std::make_tuple("data/tests/CommandSystem/ExecuteLongRunning.lua"),
    std::make_tuple("data/tests/CommandSystem/ExecuteMultipleInFlight.lua"),
    std::make_tuple("data/tests/CommandSystem/RecordAndPlayback.lua")
    ));

class CommandSystem_testLog : public ::testing::TestWithParam<std::tuple<TestCommand::Command, const char*>>
{

};

TEST_P(CommandSystem_testLog, testExpectedResult)
{
    auto opcode = std::get<0>(GetParam());
    auto log = std::get<1>(GetParam());
    dagbase::CommandSystem sut;
    auto cmd = new TestCommand(opcode, true, true);
    cmd->cmd = opcode;
    sut.registerCommand(opcode, cmd);
    std::ostringstream oss;
    dagbase::TransactionLog logger;
    logger.setStr(&oss);
    sut.setLog(&logger);
    std::pmr::vector<dagbase::Variant> results;
    auto actualStatus = sut.makeItSo(opcode, cmd);
    ASSERT_EQ(dagbase::Status::STATUS_OK, actualStatus.status) << "Got " << dagbase::Status::statusCodeToString(actualStatus.status);
    auto actualLog = oss.str();
    EXPECT_EQ(log, actualLog);
}

INSTANTIATE_TEST_CASE_P(CommandSystem, CommandSystem_testLog, ::testing::Values(
    std::make_tuple(TestCommand::CMD_INCREMENT, "op(1)\n")
    ));

class CommandSystem_testRecordAndPlayback : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Variant, double, dagbase::ConfigurationElement::RelOp>>
{

};


TEST_P(CommandSystem_testRecordAndPlayback, testExpectedResult)
{
    auto path = std::get<0>(GetParam());
    auto value = std::get<1>(GetParam());
    auto tolerance = std::get<2>(GetParam());
    auto op = std::get<3>(GetParam());
    dagbase::CommandSystem sut;
    auto cmd = new TestCommand(TestCommand::CMD_INCREMENT, true, true);
    cmd->cmd = TestCommand::CMD_INCREMENT;
    sut.registerCommand(TestCommand::CMD_INCREMENT, cmd);
    std::ostringstream logStr;
    dagbase::TransactionLog log;
    log.setStr(&logStr);
    sut.setLog(&log);
    std::pmr::vector<dagbase::Variant> results;
    cmd = dynamic_cast<TestCommand*>(sut.instantiateCommand(TestCommand::CMD_INCREMENT));
    ASSERT_NE(nullptr, cmd);
    auto actualStatus = sut.makeItSo(TestCommand::CMD_INCREMENT, cmd);
    ASSERT_EQ(dagbase::Status::STATUS_OK, actualStatus.status);
//    dagbase::Function func(lua.get(), "operation");
    std::istringstream playbackStr(logStr.str());
    sut.playback(playbackStr);
    auto actual = sut.find(path);
    assertComparison(value, actual, tolerance, op, path);
}

INSTANTIATE_TEST_SUITE_P(CommandSystem, CommandSystem_testRecordAndPlayback, ::testing::Values(
    std::make_tuple("numCalls", std::int64_t{1}, 0.0, dagbase::ConfigurationElement::RELOP_EQ)
    ));

class CommandSystem_testPlaybackLogFile : public ::testing::TestWithParam<std::tuple<const char*, dagbase::Status, int>>
{

};

TEST_P(CommandSystem_testPlaybackLogFile, testExpectedResult)
{
    auto filename = std::get<0>(GetParam());
    auto status = std::get<1>(GetParam());
    dagbase::CommandSystem sut;
    std::ostringstream logStr;
    dagbase::TransactionLog log;
    log.setStr(&logStr);
    sut.setLog(&log);
    sut.registerCommand(TestCommand::CMD_INCREMENT, new TestCommand(TestCommand::CMD_INCREMENT, true, true));
    sut.registerCommand(TestCommand::CMD_SERIALISE, new TestCommand(TestCommand::CMD_SERIALISE, true, true));
    sut.registerDispatch(TestCommand::CMD_INCREMENT, TestCommand::CMD_SERIALISE+1, &TestCommand::dispatch);
    sut.registerOperation("test", &testOp);
    std::ifstream str(filename);
    ASSERT_TRUE(str);
    auto actualStatus = sut.playback(str);
    EXPECT_EQ(status, actualStatus);
}

INSTANTIATE_TEST_SUITE_P(CommandSystem, CommandSystem_testPlaybackLogFile, ::testing::Values(
    std::make_tuple("data/tests/CommandSystem/LogSyntaxError.lua", dagbase::Status{dagbase::Status::STATUS_SYNTAX_ERROR}, 0),
    std::make_tuple("data/tests/CommandSystem/TransactionLog.lua", dagbase::Status{dagbase::Status::STATUS_OK}, 1)
    ));

struct ArgumentsCase
{
    enum Command : std::uint32_t
    {
        CMD_UNKNOWN,
        CMD_APPEND,
        CMD_GET
    };

    void configure(dagbase::ConfigurationElement& config)
    {
        dagbase::ConfigurationElement::readConfig<Command>(config, "cmd", &parseCommand, &cmd);
        dagbase::ConfigurationElement::readConfig(config, "value", &value, true);
        dagbase::ConfigurationElement::readConfig(config, "index", &index);
        dagbase::ConfigurationElement::readConfig(config, "bufferSize", &bufferSize);
        dagbase::ConfigurationElement::readConfig(config, "status", &status);
    }

    void makeItSo(dagbase::Arguments& sut)
    {
        dagbase::Status actualStatus;

        switch (cmd)
        {
            case CMD_APPEND:
            {
                actualStatus = sut.append(std::get<dagbase::Value>(value.value().value()));
                EXPECT_EQ(bufferSize, sut.bufferSize());

                break;
            }
            case CMD_GET:
            {
                actual = std::make_shared<dagbase::Value>();//new dagbase::Value();
                actualStatus = sut.get(index, actual.get());
                EXPECT_EQ(value, dagbase::Variant(*actual));

                break;
            }
            default:
                FAIL() << "Unhandled command " << commandToString(cmd);
        }

        EXPECT_EQ(status, actualStatus);
    }

    static const char* commandToString(Command value)
    {
        switch (value)
        {
            ENUM_NAME(CMD_UNKNOWN)
            ENUM_NAME(CMD_APPEND)
            ENUM_NAME(CMD_GET)
        }

        return "<error>";
    }

    static Command parseCommand(const char* str)
    {
        TEST_ENUM(CMD_APPEND, str)
        TEST_ENUM(CMD_GET, str)

        return CMD_UNKNOWN;
    }
    Command cmd{CMD_UNKNOWN};
    dagbase::Variant value;
    std::uint32_t index{0};
    std::uint32_t bufferSize{0};
    dagbase::Status status{dagbase::Status::STATUS_OK};
    std::shared_ptr<dagbase::Value> actual;
};

class Arguments_testAppend : public ::testing::TestWithParam<std::tuple<const char*>>
{
public:
    void configure(dagbase::ConfigurationElement& config)
    {
        dagbase::ConfigurationElement::readConfigVector(config, "cases", &_cases);
        std::uint32_t size{0};
        dagbase::ConfigurationElement::readConfig(config, "size", &size);
        _sut = new dagbase::Arguments(size);
    }

    void makeItSo()
    {
        for (auto& testCase : _cases)
        {
            testCase.makeItSo(*_sut);
        }
    }
protected:
    using CaseArray = std::vector<ArgumentsCase>;
    CaseArray _cases;
    dagbase::Arguments* _sut{nullptr};
};

TEST_P(Arguments_testAppend, testExpectedResult)
{
    auto configFilename = std::get<0>(GetParam());
    dagbase::Lua lua;
    auto config = dagbase::ConfigurationElement::fromFile(lua, configFilename);
    ASSERT_NE(nullptr, config);
    configure(*config);
    makeItSo();
}

INSTANTIATE_TEST_SUITE_P(Arguments, Arguments_testAppend, ::testing::Values(
    std::make_tuple("data/tests/Arguments/UInt8.lua"),
    std::make_tuple("data/tests/Arguments/Int64.lua"),
    std::make_tuple("data/tests/Arguments/Mixture.lua"),
    std::make_tuple("data/tests/Arguments/MixturePreallocated.lua"),
    std::make_tuple("data/tests/Arguments/Compound.lua"),
    std::make_tuple("data/tests/Arguments/String.lua")
    ));

TEST(Arguments, testGetEmptyArguments)
{
    dagbase::Arguments sut;
    dagbase::Value value;
    auto actualStatus = sut.get(0,&value);
    EXPECT_EQ(dagbase::Status{dagbase::Status::STATUS_ARGUMENT_OUT_OF_RANGE}, actualStatus);
}

TEST(Arguments, testGetInvalidArgument)
{
    dagbase::Arguments sut;
    dagbase::Value value;
    value = std::int64_t{1};
    auto actualStatus =  sut.append(value);
    ASSERT_EQ(dagbase::Status{dagbase::Status::STATUS_OK}, actualStatus);
    actualStatus = sut.get(0,nullptr);
    EXPECT_EQ(dagbase::Status(dagbase::Status::STATUS_ARGUMENT_NULL), actualStatus);
}

class CommandSystem_testRegisterDispatchFunc : public ::testing::TestWithParam<std::tuple<std::uint32_t, std::uint32_t, dagbase::CommandSystem::DispatchFunc, std::uint32_t, dagbase::CommandSystem::DispatchFunc>>
{

};

TEST_P(CommandSystem_testRegisterDispatchFunc, testExpectedResult)
{
    auto lower = std::get<0>(GetParam());
    auto upper = std::get<1>(GetParam());
    auto dispatch = std::get<2>(GetParam());
    auto opcode = std::get<3>(GetParam());
    auto result = std::get<4>(GetParam());

    dagbase::CommandSystem sut;
    sut.registerDispatch(lower, upper, dispatch);
    auto actualResult = sut.lookupDispatch(opcode);
    ASSERT_EQ(result, actualResult);
}

INSTANTIATE_TEST_SUITE_P(CommandSystem, CommandSystem_testRegisterDispatchFunc, ::testing::Values(
    std::make_tuple(0, 1, TestCommand::dispatch, 0, TestCommand::dispatch),
    std::make_tuple(0, 20, TestCommand::dispatch, 1, TestCommand::dispatch),
    std::make_tuple(0, 20, TestCommand::dispatch, 19, TestCommand::dispatch),
    std::make_tuple(0, 20, TestCommand::dispatch, 19, TestCommand::dispatch),
    std::make_tuple(0, 20, TestCommand::dispatch, 20, nullptr)
));

struct TransactionLogCase
{
    enum Command
    {
        CMD_UNKNOWN,
        CMD_BEGIN_ENTRY,
        CMD_ADD_ARGUMENT,
        CMD_END_ENTRY
    };

    Command cmd{CMD_UNKNOWN};
    TestCommand::Command opcode{TestCommand::CMD_UNKNOWN};
    dagbase::Variant value;

    void configure(dagbase::ConfigurationElement& config)
    {
        dagbase::ConfigurationElement::readConfig<Command>(config, "cmd", &parseCommand, &cmd);
        dagbase::ConfigurationElement::readConfig<TestCommand::Command>(config, "opcode", &TestCommand::parseCommand, &opcode);
        dagbase::ConfigurationElement::readConfig(config, "value", &value, true);
    }

    void makeItSo(dagbase::TransactionLog& sut, TestSystem& testSys) const
    {
        switch (cmd)
        {
            case CMD_BEGIN_ENTRY:
            {
                sut.beginEntry(opcode);

                break;
            }
            case CMD_ADD_ARGUMENT:
            {
                sut.addArgument(value);

                break;
            }
            case CMD_END_ENTRY:
            {
                sut.endEntry();

                break;
            }
            default:
                FAIL() << "Unhandled command " << commandToString(cmd);
        }

    }

    static const char* commandToString(Command value)
    {
        switch (value)
        {
            ENUM_NAME(CMD_UNKNOWN)
            ENUM_NAME(CMD_BEGIN_ENTRY)
            ENUM_NAME(CMD_ADD_ARGUMENT)
            ENUM_NAME(CMD_END_ENTRY)
        }

        return "<error>";
    }

    static Command parseCommand(const char* str)
    {
        TEST_ENUM(CMD_UNKNOWN, str)
        TEST_ENUM(CMD_BEGIN_ENTRY, str)
        TEST_ENUM(CMD_ADD_ARGUMENT, str)
        TEST_ENUM(CMD_END_ENTRY, str)

        return CMD_UNKNOWN;
    }
};

class TransactionLog_testScripted : public ::testing::TestWithParam<std::tuple<const char*>>
{
protected:
    void SetUp() override
    {
        registerCommand(TestCommand::CMD_INCREMENT);
        registerCommand(TestCommand::CMD_DECREMENT);
        registerCommand(TestCommand::CMD_SERIALISE);
        registerCommand(TestCommand::CMD_SUM);
        _cmdSys.registerOperation("op", &testOp);
        _cmdSys.registerDispatch(TestCommand::CMD_INCREMENT, TestCommand::CMD_SUM+1, &TestCommand::dispatch);
        _recordStr = new std::ostringstream();
        _sut.setStr(_recordStr);
        _cmdSys.setLog(&_sut);
    }

    void registerCommand(TestCommand::Command opcode)
    {
        auto cmd = new TestCommand(opcode);
        cmd->setSystem(&_testSys);
        _cmdSys.registerCommand(opcode, cmd);
    }

    void TearDown() override
    {
        delete _recordStr;
    }

    void configure(dagbase::ConfigurationElement& config)
    {
        dagbase::ConfigurationElement::readConfigVector(config, "cases", &_cases);
        dagbase::ConfigurationElement::readConfigVector(config, "assertions", &assertions);
    }

    void makeItSo()
    {
        for (const auto& testCase : _cases)
        {
            testCase.makeItSo(_sut, _testSys);
        }
        std::istringstream playbackStr(_recordStr->str());
        _cmdSys.playback(playbackStr);
        for (const auto& a : assertions)
        {
            a.makeItSo(_sut, _testSys, "post");
        }
    }
private:
    using CaseArray = std::vector<TransactionLogCase>;
    CaseArray _cases;
    dagbase::TransactionLog _sut;
    std::ostringstream *_recordStr{nullptr};
    dagbase::CommandSystem _cmdSys;
    TestSystem _testSys;
    using AssertionArray = std::vector<Assertion<dagbase::TransactionLog, TestSystem>>;
    AssertionArray assertions;
};

TEST_P(TransactionLog_testScripted, testExpectedResult)
{
    auto configFilename = std::get<0>(GetParam());
    dagbase::Lua lua;
    auto config = dagbase::ConfigurationElement::fromFile(lua, configFilename);
    ASSERT_NE(nullptr, config);
    configure(*config);
    makeItSo();
}

INSTANTIATE_TEST_SUITE_P(TransactionLog, TransactionLog_testScripted, ::testing::Values(
    std::make_tuple("data/tests/TransactionLog/NoArguments.lua"),
    std::make_tuple("data/tests/TransactionLog/SingleArguments.lua"),
    std::make_tuple("data/tests/TransactionLog/TableArguments.lua")
    ));
