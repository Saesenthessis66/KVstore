#include <CLI/CLI.hpp>

#include "common/log.h"
#include "common/config.h"

int main(int argc, char** argv) {

  // todo pack to functions {
  kvstore::Config conf;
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

  app.set_config("--config", "node.conf", "Read a config file");
  app.allow_config_extras(false);

  kvstore::ErrorCodes error_code = kvstore::parseArgs(app, argc, argv);
  
  if ( error_code != kvstore::ErrorCodes::kSuccess) {
    return ( error_code == kvstore::ErrorCodes::kHelpCall ? kvstore::ErrorCodes::kSuccess : error_code);
  }

  std::optional<std::string> validation_error_string = kvstore::validateConfig(conf);
  if ( validation_error_string ) {
    KV_LOG_ERROR("Config validation error: {}", *validation_error_string);
    return kvstore::ErrorCodes::kBadConfig;
  }

  logger::LogConfig::setLevel(logger::parseString(conf.log_level));
  logger::LogConfig::setNodeId(conf.node_id);

  KV_LOG_INFO("App args: node id: {}, log level: {}, port: {}", 
    conf.node_id, conf.log_level, conf.port);
  // }
  return 0;
}
