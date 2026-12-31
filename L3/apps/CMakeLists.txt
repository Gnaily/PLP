# Command-line entry points: Classy, Module, Types, Mixed and MixedSound.

add_executable(Classy src/Classy.cpp)
target_link_libraries(Classy PRIVATE classy_validity classy_semantics)

add_executable(Module src/Module.cpp)
target_link_libraries(Module PRIVATE module_validity module_semantics classy_semantics)

add_executable(Types src/Types.cpp)
target_link_libraries(Types PRIVATE type_validity type_semantics module_semantics classy_semantics)

add_executable(Mixed src/Mixed.cpp)
target_link_libraries(Mixed PRIVATE mixed_validity mixed_semantics module_semantics classy_semantics)

add_executable(MixedSound src/MixedSound.cpp)
target_link_libraries(MixedSound PRIVATE mixed_validity mixed_semantics module_semantics classy_semantics)

set_target_properties(Classy Module Types Mixed MixedSound
  PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
