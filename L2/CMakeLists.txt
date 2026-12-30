cmake_minimum_required(VERSION 3.16)
project(l2 CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

# S-expression reader layer.
add_library(sexpr STATIC
  src/sexpr/SimpleSexpr.cpp
  src/sexpr/Sparser.cpp)
target_include_directories(sexpr PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# AST, validity, and CESK machine.
add_library(l2 STATIC
  src/ast/AstParser.cpp
  src/validity/Validity.cpp
  src/cesk/Numbers.cpp
  src/cesk/Machine.cpp)
target_link_libraries(l2 PUBLIC sexpr)

add_executable(L2 src/Main.cpp)
target_link_libraries(L2 PRIVATE l2)
set_target_properties(L2 PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)

enable_testing()
add_executable(test tests/test.cpp)
target_link_libraries(test PRIVATE l2)
add_test(NAME l2 COMMAND test)
