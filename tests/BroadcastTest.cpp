#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "Server.h"
#include "IChannel.h"

using namespace networking;

class MockChannel : public IChannel {
    public:
        MOCK_METHOD(void, send, (const std::string message), (override));
        MOCK_METHOD(void, disconnect, (), (override));
        MOCK_METHOD(Connection, getConnection, (), (const, noexcept, override));
};

class BroadcastTest : public ::testing::Test {
    protected:
        Server server{0, "<html>test</html>",
                    [](auto){}, [](auto){}};

        Connection connection1{1};
        Connection connection2{2};

        std::shared_ptr<MockChannel> channel1 = std::make_shared<MockChannel>();
        std::shared_ptr<MockChannel> channel2 = std::make_shared<MockChannel>();

        void SetUp() override {
            auto& impl = *server.impl; // need to figure out how to access because it's hidden

            EXPECT_CALL(*channel1, getConnection()).WillRepeatedly(::testing::Return(connection1));
            EXPECT_CALL(*channel2, getConnection()).WillRepeatedly(::testing::Return(connection2));

            impl.channels[connection1] = channel1;
            impl.channels[connection2] = channel2;
        }
};

    TEST_F(BroadcastTest, BroadcastsToAllConnections) {
        EXPECT_CALL(*channel1, send("This is a test")).Times(1);
        EXPECT_CALL(*channel2, send("This is a test")).Times(1);

        server.broadcastToConnections({connection1, connection2}, "This is a test");
    }

    TEST_F(BroadcastTest, BroadcastsMessageToSubset) {
        EXPECT_CALL(*channel1, send("Only to connection1")).Times(1);
        EXPECT_CALL(*channel2, send("Only to connection1")).Times(0);

        server.broadcastToConnections({connection1}, "Only to connection1");
    }

    TEST_F(BroadcastTest, UnknownConnections) {
        Connection fakeConnection{0};

        // No sends expected
        EXPECT_CALL(*channel1, send("This is a test")).Times(0);
        EXPECT_CALL(*channel2, send("This is a test")).Times(0);

        server.broadcastToConnections({fakeConnection}, "This is a test");
    }

    TEST_F(BroadcastTest, EmptyList) {
        EXPECT_CALL(*channel1, send("Empty")).Times(0);
        EXPECT_CALL(*channel2, send("Empty")).Times(0);

        server.broadcastToConnections({}, "Empty");
    }

