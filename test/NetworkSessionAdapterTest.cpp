#include <gtest/gtest.h>

#include "NetworkSessionAdapter.h"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class NetworkSessionAdapter_WithUsers_Test : public ::testing::Test {
protected:
    std::vector<std::string> addPendingTexts;
    std::vector<std::string> broadcasts;

    std::unordered_map<networking::Connection, User, networking::ConnectionHash> users;

    networking::Connection c1{1};
    networking::Connection c2{2};

    std::unique_ptr<NetworkSessionAdapter> dut;

    void SetUp() override {
        auto addPending = [this](networking::Connection, const std::string &text) {
            addPendingTexts.push_back(text);
        };
        auto broadcast = [this](const std::string &text) {
            broadcasts.push_back(text);
        };
        auto getName = [](networking::Connection) -> std::optional<std::string> {
            return std::nullopt;
        };

        users.emplace(c1, User{c1});
        users.emplace(c2, User{c2});

        ASSERT_EQ(users.size(), 2u) << "Connections must be distinct; ensure networking::Connection{1} and {2} create unique keys.";

        dut = std::make_unique<NetworkSessionAdapter>(addPending, broadcast, getName, &users);
    }
};

TEST_F(NetworkSessionAdapter_WithUsers_Test, MessageAll_SendsOncePerUser) {
    const std::string msg = "Hello room";

    dut->messageAll(msg);

    ASSERT_EQ(addPendingTexts.size(), 2u) << "messageAll should send once to each user";
    EXPECT_EQ(addPendingTexts[0], msg);
    EXPECT_EQ(addPendingTexts[1], msg);

    EXPECT_TRUE(broadcasts.empty());
}

TEST_F(NetworkSessionAdapter_WithUsers_Test, LatestInput_ReadsAndWritesPerPlayer) {
    EXPECT_EQ(dut->readLatestInput("Alisha"), std::nullopt);

    dut->recordInput("Alisha", "paper");
    auto v1 = dut->readLatestInput("Alisha");
    ASSERT_TRUE(v1.has_value());
    EXPECT_EQ(*v1, "paper");

    dut->recordInput("Alisha", "scissors");
    auto v2 = dut->readLatestInput("Alisha");
    ASSERT_TRUE(v2.has_value());
    EXPECT_EQ(*v2, "scissors");

    EXPECT_EQ(dut->readLatestInput("Bobby"), std::nullopt);
}

TEST_F(NetworkSessionAdapter_WithUsers_Test, StartStop_DoNotThrow) {
    (void)dut->start();
    dut->stop();
}


class NetworkSessionAdapter_NoUsers_Test : public ::testing::Test {
protected:
    std::vector<std::string> addPendingTexts;
    std::vector<std::string> broadcasts;

    std::unique_ptr<NetworkSessionAdapter> dut;

    void SetUp() override {
        auto addPending = [this](networking::Connection, const std::string &text) {
            addPendingTexts.push_back(text);
        };
        auto broadcast = [this](const std::string &text) {
            broadcasts.push_back(text);
        };
        auto getName = [](networking::Connection) -> std::optional<std::string> {
            return std::nullopt;
        };

        std::unordered_map<networking::Connection, User, networking::ConnectionHash> *usersPtr = nullptr;
        dut = std::make_unique<NetworkSessionAdapter>(addPending, broadcast, getName, usersPtr);
    }
};

TEST_F(NetworkSessionAdapter_NoUsers_Test, MessageAll_NoUsersMap_IsNoOp) {
    const std::string msg = "Hello room";

    dut->messageAll(msg);

    EXPECT_TRUE(addPendingTexts.empty());
    EXPECT_TRUE(broadcasts.empty());
}
