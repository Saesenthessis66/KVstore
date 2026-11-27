#include "log.h"

#include <format>
#include <chrono>
#include <iostream>
#include <syncstream>
#include <unistd.h>

namespace {
std::string_view _toFixed(logger::Level level) {
  switch (level) {
    case logger::Level::Debug:
      return "DBG";
    case logger::Level::Info:
      return "INF";
    case logger::Level::Warn:
      return "WAR";
    case logger::Level::Error:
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

std::string_view tid() {
  thread_local const std::string id = std::to_string(gettid());
  return id;
}
} // namespace

logger::Level logger::parseString(std::string_view s)
{
  if (s == "debug") {
    return logger::Level::Debug;
  }
  if (s == "info") {
    return logger::Level::Info;
  }
  if (s == "warn") {
    return logger::Level::Warn;
  }
  if (s == "error") {
    return logger::Level::Error;
  }
  LOG_WARN("Unknown log level input. Setting up INFO level.");
  return logger::Level::Info;
}

void logger::LogConfig::writeLogLine(Level level, std::string_view msg)
{
  std::osyncstream(std::cerr) << std::format("{} {} [NODE_ID: {}] [TID: {}] {}\n",timestamp(), _toFixed(level), logger::LogConfig::_nodeId, tid(), msg);
}
