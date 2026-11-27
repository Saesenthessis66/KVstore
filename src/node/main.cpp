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
  LOG_DEBUG(msg);
  LOG_INFO(msg);
  LOG_WARN(msg);
  LOG_ERROR(msg);
  return 0;
}
