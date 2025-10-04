cmake_minimum_required(VERSION 3.14)
project(boxty VERSION 1.0)

# Specify C++ standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include directories - add the root directory for TestGameSession.h
include_directories(
    ${CMAKE_SOURCE_DIR}/lib/include
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/test
)

# Main library
add_library(boxty_lib
    lib/src/SessionRegistry.cpp
)

# Demo executable
add_executable(session_registry_demo SessionRegistryDemo.cpp)
target_link_libraries(session_registry_demo boxty_lib)

# GoogleTest setup
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG release-1.12.1
)
# For Windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

# Test executable
add_executable(
    boxty_tests
    test/SessionRegistryTest.cpp
)
target_link_libraries(
    boxty_tests
    boxty_lib
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(boxty_tests)
