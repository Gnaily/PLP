# Mixed: union types, subsumption, if-splitting and type erasure.

add_library(mixed_ast STATIC
  src/ast/Type.cpp
  src/ast/AstParser.cpp)
target_link_libraries(mixed_ast PUBLIC classy_ast)

add_library(mixed_validity STATIC
  src/validity/Validity.cpp
  src/validity/TypeCheck.cpp)
target_link_libraries(mixed_validity PUBLIC mixed_ast module_validity classy_validity)

add_library(mixed_semantics STATIC
  src/semantics/Erase.cpp
  src/semantics/SoundLink.cpp
  src/semantics/Proxy.cpp
  src/semantics/ProxyMachine.cpp)
target_link_libraries(mixed_semantics PUBLIC mixed_ast module_ast module_semantics classy_semantics)

add_executable(test_mixed tests/test_mixed.cpp)
target_link_libraries(test_mixed PRIVATE mixed_validity mixed_semantics)
add_test(NAME mixed COMMAND test_mixed)

add_executable(test_proxy tests/test_proxy.cpp)
target_compile_definitions(test_proxy PRIVATE MIXED_DATA_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries(test_proxy PRIVATE mixed_validity mixed_semantics)
add_test(NAME proxy COMMAND test_proxy)
add_test(NAME mixed_fixtures COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_tests.sh)
add_test(NAME mixed_sound_fixtures COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_sound_tests.sh)
