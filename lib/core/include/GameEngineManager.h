#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "GameCatalog.h"
#include "GameSession.h"
#include "Server.h"

/*
 * GameEngineManager
 * --------------------------------------------------------------------
 * Looks after every session on the server: creating, joining, starting,
 * restarting, leaving and closing them, carrying their games forward,
 * and delivering what the games say to the right people.
 *
 * The first group of functions does the work for any client. The
 * executeCmd functions are the text commands built on top of them, and
 * WebCommands does the same for web clients.
 */
class GameEngineManager {
public:
    using Connection = networking::Connection;
    using Problem = std::optional<std::string>; // what went wrong, or nothing

    explicit GameEngineManager(GameCatalog catalog = {}) : catalog_(std::move(catalog)) {}
    void setCatalog(GameCatalog catalog) { catalog_ = std::move(catalog); }
    const GameCatalog& catalog() const { return catalog_; }

    // Provided by the Lobby, which knows who is connected
    std::function<void(Connection, const std::string&)> addPendingMessage;
    std::function<void(const std::string&)> broadcastToLobby;
    std::function<std::optional<std::string>(Connection)> getUserName;
    std::function<bool(Connection)> isWebClient;

    // ----------------------------------------------------------------
    // Sessions
    // ----------------------------------------------------------------

    // Settings that the owner left out get their default. The owner's seat is the main screen.
    Problem create(Connection owner, const std::string& gameFile, int maxPlayers, bool isPublic,
                   const std::map<std::string, std::string>& settings);
    Problem join(Connection c, const std::string& code, SeatRole role);
    Problem resume(Connection c, const std::string& code, const std::string& token);
    Problem start(Connection c);
    Problem restart(Connection c);
    Problem leave(Connection c);
    Problem answer(Connection c, const std::string& text, std::optional<int> id = std::nullopt);
    Problem chat(Connection c, const std::string& text);

    // Carries every game forward, and gives up on people who have been disconnected for too long
    void update(TimePoint now);

    GameSession* sessionOf(Connection c);
    GameSession* findSession(const std::string& code);
    std::vector<const GameSession*> publicSessions() const;
    // Someone who is reconnecting still owns their name
    bool isNameReserved(const std::string& name) const;
    // "Lobby", an invite code, or "Private"
    std::string roomOf(Connection c) const;

    // ----------------------------------------------------------------
    // Text commands
    // ----------------------------------------------------------------

    bool isInSession(Connection c) const { return whereabouts_.contains(c); }
    bool isLobbyMuted(Connection c) const { return muted_.contains(c); }
    // True while the next line a user types is the reply to a question from one of these commands
    bool isInConversation(Connection c) const { return conversations_.contains(c); }
    void continueConversation(Connection c, const std::string& reply);

    void executeCmdCreate(Connection c);
    void executeCmdJoin(Connection c, const std::string& code);
    void executeCmdStart(Connection c);
    void executeCmdRestart(Connection c);
    void executeCmdLeave(Connection c);
    void executeCmdClose(Connection c);
    void executeCmdList(Connection c);
    void executeCmdGame(Connection c);
    void executeCmdMute(Connection c, const std::string& onOrOff);
    void executeCmdAnswer(Connection c, const std::string& text);
    void executeCmdRoomChat(Connection c, const std::string& text);
    void executeCmdGameHelp(Connection c);

    void onDisconnect(Connection c);

private:
    // Handles one reply. Returns false when it wants another one.
    using Conversation = std::function<bool(const std::string& reply)>;

    void send(Connection c, const std::string& text);
    void sendProblem(Connection c, const std::string& label, const Problem& problem);
    void tell(Seat& seat, const GameEvent& event);
    // One line to every text client in a session. Web clients get the new state instead.
    void announce(GameSession& session, const std::string& text);
    void sendState(GameSession& session);
    void deliver(GameSession& session);

    void removeFrom(GameSession& session, std::string name);
    void closeSession(const std::string& code, const std::string& reason);
    void forget(Connection c);
    // Keeps the seat for someone whose connection is gone, so that they can come back to it
    void leaveSeatFree(GameSession& session, Seat& seat);
    void askYesNo(Connection c, const std::string& question, std::function<void()> onYes);
    std::string userName(Connection c) const;
    std::string newCode() const;

    GameCatalog catalog_;
    TimePoint now_ = GameClock::now();
    std::map<std::string, GameSession> sessions_; // by invite code
    std::unordered_map<Connection, std::string, networking::ConnectionHash> whereabouts_; // to invite code
    std::unordered_set<Connection, networking::ConnectionHash> muted_;
    std::unordered_map<Connection, Conversation, networking::ConnectionHash> conversations_;
};
