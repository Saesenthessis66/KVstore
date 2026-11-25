#include <string>
#include <string_view>

#ifndef COMMON_LOG_H
#define COMMON_LOG_H

namespace logger {
enum class Level {
  DEBUG, INFO, WARN, ERROR
};

Level parseString(std::string_view s);

class LogConfig {
 public:
  static void setLevel(Level level) { _level = level; }
  static Level level() { return _level; }
  static void setNodeID(std::string_view nodeId) { _nodeId = nodeId; }
  static std::string write(Level level, std::string_view msg);
 private:
  LogConfig() = default;
  inline static Level _level = Level::WARN;
  inline static std::string _nodeId = "0";
};
} // namespace logger

#endif // COMMON_LOG_H