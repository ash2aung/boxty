# GoogleTest setup 
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG release-1.12.1
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(ListOpsTest
    ListOpsTest.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/ListOps.cpp
)

target_include_directories(ListOpsTest PRIVATE
    ${CMAKE_SOURCE_DIR}/lib/core/include
    ${CMAKE_SOURCE_DIR}/lib/adapters/include
)

target_link_libraries(ListOpsTest PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(ListOpsTest)