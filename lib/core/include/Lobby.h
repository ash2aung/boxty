#pragma once

#include "Server.h"
#include "GameSession.h"
#include "GameEngineManager.h"
#include "User.h"
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <string>
#include <optional>

// Forward declarations
class IOManager;
//class GameEngineManager;
class Lobby {
public:

    // -----------------------------------------------------------------------------
    //  Lifecycle
    // -----------------------------------------------------------------------------
    void onConnect(networking::Connection c);
    void onDisconnect(networking::Connection c);
    bool onMessage(networking::Connection c, const std::string& text);
    void exportPendingMessages(std::deque<networking::Message>& outbox);

    // -----------------------------------------------------------------------------
    //  User queries
    // -----------------------------------------------------------------------------
    User* getUser(networking::Connection c);
    std::optional<std::string> getName(networking::Connection c) const;
    bool isUnregistered(networking::Connection c) const;
    std::string getOnlineUsersList() const;

    bool setUserName(networking::Connection c, const std::string &name);

    // -----------------------------------------------------------------------------
    //  Command handling (via CommandRouter)
    // -----------------------------------------------------------------------------
    bool handleLocalCommand(networking::Connection c, const std::string& text);
    bool executeCommand(networking::Connection c, const std::string& cmd, const std::string& arg);

    void executeCmdHelp(networking::Connection c);
    void executeCmdName(networking::Connection c, const std::string& nameCandidate);
    void executeCmdWho(networking::Connection c);

    // -----------------------------------------------------------------------------
    //  Lobby Chat
    // -----------------------------------------------------------------------------
    void executeCmdLobbyChat(networking::Connection c, const std::string& text);

    // -----------------------------------------------------------------------------
    //  GameEngineManager passthrough
    // -----------------------------------------------------------------------------
    std::vector<std::string> listActiveSessionCodes() const;
    std::vector<std::string> listActivePublicSessionCodes() const;

private:

    // -----------------------------------------------------------------------------
    //  Internal User Management
    // -----------------------------------------------------------------------------
    void addRegisteredUser(networking::Connection c, const std::string& name);
    bool removeRegisteredUser(networking::Connection c);

    enum class NameChangeResult { Renamed, NewlyRegistered };
    NameChangeResult applyUserName(networking::Connection c, const std::string& name);

    void announceUserJoined(const std::string& name);

    // -----------------------------------------------------------------------------
    //  Name Validation helpers
    // -----------------------------------------------------------------------------
    void rejectCommandBeforeNaming(networking::Connection c);
    std::optional<std::string> validateNameRequest(const std::string& name) const;
    bool isNameValid(const std::string& name) const;
    bool isNameTaken(const std::string& name) const;
    bool isRenaming(networking::Connection c) const; // in renaming process

    // -----------------------------------------------------------------------------
    //  GEM integration
    // -----------------------------------------------------------------------------
    void bindGemCallbacks();

    // -----------------------------------------------------------------------------
    //  Output plumbing (temporary until IOManager)
    // -----------------------------------------------------------------------------
    void addPendingMessage(networking::Connection c, const std::string& text);
    void broadcastMessage(const std::string& text);

    // -----------------------------------------------------------------------------
    //  Utility //TODO Move to IOManager
    // -----------------------------------------------------------------------------
    std::string trimWhitespace(std::string s);

    // -----------------------------------------------------------------------------
    //  Internal State Members (not shown but implied)
    // -----------------------------------------------------------------------------
    std::unordered_map<networking::Connection, User, networking::ConnectionHash> registeredConnections_;
    std::unordered_set<networking::Connection, networking::ConnectionHash> unregisteredConnections_;
    std::unordered_set<networking::Connection, networking::ConnectionHash> renaming_; // for those in the name change process flow
    std::deque<networking::Message> pending_;

    //GameEngineManager* gem_; // will be created as a pointer when implementing IOManager
    GameEngineManager gem_;
};