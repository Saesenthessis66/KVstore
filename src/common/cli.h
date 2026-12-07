#ifndef COMMON_CLI_H_
#define COMMON_CLI_H_

#include <optional>
#include <string>

#include <CLI/CLI.hpp>

#include "common/config.h"

namespace kvstore {

enum class ExitCodes {
  kSuccess = 0, kHelpCall = 255, kAppFailure = 70, kBadArg = 64, kBadConfig = 78
};

ExitCodes initConfig(Config& conf, int argc, const char* const* argv);
void setAppArguments(CLI::App& app, Config& conf);
ExitCodes parseArgs(CLI::App& app, int argc, const char* const* argv);
std::optional<std::string> validateConfig(const Config& conf);

}  // namespace kvstore
#endif  // COMMON_CLI_H_
