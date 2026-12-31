# Modules: syntax, module validity and linking.

add_library(module_ast STATIC
  src/ast/AstParser.cpp
  src/ast/AstCopy.cpp)
target_link_libraries(module_ast PUBLIC classy_ast)

# Single-module checks reuse classy checkValidity with stub classes and a packed Program.
add_library(module_validity STATIC src/validity/Validity.cpp)
target_link_libraries(module_validity PUBLIC module_ast classy_validity)

add_library(module_semantics STATIC
  src/semantics/ExportMap.cpp
  src/semantics/Linker.cpp)
target_link_libraries(module_semantics PUBLIC module_ast)

foreach(t test_module_ast test_export_map test_linker)
  add_executable(${t} tests/${t}.cpp)
  target_link_libraries(${t} PRIVATE module_validity module_semantics)
  add_test(NAME ${t} COMMAND ${t})
endforeach()
add_test(NAME module_fixtures COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_tests.sh)
