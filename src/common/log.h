#include <string>
#include <string_view>

#ifndef COMMON_LOG_H
#define COMMON_LOG_H

#define KV_LOG_DEBUG(msg) do {if (logger::LogConfig::level() <= logger::Level::KV_Debug) logger::LogConfig::writeLogLine(logger::Level::KV_Debug, msg); } while (0)
#define KV_LOG_INFO(msg)  do {if (logger::LogConfig::level() <= logger::Level::KV_Info)  logger::LogConfig::writeLogLine(logger::Level::KV_Info,  msg); } while (0)
#define KV_LOG_WARN(msg)  do {if (logger::LogConfig::level() <= logger::Level::KV_Warn)  logger::LogConfig::writeLogLine(logger::Level::KV_Warn,  msg); } while (0)
#define KV_LOG_ERROR(msg) do {if (logger::LogConfig::level() <= logger::Level::KV_Error) logger::LogConfig::writeLogLine(logger::Level::KV_Error, msg); } while (0)

namespace logger {
enum class Level {
  KV_Debug, KV_Info, KV_Warn, KV_Error
};

Level parseString(std::string_view s);

class LogConfig {
 public:
  static void setLevel(Level level) { _level = level; }
  static Level level() { return _level; }
  static void setNodeID(std::string_view nodeId) { _nodeId = nodeId; }
  static void writeLogLine(Level level, std::string_view msg);
 private:
  LogConfig() = default;
  inline static Level _level = Level::KV_Info;
  inline static std::string _nodeId = "?";
};
} // namespace logger

#endif // COMMON_LOG_H