# Command-line entry point: Classy.

add_executable(Classy src/Classy.cpp)
target_link_libraries(Classy PRIVATE classy_validity classy_semantics)

set_target_properties(Classy
  PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
