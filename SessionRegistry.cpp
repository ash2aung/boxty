#include "SessionRegistry.h"
#include <iostream>

bool SessionRegistry::registerSession(const std::string& sessionID,
                                     const std::string& inviteCode,
                                     std::shared_ptr<GameSession> session){

    if (sessions.find(sessionID) != sessions.end()) {
        std::cerr << "Session ID " << sessionID << " already exists.\n";
        return false;
    }

    if (inviteCodeToSessionID.find(inviteCode) != inviteCodeToSessionID.end()){
        std::cerr << "Invite code " << inviteCode << " already exists.\n";
        return false;
    }

    sessions[sessionID] = session;
    inviteCodeToSessionID[inviteCode] = sessionID;

    std::cout << "Registered session " << sessionID << " with invite code " << inviteCode << "\n";
    return true;
}

std::shared_ptr<GameSession> SessionRegistry::findByInviteCode(const std::string& inviteCode) const{
    auto it = inviteCodeToSessionID.find(inviteCode);
    if (it == inviteCodeToSessionID.end()) {
        return nullptr;
    }

    const std::string& sessionID = it->second;
    return findBySessionID(sessionID);
}

std::shared_ptr<GameSession> SessionRegistry::findBySessionID(const std::string& sessionID) const{
    auto it = sessions.find(sessionID);
    if (it == sessions.end()) {
        return nullptr;
    }
    return it->second;
}

bool SessionRegistry::removeSession(const std::string& sessionID){
    auto it = sessions.find(sessionID);
    if (it == sessions.end()){
        std::cerr << "Session " << sessionID << " not found.\n";
        return false;
    }

    for (auto codeIt = inviteCodeToSessionID.begin(); codeIt != inviteCodeToSessionID.end(); ++codeIt){
        if (codeIt->second == sessionID){
            inviteCodeToSessionID.erase(codeIt);
            break;
        }
    }

    sessions.erase(it);
    std::cout << "Removed session " << sessionID << " from registry.\n";
    return true;
}

std::vector<std::shared_ptr<GameSession>> SessionRegistry::getAllActiveSessions() const{
    std::vector<std::shared_ptr<GameSession>> result;
    result.reserve(sessions.size());

    for (const auto& [id, session] : sessions){
        result.push_back(session);
    }

    return result;
}

bool SessionRegistry::inviteCodeExists(const std::string& inviteCode) const {
    return inviteCodeToSessionID.find(inviteCode) != inviteCodeToSessionID.end();
}