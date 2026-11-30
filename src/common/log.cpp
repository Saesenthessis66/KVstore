#include "common/log.h"

#include <unistd.h>

#include <chrono>

namespace {
std::string_view levelName(logger::Level level) {
  switch (level) {
    case logger::Level::kDebug:
      return "DBG";
    case logger::Level::kInfo:
      return "INF";
    case logger::Level::kWarn:
      return "WAR";
    case logger::Level::kError:
      return "ERR";
  }
  return "INF";
}

std::string timestamp() {
  auto now = std::chrono::floor<std::chrono::milliseconds>(
    std::chrono::system_clock::now());
  return std::format("{:%FT%TZ}", now);
}

std::string_view tid() {
  thread_local const std::string id = std::to_string(gettid());
  return id;
}
}  // namespace

logger::Level logger::parseString(std::string_view s) {
  if (s == "debug") {
    return logger::Level::kDebug;
  }
  if (s == "info") {
    return logger::Level::kInfo;
  }
  if (s == "warn") {
    return logger::Level::kWarn;
  }
  if (s == "error") {
    return logger::Level::kError;
  }
  KV_LOG_WARN("Unknown log level '{}', using info", s);
  return logger::Level::kInfo;
}

logger::Level logger::LogConfig::level() {
  return level_;
}

void logger::LogConfig::setNodeId(std::string_view nodeId) {
  std::scoped_lock lock{mtx_};
  nodeId_ = nodeId;
}

void logger::LogConfig::setOutput(std::ostream *out) {
  std::scoped_lock lock{mtx_};
  out_ = out;
}

void logger::LogConfig::writeLogLine(Level level, std::string_view msg) {
  std::string log = std::format(
    "{} {} [NODE_ID: {}] [TID: {}] {}\n", timestamp(), levelName(level), nodeId_, tid(), msg
  );

  std::scoped_lock lock{mtx_};

  *out_ << log;
}
