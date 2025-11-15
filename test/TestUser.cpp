#include <gtest/gtest.h>
#include "User.h"
#include "Server.h"
/*
// Validates that an offline User (created for testing) initializes correctly
TEST(User, OfflineDefaults) {
    User u("Alice");
    EXPECT_FALSE(u.isConnected());
    EXPECT_EQ(u.getName(), "Alice");
    EXPECT_EQ(u.getRoomID(), "LOBBY");
    EXPECT_EQ(u.getVisibility(), RoomVisibility::PUBLIC);
    EXPECT_EQ(u.getRole(), UserRole::Player);
}

// Ensures private room visability hides actual Room ID when accessed
TEST(User, PrivateMasking) {
    User u("Bob", "Secret", RoomVisibility::PRIVATE);
    EXPECT_EQ(u.getRoomID(), "Private");
    EXPECT_EQ(u.getRealRoomID(), "Secret");
}

// Confirms that setter methods properly update all mutable user fields
TEST(User, SettersUpdateValues) {
    User u("Temp");
    u.setName("Charlie");
    u.setRoomID("MainHub");
    u.setVisibility(RoomVisibility::PRIVATE);
    u.setRole(UserRole::Spectator);

    EXPECT_EQ(u.getName(), "Charlie");
    EXPECT_EQ(u.getRealRoomID(), "MainHub");
    EXPECT_EQ(u.getVisibility(), RoomVisibility::PRIVATE);
    EXPECT_EQ(u.getRole(), UserRole::Spectator);
}

// Online constructor with connection
// Needs stub
//TEST(User, OnlineConstructorSetsConnection) {
//    networking::Connection fakeConn{42}; // adjust if your Connection differs
//    User u(fakeConn, "Dana");
//    EXPECT_TRUE(u.isConnected());
//    EXPECT_TRUE(u.getConnection().has_value());
//}

// Adds explicit safety test that private masking doesn't leak Room ID
TEST(User, PrivateMaskHidesRealRoomName) {
    User u("Bob", "HiddenRoom", RoomVisibility::PRIVATE);
    EXPECT_NE(u.getRoomID(), u.getRealRoomID());
}

// Verifies User objects can be copied safely
TEST(User, CopyAndMoveSemantics) {
    User a("Eve");
    User b = a; // copy
    EXPECT_EQ(a.getName(), b.getName());
}
*/
