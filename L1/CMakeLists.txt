cmake_minimum_required(VERSION 3.16)
project(L1 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

# Layers: sexp reader, ast parser, csk machine
add_library(sexp STATIC src/SimpleSexpr.cpp src/Parser.cpp)
target_include_directories(sexp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(ast STATIC src/AstParser.cpp)
target_link_libraries(ast PUBLIC sexp)

add_library(csk STATIC src/Numbers.cpp src/Machine.cpp)
target_link_libraries(csk PUBLIC ast)

add_executable(Csk src/CskMain.cpp)
target_link_libraries(Csk PRIVATE csk)

add_executable(test_csk tests/test_csk.cpp)
target_link_libraries(test_csk PRIVATE csk)

# Keep executable paths identical between Make and CMake builds.
set_target_properties(Csk test_csk PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)

enable_testing()
add_test(NAME csk COMMAND test_csk)
add_test(NAME fixtures COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_fixtures.sh $<TARGET_FILE:Csk>)
