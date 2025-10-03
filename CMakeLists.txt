# GameSession branch
# tga

######################
# Required CMake stuff
######################
cmake_minimum_required(VERSION 3.16)
project(boxty LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


######################
#       Paths
######################

## TODO: Same as group set up?
set(LIB_DIR ${CMAKE_SOURCE_DIR}/lib)
set(SRC_DIR ${CMAKE_SOURCE_DIR}/lib/src)
set(INCLUDE_DIR ${CMAKE_SOURCE_DIR}/lib/include)
set(TEST_DIR ${CMAKE_SOURCE_DIR}/test)


######################
#   Library target
######################
add_library(GameSession STATIC
    ${SRC_DIR}/GameSession.cpp
)

target_include_directories(GameSession PUBLIC ${INCLUDE_DIR})

######################
# Demo executable 
# (optional: this just outputs to terminal)
######################
add_executable(GameSessionDemo
    ${SRC_DIR}/GameSession.cpp
    ${CMAKE_SOURCE_DIR}/GameSessionDemo.cpp
)
target_include_directories(GameSessionDemo PRIVATE ${INCLUDE_DIR})

######################
#  GoogleTest Setup 
######################
## Followed recommendations found online
## Not entirely sure about all the details being needed
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
# Prevent GoogleTest from forcing its own compiler flags
set(gtest_disable_pthreads on CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

# Unit test executable
add_executable(GameSessionTest
    ${TEST_DIR}/GameSessionTest.cpp
)
target_include_directories(GameSessionTest PRIVATE ${INCLUDE_DIR})
target_link_libraries(GameSessionTest PRIVATE GameSession gtest_main)

######################
# Optional "sugar"
# but recommended via Medium
######################
include(GoogleTest)
gtest_discover_tests(GameSessionTest)