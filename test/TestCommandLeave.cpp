#include <gtest/gtest.h>
#include "GameEngineManager.h"
#include "GameSession.h"
#include "GameEngine.h"

static networking::Connection C(int id) {
    return networking::Connection(static_cast<uintptr_t>(id));
}

struct TestEngineManager : GameEngineManager {
    TestEngineManager() {
        broadcastToLobby = [](const std::string&) {};
        addPendingMessage = [](networking::Connection, const std::string&) {};
    }

    // Helper: inject a bare session + user mapping
    void forceAddSession(networking::Connection c,
                         const std::string& code,
                         bool asOwner = true) {
        // Create the session if it doesn't exist yet
        if (!sessions_.count(code)) {
            GameSession session{code, c, /*maxPlayers*/ 10, /*rounds*/ 1};
            sessions_.emplace(code, std::move(session));
        }

        // Put this user in that session
        userCurrentSession_[c] = code;
        lobbyMuted_.insert(c);

        // If not owner, just add as player; do not change owner
        if (!asOwner) {
            sessions_.at(code).addPlayer(c);
        }
    }
};

// =============================================================
// TESTS
// =============================================================

TEST(TestEngineManager, LeaveWhenNotInSession) {
    TestEngineManager gem;
    auto r = gem.leaveSession(C(1));

    EXPECT_FALSE(r.wasInSession);
    EXPECT_FALSE(r.sessionClosed);
    EXPECT_TRUE(r.code.empty());
}

TEST(TestEngineManager, LeaveWhenSessionMissing) {
    TestEngineManager gem;

    gem.forceAddSession(C(1), "ABC");
    auto r1 = gem.leaveSession(C(1));
    EXPECT_TRUE(r1.wasInSession);

    // leaving again
    auto r2 = gem.leaveSession(C(1));
    EXPECT_FALSE(r2.wasInSession);
    EXPECT_TRUE(r2.code.empty());
}

TEST(TestEngineManager, NormalLeaveDoesNotCloseSession) {
    TestEngineManager gem;

    // Owner C10
    gem.forceAddSession(C(10), "ROOM", true);

    // Second player C20
    gem.forceAddSession(C(20), "ROOM", false);

    auto r = gem.leaveSession(C(20));

    EXPECT_TRUE(r.wasInSession);
    EXPECT_FALSE(r.wasOwnerOfSession);
    EXPECT_FALSE(r.sessionClosed);

    EXPECT_TRUE(gem.isInSession(C(10))); // owner remains
    EXPECT_FALSE(gem.isInSession(C(20)));
}

TEST(TestEngineManager, LastPlayerLeavingClosesSession) {
    TestEngineManager gem;

    // Single player/owner
    gem.forceAddSession(C(99), "SOLO", true);

    auto r = gem.leaveSession(C(99));

    EXPECT_TRUE(r.wasInSession);
    EXPECT_TRUE(r.wasOwnerOfSession);
    EXPECT_TRUE(r.sessionClosed);
    EXPECT_FALSE(gem.isInSession(C(99)));
}

TEST(TestEngineManager, OwnerLeavingClosesSessionAndAllPlayers) {
    TestEngineManager gem;

    // Owner
    gem.forceAddSession(C(1), "S", true);

    // Second player
    gem.forceAddSession(C(2), "S", false);

    auto r = gem.leaveSession(C(1));

    EXPECT_TRUE(r.wasOwnerOfSession);
    EXPECT_TRUE(r.sessionClosed);

    EXPECT_FALSE(gem.isInSession(C(1)));
    EXPECT_FALSE(gem.isInSession(C(2)));
}

TEST(TestEngineManager, OwnerCloseWorksWithoutEngine) {
    TestEngineManager gem;

    // Owner
    gem.forceAddSession(C(10), "G", true);

    // Second player
    gem.forceAddSession(C(11), "G", false);

    auto r = gem.leaveSession(C(10));

    EXPECT_TRUE(r.wasOwnerOfSession);
    EXPECT_TRUE(r.sessionClosed);

    // No engine attached => no engine messages
    EXPECT_TRUE(r.engineMessages.empty());
}
