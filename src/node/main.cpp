#include "common/log.h"

#include <cstdlib>

int main() {
  char* env_log_level = std::getenv("KV_LOG_LEVEL");
  char* env_node_id = std::getenv("KV_NODE_ID");
  
  if (env_log_level != nullptr) {
    logger::Level level = logger::parseString(env_log_level);
    logger::LogConfig::setLevel(level);
  }

  if (env_node_id != nullptr) {
    logger::LogConfig::setNodeId(env_node_id);
  }

  int x = 13;
  KV_LOG_DEBUG("msg");
  KV_LOG_INFO("");
  KV_LOG_WARN("msg");
  KV_LOG_ERROR("To je: {}", x);
  return 0;
}
