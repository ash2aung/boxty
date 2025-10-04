enable_testing()

add_executable(BroadcastTest
    BroadcastTest.cpp
)

target_link_libraries(BroadcastTest
    PRIVATE
    networking       
    gtest
    gmock
    gtest_main
)

include(GoogleTest)
gtest_discover_tests(BroadcastTest)