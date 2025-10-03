/*
run with:
g++ -std=c++20 -o test_registry SessionRegistry.cpp TestGameSession.cpp
./test_registry
*/

#include <iostream>
#include <memory>
#include <cassert>
#include "TestGameSession.h"
#include "SessionRegistry.h"

// Helper for test assertions
void assertMsg(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << std::endl;
        exit(1);
    }
    std::cout << "PASSED: " << message << std::endl;
}

int main() {
    std::cout << "==== Testing SessionRegistry ====\n\n";

    // Create a registry
    SessionRegistry registry;

    // Create test sessions using our mock
    auto session1 = std::make_shared<GameSession>("session-123", "ABCD1234");
    auto session2 = std::make_shared<GameSession>("session-456", "EFGH5678");

    std::cout << "\n--- Test: Register Sessions ---\n";
    bool reg1 = registry.registerSession("session-123", "ABCD1234", session1);
    bool reg2 = registry.registerSession("session-456", "EFGH5678", session2);

    assertMsg(reg1, "First session registered successfully");
    assertMsg(reg2, "Second session registered successfully");

    // Test duplicate registration
    std::cout << "\n--- Test: Duplicate Registration ---\n";
    bool dupReg = registry.registerSession("session-123", "IJKL9012", session1);
    assertMsg(!dupReg, "Duplicate session ID rejected");

    // Test finding by invite code
    std::cout << "\n--- Test: Find By Invite Code ---\n";
    auto found1 = registry.findByInviteCode("ABCD1234");
    auto found2 = registry.findByInviteCode("NONEXISTENT");

    assertMsg(found1 != nullptr, "Found session by invite code");
    assertMsg(found2 == nullptr, "Non-existent invite code returns nullptr");

    // More tests...
    std::cout << "\n--- Test: Get All Sessions ---\n";
    auto allSessions = registry.getAllActiveSessions();
    assertMsg(allSessions.size() == 2, "Registry has 2 active sessions");

    std::cout << "\n--- Test: Remove Session ---\n";
    bool removed = registry.removeSession("session-123");
    assertMsg(removed, "Session 1 removed successfully");

    auto remainingSessions = registry.getAllActiveSessions();
    assertMsg(remainingSessions.size() == 1, "Registry now has 1 active session");

    std::cout << "\n==== All SessionRegistry tests passed! ====\n";
    return 0;
}