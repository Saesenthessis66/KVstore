#include "common/cli.h"

#include <regex>
#include <string>

#include "common/log.h"

namespace kvstore {

ExitCodes initConfig(Config& conf, int argc, const char* const* argv) {
  CLI::App app{"KVstore"};
  setAppArguments(app, conf);

  ExitCodes error_code = parseArgs(app, argc, argv);

  if (error_code != ExitCodes::kSuccess) {
    if (error_code == ExitCodes::kHelpCall) {
      return ExitCodes::kSuccess;
    }
    return error_code;
  }

  std::optional<std::string> validation_error_string = validateConfig(conf);
  if (validation_error_string) {
    KV_LOG_ERROR("Config validation error: {}", *validation_error_string);
    return ExitCodes::kBadConfig;
  }

  return ExitCodes::kSuccess;
}

void setAppArguments(CLI::App& app, Config& conf) {
  app.add_option("--id", conf.node_id, "Node ID")->required()
    ->envname("KV_NODE_ID");

  app.add_option("-p,--port", conf.port, "Listen port")
    ->check(CLI::Range(kMinPort, kMaxPort))
    ->capture_default_str()
    ->envname("KV_PORT");

  app.add_option("--log-level", conf.log_level, "Log level")
    ->check(CLI::IsMember({"debug", "info", "warn", "error"}))
    ->envname("KV_LOG_LEVEL")
    ->capture_default_str();

  app.set_config("--config", "node.ini", "Read a config file");
  app.allow_config_extras(false);
}

ExitCodes parseArgs(CLI::App &app, int argc, const char *const *argv) {
  try {
    app.parse(argc, argv);
  } catch (const CLI::CallForHelp& e) {
    app.exit(e);
    return ExitCodes::kHelpCall;
  } catch (const CLI::FileError& e) {
    app.exit(e);
    return ExitCodes::kBadConfig;
  } catch (const CLI::ConfigError& e) {
    app.exit(e);
    return ExitCodes::kBadConfig;
  } catch (const CLI::ParseError& e) {
    app.exit(e);
    return ExitCodes::kBadArg;
  }
  return ExitCodes::kSuccess;
}

std::optional<std::string> validateConfig(const Config& conf) {
  static const std::regex& kNodeId = 
    *new std::regex(R"(\d{1,4}(?:-[a-zA-Z]{2})?)");

  if (!std::regex_match(conf.node_id, kNodeId)) {
    return "Node id: " + conf.node_id + " not valid.";
  }
  return std::nullopt;
}
}  // namespace kvstore
