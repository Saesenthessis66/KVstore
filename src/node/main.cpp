#include <optional>

#include "common/cli.h"
#include "common/log.h"

int main(int argc, char** argv) {
  kvstore::Config conf;

  std::optional<kvstore::ExitCodes> config_exit_code = 
    kvstore::initConfig(conf, argc, argv);

  if (config_exit_code) {
    return static_cast<int>(*config_exit_code);
  }

  logger::LogConfig::setLevel(logger::parseString(conf.log_level));
  logger::LogConfig::setNodeId(conf.node_id);
  KV_LOG_INFO("Port: {} node ID: {}", conf.port, conf.node_id);

  return 0;
}
