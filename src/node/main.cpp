#include "common/cli.h"
#include "common/log.h"

int main(int argc, char** argv) {
  kvstore::Config conf;
  int config_error = static_cast<int>(kvstore::initConfig(conf, argc, argv));
  if ( config_error ){
    return config_error;
  }
  KV_LOG_INFO("Port: {} node ID: {}", conf.port, conf.node_id);
  return 0;
}
