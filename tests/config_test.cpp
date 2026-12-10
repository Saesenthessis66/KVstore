#include <stdlib.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>
#include <string>
#include <thread>
#include <vector>

#include <CLI/App.hpp>
#include <gtest/gtest.h>

#include "common/cli.h"
#include "common/config.h"

namespace fs = std::filesystem;

class ConfigTest : public ::testing::Test {
 protected:
  CLI::App* app;
  kvstore::Config* conf;

  std::vector<char*> ptrs;

  fs::path dir;

  void SetUp() override {
    app = new CLI::App{"test app"};
    conf = new kvstore::Config();

    const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
    dir = fs::path(::testing::TempDir()) /
          (std::string(info->test_suite_name()) + "_" + info->name());

    fs::create_directories(dir);
  }

  void TearDown() override {
    delete(app);
    delete(conf);

    fs::remove_all(dir);
  }

  void resetConfig() {
    delete(conf);
    conf = new kvstore::Config();
  }

  std::pair<int, char**> stringsToCliArgs(std::initializer_list<const char*> args) {
    ptrs.clear();
    std::vector<std::string> strs(args.begin(), args.end());
    for(auto& s : strs) {
      ptrs.push_back(s.data());
    }
    ptrs.push_back(nullptr);  
    return std::make_pair(static_cast<int>(strs.size()), ptrs.data());
  }
};

TEST_F(ConfigTest, ValidatedConfigErrorMessagePresent) {
  std::optional<std::string> validation_error_string; 
  
  conf->node_id = "1234";
  validation_error_string = validateConfig(*conf);
  ASSERT_EQ(validation_error_string, std::nullopt);

  conf->node_id = "12-ab";
  validation_error_string = validateConfig(*conf);
  ASSERT_EQ(validation_error_string, std::nullopt);

  conf->node_id = "";
  validation_error_string = validateConfig(*conf);
  ASSERT_NE(validation_error_string, std::nullopt);

  conf->node_id = "12345";
  validation_error_string = validateConfig(*conf);
  ASSERT_NE(validation_error_string, std::nullopt);

  conf->node_id = "abc";
  validation_error_string = validateConfig(*conf);
  ASSERT_NE(validation_error_string, std::nullopt);

  conf->node_id = "12-";
  validation_error_string = validateConfig(*conf);
  ASSERT_NE(validation_error_string, std::nullopt);

  conf->node_id = "12-1a";
  validation_error_string = validateConfig(*conf);
  ASSERT_NE(validation_error_string, std::nullopt);

  conf->node_id = " 12 ";
  validation_error_string = validateConfig(*conf);
  ASSERT_NE(validation_error_string, std::nullopt);
}

TEST_F(ConfigTest, ParsedArgumensThrowCorrectError) {
  kvstore::setAppArguments(*app, *conf);  

  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "7"});
    app->parse(args.first, args.second);
  });

  resetConfig();

  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "10", "-p", "1"});
    app->parse(args.first, args.second);
  });

  resetConfig();

  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "10", "--port", "65535"});
    app->parse(args.first, args.second);
  });

  resetConfig();

  ASSERT_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "10", "--port", "0"});
    app->parse(args.first, args.second);
  }, CLI::ValidationError);

  resetConfig();

  ASSERT_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "10", "--port", "65536"});
    app->parse(args.first, args.second);
  }, CLI::ValidationError);

  resetConfig();

  ASSERT_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "10", "--port", "abc"});
    app->parse(args.first, args.second);
  }, CLI::ValidationError);

  resetConfig();

  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "10", "--log-level", "warn"});
    app->parse(args.first, args.second);
  });

  resetConfig();

  ASSERT_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "10", "--log-level", "verbose"});
    app->parse(args.first, args.second);
  }, CLI::ValidationError);

  resetConfig();

  ASSERT_THROW({
    auto args = stringsToCliArgs({"node_test", "--log-level", "info"});
    app->parse(args.first, args.second);
  }, CLI::RequiredError);

  resetConfig();

  ASSERT_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "1", "-foo"});
    app->parse(args.first, args.second);
  }, CLI::ExtrasError);
}

TEST_F(ConfigTest, EnvVariablesCorrectlyParsed) {
  kvstore::setAppArguments(*app, *conf);  
  setenv("KV_NODE_ID", "8", 1);
  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test"});
    app->parse(args.first, args.second);
  });
  unsetenv("KV_NODE_ID");

  resetConfig();

  setenv("KV_PORT", "1000", 1);
  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "1"});
    app->parse(args.first, args.second);
  });
  unsetenv("KV_PORT");

  resetConfig();

  setenv("KV_PORT", "1000", 1);
  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "1", "-p", "8123"});
    app->parse(args.first, args.second);
  });
  unsetenv("KV_PORT");

  resetConfig();

  setenv("KV_LOG_LEVEL", "foo", 1); // should throw xd
  ASSERT_NO_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "1"});
    app->parse(args.first, args.second);
  });
  unsetenv("KV_LOG_LEVEL");
}

TEST_F(ConfigTest, ConfigFileCorrectlyParsed) {
  kvstore::setAppArguments(*app, *conf);

  fs::path file = dir / "node.ini";
  std::ofstream(file) << "id = 1\n";

  app->parse("node_test --config " + file.string(), true);
  
  EXPECT_EQ(conf->node_id, "1");
}