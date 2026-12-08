#include <iostream>
#include <regex>
#include <string>
#include <thread>
#include <vector>

#include <CLI/App.hpp>
#include <gtest/gtest.h>

#include "common/cli.h"
#include "common/config.h"

class ConfigTest : public ::testing::Test {
 protected:
  CLI::App* app;
  kvstore::Config* conf;

  std::vector<char*> ptrs;

  void SetUp() override {
    app = new CLI::App{"test app"};
    conf = new kvstore::Config();
  }

  void TearDown() override {
    delete(app);
    delete(conf);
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

  ASSERT_THROW({
    auto args = stringsToCliArgs({"node_test", "--id", "1", "-foo"});
    app->parse(args.first, args.second);
  }, CLI::ExtrasError);
}