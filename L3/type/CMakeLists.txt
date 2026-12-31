# Types: syntax, Shape/type checking and type erasure.

add_library(type_ast STATIC
  src/ast/Type.cpp
  src/ast/AstParser.cpp)
target_link_libraries(type_ast PUBLIC classy_ast module_ast)

add_library(type_validity STATIC
  src/validity/Validity.cpp
  src/validity/TypeCheck.cpp)
target_link_libraries(type_validity PUBLIC type_ast module_validity classy_validity)

add_library(type_semantics STATIC src/semantics/Erase.cpp)
target_link_libraries(type_semantics PUBLIC type_ast module_ast)

add_test(NAME type_fixtures COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_tests.sh)
