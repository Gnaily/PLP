# Classy: syntax, validity and CESK semantics.

add_library(classy_ast STATIC src/ast/AstParser.cpp src/ast/AstParserSupport.cpp)
target_link_libraries(classy_ast PUBLIC sexp)

add_library(classy_validity STATIC src/validity/Validity.cpp)
target_link_libraries(classy_validity PUBLIC classy_ast)

add_library(classy_semantics STATIC
  src/semantics/Numbers.cpp
  src/semantics/Runtime.cpp
  src/semantics/Instructions.cpp
  src/semantics/Machine.cpp)
target_link_libraries(classy_semantics PUBLIC classy_ast)

add_executable(test_classy tests/test_classy.cpp)
target_link_libraries(test_classy PRIVATE classy_validity classy_semantics)
add_test(NAME classy COMMAND test_classy)
add_test(NAME classy_fixtures COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_tests.sh)
