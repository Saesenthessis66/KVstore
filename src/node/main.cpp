#include <iostream>
#include <string>

#include "common/log.h"

int main() {
  logger::LogConfig::setLevel(logger::Level::INFO);
  logger::LogConfig::setNodeID("abs");
  std::string msg = "Michal";
  std::cout << logger::LogConfig::write(logger::Level::WARN, msg) << std::endl;
  return 0;
}
