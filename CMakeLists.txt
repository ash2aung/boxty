# cmake_minimum_required(VERSION 3.24)
# project(WebSocketNetworking)

# set(PACKAGE_NAME WebSocketNetworking)
# set(PACKAGE_VERSION 0.3)
# set(PACKAGE_STRING "${PACKAGE_NAME} ${PACKAGE_VERSION}")
# set(PACKAGE_BUGREPORT "wsumner@sfu.ca")

# # C++ Standard
# set(CMAKE_CXX_STANDARD 23)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)

# # Compiler settings
# set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -fno-rtti")

# # Output directories
# set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/bin")
# set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")
# set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/lib")

# # Emscripten support
# if (CMAKE_SYSTEM_NAME STREQUAL Emscripten)
#   set(NETWORKING_EMSCRIPTEN_BUILD ON)
#   set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g -fno-omit-frame-pointer")
# else()
#   set(NETWORKING_EMSCRIPTEN_BUILD OFF)
#   set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g -fsanitize=address,undefined -fno-omit-frame-pointer")
# endif()

# # Include directories 
# include_directories(
#     ${CMAKE_SOURCE_DIR}/lib/include
#     ${CMAKE_SOURCE_DIR}
#     ${CMAKE_SOURCE_DIR}/test
# )

# # Build options
# option(ENABLE_FLUTTER_CLIENT "Build the Flutter client" ON)
# option(ENABLE_FTXUI_CLIENT "Build the FTXUI client" ON)
# option(ENABLE_NCURSES_CLIENT "Build the NCurses client" ON)

# # Main library 
# add_library(boxty_lib
#     lib/src/SessionRegistry.cpp
# )

# # GameSession static library
# add_library(GameSession STATIC
#     lib/src/GameSession.cpp
# )
# target_include_directories(GameSession PUBLIC lib/include)

# # GoogleTest setup 
# include(FetchContent)
# FetchContent_Declare(
#     googletest
#     GIT_REPOSITORY https://github.com/google/googletest.git
#     GIT_TAG release-1.12.1
# )
# set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
# FetchContent_MakeAvailable(googletest)

# enable_testing()

# # Test executable
# add_executable(boxty_tests test/SessionRegistryTest.cpp)
# target_link_libraries(boxty_tests boxty_lib GTest::gtest_main)


# # GameSession unit tests
# add_executable(GameSessionTest
#     test/GameSessionTest.cpp
# )
# target_include_directories(GameSessionTest PRIVATE lib/include)
# target_link_libraries(GameSessionTest PRIVATE GameSession GTest::gtest_main)


# include(GoogleTest)
# gtest_discover_tests(boxty_tests)
# gtest_discover_tests(GameSessionTest)

# add_subdirectory(test)
# # Original subdirectories 
# add_subdirectory(lib)
# add_subdirectory(tools)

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

add_subdirectory(lib)
add_subdirectory(tools)

