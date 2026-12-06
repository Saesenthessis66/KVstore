set(SOURCE_FILES log.cpp log.h config.h cli.h cli.cpp)
add_library(kv_common STATIC ${SOURCE_FILES})
target_link_libraries(kv_common PUBLIC CLI11::CLI11)
