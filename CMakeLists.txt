cmake_minimum_required(VERSION 3.16)
project(executor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_SOURCE_DIR}/lib/include)
include_directories(${CMAKE_SOURCE_DIR}/tools/tests)

set(SOURCES
    lib/src/Executor.cpp
    tools/tests/main.cpp
)

add_executable(executor ${SOURCES})