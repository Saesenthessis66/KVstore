#include <iostream>
#include <string>

#include "common/log.h"

int main() {
  logger::LogConfig::setLevel(logger::Level::Info); // api is ready for argument from cmd, i will add this later ;D
  logger::LogConfig::setNodeID("abs");
  std::string msg = "Michal";
  LOG_DEBUG(msg);
  LOG_INFO(msg);
  LOG_WARN(msg);
  LOG_ERROR(msg);
  return 0;
}
