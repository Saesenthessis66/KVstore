#ifndef COMMON_LOG_H_
#define COMMON_LOG_H_

#include <format>
#include <string>
#include <string_view>


#define KV_LOG_DEBUG(...) do {if (logger::LogConfig::level() <= logger::Level::kDebug)\
  logger::LogConfig::writeLogLine(logger::Level::kDebug, std::format(__VA_ARGS__)); } while (0)

#define KV_LOG_INFO(...)  do {if (logger::LogConfig::level() <= logger::Level::kInfo)\
  logger::LogConfig::writeLogLine(logger::Level::kInfo,  std::format(__VA_ARGS__)); } while (0)

#define KV_LOG_WARN(...)  do {if (logger::LogConfig::level() <= logger::Level::kWarn)\
  logger::LogConfig::writeLogLine(logger::Level::kWarn,  std::format(__VA_ARGS__)); } while (0)

#define KV_LOG_ERROR(...) do {if (logger::LogConfig::level() <= logger::Level::kError)\
  logger::LogConfig::writeLogLine(logger::Level::kError, std::format(__VA_ARGS__)); } while (0)

namespace logger {
enum class Level {
  kDebug, kInfo, kWarn, kError
};

Level parseString(std::string_view s);

class LogConfig {
 public:
  static void setLevel(Level level) { level_ = level; }
  static Level level() { return level_; }
  static void setNodeId(std::string_view nodeId) { nodeId_ = nodeId; }
  static void writeLogLine(Level level, std::string_view msg);
 private:
  LogConfig() = default;
  inline static Level level_ = Level::kInfo;
  inline static std::string nodeId_ = "?";
};
}  // namespace logger

#endif  // COMMON_LOG_H_