cmake_minimum_required(VERSION 3.24)
cmake_policy(SET CMP0144 NEW)
project(boxty)

set(PACKAGE_NAME boxty)
set(PACKAGE_VERSION 0.1)
set(PACKAGE_STRING "${PACKAGE_NAME} ${PACKAGE_VERSION}")
# set(PACKAGE_BUGREPORT "wsumner@sfu.ca")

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

# GoogleTest setup 
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(FetchContent)

# Logger
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.16.0    # Latest version as of 10/29/25
)
FetchContent_MakeAvailable(spdlog)

include(FetchContent)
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

include(CTest)
add_subdirectory(lib)
add_subdirectory(tools)
add_subdirectory(test)
