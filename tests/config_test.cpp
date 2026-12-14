#include <stdlib.h>

#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <CLI/App.hpp>
#include <gtest/gtest.h>

#include "common/cli.h"
#include "common/config.h"

namespace fs = std::filesystem;

struct ValidatedConfigErrorMessagePresentCase {
  std::string input;
  std::optional<std::string> expected;
};

std::ostream& operator<<(std::ostream& os, const ValidatedConfigErrorMessagePresentCase& c) {
  return os << std::format("input = {}, expected = {}", c.input, (c.expected == std::nullopt) ? "Empty error message" : *(c.expected));
}

struct ParsedArgumensThrowCorrectErrorCase {
  std::vector<std::string> input;
  std::string expected;
};

std::ostream& operator<<(std::ostream& os, const ParsedArgumensThrowCorrectErrorCase& c) {
  return os << std::format("input = [{}], expected = {}",
    [&c] {
        std::string out;
        for (const auto& s : c.input) {
            if (!out.empty()) out += ", ";
            out += '"' + s + '"';
        }
        return out;
    }(), 
    c.expected);
}

class ConfigTest : public ::testing::Test {
 protected:
  CLI::App app = CLI::App{"test app"};
  kvstore::Config conf;

  std::vector<std::string> strs;
  std::vector<char*> ptrs;

  fs::path dir;
  fs::path curr_dir;

  void SetUp() override {
    conf = kvstore::Config();

    const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();

    dir = fs::path(::testing::TempDir()) /
          (std::string(info->test_suite_name()) + "_" + info->name());
    fs::create_directories(dir);

    curr_dir = fs::current_path();
    fs::current_path(dir);

    unsetenv("KV_NODE_ID");
    unsetenv("KV_PORT");
    unsetenv("KV_LOG_LEVEL");
  }

  void TearDown() override {

    fs::current_path(curr_dir);

    fs::remove_all(dir);

    unsetenv("KV_NODE_ID");
    unsetenv("KV_PORT");
    unsetenv("KV_LOG_LEVEL");
  }

  void resetConfig() {
    conf = kvstore::Config();
  }

  std::pair<int, char**> stringsToCliArgs(std::vector<std::string> args) {
    ptrs.clear();
    strs = args;
    for(auto& s : strs) {
      ptrs.push_back(s.data());
    }
    ptrs.push_back(nullptr);  
    return std::make_pair(static_cast<int>(strs.size()), ptrs.data());
  }
};

class NodeIdValidationTest : public ConfigTest, public ::testing::WithParamInterface<ValidatedConfigErrorMessagePresentCase> {};
class CLIParsingTest : public ConfigTest, public ::testing::WithParamInterface<ParsedArgumensThrowCorrectErrorCase> {};

TEST_P(NodeIdValidationTest, ValidatesNodeId) {
  const auto& [input, expected] = GetParam();
  std::optional<std::string> validation_error_string; 

  conf.node_id = input;

  validation_error_string = validateConfig(conf);
  EXPECT_EQ(validation_error_string, expected);
}

INSTANTIATE_TEST_SUITE_P(
    ValidNodeIds,
    NodeIdValidationTest,
    ::testing::Values(
      ValidatedConfigErrorMessagePresentCase{"1",       std::nullopt},
      ValidatedConfigErrorMessagePresentCase{"1234",    std::nullopt},
      ValidatedConfigErrorMessagePresentCase{"12-ab",   std::nullopt},
      ValidatedConfigErrorMessagePresentCase{"0000-XP", std::nullopt}
    )
);

INSTANTIATE_TEST_SUITE_P(
    InvalidNodeIds,
    NodeIdValidationTest,
    ::testing::Values(
      ValidatedConfigErrorMessagePresentCase{"",        std::optional<std::string>("Node id:  not valid.")},
      ValidatedConfigErrorMessagePresentCase{"12345",   std::optional<std::string>("Node id: 12345 not valid.")},
      ValidatedConfigErrorMessagePresentCase{"abc",     std::optional<std::string>("Node id: abc not valid.")},
      ValidatedConfigErrorMessagePresentCase{"12-",     std::optional<std::string>("Node id: 12- not valid.")},
      ValidatedConfigErrorMessagePresentCase{"12-a",    std::optional<std::string>("Node id: 12-a not valid.")},
      ValidatedConfigErrorMessagePresentCase{"12-abc",  std::optional<std::string>("Node id: 12-abc not valid.")},
      ValidatedConfigErrorMessagePresentCase{"12-1a",   std::optional<std::string>("Node id: 12-1a not valid.")},
      ValidatedConfigErrorMessagePresentCase{" 12, 12", std::optional<std::string>("Node id:  12, 12 not valid.")}
    )
);

TEST_P(CLIParsingTest, ThrowsCerainError) {
  const auto& [input, expected] = GetParam();

  kvstore::setAppArguments(app, conf); 

  try {
  auto args = stringsToCliArgs(input);
  app.parse(args.first, args.second);
  } catch(const CLI::Error& e) {
    EXPECT_EQ(e.get_name(), expected);
  }
}

INSTANTIATE_TEST_SUITE_P(
    InvalidCLIArguments,
    CLIParsingTest,
    ::testing::Values(
      ParsedArgumensThrowCorrectErrorCase{{"node_test", "--id", "10", "--port", "0"}            , "ValidationError"},
      ParsedArgumensThrowCorrectErrorCase{{"node_test", "--id", "10", "--port", "65536"}        , "ValidationError"},
      ParsedArgumensThrowCorrectErrorCase{{"node_test", "--id", "10", "--port", "abc"}          , "ValidationError"},
      ParsedArgumensThrowCorrectErrorCase{{"node_test", "--id", "10", "--log-level", "verbose"} , "ValidationError"},
      ParsedArgumensThrowCorrectErrorCase{{"node_test", "--log-level", "info"}                  , "RequiredError"},
      ParsedArgumensThrowCorrectErrorCase{{"node_test", "--id", "1", "--foo"}                   , "ExtrasError"}
    )
);

TEST_F(ConfigTest, ParsedArgumensThrowCorrectError) {
  kvstore::setAppArguments(app, conf); 

  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "7"});
    app.parse(args.first, args.second);
  });

  ASSERT_EQ(conf.node_id, "7");

  resetConfig();

  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "10", "-p", "1"});
    app.parse(args.first, args.second);
  });

  ASSERT_EQ(conf.port, 1);

  resetConfig();

  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "10", "--port", "65535"});
    app.parse(args.first, args.second);
  });

  ASSERT_EQ(conf.port, 65535);

  resetConfig();

  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "10", "--log-level", "warn"});
    app.parse(args.first, args.second);
  });

  ASSERT_EQ(conf.log_level, "warn");
}

TEST_F(ConfigTest, EnvVariablesCorrectlyParsed) {
  kvstore::setAppArguments(app, conf);  
  setenv("KV_NODE_ID", "8", 1);
  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test"});
    app.parse(args.first, args.second);
  });
  ASSERT_EQ(conf.node_id, "8");
  unsetenv("KV_NODE_ID");

  resetConfig();

  setenv("KV_PORT", "1000", 1);
  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "1"});
    app.parse(args.first, args.second);
  });
  ASSERT_EQ(conf.node_id, "1");
  unsetenv("KV_PORT");

  resetConfig();

  setenv("KV_PORT", "1000", 1);
  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "1", "-p", "8123"});
    app.parse(args.first, args.second);
  });
  ASSERT_EQ(conf.port, 8123);
  unsetenv("KV_PORT");

  resetConfig();

  setenv("KV_LOG_LEVEL", "foo", 1);
  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "1"});
    app.parse(args.first, args.second);
  });
  unsetenv("KV_LOG_LEVEL");
}

TEST_F(ConfigTest, LoadValuesNoId) {
  kvstore::setAppArguments(app, conf);

  fs::path file = dir / "node.ini";
  std::ofstream(file) << "port = 5000\n" << "log-level = warn\n";

  app.parse("node_test --id 5 --config " + file.string(), true);
  
  EXPECT_EQ(conf.port, 5000);
  EXPECT_EQ(conf.log_level, "warn");
}

TEST_F(ConfigTest, LoadAllValues) {
  kvstore::setAppArguments(app, conf);

  fs::path file = dir / "node.ini";
  std::ofstream(file) << "id = 12-ab\n" << "port = 50\n" << "log-level = warn\n";

  app.parse("node_test --config " + file.string(), true);
  
  EXPECT_EQ(conf.node_id, "12-ab");
  EXPECT_EQ(conf.port, 50);
  EXPECT_EQ(conf.log_level, "warn");
}

TEST_F(ConfigTest, CLIWinsWithConfFile) {
  kvstore::setAppArguments(app, conf);

  fs::path file = dir / "node.ini";
  std::ofstream(file) << "port = 1000\n";

  app.parse("node_test --id 10 --port 5000 --config " + file.string(), true);
  
  EXPECT_EQ(conf.port, 5000);
}

TEST_F(ConfigTest, ConfFIleWinsWithEnvVar) {
  kvstore::setAppArguments(app, conf);

  fs::path file = dir / "node.ini";
  std::ofstream(file) << "log-level = debug\n";

  setenv("KV_LOG_LEVEL", "warn", 1);

  app.parse("node_test --id 5 --config " + file.string(), true);
  
  EXPECT_EQ(conf.log_level, "debug");
  unsetenv("KV_PORT");
}

TEST_F(ConfigTest, UnknownVariableInConfThrowsError) {
  kvstore::setAppArguments(app, conf);

  fs::path file = dir / "node.ini";
  std::ofstream(file) << "iddd = 1\n";

  ASSERT_THROW({
  app.parse("node_test --id 10 --config " + file.string(), true);
  }, CLI::ConfigError);
}

TEST_F(ConfigTest, ConfigFileCorrectlyParsed) {
  kvstore::setAppArguments(app, conf);

  ASSERT_THROW({
  app.parse("node_test --id 10 --config non_existent.file", true);
  }, CLI::FileError);
}

TEST_F(ConfigTest, NoConfigDoesNotThrowError) {
  kvstore::setAppArguments(app, conf);
  
  ASSERT_NO_THROW({
    app.parse("node_test --id 10", true);
  });
}

TEST_F(ConfigTest, CorrectExitCodes) {
  kvstore::setAppArguments(app, conf);

  auto args = stringsToCliArgs({"node_test", "--id", "1"});
  kvstore::ExitCodes error_code = kvstore::parseArgs(app, args.first, args.second);
  
  EXPECT_EQ(error_code, kvstore::ExitCodes::kSuccess);
}