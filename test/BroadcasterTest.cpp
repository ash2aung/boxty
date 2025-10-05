#include "Broadcaster.h"
#include "Server.h"
#include <gtest/gtest.h>
#include <deque>
#include <unordered_map>

using namespace networking;

class BroadcasterTest : public ::testing::Test {
    protected:
    Connection c1{1}, c2{2}, c3{3};
    std::unordered_map<Connection, std::string, ConnectionHash> users {
        {c1, "User1"},
        {c2, "User2"},
        {c3, "User3"}
    };

    Broadcaster broadcaster;

    BroadcasterTest() : broadcaster(users) {}
};

    TEST_F(BroadcasterTest, AddSingleMessage) {
        std::deque<Message> outbox;

        broadcaster.addPendingMessage(c1, "Single Message To User1");
        broadcaster.exportPendingMessages(outbox);
    }

    TEST_F(BroadcasterTest, BroadcastMessageToAll) {
        std::deque<Message> outbox;
        const std::string text = "Message To All Users";

        broadcaster.broadcastMessage(text);
        broadcaster.exportPendingMessages(outbox);

        ASSERT_EQ(outbox.size(), users.size());

        for (const auto& message : outbox) {
            EXPECT_EQ(message.text, text);
            EXPECT_TRUE(users.find(message.connection) != users.end());
        }
    }

    TEST_F(BroadcasterTest, BroadcastMessageToSubset) {
        std::deque<Message> outbox;
        const std::string text = "Message For Only User1 And User3";
        std::vector<Connection> subset = {c1, c3};

        broadcaster.broadcastMessageTo(subset, text);
        broadcaster.exportPendingMessages(outbox);

        ASSERT_EQ(outbox.size(), subset.size());
    }

    TEST_F(BroadcasterTest, BroadcastMessageToIgnoresUnknownConnections) {
        std::deque<Message> outbox;
        const std::string text = "Unknown Connections Should Be Ignored";
        Connection unknown{0};
        std::vector<Connection> subset = {c1, unknown};

        broadcaster.broadcastMessageTo(subset, text);
        broadcaster.exportPendingMessages(outbox);

        ASSERT_EQ(outbox.size(), 1);
        EXPECT_EQ(outbox.front().connection, c1);
        EXPECT_EQ(outbox.front().text, text);
    }

    TEST_F(BroadcasterTest, BroadcastMessageToEmptyConnections) {
        std::deque<Message> outbox;
        const std::string text = "Sending Message To No Connections";

        broadcaster.broadcastMessageTo({}, text);
        broadcaster.exportPendingMessages(outbox);

        ASSERT_EQ(outbox.size(), 0);
    }

    TEST_F(BroadcasterTest, ExportPendingMessagesClearsPendingQueue) {
        std::deque<Message> outbox;
        std::deque<Message> outbox2;

        broadcaster.broadcastMessage("Message To All Users");
        broadcaster.exportPendingMessages(outbox);

        ASSERT_EQ(outbox.size(), users.size());

        broadcaster.exportPendingMessages(outbox2);
        EXPECT_TRUE(outbox2.empty());
    }