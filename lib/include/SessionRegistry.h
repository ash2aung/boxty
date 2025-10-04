#ifndef SESSION_REGISTRY_H
#define SESSION_REGISTRY_H

#include <string>
#include <unordered_map>
#include <memory>
#include <vector>

class GameSession;

class SessionRegistry{
private:
    std::unordered_map<std::string, std::shared_ptr<GameSession>> sessions;
    std::unordered_map<std::string, std::string> inviteCodeToSessionID;

public:
    bool registerSession(const std::string& sessionID,
                        const std::string& inviteCode,
                        std::shared_ptr<GameSession> session);

    std::shared_ptr<GameSession> findByInviteCode(const std::string& inviteCode) const;
    std::shared_ptr<GameSession> findBySessionID(const std::string& sessionID) const;
    bool removeSession(const std::string& sessionID);
    std::vector<std::shared_ptr<GameSession>> getAllActiveSessions() const;
    bool inviteCodeExists(const std::string& inviteCode) const;
};

#endif