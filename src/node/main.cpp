#include <iostream>
#include <string>
#include <cstdlib>

#include "common/log.h"

int main() {
  if (std::getenv("KV_LOG_LEVEL") != nullptr) {
    logger::Level level = logger::parseString(std::getenv("KV_LOG_LEVEL"));
    logger::LogConfig::setLevel(level);
  }

  if (std::getenv("KV_NODE_ID") != nullptr) {
    logger::LogConfig::setNodeID(std::getenv("KV_NODE_ID"));
  }

  std::string msg = "Michal";
  KV_LOG_DEBUG(msg);
  KV_LOG_INFO(msg);
  KV_LOG_WARN(msg);
  KV_LOG_ERROR(msg);
  return 0;
}
