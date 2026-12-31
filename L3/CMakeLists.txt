cmake_minimum_required(VERSION 3.16)
project(plp_mixed CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

enable_testing()
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# One library per layer (ast / validity / semantics); entry points live in apps/.
add_subdirectory(sexp)
add_subdirectory(classy)
add_subdirectory(module)
add_subdirectory(type)
add_subdirectory(mixed)
add_subdirectory(apps)
