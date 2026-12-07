#ifndef COMMON_LOG_H_
#define COMMON_LOG_H_

#include <atomic>
#include <format>
#include <iostream>
#include <mutex>
#include <string>
#include <string_view>


#define KV_LOG_DEBUG(...) do {\
  if (logger::LogConfig::level() <= logger::Level::kDebug)\
  logger::LogConfig::writeLogLine(logger::Level::kDebug,\
    std::format(__VA_ARGS__));\
  } while (0)

#define KV_LOG_INFO(...)  do {\
  if (logger::LogConfig::level() <= logger::Level::kInfo)\
  logger::LogConfig::writeLogLine(logger::Level::kInfo,\
    std::format(__VA_ARGS__));\
  } while (0)

#define KV_LOG_WARN(...)  do {\
  if (logger::LogConfig::level() <= logger::Level::kWarn)\
  logger::LogConfig::writeLogLine(logger::Level::kWarn,\
    std::format(__VA_ARGS__));\
  } while (0)

#define KV_LOG_ERROR(...) do {\
  if (logger::LogConfig::level() <= logger::Level::kError)\
  logger::LogConfig::writeLogLine(logger::Level::kError,\
    std::format(__VA_ARGS__));\
  } while (0)

namespace logger {
enum class Level {
  kDebug, kInfo, kWarn, kError
};

Level parseString(std::string_view s);

class LogConfig {
 public:
  static void setLevel(Level level) { level_ = level; }
  static Level level();
  static void setNodeId(std::string_view nodeId);
  static void setOutput(std::ostream* out);
  static void writeLogLine(Level level, std::string_view msg);
 private:
  LogConfig() = default;
  inline static std::ostream *out_ = &std::cerr;
  inline static std::atomic<Level> level_ = Level::kInfo;
  inline static std::string nodeId_ = "?";
  inline static std::mutex mtx_ = std::mutex{};
};
}  // namespace logger

#endif  // COMMON_LOG_H_