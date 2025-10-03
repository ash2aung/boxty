#ifndef TEST_GAME_SESSION_H
#define TEST_GAME_SESSION_H

#include <string>
#include <string_view>

// Minimal implementation for testing purposes only
class GameSession {
private:
    std::string sessionId;
    std::string inviteCode;

public:
    GameSession(std::string id, std::string code = "TESTCODE") 
        : sessionId(std::move(id)), inviteCode(std::move(code)) {}

    std::string_view getInviteCode() const noexcept {
        return inviteCode;
    }

    std::string_view getSessionId() const noexcept {
        return sessionId;
    }
};

#endif