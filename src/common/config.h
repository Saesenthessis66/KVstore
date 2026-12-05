#ifndef COMMON_CONFIG_H_
#define COMMON_CONFIG_H_

#include <regex>
#include <string>
#include <optional>

#include <CLI/CLI.hpp>

namespace kvstore {
constexpr int kDefaultPort = 2137;
constexpr int kMinPort = 1;
constexpr int kMaxPort = 65535;

enum ErrorCodes {
kSuccess, kHelpCall, kAppFailure, kBadArg = 64, kBadConfig = 78
};

ErrorCodes parseArgs(CLI::App& app, int argc, const char *const *argv) {
  auto config_file_name = app.get_config_ptr()->as<std::string>();
    if ( !std::filesystem::exists(config_file_name) ) {
      KV_LOG_WARN("Config file '{}' not found.", app.get_config_ptr()->as<std::string>());
    }

    try {
      app.parse(argc, argv);
    } catch(const CLI::CallForHelp &e) {
      app.exit(e);
      return ErrorCodes::kHelpCall;
    } catch(const CLI::CallForVersion &e) {
      app.exit(e);
      return ErrorCodes::kHelpCall;
    } catch(const CLI::FileError &e) {
      app.exit(e);
      return ErrorCodes::kBadConfig;
    } catch(const CLI::ConfigError &e) {
      app.exit(e);
      return ErrorCodes::kBadConfig;
    } catch(const CLI::ParseError &e) {
      app.exit(e);
      return ErrorCodes::kBadArg;
    }
  return ErrorCodes::kSuccess;
}

struct Config {
  int port = kDefaultPort;
  std::string node_id;
  std::string log_level = "info";
};

std::optional<std::string> validateConfig(const Config& conf) {
  const std::regex kNodeId(R"(^\d{1,4}(?:-[a-zA-Z]{2})?$)");

  if (!std::regex_match(conf.node_id, kNodeId)) {
    return "Node id: " + conf.node_id + " not valid.";
  }
  return std::nullopt;
}
}  // namespace kvstore
#endif  // COMMON_CONFIG_H_
