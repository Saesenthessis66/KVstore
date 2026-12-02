#include "common/log.h"

#include <iostream>
#include <regex>
#include <string>
#include <thread>

#include <gtest/gtest.h>

class LogTest : public ::testing::Test {
 protected:
  void SetUp() override {
    logger::LogConfig::setLevel(logger::Level::kDebug);
    logger::LogConfig::setNodeId("1");
    logger::LogConfig::setOutput(&ss);
  }

  void TearDown() override {
    logger::LogConfig::setOutput(&std::cerr);
  }

  std::stringstream ss;
};

void logLines(int numberOfLines, int threadNo) {
  for (int i = 0; i < numberOfLines; i++)
  {
    KV_LOG_INFO("Thread no: {} ,line no: {}", threadNo, i);
  }
}

TEST_F(LogTest, ConcurrentLinesDoNotInterleave) {
  int numberOfLines = 10000;
  int numberOfThreads = 8;

  std::vector<std::thread> threads;

  for (int i = 1; i <= numberOfThreads; i++) {
    threads.emplace_back(std::thread(logLines, numberOfLines, i));
  }

  for (std::thread& t : threads) t.join();

  std::vector<std::string> lines;
  const std::regex kLogLine(R"(^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}\.\d{3}Z (DBG|INF|WAR|ERR) \[NODE_ID: \d+] \[TID: \d+] Thread no: (\d+) ,line no: (\d+)$)");
  std::smatch m;
  std::set<std::pair<int, int>> seen;

  for (std::string line; std::getline(ss, line);) {
    lines.push_back(line);
    if (!std::regex_match(line, m, kLogLine)) {
    ADD_FAILURE() << "malformed line: " << line;
    continue;
    }

    int lineNo = std::stoi(m[2]);
    int threadNo = std::stoi(m[3]);

    if (!seen.insert({threadNo, lineNo}).second) {
      ADD_FAILURE() << "duplicate: " << line;
    }
  }

  ASSERT_EQ(lines.size(), numberOfThreads * numberOfLines);
}