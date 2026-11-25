#include "log.h"

#include <format>
#include <chrono>
#ifdef _WIN32
  #include <process.h>
#else
  #include <unistd.h>
#endif


namespace {
std::string_view _toFixed(logger::Level level) {
  switch (level) {
    case logger::Level::DEBUG:
      return "DEB";
    case logger::Level::INFO:
      return "INF";
    case logger::Level::WARN:
      return "WAR";
    case logger::Level::ERROR:
      return "ERR";
    default:
      return "INF";
  }
}

std::string timestamp() {
  auto now = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
  auto local = std::chrono::zoned_time{std::chrono::current_zone(), now};
  return std::format("{:%Y-%m-%d %H:%M:%S}", local);
}

const std::string_view pid() {
  static const std::string value = [] {
#ifdef _WIN32
    return std::to_string(_getpid());
#else
    return std::to_string(getpid());
#endif
  }();
  return value;
}
} // namespace

logger::Level logger::parseString(std::string_view s)
{
  if (s == "debug") {
    return logger::Level::DEBUG;
  }
  if (s == "info") {
    return logger::Level::INFO;
  }
  if (s == "warn") {
    return logger::Level::WARN;
  }
  if (s == "error") {
    return logger::Level::ERROR;
  }
  return logger::Level::INFO;
}

std::string logger::LogConfig::write(Level level, std::string_view msg)
{
  return std::format("{} [PID: {}] {} [NODE_ID: {}] {}",timestamp(), pid(),_toFixed(level), LogConfig::_nodeId, msg);
}
