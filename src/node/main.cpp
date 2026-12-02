#include <CLI/CLI.hpp>

#include "common/log.h"
#include "common/config.h"

int main(int argc, char** argv) {
  kvstore::Config conf;
  CLI::App app{"KVstore"};

  app.add_option("--id", conf.node_id, "Node ID")->required();

  app.add_option("-p,--port", conf.port, "Listen port")
    ->check(CLI::Range(kvstore::kMinPort, kvstore::kMaxPort))
    ->capture_default_str();

  app.add_option("--log-level", conf.log_level, "Log level")
    ->check(CLI::IsMember({"debug", "info", "warn", "error"}))
    ->envname("KV_LOG_LEVEL")
    ->capture_default_str();

  CLI11_PARSE(app, argc, argv);

  logger::LogConfig::setLevel(logger::parseString(conf.log_level));
  logger::LogConfig::setNodeId(conf.node_id);

  KV_LOG_INFO("cli args: node id: {}, log level: {}, port: {}", 
    conf.node_id, conf.log_level, conf.port);

  return 0;
}
