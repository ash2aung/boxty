#include <gtest/gtest.h>
#include "GameEngineManager.h"
#include "GameSession.h"
#include "GameEngine.h"

static networking::Connection C(int id) {
    return networking::Connection(static_cast<uintptr_t>(id));
}

TEST(GameEngineManagerLeaveTest, LeaveWhenNotInSession) {
    GameEngineManager gem;
    auto r = gem.leaveSession(C(1));

    EXPECT_FALSE(r.wasInSession);
    EXPECT_FALSE(r.sessionClosed);
    EXPECT_TRUE(r.code.empty());
}

TEST(GameEngineManagerLeaveTest, LeaveWhenSessionMissing) {
    GameEngineManager gem;

    gem.joinSession(C(1), "ABC", std::nullopt);
    auto r1 = gem.leaveSession(C(1));
    EXPECT_TRUE(r1.wasInSession);

    // leaving again
    auto r2 = gem.leaveSession(C(1));
    EXPECT_FALSE(r2.wasInSession);
    EXPECT_TRUE(r2.code.empty());
}

TEST(GameEngineManagerLeaveTest, NormalLeaveDoesNotCloseSession) {
    GameEngineManager gem;

    gem.joinSession(C(10), "ROOM", std::nullopt); // owner
    gem.joinSession(C(20), "ROOM", std::nullopt); // second user

    auto r = gem.leaveSession(C(20));

    EXPECT_TRUE(r.wasInSession);
    EXPECT_FALSE(r.wasOwnerOfSession);
    EXPECT_FALSE(r.sessionClosed);

    EXPECT_TRUE(gem.isInSession(C(10))); // owner remains
    EXPECT_FALSE(gem.isInSession(C(20)));
}

TEST(GameEngineManagerLeaveTest, LastPlayerLeavingClosesSession) {
    GameEngineManager gem;

    gem.joinSession(C(99), "SOLO", std::nullopt);

    auto r = gem.leaveSession(C(99));

    EXPECT_TRUE(r.wasInSession);
    EXPECT_TRUE(r.wasOwnerOfSession);
    EXPECT_TRUE(r.sessionClosed);
    EXPECT_FALSE(gem.isInSession(C(99)));
}

TEST(GameEngineManagerLeaveTest, OwnerLeavingClosesSessionAndAllPlayers) {
    GameEngineManager gem;

    gem.joinSession(C(1), "S", std::nullopt);
    gem.joinSession(C(2), "S", std::nullopt);

    auto r = gem.leaveSession(C(1));

    EXPECT_TRUE(r.wasOwnerOfSession);
    EXPECT_TRUE(r.sessionClosed);

    EXPECT_FALSE(gem.isInSession(C(1)));
    EXPECT_FALSE(gem.isInSession(C(2)));
}

TEST(GameEngineManagerLeaveTest, OwnerCloseWorksWithoutEngine) {
    GameEngineManager gem;

    gem.joinSession(C(10), "G", std::nullopt);
    gem.joinSession(C(11), "G", std::nullopt);

    auto r = gem.leaveSession(C(10));

    EXPECT_TRUE(r.wasOwnerOfSession);
    EXPECT_TRUE(r.sessionClosed);

    // No engine, so no messages is correct
    EXPECT_TRUE(r.engineMessages.empty());
}
