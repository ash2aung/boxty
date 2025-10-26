CPMAddPackage(
  NAME boost_variant
  GITHUB_REPOSITORY boostorg/variant
  GIT_TAG boost-1.85.0
  DOWNLOAD_ONLY YES
)

CPMAddPackage(
  NAME boost_variant2
  GITHUB_REPOSITORY boostorg/variant2
  GIT_TAG boost-1.85.0
  DOWNLOAD_ONLY YES
)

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
  src/TreeInterpreter.cpp
  src/Server.cpp
  src/Client.cpp
  src/GameSpecification.cpp
<<<<<<< HEAD
<<<<<<< HEAD
=======
  src/Rule.cpp
  src/NetworkSessionAdapter.cpp
>>>>>>> origin/Iteration-2(SPR2)
=======
  src/Rule.cpp
  src/NetworkSessionAdapter.cpp
>>>>>>> c365b6d39599f1b6bd1a0d25c32f188430a643a4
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
    ${boost_variant_SOURCE_DIR}/include
    ${boost_variant2_SOURCE_DIR}/include
)

target_link_libraries(adapters PRIVATE core)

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
  find_package(Boost 1.72 CONFIG COMPONENTS)
  target_link_libraries(adapters
    PUBLIC
      tree-sitter-socialgaming
      cpp-tree-sitter
      externallibs
    PRIVATE
      Boost::boost
  )
endif()

set_target_properties(adapters
                      PROPERTIES
                      LINKER_LANGUAGE CXX
                      CXX_STANDARD 17
)



install(TARGETS adapters
  ARCHIVE DESTINATION lib
)

