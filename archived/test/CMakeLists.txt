enable_testing()

add_executable(BroadcasterTest
    BroadcasterTest.cpp
    ${CMAKE_SOURCE_DIR}/lib/networking/src/Broadcaster.cpp
)

target_include_directories(BroadcasterTest PRIVATE
    ${CMAKE_SOURCE_DIR}/lib/networking/include
)

target_link_libraries(BroadcasterTest PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(BroadcasterTest)