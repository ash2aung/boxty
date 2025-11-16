#include "GameEngineManager.h"
#include <random>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iostream>
//#include "NetworkSessionAdapter.h"
#include "TimeStamp.h"

#include <dirent.h>
#include <sys/types.h>
#include <cstring>
#include <optional>

#include "TreeInterpreter.h"
#include "GameEngine.h"
#include <unordered_map>
#include <memory>
// Updates:
// Restrict use of the /create command within a game session room.
// The room will be destroyed if the owner disconnects.
// The room will be destroyed if the owner use /leave command.
// Lobby chats are not displayed by default after user entering a room. Add a new command to toggle it on and off. /mute on|off
// When a user uses /join in one room to join another, they will exit the current room and then rejoin the corresponding room.
// The user's name will be displayed when they join a session (and also when they leave).

namespace {
    std::unordered_map<std::string, std::unique_ptr<GameEngine>> g_sessionEngines;
}

// ===========================================================
// Helper Functions (refactored repeated code blocks)
// ===========================================================

std::string
GameEngineManager::getUserNameOrDefault(networking::Connection c) {
    std::string name = "A user";
    if (getUserName) {
        if (auto n = getUserName(c)) name = *n;
    }
	return name;
}

bool
GameEngineManager::isOwnerOfSession(networking::Connection c, const std::string& code) const {
    auto it = sessions_.find(code);
    return it != sessions_.end() && it->second.owner() == c;
}

bool
GameEngineManager::sessionExists(const std::string code) const {
	auto it = sessions_.find(code);
    if (it == sessions_.end())
		return false;
	return true;
}

// ===========================================================
// Helper Functions for Game Engine
// ===========================================================

GameEngine*
GameEngineManager::getGameEngine(const std::string& code) {
    auto it = g_sessionEngines.find(code);
    if (it != g_sessionEngines.end()) {
        return it->second.get();
    }
    return nullptr;
}

const GameEngine*
GameEngineManager::getGameEngine(const std::string& code) const {
    auto it = g_sessionEngines.find(code);
    if (it != g_sessionEngines.end()) {
        return it->second.get();
    }
    return nullptr;
}

void
GameEngineManager::collectForEngineRemoval(const std::string& code, const std::vector<std::string>& playerNames, ExitResult& r) {
    if (auto* engine = getGameEngine(code)) {
        GameOutput out;
        for (auto& name : playerNames)
            engine->removePlayer(name, out);
        for (auto& line : out.lines)
            r.engineMessages.push_back(std::move(line));
    }
}

void
GameEngineManager::removeUserFromSessionMaps(networking::Connection c) {
    userCurrentSession_.erase(c);
    setUserRoom(c, "Lobby");
    lobbyMuted_.erase(c);
}

// ===========================================================
// GEM User Related Things
// ===========================================================

void
GameEngineManager::setUserRoom(networking::Connection c, const std::string& roomID) {
    if (!namedUsers_) return;
    auto it = namedUsers_->find(c);
    if (it != namedUsers_->end())
        it->second.setRoomID(roomID);
}

void
GameEngineManager::setNamedUsers(std::unordered_map<networking::Connection, User, networking::ConnectionHash>* users) {
    namedUsers_ = users;
}

bool
GameEngineManager::isInSession(networking::Connection c) const {
    return userCurrentSession_.contains(c);
}

bool
GameEngineManager::isCreating(networking::Connection c) const {
    return creating_.contains(c);
}

bool
GameEngineManager::isJoining(networking::Connection c) const {
    return joining_.contains(c);
}


// ===========================================================
// IO for GameEngine
// ===========================================================

static
std::string trimWhitespace(std::string s) {
    auto not_space = [](unsigned char ch){ return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

// ===========================================================
// TODO Temporary - for development purposes
// ===========================================================
struct
GameCatalogEntry { std::string displayName; std::string filename; };

static std::vector<GameCatalogEntry>
discoverGamesViaParser() {
    std::vector<GameCatalogEntry> out;

    TreeInterpreter ti;
    const std::string anyPath = ti.getGameSpecPath("RockPaperScissors.txt");
    std::string base = anyPath;
    {
        const auto pos = base.find_last_of("/\\");
        if (pos != std::string::npos) base = base.substr(0, pos);
    }

    DIR* dir = opendir(base.c_str());
    if (!dir) return out;

    for (dirent* ent = readdir(dir); ent != nullptr; ent = readdir(dir)) {
        const char* nm = ent->d_name;
        if (!nm) continue;
        std::string name(nm);
        if (name.size() < 4) continue;
        if (name.substr(name.size() - 4) != ".txt") continue;

        try {
            GameSpecification spec = ti.createSpecification(name);
            const std::string disp = spec.name.empty() ? name : spec.name;
            out.push_back(GameCatalogEntry{disp, name});
        } catch (...) {
        }
    }
    closedir(dir);

    std::sort(out.begin(), out.end(),
              [](const GameCatalogEntry& a, const GameCatalogEntry& b) {
                  return a.displayName < b.displayName;
              });
    return out;
}
// TODO End of temp

// ===========================================================
// '/create' Commands
// ===========================================================
std::string
GameEngineManager::generateSessionCode() const {
    static const char* alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    static thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist(0, 35);
    std::string code;
    do {
        code.clear();
        for (int i = 0; i < 6; ++i) code.push_back(alphabet[dist(rng)]);
    } while (sessions_.count(code));
    return code;
}

// ===========================================================
// TODO - IO
// ===========================================================
void
GameEngineManager::sendToSession(const std::string& code, const std::string& text) {
    auto it = sessions_.find(code);
    if (it == sessions_.end() || !addPendingMessage) return;
    sendToSession(it->second, text);
}

void
GameEngineManager::sendToSession(const GameSession& gs, const std::string& text) {
    if (!addPendingMessage) return;
    for (const auto& kv : userCurrentSession_) {
        if (kv.second == gs.code()) {
            addPendingMessage(kv.first, text);
        }
    }
}
// TODO END

void
GameEngineManager::handleCreateFlow(networking::Connection c, const std::optional<std::string>& inputOpt) {
    if (!isCreating(c)) {
        creating_[c] = PendingCreation{};
        creating_[c].catalog.clear();

        auto cats = discoverGamesViaParser();
        if (cats.empty()) {
            addPendingMessage(c, "[CREATE] No games found in specs directory.");
            creating_.erase(c);
            return;
        }
        for (auto& e : cats) creating_[c].catalog.push_back(e.filename);
            std::ostringstream oss;
            oss << "[CREATE] Please select the game type:\n";
            for (size_t i=0;i<cats.size();++i) {
                oss << "  " << (i+1) << ". " << cats[i].displayName << " (" << cats[i].filename << ")\n";
            }
            oss << "[CREATE] Enter a number (1-" << cats.size() << "):";
            addPendingMessage(c, oss.str());
        creating_[c].step = PendingCreation::Step::ChooseType;
        return;
    }

    auto it = creating_.find(c);
    if (it == creating_.end()) return;
    auto& pc = it->second;

    if (pc.step == PendingCreation::Step::ChooseType) {
        if (!inputOpt) {
            addPendingMessage(c, "[CREATE] Enter a number:");
            return;
        }
        std::string t = trimWhitespace(*inputOpt);
        if (!std::all_of(t.begin(), t.end(), ::isdigit) || t.empty()) {
            addPendingMessage(c, "[CREATE] Invalid selection. Enter a number.");
            return;
        }
        size_t idx = std::stoul(t);
        if (idx==0 || idx>pc.catalog.size()) {
            addPendingMessage(c, "[CREATE] Out of range.");
            return;
        }
        pc.gameType = pc.catalog[idx-1];
        TreeInterpreter ti;
        pc.spec = ti.createSpecification(pc.gameType);
        pc.step = PendingCreation::Step::ChooseMaxPlayers;
        {
            std::ostringstream oss;
            oss << "[CREATE] Please enter the maximum number of players (range: " << pc.spec.player_range.first << "-" << pc.spec.player_range.second << "):";
            addPendingMessage(c, oss.str());
        }
        return;
    }

    if (pc.step == PendingCreation::Step::ChooseMaxPlayers) {
        if (!inputOpt) {
            std::ostringstream oss;
            oss << "[CREATE] Please enter the maximum number of players (range: " << pc.spec.player_range.first << "-" << pc.spec.player_range.second << "):";
            addPendingMessage(c, oss.str());
            return;
        }
        std::string t = trimWhitespace(*inputOpt);
        if (!std::all_of(t.begin(), t.end(), ::isdigit) || t.empty()) {
            addPendingMessage(c, "[CREATE] Invalid input. Enter a number.");
            return;
        }
        int val = std::stoi(t);
        if (val < pc.spec.player_range.first || val > pc.spec.player_range.second) {
            addPendingMessage(c, "[CREATE] Out of range.");
            return;
        }
        pc.maxPlayers = val;
        pc.step = PendingCreation::Step::ChooseRounds;
        std::ostringstream oss;
        oss << "[CREATE] Please enter the number of rounds (range: " << pc.spec.num_rounds.first << "-" << pc.spec.num_rounds.second << "):";
        addPendingMessage(c, oss.str());
        return;
    }

    if (pc.step == PendingCreation::Step::ChooseRounds) {
        if (!inputOpt) {
            std::ostringstream oss;
            oss << "[CREATE] Please enter the number of rounds (range: " << pc.spec.num_rounds.first << "-" << pc.spec.num_rounds.second << "):";
            addPendingMessage(c, oss.str());
            return;
        }
        std::string t = trimWhitespace(*inputOpt);
        if (!std::all_of(t.begin(), t.end(), ::isdigit) || t.empty()) {
            addPendingMessage(c, "[CREATE] Invalid input. Enter a number.");
            return;
        }
        int val = std::stoi(t);
        if (val < pc.spec.num_rounds.first || val > pc.spec.num_rounds.second) {
            addPendingMessage(c, "[CREATE] Out of range.");
            return;
        }
        pc.rounds = val;

        std::string code = generateSessionCode();
        GameSession gs{code, c, pc.maxPlayers, pc.rounds};
        sessions_.emplace(code, std::move(gs));
        userCurrentSession_[c] = code;
        setUserRoom(c, code);
        lobbyMuted_.insert(c);

		std::string ownerName = getUserNameOrDefault(c);

        try {
            g_sessionEngines[code] = std::make_unique<GameEngine>(pc.spec, pc.rounds);

            GameOutput out;
            g_sessionEngines[code]->addPlayer(ownerName, out);
            for (auto& line : out.lines) sendToSession(code, "[ROOM " + code + "] " + line);
        } catch (...) {
            addPendingMessage(c, "[CREATE] Failed to create game engine for: " + pc.gameType);
            sessions_.erase(code); userCurrentSession_.erase(c); lobbyMuted_.erase(c); creating_.erase(it);
            return;
        }

        creating_.erase(it);

        TIMESTAMP_OUT("[LOBBY] User:" << ownerName << " | Create Session | Session Code:" << code);
        if (addPendingMessage)
            addPendingMessage(c, "[CREATE] Session created, your role: Owner. Session code: " + code +
                                   "\n[Tip] Others can /join " + code);
        if (broadcastToLobby)
            broadcastToLobby("[LOBBY] New game session created, code: " + code);
        return;
    }
}

// =====================================
// Join Command
// =====================================

GameEngineManager::JoinResult
GameEngineManager::joinSession(networking::Connection c, const std::string& code, bool asPlayer) {
    JoinResult r;
    r.code = code;
    r.username = getUserNameOrDefault(c);
    auto it = sessions_.find(code);
    if (it == sessions_.end()) {
        r.error = "[JOIN] Session not found.";
        return r;
    }
    if (asPlayer && it->second.playersCount() >= static_cast<size_t>(it->second.maxPlayers())) {
        r.error = "[JOIN] Session is full. You may join as audience.";
        return r;
    }
    userCurrentSession_[c] = code;
    if (asPlayer)
        it->second.addPlayer(c);
    else
        it->second.addAudience(c);
    if (auto itE = g_sessionEngines.find(code); itE != g_sessionEngines.end()) {
        GameOutput out;
        itE->second->addPlayer(r.username, out);
    }
    r.success = true;
    return r;
}

// =====================================
// Leave and Close Commands
// =====================================

// leave the session by /leave
GameEngineManager::ExitResult
GameEngineManager::leaveSession(networking::Connection c) {
    ExitResult r;
    if (!isInSession(c))
        return r;
    r.wasInSession = true;
    r.code = userCurrentSession_[c];
    r.leaveCaller = getUserNameOrDefault(c);
    // Find session
    auto it = sessions_.find(r.code);
    if (it == sessions_.end()) {
        // Session vanished but user was still mapped — safeguard
        userCurrentSession_.erase(c);
        lobbyMuted_.erase(c);
        return r;
    }
    // Owner -> delegate
    if (isOwnerOfSession(c, r.code)) {
        r.wasOwnerOfSession = true;
        closeSession(r);
        return r;
    }
    // Remove from GameEngine
    collectForEngineRemoval(r.code, {r.leaveCaller}, r);

    // Remove from session
    it->second.remove(c);
    // Session now empty?
    if (it->second.empty()) {
        r.sessionClosed = true;
        sessions_.erase(it);
        g_sessionEngines.erase(r.code);
    }
    // Clean up mapping
    removeUserFromSessionMaps(c);
    return r;
}

// If the user is the owner, close the session and return all members to the lobby.
void GameEngineManager::closeSession(ExitResult& r) {
    r.wasOwnerOfSession = true;
    r.sessionClosed = true;
    auto it = sessions_.find(r.code);
    if (it == sessions_.end()) {
        // Should never happen unless already removed
        return;
    }
    // Gather everyone in the session
    std::vector<networking::Connection> toRemove;
    toRemove.reserve(userCurrentSession_.size());

    for (auto& kv : userCurrentSession_) {
        if (kv.second == r.code)
            toRemove.push_back(kv.first);
    }
    // Remove players from GameEngine

	std::vector<std::string> names;
	names.reserve(toRemove.size());
	for (auto cc : toRemove)
    	names.push_back(getUserNameOrDefault(cc));
	r.removedPlayers = names;
	collectForEngineRemoval(r.code, names, r);
    // Remove session + engine
    sessions_.erase(it);
    g_sessionEngines.erase(r.code);
    // Remove mappings
    for (auto cc : toRemove)
	    removeUserFromSessionMaps(cc);
}

// ======================================
// List Commands
// ======================================

std::vector<std::string>
GameEngineManager::listActivePublicSessionCodes() const {
    std::vector<std::string> out;
    out.reserve(sessions_.size());
    for (auto& kv : sessions_) {
        if (kv.second.visibility() == RoomVisibility::PUBLIC)
             out.push_back(kv.first);
    }
    std::sort(out.begin(), out.end());
    return out;
}

// ======================================
// Mute Commands
// ======================================
bool GameEngineManager::isLobbyMuted(networking::Connection c) const {
    return lobbyMuted_.count(c) > 0;
}
void GameEngineManager::setLobbyMute(networking::Connection c, bool m) {
    if (m) lobbyMuted_.insert(c);
    else   lobbyMuted_.erase(c);
}

// TODO Move into IO -> CommandRouter for all commands
void
GameEngineManager::handleCommand(networking::Connection c, const std::string& cmdline) {
    std::istringstream iss(cmdline);
    std::string text; iss >> text;

	std::string name = getUserNameOrDefault(c);
	TIMESTAMP_OUT("User:" << name << " | Use command | " << text); // Server side output

    if (text == "/create") {
        if (isInSession(c)) {
            addPendingMessage(c, "[ERROR] You are already in a session. Please return to LOBBY before creating a new one.");
            return;
        }
        handleCreateFlow(c, std::nullopt);
        return;
    }

    if (text == "/list")   {
        executeCmdList(c);
        return; 
    }

    if (text == "/debuglist") {
        executeCmdDebugList(c);
        return;
    }

    if (text == "/join") {
        std::string code; iss >> code;
        executeCmdJoin(c, code);
        return;
    }

    if (text == "/leave") {
        executeCmdLeave(c);
        return;
    }

    if (text == "/close") { 
       	executeCmdLeave(c);
        return; 
    }

    if (text == "/start") {
        executeCmdStart(c);
        return;


// TODO Add safeguarding for PlayerCount > MinPlayers and
        if (!isInSession(c)) {
            addPendingMessage(c, "[ERROR] You are not in a session.");
            return;
        }
        const std::string code = userCurrentSession_[c];
        auto it = sessions_.find(code);
        if (it == sessions_.end()) {
            addPendingMessage(c, "[ERROR] Session not found.");
            return;
        }
        if (it->second.owner() == c) {
			std::string ownerName = getUserNameOrDefault(c);

            if (auto itE = g_sessionEngines.find(code); itE != g_sessionEngines.end()) {
                GameOutput out;
                itE->second->start(out);
                for (auto& line : out.lines) sendToSession(code, "[ROOM " + code + "] " + line);
            }

        } else {
            addPendingMessage(c, "[ERROR] Only Owner can start the session.");
            return;
        }
        return;
    }

    if (text == "/mute") {
        std::string arg;
        iss >> arg;
        executeCmdMute(c, arg);
        return;
    }


    if (!cmdline.empty() && cmdline[0] == '/') {
        if (!isInSession(c)) {
            addPendingMessage(c, "[ERROR] Unknown command. Type /help to view help.");
            return;
        }

        std::string move = cmdline.substr(1);
        move = trimWhitespace(move);
        if (move.empty()) {
            addPendingMessage(c, "[MOVE] Usage: /<option>, e.g. /Rock");
            return;
        }

        const std::string code = userCurrentSession_.at(c);
        auto itE = g_sessionEngines.find(code);
        if (itE == g_sessionEngines.end()) {
            addPendingMessage(c, "[ERROR] Engine not started.");
            return;
        }

		std::string playerName = getUserNameOrDefault(c);

        GameOutput out;
        itE->second->applyMove(playerName, move, out);
        for (auto& line : out.lines) {
            sendToSession(code, "[ROOM " + code + "] " + line);
        }
        return;
    }
    addPendingMessage(c, "[ERROR] Unknown command. Type /help to view help.");
}

// ===========================================================
// '/start' Command
// ===========================================================
GameEngineManager::StartResult
GameEngineManager::startSession(networking::Connection c) {
    StartResult r;
    if (!isInSession(c)) {
        r.error = "[ERROR] You are not in a session.";
        return r;
    }
    r.code = userCurrentSession_[c];
    auto it = sessions_.find(r.code);
    if (it == sessions_.end()) {
        r.error = "[ERROR] Session not found.";
        return r;
    }
    // Only owner can start
    if (it->second.owner() != c) {
        r.error = "[ERROR] Only the Owner can start the session.";
        return r;
    }
    // Try to start the engine
    if (auto itE = g_sessionEngines.find(r.code); itE != g_sessionEngines.end()) {
        GameOutput out;
        itE->second->start(out);
        r.engineLines = std::move(out.lines);
    }

    r.success = true;
    return r;
}



// ============================================================================
//  These will be fully implemented next week
//	IOManager will receive inputs from User, delegate them to appropriate object
//		`/help` will call Lobby::executeCmdHelp() which uses IOManager to output the help list
//		'/create' will call GameEngineManager::executeCmdCreate() which progresses through creating a Game Session
// ============================================================================

void
GameEngineManager::executeCmdJoin(networking::Connection c, const std::string& arg) {
    if (arg.empty()) {
        addPendingMessage(c, "[JOIN] Usage: /join <SessionCode>");
        return;
    }
    auto waiting = joining_.find(c);
    if (waiting != joining_.end()) {
        std::string code = waiting->second;
        std::string t = trimWhitespace(arg);
        if (t != "1" && t != "2") {
            addPendingMessage(c, "[JOIN] Invalid selection. Enter 1 or 2.");
            return;
        }
        bool asPlayer = (t == "1");
        auto result = joinSession(c, code, asPlayer);
        joining_.erase(c);
        if (!result.success) {
            addPendingMessage(c, result.error);
            return;
        }
        setUserRoom(c, code);
        lobbyMuted_.insert(c);
        if (asPlayer)
            addPendingMessage(c, "[JOIN] Joined " + code + " as player.");
        else
            addPendingMessage(c, "[JOIN] Joined " + code + " as audience.");

        sendToSession(code, "[ROOM " + code + "] " + result.username +
                                 " has joined as " + (asPlayer ? "player." : "audience."));
        return;
    }
    std::string code = arg;
    if (!sessionExists(code)) {
        addPendingMessage(c, "[JOIN] Session not found: " + code);
        return;
    }
    if (isInSession(c)) {
        // TODO Add confirmation
        leaveSession(c);
    }
    addPendingMessage(c, "[JOIN] Choose role: 1 = player, 2 = audience");
    joining_[c] = code;
}

void
GameEngineManager::executeCmdLeave(networking::Connection c) {
    ExitResult r = leaveSession(c);
    if (!r.wasInSession) {
        addPendingMessage(c, "[LEAVE] You are not in a session.");
        return;
    }
    // Relay engine messages
    for (auto& line : r.engineMessages)
        sendToSession(r.code, "[ROOM " + r.code + "] " + line);
    // Owner case — session is closed
    if (r.wasOwnerOfSession && r.sessionClosed) {
        sendToSession(r.code, "[ROOM " + r.code + "] Session closed by owner — returning to lobby.");
        if (broadcastToLobby)
            broadcastToLobby("[LOBBY] " + r.leaveCaller + " closed session " + r.code + ".");
        TIMESTAMP_OUT("[LOBBY] User:" << r.leaveCaller << " | Closed Session | Code:" << r.code);
        return;
    }
    // Standard leave
    sendToSession(r.code, "[ROOM " + r.code + "] " + r.leaveCaller + " has left the session.");
    addPendingMessage(c, "[LEAVE] Returned to lobby.");
    TIMESTAMP_OUT("[LOBBY] User:" << r.leaveCaller << " | Left Session | Code:" << r.code);
    // If session closed due to being last player
    if (r.sessionClosed && broadcastToLobby)
        broadcastToLobby("[LOBBY] Session " + r.code + " has been closed.");
}

void
GameEngineManager::executeCmdStart(networking::Connection c) {
    auto r = startSession(c);
    if (!r.success) {
        addPendingMessage(c, r.error);
        return;
    }
    for (const auto& line : r.engineLines) {
        sendToSession(r.code, "[ROOM " + r.code + "] " + line);
    }
}

void
GameEngineManager::executeCmdMute(networking::Connection c, const std::string& arg) {
    if (!isInSession(c)) {
        addPendingMessage(c, "[MUTE] You are not in a room.");
        return;
    }
    if (arg == "on") {
        setLobbyMute(c, true);
        addPendingMessage(c, "[MUTE] Lobby messages will be hidden while you are in a room.");
    }
    else if (arg == "off") {
        setLobbyMute(c, false);
        addPendingMessage(c, "[MUTE] Lobby messages will be visible while you are in a room.");
    }
    else {
        addPendingMessage(c, "[MUTE] Usage: /mute on || off");
    }
}

void
GameEngineManager::executeCmdList(networking::Connection c) {
    auto codes = listActivePublicSessionCodes();

    std::ostringstream oss;
    oss << "[LIST] Public sessions:" << (codes.empty() ? " (none)" : "") << "\n";

    for (const auto& code : codes) {
        const auto& sess = sessions_.at(code);
        oss << "  - " << code
            << " (Players=" << sess.playersCount()
            << ", Audience=" << sess.audiencesCount() << ")\n";
    }

    addPendingMessage(c, oss.str());
}

void
GameEngineManager::executeCmdDebugList(networking::Connection c) {
    std::ostringstream oss;
    oss << "[DEBUGLIST] All sessions:" << (sessions_.empty() ? " (none)" : "") << "\n";
    for (const auto& kv : sessions_) {
        const auto& code = kv.first;
        const auto& sess = kv.second;
        bool isPublic = (sess.visibility() == RoomVisibility::PUBLIC);
        oss << "  - " << code
            << " (Players=" << sess.playersCount()
            << ", Audience=" << sess.audiencesCount() << ") "
            << (isPublic ? "[PUBLIC]" : "[PRIVATE]") << "\n";
    }
    addPendingMessage(c, oss.str());
}

/*
void GameEngineManager::executeCmdCreate(IOManager& io, networking::Connection c, const std::string&) {
    io.queueMessage(c, IOManager::Channel::Lobby, "Creating a new session...");
    // TODO: actual create session logic
}
void GameEngineManager::executeCmdJoin(IOManager& io, networking::Connection c, const std::string& args) {
    io.queueMessage(c, IOManager::Channel::Lobby, "Joining session: " + args);
    // TODO: actual join logic
}
*/
