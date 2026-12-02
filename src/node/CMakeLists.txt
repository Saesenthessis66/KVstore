add_executable(node main.cpp)
target_link_libraries(node PRIVATE kv_common CLI11::CLI11)
