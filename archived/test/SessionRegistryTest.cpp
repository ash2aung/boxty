#include <gtest/gtest.h>
#include "SessionRegistry.h"
#include "TestGameSession.h"
#include <memory>

class SessionRegistryTest : public ::testing::Test {
protected:
    SessionRegistry registry;
    std::shared_ptr<GameSession> session1;
    std::shared_ptr<GameSession> session2;

    void SetUp() override {
        session1 = std::make_shared<GameSession>("session-123", "ABCD1234");
        session2 = std::make_shared<GameSession>("session-456", "EFGH5678");
    }
};

TEST_F(SessionRegistryTest, RegisterSession) {
    EXPECT_TRUE(registry.registerSession("session-123", "ABCD1234", session1));
    EXPECT_TRUE(registry.registerSession("session-456", "EFGH5678", session2));
}

TEST_F(SessionRegistryTest, FindByInviteCode) {
    registry.registerSession("session-123", "ABCD1234", session1);
    
    auto found = registry.findByInviteCode("ABCD1234");
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->getSessionId(), "session-123");
    
    auto notFound = registry.findByInviteCode("NONEXISTENT");
    EXPECT_EQ(notFound, nullptr);
}

TEST_F(SessionRegistryTest, GetAllActiveSessions) {
    registry.registerSession("session-123", "ABCD1234", session1);
    registry.registerSession("session-456", "EFGH5678", session2);
    
    auto allSessions = registry.getAllActiveSessions();
    EXPECT_EQ(allSessions.size(), 2);
}