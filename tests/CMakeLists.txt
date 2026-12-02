add_executable(log_test log_test.cpp)
target_link_libraries(log_test PRIVATE GTest::gtest_main)
target_link_libraries(log_test PRIVATE kv_common)

include(GoogleTest)
gtest_discover_tests(log_test)
