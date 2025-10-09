#include "SessionRegistry.h"
#include "TestGameSession.h"
#include <iostream>
#include <memory>

int main() {
    std::cout << "Session Registry Demo\n";
    std::cout << "=====================\n\n";

    SessionRegistry registry;

    auto session1 = std::make_shared<GameSession>("session-123", "ABCD1234");
    auto session2 = std::make_shared<GameSession>("session-456", "EFGH5678");

    // Register sessions
    registry.registerSession("session-123", "ABCD1234", session1);
    registry.registerSession("session-456", "EFGH5678", session2);

    // Find and display sessions
    std::cout << "\nLooking up sessions by invite code:\n";
    auto found = registry.findByInviteCode("ABCD1234");
    if (found) {
        std::cout << "Found session: " << found->getSessionId() << "\n";
    }

    // List all active sessions
    std::cout << "\nAll active sessions:\n";
    auto allSessions = registry.getAllActiveSessions();
    for (const auto& session : allSessions) {
        std::cout << "Session: " << session->getSessionId() 
                  << ", Invite: " << session->getInviteCode() << "\n";
    }
    
    return 0;
}