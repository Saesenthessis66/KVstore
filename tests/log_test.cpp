#include "common/log.h"

#include <iostream>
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

void logLines(int thread_no) {
  for (int i = 0; i < 5; i++)
  {
    KV_LOG_INFO("Thread no: {} ,line no: {}", thread_no, i);
  }
}

TEST_F(LogTest, ConcurrentLinesDoNotInterleave) {

  std::thread t1(logLines, 1);
  std::thread t2(logLines, 2);

  t1.join();
  t2.join();

  EXPECT_EQ("xdd", ss.str());
}