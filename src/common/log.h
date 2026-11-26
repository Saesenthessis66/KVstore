#include <string>
#include <string_view>

#ifndef COMMON_LOG_H
#define COMMON_LOG_H

#define LOG_DEBUG(msg) do {if (logger::LogConfig::level() <= logger::Level::Debug) logger::LogConfig::writeLogLine(logger::Level::Debug, msg); } while (0)
#define LOG_INFO(msg)  do {if (logger::LogConfig::level() <= logger::Level::Info)  logger::LogConfig::writeLogLine(logger::Level::Info,  msg); } while (0)
#define LOG_WARN(msg)  do {if (logger::LogConfig::level() <= logger::Level::Warn)  logger::LogConfig::writeLogLine(logger::Level::Warn,  msg); } while (0)
#define LOG_ERROR(msg) do {if (logger::LogConfig::level() <= logger::Level::Error) logger::LogConfig::writeLogLine(logger::Level::Error, msg); } while (0)

namespace logger {
enum class Level {
  Debug, Info, Warn, Error
};

Level parseString(std::string_view s);

class LogConfig {
 public:
  static void setLevel(Level level) { _level = level; }
  static Level level() { return _level; }
  static void setNodeID(std::string_view nodeId) { _nodeId = nodeId; }
  static std::string writeLogLine(Level level, std::string_view msg);
 private:
  LogConfig() = default;
  inline static Level _level = Level::Info;
  inline static std::string _nodeId = "?";
};
} // namespace logger

#endif // COMMON_LOG_H