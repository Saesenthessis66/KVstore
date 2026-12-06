#ifndef COMMON_CONFIG_H_
#define COMMON_CONFIG_H_

#include <string>

namespace kvstore {
constexpr int kDefaultPort = 2137;
constexpr int kMinPort = 1;
constexpr int kMaxPort = 65535;
constexpr std::string kConfigFile = "node.ini";

struct Config {
  int port = kDefaultPort;
  std::string node_id;
  std::string log_level = "info";
};
}  // namespace kvstore
#endif  // COMMON_CONFIG_H_
