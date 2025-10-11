cmake_minimum_required(VERSION 3.24)
project(WebSocketNetworking)

set(PACKAGE_NAME WebSocketNetworking)
set(PACKAGE_VERSION 0.3)
set(PACKAGE_STRING "${PACKAGE_NAME} ${PACKAGE_VERSION}")
set(PACKAGE_BUGREPORT "wsumner@sfu.ca")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -fno-rtti")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")
set(RESOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/resources/specs")
file(GLOB_RECURSE RESOURCE_FILES "${RESOURCE_DIR}/*.txt")

foreach(spec ${RESOURCE_FILES})
  get_filename_component(fname ${spec} NAME)
  configure_file(
    ${spec}
    ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/resources/specs/${fname}
    COPYONLY
  )
endforeach()

install(
    FILES ${RESOURCE_FILES}
    DESTINATION ${CMAKE_INSTALL_DATADIR}/tree_sitter/specs
)

if (CMAKE_SYSTEM_NAME STREQUAL Emscripten)
  set(NETWORKING_EMSCRIPTEN_BUILD ON)
  set(CMAKE_CXX_FLAGS_DEBUG
      "-O0 -g -fno-omit-frame-pointer"
  )
else()
  set(NETWORKING_EMSCRIPTEN_BUILD OFF)
  set(CMAKE_CXX_FLAGS_DEBUG
      "-O0 -g -fsanitize=address,undefined -fno-omit-frame-pointer"
  )
endif()

option(ENABLE_FLUTTER_CLIENT "Build the Flutter client" ON)
option(ENABLE_FTXUI_CLIENT   "Build the FTXUI client" ON)
option(ENABLE_NCURSES_CLIENT "Build the NCurses client" ON)

include(cmake/CPM.cmake)
add_subdirectory(lib)
add_subdirectory(tools)


