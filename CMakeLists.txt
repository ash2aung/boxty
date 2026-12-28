cmake_minimum_required(VERSION 3.24)
cmake_policy(SET CMP0144 NEW)
project(boxty)

set(PACKAGE_NAME boxty)
set(PACKAGE_VERSION 0.1)
set(PACKAGE_STRING "${PACKAGE_NAME} ${PACKAGE_VERSION}")

# C++ Standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -fno-rtti")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")
set(RESOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/resources")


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

# Fuzzers for everything that reads a game file or a message, see fuzz/README.md. The whole build gets
# the sanitizers, and counters that show a fuzzer which code an input reached.
option(ENABLE_FUZZERS "Build the fuzzers" OFF)
if (ENABLE_FUZZERS)
  add_compile_options(-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all)
  add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-fsanitize-coverage=inline-8bit-counters>)
  add_link_options(-fsanitize=address,undefined)
endif()

include(FetchContent)

# GoogleTest setup
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Logger
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.16.0    # Latest version as of 10/29/25
)
FetchContent_MakeAvailable(spdlog)

FetchContent_Declare(
  fmt
  GIT_REPOSITORY https://github.com/fmtlib/fmt.git
  GIT_TAG 12.1.0    # Latest version as of 10/29/25
)
FetchContent_MakeAvailable(fmt)

file(
  COPY 
  ${RESOURCE_DIR}
  DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/bin
)

install(
  DIRECTORY 
  ${RESOURCE_DIR}
  DESTINATION ${CMAKE_INSTALL_DATADIR}/${PROJECT_NAME}
)

include(cmake/CPM.cmake)

# Boost is only used through its headers (Asio, Beast, Variant2)
find_package(Boost 1.81 REQUIRED CONFIG)

# JSON for game files, the server's settings and messages to web clients
FetchContent_Declare(
  json
  URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
)
FetchContent_MakeAvailable(json)

include(CTest)
add_subdirectory(lib)
add_subdirectory(tools)
add_subdirectory(test)
if (ENABLE_FUZZERS)
  add_subdirectory(fuzz)
endif()
