CPMAddPackage(
  NAME cpp-tree-sitter
  GIT_REPOSITORY https://github.com/nsumner/cpp-tree-sitter.git
  GIT_TAG v0.0.1
)
add_grammar_from_repo(tree-sitter-socialgaming                 
    https://github.com/nsumner/tree-sitter-socialgaming.git
    0.0.2                                                    
)

add_library(externallibs STATIC
  src/whereami.c
)
add_library(adapters
  src/Client.cpp
  src/GameCatalog.cpp
  src/JsonSpecification.cpp
  src/Server.cpp
  src/ServerConfig.cpp
  src/SpecificationTools.cpp
  src/TreeInterpreter.cpp
)


target_include_directories(externallibs
  PUBLIC
    $<INSTALL_INTERFACE:include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_include_directories(adapters
  PUBLIC
    $<INSTALL_INTERFACE:include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(adapters PUBLIC core nlohmann_json::nlohmann_json)

if (NETWORKING_EMSCRIPTEN_BUILD)
  target_link_libraries(adapters
    PUBLIC
    tree-sitter-socialgaming
    cpp-tree-sitter
    externallibs
    PRIVATE
      websocket.js
  )

else()
  target_link_libraries(adapters
    PUBLIC
      tree-sitter-socialgaming
      cpp-tree-sitter
      externallibs
    PRIVATE
      Boost::headers
  )
endif()

set_target_properties(adapters
                      PROPERTIES
                      LINKER_LANGUAGE CXX
)



install(TARGETS adapters
  ARCHIVE DESTINATION lib
)

