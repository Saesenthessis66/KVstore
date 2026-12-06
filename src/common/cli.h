#ifndef COMMON_CLI_H_
#define COMMON_CLI_H_

#include <optional>

#include <CLI/CLI.hpp>

#include "common/config.h"

namespace kvstore {

enum class ErrorCodes {
  kSuccess, kAppFailure, kBadArg = 64, kBadConfig = 78
};

ErrorCodes initConfig(Config& conf, int argc, const char *const *argv);
ErrorCodes parseArgs(CLI::App& app, int argc, const char *const *argv);
std::optional<std::string> validateConfig(const Config& conf);  

}// namespace kvstore
#endif // COMMON_CLI_H_
