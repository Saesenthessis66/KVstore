#include "common/log.h"

#include <cstdlib>

int main() {
  if (std::getenv("KV_LOG_LEVEL") != nullptr) {
    logger::Level level = logger::parseString(std::getenv("KV_LOG_LEVEL"));
    logger::LogConfig::setLevel(level);
  }

  if (std::getenv("KV_NODE_ID") != nullptr) {
    logger::LogConfig::setNodeId(std::getenv("KV_NODE_ID"));
  }

  int x = 13;
  KV_LOG_DEBUG("msg");
  KV_LOG_INFO("");
  KV_LOG_WARN("msg");
  KV_LOG_ERROR("To je: {}", x);
  return 0;
}
