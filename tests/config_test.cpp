#include <stdlib.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include <CLI/CLI.hpp>
#include <gtest/gtest.h>

#include "common/cli.h"
#include "common/config.h"

namespace kvstore {

void PrintTo(ExitCodes code, std::ostream* os) {
  *os << static_cast<int>(code);
}

}  // namespace kvstore

namespace {

namespace fs = std::filesystem;

using kvstore::ExitCodes;

std::string joinArgs(const std::vector<std::string>& args) {
  std::string out;
  for (const auto& arg : args) {
    if (!out.empty()) {
      out += ", ";
    }
    out += '"' + arg + '"';
  }
  return out;
}

template <typename Case>
std::string caseName(const ::testing::TestParamInfo<Case>& info) {
  return info.param.name;
}

struct NodeIdCase {
  std::string name;
  std::string input;
  std::optional<std::string> expected;
};

std::ostream& operator<<(std::ostream& os, const NodeIdCase& c) {
  return os << std::format("input = \"{}\", expected = {}", c.input,
                           c.expected.value_or("valid"));
}

struct ParseErrorCase {
  std::string name;
  std::vector<std::string> args;
  std::string expected;
};

std::ostream& operator<<(std::ostream& os, const ParseErrorCase& c) {
  return os << std::format("args = [{}], expected = {}", joinArgs(c.args),
                           c.expected);
}

struct ExitCodeCase {
  std::string name;
  std::vector<std::string> args;
  ExitCodes expected;
};

std::ostream& operator<<(std::ostream& os, const ExitCodeCase& c) {
  return os << std::format("args = [{}], expected = {}", joinArgs(c.args),
                           static_cast<int>(c.expected));
}

class ConfigTest : public ::testing::Test {
 protected:
  void SetUp() override {
    const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
    std::string folder =
        std::string(info->test_suite_name()) + "_" + info->name();
    std::replace(folder.begin(), folder.end(), '/', '_');

    temp_dir_ = fs::path(::testing::TempDir()) / folder;
    fs::create_directories(temp_dir_);

    original_dir_ = fs::current_path();
    fs::current_path(temp_dir_);

    clearEnv();
  }

  void TearDown() override {
    fs::current_path(original_dir_);
    fs::remove_all(temp_dir_);
    clearEnv();
  }

  static void clearEnv() {
    unsetenv("KV_NODE_ID");
    unsetenv("KV_PORT");
    unsetenv("KV_LOG_LEVEL");
  }

  fs::path writeConfigFile(const std::string& content,
                           const std::string& file_name = "test.ini") {
    fs::path path = temp_dir_ / file_name;
    std::ofstream(path) << content;
    return path;
  }

  std::pair<int, char**> toArgv(const std::vector<std::string>& args) {
    arg_strings_ = {"node_test"};
    arg_strings_.insert(arg_strings_.end(), args.begin(), args.end());
    arg_ptrs_.clear();
    for (auto& arg : arg_strings_) {
      arg_ptrs_.push_back(arg.data());
    }
    arg_ptrs_.push_back(nullptr);
    return {static_cast<int>(arg_strings_.size()), arg_ptrs_.data()};
  }

  void parse(const std::vector<std::string>& args) {
    kvstore::setAppArguments(app_, conf_);
    auto [argc, argv] = toArgv(args);
    app_.parse(argc, argv);
  }
  [[noreturn]] void exitLikeMain(const std::vector<std::string>& args) {
    auto [argc, argv] = toArgv(args);
    std::exit(static_cast<int>(kvstore::initConfig(conf_, argc, argv)));
  }

  CLI::App app_{"test app"};
  kvstore::Config conf_;

 private:
  std::vector<std::string> arg_strings_;
  std::vector<char*> arg_ptrs_;
  fs::path temp_dir_;
  fs::path original_dir_;
};

class NodeIdValidationTest : public ::testing::TestWithParam<NodeIdCase> {};

TEST_P(NodeIdValidationTest, ValidatesNodeId) {
  kvstore::Config conf;
  conf.node_id = GetParam().input;

  EXPECT_EQ(kvstore::validateConfig(conf), GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(
    ValidNodeIds, NodeIdValidationTest,
    ::testing::Values(NodeIdCase{"OneDigit", "1", std::nullopt},
                      NodeIdCase{"FourDigits", "1234", std::nullopt},
                      NodeIdCase{"LowerCaseSuffix", "12-ab", std::nullopt},
                      NodeIdCase{"UpperCaseSuffix", "0000-XP", std::nullopt}),
    caseName<NodeIdCase>);

INSTANTIATE_TEST_SUITE_P(
    InvalidNodeIds, NodeIdValidationTest,
    ::testing::Values(
        NodeIdCase{"Empty", "", "Node id:  not valid."},
        NodeIdCase{"FiveDigits", "12345", "Node id: 12345 not valid."},
        NodeIdCase{"Letters", "abc", "Node id: abc not valid."},
        NodeIdCase{"DashWithoutSuffix", "12-", "Node id: 12- not valid."},
        NodeIdCase{"OneLetterSuffix", "12-a", "Node id: 12-a not valid."},
        NodeIdCase{"ThreeLetterSuffix", "12-abc",
                   "Node id: 12-abc not valid."},
        NodeIdCase{"DigitInSuffix", "12-1a", "Node id: 12-1a not valid."},
        NodeIdCase{"LeadingSpace", " 12", "Node id:  12 not valid."},
        NodeIdCase{"TrailingSpace", "12 ", "Node id: 12  not valid."}),
    caseName<NodeIdCase>);

TEST_F(ConfigTest, ParsesIdAndKeepsDefaults) {
  parse({"--id", "7"});

  EXPECT_EQ(conf_.node_id, "7");
  EXPECT_EQ(conf_.port, kvstore::kDefaultPort);
  EXPECT_EQ(conf_.log_level, "info");
}

TEST_F(ConfigTest, ParsesShortPortFlagAtMinPort) {
  parse({"--id", "10", "-p", "1"});

  EXPECT_EQ(conf_.port, kvstore::kMinPort);
}

TEST_F(ConfigTest, ParsesLongPortFlagAtMaxPort) {
  parse({"--id", "10", "--port", "65535"});

  EXPECT_EQ(conf_.port, kvstore::kMaxPort);
}

TEST_F(ConfigTest, ParsesLogLevel) {
  parse({"--id", "10", "--log-level", "warn"});

  EXPECT_EQ(conf_.log_level, "warn");
}

class CliParsingTest : public ConfigTest,
                       public ::testing::WithParamInterface<ParseErrorCase> {};

TEST_P(CliParsingTest, ThrowsExpectedError) {
  const ParseErrorCase& test_case = GetParam();

  try {
    parse(test_case.args);
    FAIL() << "Expected " << test_case.expected << ", but parsing succeeded.";
  } catch (const CLI::Error& e) {
    EXPECT_EQ(e.get_name(), test_case.expected);
  }
}

INSTANTIATE_TEST_SUITE_P(
    InvalidCliArguments, CliParsingTest,
    ::testing::Values(
        ParseErrorCase{"PortZero", {"--id", "10", "--port", "0"},
                       "ValidationError"},
        ParseErrorCase{"PortAboveMax", {"--id", "10", "--port", "65536"},
                       "ValidationError"},
        ParseErrorCase{"PortNotNumber", {"--id", "10", "--port", "abc"},
                       "ValidationError"},
        ParseErrorCase{"UnknownLogLevel",
                       {"--id", "10", "--log-level", "verbose"},
                       "ValidationError"},
        ParseErrorCase{"MissingId", {"--log-level", "info"}, "RequiredError"},
        ParseErrorCase{"UnknownOption", {"--id", "1", "--foo"},
                       "ExtrasError"}),
    caseName<ParseErrorCase>);


TEST_F(ConfigTest, EnvSetsNodeId) {
  setenv("KV_NODE_ID", "8", 1);

  parse({});

  EXPECT_EQ(conf_.node_id, "8");
}

TEST_F(ConfigTest, EnvSetsPort) {
  setenv("KV_PORT", "1000", 1);

  parse({"--id", "1"});

  EXPECT_EQ(conf_.port, 1000);
}

TEST_F(ConfigTest, CliOverridesEnv) {
  setenv("KV_PORT", "1000", 1);

  parse({"--id", "1", "-p", "8123"});

  EXPECT_EQ(conf_.port, 8123);
}

TEST_F(ConfigTest, InvalidEnvValueIsIgnored) {
  setenv("KV_LOG_LEVEL", "foo", 1);

  parse({"--id", "1"});

  EXPECT_EQ(conf_.log_level, "info");
}

TEST_F(ConfigTest, ConfigFileSetsPortAndLogLevel) {
  fs::path file = writeConfigFile("port = 5000\nlog-level = warn\n");

  parse({"--id", "5", "--config", file.string()});

  EXPECT_EQ(conf_.port, 5000);
  EXPECT_EQ(conf_.log_level, "warn");
}

TEST_F(ConfigTest, ConfigFileCanProvideId) {
  fs::path file =
      writeConfigFile("id = 12-ab\nport = 50\nlog-level = warn\n");

  parse({"--config", file.string()});

  EXPECT_EQ(conf_.node_id, "12-ab");
  EXPECT_EQ(conf_.port, 50);
  EXPECT_EQ(conf_.log_level, "warn");
}

TEST_F(ConfigTest, CliOverridesConfigFile) {
  fs::path file = writeConfigFile("port = 1000\n");

  parse({"--id", "10", "--port", "5000", "--config", file.string()});

  EXPECT_EQ(conf_.port, 5000);
}

TEST_F(ConfigTest, ConfigFileOverridesEnv) {
  fs::path file = writeConfigFile("log-level = debug\n");
  setenv("KV_LOG_LEVEL", "warn", 1);

  parse({"--id", "5", "--config", file.string()});

  EXPECT_EQ(conf_.log_level, "debug");
}

TEST_F(ConfigTest, UnknownConfigKeyThrows) {
  fs::path file = writeConfigFile("iddd = 1\n");

  EXPECT_THROW(parse({"--id", "10", "--config", file.string()}),
               CLI::ConfigError);
}

TEST_F(ConfigTest, MissingConfigFileThrows) {
  EXPECT_THROW(parse({"--id", "10", "--config", "missing.ini"}),
               CLI::FileError);
}

TEST_F(ConfigTest, DefaultConfigFileIsLoaded) {
  writeConfigFile("port = 4000\n", "node.ini");

  parse({"--id", "10"});

  EXPECT_EQ(conf_.port, 4000);
}

TEST_F(ConfigTest, MissingDefaultConfigIsIgnored) {
  EXPECT_NO_THROW(parse({"--id", "10"}));

  EXPECT_EQ(conf_.port, kvstore::kDefaultPort);
}

class ParseArgsTest : public ConfigTest,
                      public ::testing::WithParamInterface<ExitCodeCase> {};

TEST_P(ParseArgsTest, MapsErrorToExitCode) {
  kvstore::setAppArguments(app_, conf_);
  auto [argc, argv] = toArgv(GetParam().args);

  EXPECT_EQ(kvstore::parseArgs(app_, argc, argv), GetParam().expected);
}

INSTANTIATE_TEST_SUITE_P(
    ParseArgs, ParseArgsTest,
    ::testing::Values(
        ExitCodeCase{"Help", {"--help"}, ExitCodes::kHelpCall},
        ExitCodeCase{"MissingId", {"--port", "123"}, ExitCodes::kBadArg},
        ExitCodeCase{"PortOutOfRange",
                     {"--id", "5", "--port", "1500100900"},
                     ExitCodes::kBadArg},
        ExitCodeCase{"MissingConfigFile",
                     {"--id", "15", "--config", "missing.ini"},
                     ExitCodes::kBadConfig},
        ExitCodeCase{"InvalidIdStillParses", {"--id", "abc"},
                     ExitCodes::kSuccess},
        ExitCodeCase{"ValidArgs", {"--id", "12"}, ExitCodes::kSuccess}),
    caseName<ExitCodeCase>);

TEST_F(ConfigTest, InitConfigRejectsInvalidId) {
  fs::path file = writeConfigFile("id = abc\n");
  auto [argc, argv] = toArgv({"--config", file.string()});

  kvstore::setAppArguments(app_, conf_);
  EXPECT_EQ(kvstore::parseArgs(app_, argc, argv), ExitCodes::kSuccess);

  kvstore::Config conf;
  EXPECT_EQ(kvstore::initConfig(conf, argc, argv), ExitCodes::kBadConfig);
}

TEST_F(ConfigTest, InitConfigReturnsSuccessForHelp) {
  auto [argc, argv] = toArgv({"--help"});

  kvstore::setAppArguments(app_, conf_);
  EXPECT_EQ(kvstore::parseArgs(app_, argc, argv), ExitCodes::kHelpCall);

  kvstore::Config conf;
  EXPECT_EQ(kvstore::initConfig(conf, argc, argv), ExitCodes::kSuccess);
}

TEST_F(ConfigTest, InitConfigReturnsBadConfigForUnknownKey) {
  fs::path file = writeConfigFile("idxd = xabc\n");
  auto [argc, argv] = toArgv({"--config", file.string()});

  EXPECT_EQ(kvstore::initConfig(conf_, argc, argv), ExitCodes::kBadConfig);
}

using ConfigDeathTest = ConfigTest;

TEST_F(ConfigDeathTest, ValidArgsExitWithSuccess) {
  EXPECT_EXIT(exitLikeMain({"--id", "12"}), ::testing::ExitedWithCode(0),
              "");
}

TEST_F(ConfigDeathTest, HelpExitsWithSuccess) {
  EXPECT_EXIT(exitLikeMain({"--help"}), ::testing::ExitedWithCode(0), "");
}

TEST_F(ConfigDeathTest, MissingIdExitsWithBadArg) {
  EXPECT_EXIT(exitLikeMain({}), ::testing::ExitedWithCode(64),
              "--id is required");
}

TEST_F(ConfigDeathTest, PortOutOfRangeExitsWithBadArg) {
  EXPECT_EXIT(exitLikeMain({"--id", "1", "--port", "0"}),
              ::testing::ExitedWithCode(64), "not in range");
}

TEST_F(ConfigDeathTest, MissingConfigFileExitsWithBadConfig) {
  EXPECT_EXIT(exitLikeMain({"--id", "1", "--config", "missing.ini"}),
              ::testing::ExitedWithCode(78), "missing.ini was not readable");
}

TEST_F(ConfigDeathTest, InvalidIdExitsWithBadConfig) {
  EXPECT_EXIT(exitLikeMain({"--id", "abc"}), ::testing::ExitedWithCode(78),
              "Node id: abc not valid");
}

}  // namespace
