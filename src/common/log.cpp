#include "log.h"

#include <format>

namespace {
std::string_view _toFixed(logger::Level level)
{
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
  return std::format("{} [{}] {}", _toFixed(level), LogConfig::_nodeId, msg);
}
