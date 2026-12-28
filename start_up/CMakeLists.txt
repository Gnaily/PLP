cmake_minimum_required(VERSION 3.16)
project(plp_start_up CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

add_library(sexp STATIC src/SimpleSexpr.cpp src/Parser.cpp src/Counter.cpp)
target_include_directories(sexp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# 和参考仓库一致：可执行文件落在 bin/Count
add_executable(Count src/Count.cpp)
target_link_libraries(Count PRIVATE sexp)
set_target_properties(Count PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)

enable_testing()
add_executable(test_count tests/test_count.cpp)
target_link_libraries(test_count PRIVATE sexp)
add_test(NAME count COMMAND test_count)
