# Command-line entry points: Classy and Module.

add_executable(Classy src/Classy.cpp)
target_link_libraries(Classy PRIVATE classy_validity classy_semantics)

add_executable(Module src/Module.cpp)
target_link_libraries(Module PRIVATE module_validity module_semantics classy_semantics)

set_target_properties(Classy Module
  PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
