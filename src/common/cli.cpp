#include "common/cli.h"

#include <regex>
#include <string>

#include "common/log.h"

kvstore::ErrorCodes kvstore::initConfig(Config& conf, int argc, const char *const *argv)
{
  CLI::App app{"KVstore"};

  app.add_option("--id", conf.node_id, "Node ID")->required()
  ->envname("KV_NODE_ID");

  app.add_option("-p,--port", conf.port, "Listen port")
    ->check(CLI::Range(kvstore::kMinPort, kvstore::kMaxPort))
    ->capture_default_str()
    ->envname("KV_PORT");

  app.add_option("--log-level", conf.log_level, "Log level")
    ->check(CLI::IsMember({"debug", "info", "warn", "error"}))
    ->envname("KV_LOG_LEVEL")
    ->capture_default_str();

  app.set_config("--config", kConfigFile, "Read a config file");
  app.allow_config_extras(false);

  kvstore::ErrorCodes error_code = kvstore::parseArgs(app, argc, argv);
  
  if ( error_code != kvstore::ErrorCodes::kSuccess) {
    return error_code;
  }

  std::optional<std::string> validation_error_string = kvstore::validateConfig(conf);
  if ( validation_error_string ) {
    KV_LOG_ERROR("Config validation error: {}", *validation_error_string);
    return kvstore::ErrorCodes::kBadConfig;
  }

  logger::LogConfig::setLevel(logger::parseString(conf.log_level));
  logger::LogConfig::setNodeId(conf.node_id);

  return kvstore::ErrorCodes::kSuccess;
}

kvstore::ErrorCodes kvstore::parseArgs(CLI::App &app, int argc, const char *const *argv)
{
  try
  {
    app.parse(argc, argv);
  }
  catch (const CLI::CallForHelp &e)
  {
    app.exit(e);
    return ErrorCodes::kSuccess;
  }
  catch (const CLI::CallForVersion &e)
  {
    app.exit(e);
    return ErrorCodes::kSuccess;
  }
  catch (const CLI::FileError &e)
  {
    app.exit(e);
    return ErrorCodes::kBadConfig;
  }
  catch (const CLI::ConfigError &e)
  {
    app.exit(e);
    return ErrorCodes::kBadConfig;
  }
  catch (const CLI::ParseError &e)
  {
    app.exit(e);
    return ErrorCodes::kBadArg;
  }
  return ErrorCodes::kSuccess;
}

std::optional<std::string> kvstore::validateConfig(const kvstore::Config &conf)
{
  static const std::regex kNodeId(R"(\d{1,4}(?:-[a-zA-Z]{2})?)");

  if (!std::regex_match(conf.node_id, kNodeId)) {
    return "Node id: " + conf.node_id + " not valid.";
  }
  return std::nullopt;
}
