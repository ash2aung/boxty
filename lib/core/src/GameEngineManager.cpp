#include <random>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iostream>
#include <dirent.h>
#include <sys/types.h>
#include <cstring>
#include <optional>
#include <unordered_map>
#include <memory>
#include <variant>
#include <boost/variant2/variant.hpp>

#include "GameEngineManager.h"
#include "TimeStamp.h"
#include "TreeInterpreter.h"
#include "GameEngine.h"

namespace {

struct PromptVisitor {
    std::string operator()(const IntegerConfig& c) const {
        std::stringstream ss;
        ss << c.prompt << " (Range: " << c.rangeMin << "-" << c.rangeMax;
        if (c.defaultValue) ss << ", Default: " << *c.defaultValue;
        ss << ")";
        return ss.str();
    }
    std::string operator()(const BooleanConfig& c) const {
        std::stringstream ss;
        ss << c.prompt << " (y/n";
        if (c.defaultValue) ss << ", Default: " << (*c.defaultValue ? "y" : "n");
        ss << ")";
        return ss.str();
    }
    std::string operator()(const StringConfig& c) const {
        std::stringstream ss;
        ss << c.prompt;
        if (c.defaultValue) ss << " (Default: " << *c.defaultValue << ")";
        return ss.str();
    }
    std::string operator()(const EnumConfig& c) const {
        std::stringstream ss;
        ss << c.prompt << " (Options: ";
        bool first = true;
        for (const auto& [key, desc] : c.choices) {
            if (!first) ss << ", ";
            ss << key;
            first = false;
        }
        ss << ")";
        if (c.defaultValue) ss << " [Default: " << *c.defaultValue << "]";
        return ss.str();
    }
    template <typename T> std::string operator()(const T& c) const {
        return c.prompt + " (Enter value)";
    }
};

struct ParseVisitor {
    std::string input;
    ParseVisitor(std::string s) : input(std::move(s)) {}
    std::string trim(const std::string& s) const {
        auto first = s.find_first_not_of(' ');
        if (std::string::npos == first) return "";
        auto last = s.find_last_not_of(' ');
        return s.substr(first, (last - first + 1));
    }
    std::optional<ValueTypeWrapper> operator()(const IntegerConfig& c) {
        //std::cout << "Integer Config visited" << std::endl;
        std::string s = trim(input);
        if (s.empty() && c.defaultValue) return ValueTypeWrapper(*c.defaultValue);
        try {
            int val = std::stoi(s);
            if (val >= c.rangeMin && val <= c.rangeMax) {
                return ValueTypeWrapper(val);
            }
        } catch (...) {}
        return std::nullopt;
    }
    std::optional<ValueTypeWrapper> operator()(const BooleanConfig& c) {
        std::string s = trim(input);
        std::transform(s.begin(), s.end(), s.begin(), ::tolower);
        if (s.empty() && c.defaultValue) return ValueTypeWrapper(*c.defaultValue);
        if (s == "y" || s == "yes" || s == "true" || s == "1") return ValueTypeWrapper(true);
        if (s == "n" || s == "no" || s == "false" || s == "0") return ValueTypeWrapper(false);
        return std::nullopt;
    }
    std::optional<ValueTypeWrapper> operator()(const StringConfig& c) {
        std::string s = trim(input);
        if (s.empty() && c.defaultValue) return ValueTypeWrapper(*c.defaultValue);
        if (s.empty()) return std::nullopt;
        return ValueTypeWrapper(s);
    }
	std::optional<ValueTypeWrapper> operator()(const EnumConfig& c) {
        std::string s = trim(input);
        if (s.empty() && c.defaultValue) s = *c.defaultValue;
        if (c.choices.count(s)) return ValueTypeWrapper(s);
        return std::nullopt;
    }
    template <typename T> std::optional<ValueTypeWrapper> operator()(const T&) {
        if (input.empty()) return std::nullopt;
        return ValueTypeWrapper(input);
    }
};
} // namespace

// ===========================================================
// Helper Functions (refactored repeated code blocks)
// ===========================================================
static std::string
toLower(std::string s) {std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    return s;
}

std::string
GameEngineManager::getUserNameOrDefault(networking::Connection c) {
    std::string name = "A user";
    if (getUserName) { // Added braces to fix compilation warning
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

std::optional<networking::Connection>
GameEngineManager::findConnectionByName(const std::string& name) const {
    if (!users_)
		return std::nullopt;
    for (const auto& [conn, user] : *users_)
        if (user.getName() == name)
            return conn;
    return std::nullopt;
}


void
GameEngineManager::collectForEngineRemoval(
    const std::string& code,
    const std::vector<std::string>& playerNames,
    ExitResult& r) {
    auto* engine = getGameEngine(code);
    if (!engine) return;
    auto& sess = sessions_.at(code);
    GameOutput out;
    for (const auto& name : playerNames) {
        // Convert name -> connection
        auto maybeConn = findConnectionByName(name);
        if (!maybeConn.has_value()) continue;
        networking::Connection conn = maybeConn.value();
        // Only remove from engine if this user was a real player
        if (sess.isPlayer(conn)) {
            engine->removePlayer(name, out);
        }
    }
    // Capture output
    for (auto& line : out.publicLines)
        r.engineMessages.push_back(std::move(line));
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

bool
GameEngineManager::isSessionPublic(const std::string& code) const {
    auto it = sessions_.find(code);
    if (it == sessions_.end()) return false;
    return it->second.getRoomVisibility();
}

// TODO: GameEngine and GameSession onDisconnect will be handled in here
void
GameEngineManager::onDisconnect(networking::Connection c) {
    executeCmdLeave(c);
    // Clear any partial create/join state
    creating_.erase(c);
    joining_.erase(c);
    joinConfirm_.erase(c);
    // lobbyMuted_ and room mapping already cleared inside leaveSession()
}

std::vector<std::pair<std::string, networking::Connection>>
GameEngineManager::getPlayers(const GameSession& session) const {
    std::vector<std::pair<std::string, networking::Connection>> result;
    for (auto& conn : session.getPlayerConnections()) {
        std::string name = "A user";
        if (users_) {
            auto it = users_->find(conn);
            if (it != users_->end())
                if (!it->second.getName().empty())
                    name = it->second.getName();
        }
        result.emplace_back(name, conn);
    }
    return result;
}

std::string
GameEngineManager::sessionOf(const networking::Connection c) const {
    auto it = userCurrentSession_.find(c);
    if (it == userCurrentSession_.end()) return "";
    return it->second;
}

void
GameEngineManager::setUserRoom(networking::Connection c, const std::string& roomID) {
    if (!users_) return;
    auto it = users_->find(c);
    if (it != users_->end())
        it->second.setRoomID(roomID);
}

void
GameEngineManager::setUserName(std::unordered_map<networking::Connection, User, networking::ConnectionHash>* users) {
    users_ = users;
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

bool
GameEngineManager::isRestarting(networking::Connection c) const {
    return restarting_.contains(c);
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
    const std::string anyPath = ti.getGameSpecPath("RockPaperScissors.game");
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
        if (name.size() < 5) continue;
        if (name.substr(name.size() - 5) != ".game") continue;

        try {
            GameSpecification spec = ti.createSpecification(name);
            const std::string disp = spec.name.empty() ? name : spec.name;
            out.push_back(GameCatalogEntry{disp, name});
        } catch (...) {}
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

std::string
GameEngineManager::finalizeCreation(networking::Connection c, PendingCreation& pc) {
    // 1. Extract rounds from gathered configs if present
    if (pc.gatheredConfigs.count("rounds")) {
        try {
            auto& val = pc.gatheredConfigs.at("rounds");
            if (auto pVal = boost::variant2::get_if<int>(&val.value)) {
                pc.rounds = *pVal;
            }
        } catch(...) {}
    }
    if (pc.rounds == 0) pc.rounds = 1; // Default
    // Create Session using Infrastructure
    std::string code = generateSessionCode();
    std::shared_ptr<const GameSpecification> specPtr = std::make_shared<GameSpecification>(pc.spec);
    // [FIX] Using boolean for visibility, passing minPlayers
    GameSession gs{
        code,
        c,
        // specPtr,
        //pc.minPlayers,
        pc.maxPlayers,
        pc.rounds,
        pc.roomVisibility
    };

    bool ok;
    std::tie(std::ignore, ok) = sessions_.emplace(code, std::move(gs));
        // Changed to this to resolve compilation warning. Tells the compiler the first returned value can be ignored

    // 4. Update Infrastructure Mappings
    userCurrentSession_[c] = code;
    setUserRoom(c, code);
    lobbyMuted_.insert(c);
    std::string ownerName = getUserNameOrDefault(c);
    // Initialize Engine
    try {
        g_sessionEngines[code] = std::make_unique<GameEngine>(GameState{specPtr}, pc.rounds, pc.gatheredConfigs);
        g_sessionEngines[code]->setUpRules(specPtr->rules);
		GameOutput out;
		g_sessionEngines[code]->addPlayer(ownerName, out);
		for (auto& line : out.publicLines)
    		broadcastToSession(code, "[ROOM " + code + "] " + line);
	}
    catch (...) {
        // fallback cleanup if engine fails
        sessions_.erase(code);
        removeUserFromSessionMaps(c);
        return "";
    }
    if (broadcastToLobby && pc.roomVisibility) {
        broadcastToLobby("[LOBBY] New PUBLIC session created: " + code + " (" + pc.gameType + ")");
    }
    return code;
}

// ===========================================================
// TODO - IO
// ===========================================================
void // Internal; Private for GEM
GameEngineManager::deliverToSession(const GameSession& gs, const std::string& text) {
    if (!addPendingMessage)
		return;
    for (auto& kv : userCurrentSession_)
        if (kv.second == gs.code())
            addPendingMessage(kv.first, text);
}

void // Chat is always broadcast to entire session (players + audience)
GameEngineManager::sendChatMessage(const std::string& code, const std::string& text) {
    broadcastToSession(code, text);
}

void // broadcast to entire session (audience and players, via Session obj)
GameEngineManager::broadcastToSession(const GameSession& gs, const std::string& message) {
	if (!addPendingMessage)
		return;
	for (auto& [conn, sessionCode] : userCurrentSession_) {
		if (sessionCode == gs.code())
			addPendingMessage(conn, message);
	}
}

void // broadcast to entire session (audience and players, via roomID)
GameEngineManager::broadcastToSession(const std::string& code, const std::string& message) {
    auto it = sessions_.find(code);
    if (it == sessions_.end())
		return;
    deliverToSession(it->second, message);
}

void // broadcast to session (only players, no audience, via Session obj)
GameEngineManager::broadcastToPlayers(const GameSession& gs, const std::string& message) {
	if (!addPendingMessage)
		return;
    for (auto& conn : gs.getPlayerConnections()) {
        addPendingMessage(conn, message);
    }
}
// TODO END

void // PRIVATE to GEM
GameEngineManager::deliverEngineOutput(const std::string& code, const GameOutput& out) {
    auto it = sessions_.find(code);
    if (it == sessions_.end()) return;
    const GameSession& sess = it->second;
// Send all PRIVATE lines
    for (const auto& kv : out.privateLines) {
        const std::string& playerName = kv.first;
        const auto& lines = kv.second;
        networking::Connection targetConn;
        bool found = false;
        for (auto& [name, conn] : getPlayers(sess)) {
            if (name == playerName) {
                targetConn = conn;
                found = true;
                break;
            }
        }
        if (!found) continue;
        for (const std::string& msg : lines)
            addPendingMessage(targetConn, "[GAME] " + msg);
    }
    // Send all PUBLIC lines
    for (const auto& line : out.publicLines) {
        broadcastToSession(code, "[GAME] " + line);
    }
}

// =====================================
// Join Command
// =====================================

GameEngineManager::JoinResult
GameEngineManager::joinSession(networking::Connection c, const std::string& code, std::optional<bool> asPlayer) {
    JoinResult r;
    r.code = code;
    r.username = getUserNameOrDefault(c);
    if (!sessionExists(code)) {
        r.error = "[ERROR] Session not found.";
        return r;
    }
    if (isInSession(c)) {
        if (userCurrentSession_[c] != code) {
            r.alreadyInSession = true;
            return r;
        }
        r.error = "[JOIN] You are already in this session.";
        return r;
    }
    if (!asPlayer.has_value()) {
        r.needsRoleChoice = true;
        return r;
    }
    auto& sess = sessions_.at(code);
    if (*asPlayer) {
        if (sess.playersCount() >= (size_t)sess.maxPlayers()) {
            r.error = "[JOIN] Session is full. You may only join as audience.";
            return r;
        }
        sess.addPlayer(c);
        if (auto itE = g_sessionEngines.find(code); itE != g_sessionEngines.end()) {
            GameOutput out;
            itE->second->addPlayer(r.username, out);
        }
    } else
        sess.addAudience(c);
    userCurrentSession_[c] = code;
    lobbyMuted_.insert(c);
    r.success = true;
    setUserRoom(c, code);
    return r;
}

// =====================================
// Leave and Close Commands
// =====================================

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
    auto itEngine = g_sessionEngines.find(r.code);
    if (itEngine != g_sessionEngines.end()) {
        if (itEngine->second->hasGameStarted()) {
            auto specPtr = itEngine->second->getSpecification();
            int minPlayers = specPtr->player_range.first;
            int currPlayers = it->second.playersCount();
            if (currPlayers > 0 && currPlayers < minPlayers) {
            // force restart but keep only remaining players
                restartSession(it->second.owner(), r.code);
                broadcastToSession(r.code,
                    "[ROOM " + r.code + "] Not enough players — session has been reset.");
            }
        }
    }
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

void
GameEngineManager::handleRestartConfirmation(networking::Connection c, const std::string& args) {
    std::string reply = toLower(trimWhitespace(args));
    auto it = restarting_.find(c);
    if (it == restarting_.end())
        return;
    std::string code = it->second;
    if (reply == "yes" || reply == "y") {
        restarting_.erase(c);
        restartSession(c, code);
	    broadcastToSession(code, "[ROOM " + code + "] Game has been reset.");
        return;
    }
    if (reply == "no" || reply == "n") {
        restarting_.erase(c);
        addPendingMessage(c, "[RESTART] Cancelled.");
        return;
    }
    addPendingMessage(c, "[RESTART] Please answer yes or no.");
}

void
GameEngineManager::restartSession(networking::Connection owner, const std::string& code) {
    auto it = sessions_.find(code);
    if (it == sessions_.end()) {
        addPendingMessage(owner, "[RESTART] Session not found.");
        return;
    }
    GameSession& sess = it->second;
    int rounds = sess.maxRounds();
    auto itEngine = g_sessionEngines.find(code);
    if (itEngine == g_sessionEngines.end()) {
        addPendingMessage(owner, "[ERROR] Engine not found.");
        return;
    }
    GameEngine* oldEngine = itEngine->second.get();
    std::shared_ptr<const GameSpecification> specPtr = oldEngine->getSpecification();
    auto prevConfigs = oldEngine->getInitialConfigs();
    g_sessionEngines.erase(code);
    try {
        GameState state { specPtr };
        g_sessionEngines[code] = std::make_unique<GameEngine>(state, rounds, prevConfigs);
        g_sessionEngines[code] ->setUpRules(specPtr->rules);
    }
    catch (...) {
        addPendingMessage(owner, "[ERROR] Failed to restart the game.");
        return;
    }
    // Re-add all the players to engine
    GameOutput out;
    for (auto& [name, conn] : getPlayers(sess))
        g_sessionEngines[code]->addPlayer(name, out);
    deliverEngineOutput(code, out);
    // Start automatically - removed for now; owner must /restart and then /start when ready
    /*
    StartResult r = startSession(owner);
    if (!r.success) {
        addPendingMessage(owner, r.error);
        return;
    }
    deliverEngineOutput(code, r.engineLines);
    broadcastToSession(code, "[ROOM " + code + "] Game started.");
    addPendingMessage(owner, "[RESTART] Restart complete. \n[RESTART] Game has begun...");
    */
}


// If the user is the owner, close the session and return all members to the lobby.
void
GameEngineManager::closeSession(ExitResult& r) {
    r.wasOwnerOfSession = true;
    r.sessionClosed = true;
    auto it = sessions_.find(r.code);
    if (it == sessions_.end()) {
        return;
    }
    std::vector<networking::Connection> toRemove;
    toRemove.reserve(userCurrentSession_.size());
    for (auto& kv : userCurrentSession_) {
        if (kv.second == r.code)
            toRemove.push_back(kv.first);
    }
	std::vector<std::string> names;
	names.reserve(toRemove.size());
	for (auto cc : toRemove)
    	names.push_back(getUserNameOrDefault(cc));
	r.removedPlayers = names;
	collectForEngineRemoval(r.code, names, r);
    sessions_.erase(it);
    g_sessionEngines.erase(r.code);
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
        const auto& sess = kv.second;
        if (sess.getRoomVisibility())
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


// ===========================================================
// Start Commands
// ===========================================================
GameEngineManager::StartResult
GameEngineManager::startSession(networking::Connection c) {
    StartResult r;
    if (!isInSession(c)) {
        r.error = "[ERROR] You are not in a session.";
        return r;
    }
    r.code = userCurrentSession_[c];
    auto itSess = sessions_.find(r.code);
    if (itSess == sessions_.end()) {
        r.error = "[ERROR] Session not found.";
        return r;
    }
    if (itSess->second.owner() != c) {
        r.error = "[ERROR] Only the Owner can start the session.";
        return r;
    }
    int currPlayers = itSess->second.playersCount();
    auto itEngine = g_sessionEngines.find(r.code);
    if (itEngine == g_sessionEngines.end()) {
        r.error = "[ERROR] Engine not found.";
        return r;
    }
    auto specPtr = itEngine->second->getSpecification();
    int minPlayers = specPtr->player_range.first;
    if (currPlayers < minPlayers) {
        r.error = "[ERROR] Not enough players to start. \n[ERROR] Session requires at least " + std::to_string(minPlayers) + " players.";
        return r;
    }
    if (itEngine->second->hasGameStarted()) {
		restarting_[c] = r.code;
		r.error = "[START] Game has already started. Restart instead? (yes/no)";
        return r;
    }
    GameOutput out;
    itEngine->second->start(out);
    r.engineLines = std::move(out);
    r.success = true;
    return r;
}

void
GameEngineManager::executeCmdRestart(networking::Connection c) {
    if (!isInSession(c)) {
        addPendingMessage(c, "[ERROR] You are not in a session.");
        return;
    }
    std::string code = userCurrentSession_[c];
    if (!isOwnerOfSession(c, code)) {
        addPendingMessage(c, "[RESTART] Only the owner may restart the game.");
        return;
    }
    if (!isOwnerOfSession(c, code)) {
        addPendingMessage(c, "[RESTART] Only the owner may restart the game.");
        return;
    }
    auto itEng = g_sessionEngines.find(code);
    if (itEng == g_sessionEngines.end()) {
        addPendingMessage(c, "[ERROR] Game Engine not found.");
        return;
    }
    GameEngine* engine = itEng->second.get();
    if (!engine->hasGameStarted()) {
        addPendingMessage(c, "[RESTART] Game cannot be restarted as it has not started yet.");
        return;
    }
    // Ask for confirmation
    addPendingMessage(c, "[RESTART] Restart the game? (yes/no)");
    restarting_[c] = code;

    std::string ownerName = getUserNameOrDefault(c);
    TIMESTAMP_OUT("[ROOM] User:" << ownerName << " | Restart Game | Session Code:" << code);
}

// ============================================================================
//  TODO: // CommandRouter called functions
// ============================================================================
void
GameEngineManager::executeCmdClose(networking::Connection c) {
    if (!isInSession(c)) {
        addPendingMessage(c, "[CLOSE] You are not in a session.");
        return;
    }
    std::string code = sessionOf(c);
    if (!isOwnerOfSession(c, code)) {
        addPendingMessage(c, "[CLOSE] Only the owner can close a session. Use /leave to return to the lobby.");
        return;
    }
    ExitResult r = leaveSession(c);
    for (auto& line : r.engineMessages)
        broadcastToSession(r.code, "[ROOM " + r.code + "] " + line);
    broadcastToSession(r.code, "[ROOM " + r.code + "] Session closed by owner — returning to lobby.");
    broadcastToLobby("[INFO] " + r.leaveCaller + " closed session " + r.code + ".");
    TIMESTAMP_OUT("[INFO] User:" << r.leaveCaller << " | Closed Session | Code:" << r.code);
}


void
GameEngineManager::executeCmdGameHelp(networking::Connection c) {
    std::string name = getUserNameOrDefault(c);
    TIMESTAMP_OUT("[INFO] User:" << name << " | Use command | /help");
    addPendingMessage(c, "[HELP] Use the following commands: \n"
    " === [Help Commands] ====                            \n"
    "  /name <new name>         - Change your user name\n"
    "  /create                  - Create a new game\n"
    "  /join <invite code>      - Join an existing game by invite code\n"
    "  /list                    - List all public game session rooms\n"
    "  /help                    - Show help message\n"
    " === [Game Commands] ===                           \n"
    "  /start                   - Game creator can start the game when ready\n"
    "  /restart                 - Game creator can restart the game if it has already started\n"
    "  /close                   - Game creator can close and end a game session\n"
    "  /leave                   - Leave current game session room\n"
    "  /mute                    - Turn on/off Lobby chat\n"
    "  /game                    - See game info, including list of available moves\n"
    "  /lobby <message>         - Send a message to the lobby chat\n"
    );
}



void
GameEngineManager::executeCmdLeave(networking::Connection c) {
    ExitResult r = leaveSession(c);
    if (!r.wasInSession) {
        addPendingMessage(c, "[LEAVE] You are not in a session.");
        return;
    }
    for (auto& line : r.engineMessages)
        broadcastToSession(r.code, "[ROOM " + r.code + "] " + line);
    if (r.wasOwnerOfSession && r.sessionClosed) {
        broadcastToSession(r.code, "[ROOM " + r.code + "] Session closed by owner — returning to lobby.");
        addPendingMessage(c, "[LEAVE] Returned to lobby.");
        broadcastToLobby("[INFO] " + r.leaveCaller + " closed session " + r.code + ".");
        TIMESTAMP_OUT("[INFO] User:" << r.leaveCaller << " | Closed Session | Code:" << r.code);
        return;
    }
    broadcastToSession(r.code, "[ROOM " + r.code + "] " + r.leaveCaller + " has left the session.");
    addPendingMessage(c, "[LEAVE] Returned to lobby.");
    TIMESTAMP_OUT("[INFO] User:" << r.leaveCaller << " | Left Session | Code:" << r.code);
    if (r.sessionClosed && broadcastToLobby)
        broadcastToLobby("[INFO] Session " + r.code + " has been closed.");
}

void
GameEngineManager::executeCmdStart(networking::Connection c) {
    std::string name = getUserNameOrDefault(c);
    TIMESTAMP_OUT("[INFO] User:" << name << " | Use command | /start");

    auto r = startSession(c);
    if (!r.success) {
        addPendingMessage(c, r.error);
        return;
    }
    std::string ownerName = name;
    std::string code = r.code;
    TIMESTAMP_OUT("[ROOM] User:" << ownerName << " | Start Session | Session Code:" << code);
    deliverEngineOutput(r.code, r.engineLines);
}

void
GameEngineManager::executeCmdMute(networking::Connection c, const std::string& arg) {
    std::string name = getUserNameOrDefault(c);
    if (!isInSession(c)) {
        addPendingMessage(c, "[MUTE] You are not in a room.");
        return;
    }
    if (arg == "on") {
        TIMESTAMP_OUT("[INFO] User:" << name << " | Use command | /mute on");
        setLobbyMute(c, true);
        addPendingMessage(c, "[MUTE] Lobby messages will be hidden while you are in a room.");
    }
    else if (arg == "off") {
        TIMESTAMP_OUT("[INFO] User:" << name << " | Use command | /mute off");
        setLobbyMute(c, false);
        addPendingMessage(c, "[MUTE] Lobby messages will be visible while you are in a room.");
    }
    else {
        addPendingMessage(c, "[MUTE] Usage: /mute on || off");
    }
}

void
GameEngineManager::executeCmdList(networking::Connection c) {
    std::string name = getUserNameOrDefault(c);
    TIMESTAMP_OUT("[INFO] User:" << name << " | Use command | /list");

    auto codes = listActivePublicSessionCodes();
    std::ostringstream oss;
    oss << "[LIST] Public sessions:" << (codes.empty() ? " (none)" : "");
    for (const auto& code : codes) {
        const auto& sess = sessions_.at(code);
        oss << "\n  - " << code
            << " (Players=" << sess.playersCount()
            << ", Audience=" << sess.audiencesCount() << ")";
    }
    addPendingMessage(c, oss.str());
}

// TODO Remove for final
void
GameEngineManager::executeCmdDebugList(networking::Connection c) {
    std::ostringstream oss;
    oss << "[DEBUG] All sessions:" << (sessions_.empty() ? " (none)" : "") << "\n";
    for (const auto& kv : sessions_) {
        const auto& code = kv.first;
        const auto& sess = kv.second;
        bool isPublic = (sess.getRoomVisibility() == true);
        oss << "  - " << code
            << " (Players=" << sess.playersCount()
            << ", Audience=" << sess.audiencesCount() << ") "
            << (isPublic ? "[PUBLIC]" : "[PRIVATE]") << "\n";
    }
    addPendingMessage(c, oss.str());
}

void
GameEngineManager::executeCmdRoomChat(networking::Connection c, const std::string& text) {
    if (!isInSession(c)) {
        addPendingMessage(c, "[ERROR] You are not in a session.");
        return;
    }
    std::string msg = trimWhitespace(text);
    if (msg.empty()) {
        return; // ignore empty chat
    }
    const std::string code = userCurrentSession_.at(c);
    std::string speaker = getUserNameOrDefault(c);
    sendChatMessage(code, "[ROOM " + code + "] " + speaker + ": " + msg);
}

void
GameEngineManager::executeCmdGameAction(networking::Connection c, const std::string& move) {
    if (!isInSession(c)) {
        addPendingMessage(c, "[ERROR] Unknown command. Type /help to view help.");
        return;
    }
    if (move.empty()) {
        addPendingMessage(c, "[MOVE] Usage: /<option>, e.g. /Rock");
        return;
    }
    const std::string code = userCurrentSession_.at(c);
    auto itE = g_sessionEngines.find(code);
    auto& sess = sessions_.at(code);
    if (itE == g_sessionEngines.end()) {
        addPendingMessage(c, "[ERROR] Engine not started.");
        return;
    }
    if (!itE->second->hasGameStarted()) {
        addPendingMessage(c, "[GAME] Game has not started yet. Please wait for the game to begin.");
        return;
    }
    bool isPlayer = false;
    for (auto& conn : sess.getPlayerConnections()) {
        if (conn == c) {
            isPlayer = true;
            break;
        }
    }
    if (!isPlayer) {
        addPendingMessage(c, "[GAME] Only players may perform game actions. Audience may not.");
        return;
    }
    std::string playerName = getUserNameOrDefault(c);
    GameOutput out;
    itE->second->applyMove(playerName, move, out);
    deliverEngineOutput(code, out);
}

void
GameEngineManager::executeCmdCreate(networking::Connection c, const std::string& input) {
    std::string name = getUserNameOrDefault(c);
    if (!isCreating(c)) {
        TIMESTAMP_OUT("[INFO] User:" << name << " | Use command | /create");
    }
    if (isInSession(c)) {
        addPendingMessage(c, "[CREATE] You are already in a game. Please '/leave' to be able to create a game.");
        return;
    }
    std::optional<std::string> arg = input.empty() ? std::nullopt : std::optional<std::string>{input};
    handleCreateFlow(c, arg);
}


// TODO Wishlist: refactor into indidivual function pieces
void GameEngineManager::handleCreateFlow(networking::Connection c, const std::optional<std::string>& inputOpt) {
    // TODO Wishlist: switch based on pc.step instead of if-else
	if (!isCreating(c)) {
        creating_[c] = PendingCreation{};
        creating_[c].catalog.clear();
        auto cats = discoverGamesViaParser();
        if (cats.empty()) {
            if (addPendingMessage) addPendingMessage(c, "[CREATE] No games found in specs directory.");
            creating_.erase(c);
            return;
        }
        for (auto& e : cats) creating_[c].catalog.push_back(e.filename);
        if (addPendingMessage) {
            std::ostringstream oss;
            oss << "[CREATE] Please select the game type:\n";
            for (size_t i=0; i<cats.size(); ++i) {
                oss << "  " << (i+1) << ". " << cats[i].displayName << " (" << cats[i].filename << ")\n";
            }
            oss << "[CREATE] Enter a number (1-" << cats.size() << "):";
            addPendingMessage(c, oss.str());
        }
        creating_[c].step = PendingCreation::Step::ChooseType;
        return;
    }
    auto it = creating_.find(c);
    if (it == creating_.end()) return;
    auto& pc = it->second;
    // Choose game type
    if (pc.step == PendingCreation::Step::ChooseType) {
        if (!inputOpt) {
            if (addPendingMessage) addPendingMessage(c, "[CREATE] Enter a number:");
            return;
        }
        std::string t = trimWhitespace(*inputOpt);
        if (!std::all_of(t.begin(), t.end(), ::isdigit) || t.empty()) {
            if (addPendingMessage) addPendingMessage(c, "[CREATE] Invalid selection. Enter a number.");
            return;
        }
        size_t idx = std::stoul(t);
        if (idx == 0 || idx > pc.catalog.size()) {
            if (addPendingMessage) addPendingMessage(c, "[CREATE] Out of range.");
            return;
        }
        pc.gameType = pc.catalog[idx-1];
        TreeInterpreter ti;
        try {
            pc.spec = ti.createSpecification(pc.gameType);
        } catch(std::exception& e) {
             if (addPendingMessage) addPendingMessage(c, std::string("[CREATE] Error loading spec: ") + e.what());
             creating_.erase(it);
             return;
        }
        pc.step = PendingCreation::Step::ChooseMaxPlayers;
        if (addPendingMessage) {
            std::ostringstream oss;
            oss << "[CREATE] Please enter the maximum number of players (range: "
                << pc.spec.player_range.first << "-" << pc.spec.player_range.second << "):";
            addPendingMessage(c, oss.str());
        }
        return;
    }
    // STEP 2: Max Players
    if (pc.step == PendingCreation::Step::ChooseMaxPlayers) {
        if (!inputOpt) return;
        std::string t = trimWhitespace(*inputOpt);
        if (!std::all_of(t.begin(), t.end(), ::isdigit) || t.empty()) {
            if (addPendingMessage) addPendingMessage(c, "[CREATE] Invalid input. Enter a number.");
            return;
        }
        int val = std::stoi(t);
        if (val < pc.spec.player_range.first || val > pc.spec.player_range.second) {
            if (addPendingMessage) addPendingMessage(c, "[CREATE] Out of range.");
            return;
        }
        pc.maxPlayers = val;
        //pc.minPlayers = pc.spec.player_range.first; // set minPlayers
        // Setup dynamic configuration
        pc.step = PendingCreation::Step::Configuring;
        pc.configKeys = pc.spec.setupConfigOrder;
        pc.configIndex = 0;
        if (!pc.configKeys.empty()) {
            const std::string& nextKey = pc.configKeys[pc.configIndex];
            const auto& nextVariant = pc.spec.setupConfigs.at(nextKey);
            std::string prompt = std::visit(PromptVisitor(), nextVariant);
            if (addPendingMessage) addPendingMessage(c, "[CREATE] " + prompt + ":");
            return;
        }
        // If no configs, fallthrough will handle transition to next step in next block
    }
    // Dynamic Configuring
    if (pc.step == PendingCreation::Step::Configuring) {
        // If we have items to configure
        //std::cout << pc.configKeys.size() << std::endl;
        if (pc.configIndex < pc.configKeys.size()) {
            const std::string& key = pc.configKeys[pc.configIndex];
            //std::cout << "Key: " << key << std::endl;
            const auto& variant = pc.spec.setupConfigs.at(key);

            if (inputOpt) {
                auto result = std::visit(ParseVisitor(*inputOpt), variant);
                if (result) {
                    pc.gatheredConfigs[key] = *result;
                    pc.configIndex++;
                } else {
                    if (addPendingMessage) addPendingMessage(c, "[CREATE] Invalid input. Please try again.");
                    if (addPendingMessage) {
                        std::string prompt = std::visit(PromptVisitor(), variant);
                        addPendingMessage(c, "[CREATE] " + prompt + ":");
                    }
                    return;
                }
            }
            // Check if there's another config item
            if (pc.configIndex < pc.configKeys.size()) {
                const std::string& nextKey = pc.configKeys[pc.configIndex];
                const auto& nextVariant = pc.spec.setupConfigs.at(nextKey);
                std::string prompt = std::visit(PromptVisitor(), nextVariant);
                if (addPendingMessage) addPendingMessage(c, "[CREATE] " + prompt + ":");
                return;
            }
        }
        // Config done -> Move to Visibility (Added from SPR3 requirements)
        pc.step = PendingCreation::Step::ChooseVisibility;
        if (addPendingMessage) {
            addPendingMessage(c, "[CREATE] Make session PUBLIC or PRIVATE? (public/private)");
        }
        return;
    }
    // STEP 4: Choose Visibility (Infrastructure requirement)
    if (pc.step == PendingCreation::Step::ChooseVisibility) {
        bool isPublic = true;
        if (inputOpt) {
            std::string val = trimWhitespace(*inputOpt);
            std::transform(val.begin(), val.end(), val.begin(), ::tolower);

            if (val == "private") {
                isPublic = false;
            } else if (val == "public") {
                isPublic = true;
            } else {
                if (addPendingMessage) addPendingMessage(c, "[CREATE] Please enter 'public' or 'private'.");
                return;
            }
        }
        pc.roomVisibility = isPublic;
        // Finalize
        std::string ownerName = getUserNameOrDefault(c);
        std::string code = finalizeCreation(c, pc);
        TIMESTAMP_OUT("[ROOM] User:" << ownerName << " | Create Session | Session Code:" << code);
        creating_.erase(it); // Clear creation state
        if (addPendingMessage)
            addPendingMessage(c, "[CREATE] Session created! Role: Owner. Code: " + code +
                                   (isPublic ? " [PUBLIC]" : " [PRIVATE]") +
                                   "\n[Tip] Others can /join " + code);
        return;
    }
}

void // TODO Wishlist: refactor into indidivual function pieces
GameEngineManager::executeCmdJoin(networking::Connection c, const std::string& arg) {
    // CASE 1 — User is currently choosing (1 = player, 2 = audience)
    if (auto waiting = joining_.find(c); waiting != joining_.end()) {
        auto& sess = sessions_.at(waiting->second);
        std::string choice = trimWhitespace(arg);
        if (choice != "1" && choice != "2") {
            addPendingMessage(c, "[JOIN] Invalid choice. Enter 1 for player or 2 for audience.");
            return;
        }
        bool wantsPlayer = (choice == "1");
        // Audience not allowed
        if (!sess.audienceAllowed() && !wantsPlayer) {
            addPendingMessage(c, "[JOIN] This game does not allow audience members.");
            addPendingMessage(c, "[JOIN] You must join as a player.");
            return;
        }
        // Player slots full
        if (wantsPlayer && sess.playersCount() >= sess.maxPlayers()) {
            // No audience option → cannot join at all
            if (!sess.audienceAllowed()) {
                addPendingMessage(c, "[JOIN] Session is full. You cannot join.");
                return;
            }
            // Otherwise force audience
            addPendingMessage(c, "[JOIN] Player slots full — you can only join as audience.");
            wantsPlayer = false;
        }
        bool asPlayer = wantsPlayer;
        auto r = joinSession(c, waiting->second, asPlayer);
        joining_.erase(c);
        if (!r.success) {
            addPendingMessage(c, r.error);
            return;
        }

        TIMESTAMP_OUT("[INFO] User:" << r.username << " | Join Session | Session Code:" << r.code);

        broadcastToSession(
            r.code,
            "[ROOM " + r.code + "] " + r.username +
                " has joined as " + (asPlayer ? "player." : "audience.")
        );
        addPendingMessage(c, "[JOIN] Joined " + r.code + ".");
        return;
    }
    // CASE 2 — User was asked: "Leave current game to join X? (yes/no)"
    if (auto confirm = joinConfirm_.find(c); confirm != joinConfirm_.end()) {
        std::string reply = toLower(arg);
        std::string target = confirm->second;
        if (reply == "yes" || reply == "y") {
            joinConfirm_.erase(c);
            leaveSession(c);
            executeCmdJoin(c, target); // retry
            return;
        }
        if (reply == "no" || reply == "n") {
            joinConfirm_.erase(c);
            addPendingMessage(c, "[JOIN] Cancelled.");
            return;
        }
        addPendingMessage(c, "[JOIN] Please answer yes or no.");
        return;
    }
    // CASE 3 — /join with no arguments
    if (arg.empty()) {
        addPendingMessage(c, "[JOIN] Usage: /join <SessionCode>");
        return;
    }
    // CASE 4 — Initial attempt to join a session
    auto r = joinSession(c, arg, std::nullopt);
    // Already in a different session
    if (r.alreadyInSession) {
        std::string current = userCurrentSession_[c];
        addPendingMessage(c,
            "[JOIN] You are currently in session " + current +
            ". Leave and join " + r.code + "? (yes/no)"
        );
        joinConfirm_[c] = r.code;
        return;
    }
    // Need to choose: player or audience
    if (r.needsRoleChoice) {
        auto& sess = sessions_.at(r.code);
        // If no audience allowed → force player join
        if (!sess.audienceAllowed()) {
            // But if players full → cannot join
            if (sess.playersCount() >= sess.maxPlayers()) {
                addPendingMessage(c, "[JOIN] This session does not allow audience members.");
                addPendingMessage(c, "[JOIN] Session is full. You cannot join.");
                return;
            }
            // Otherwise automatically join as player
            auto r2 = joinSession(c, r.code, true);
            if (!r2.success) {
                addPendingMessage(c, r2.error);
                return;
            }
            broadcastToSession(
                r2.code,
                "[ROOM " + r2.code + "] " + r2.username + " has joined as player."
            );
            addPendingMessage(c, "[JOIN] Joined " + r2.code + " as player.");
            return;
        }
        // Audience allowed → present choice
        addPendingMessage(c, "[JOIN] Choose: 1 = player, 2 = audience");
        joining_[c] = r.code;
        return;
    }
    // CASE 5 — Immediate join success (no role choice)
    if (!r.success) {
        addPendingMessage(c, r.error);
        return;
    }
    TIMESTAMP_OUT("[INFO] User:" << r.username << " | Join Session | Session Code:" << r.code);
    addPendingMessage(c, "[JOIN] Joined " + r.code + ".");
}


void
GameEngineManager::executeCmdGame(networking::Connection c) {
    if (!isInSession(c)) {
        addPendingMessage(c, "[ERROR] You are not in a session.");
        return;
    }
    std::string code = userCurrentSession_.at(c);
    auto it = sessions_.find(code);
    if (it == sessions_.end()) {
        addPendingMessage(c, "[ERROR] Session not found.");
        return;
    }
    GameSession& session = it->second;
    GameEngine* engine = getGameEngine(code);
    if (!engine) {
        addPendingMessage(c, "[ERROR] Engine not found for this session.");
        return;
    }
    std::ostringstream oss;
    // --------------------------
    // SESSION OVERVIEW
    // --------------------------
    oss << "[GAME] === SESSION OVERVIEW ===\n";
    oss << "[GAME] Room Code: " << code << "\n";
    oss << "[GAME] Players in session:\n";
    for (auto& [name, conn] : getPlayers(session))
        oss << " - " << name << "\n";
    oss << "[GAME] Audience:\n";
    {
        auto audienceConns = session.getAudience();
        if (audienceConns.empty()) {
            oss << " (none)\n";
        } else {
            for (auto& conn : audienceConns) {
                std::string name = "A user";
                if (users_) {
                    auto itU = users_->find(conn);
                    if (itU != users_->end() && !itU->second.getName().empty())
                        name = itU->second.getName();
                }
                oss << " - " << name << "\n";
            }
        }
    }

    // --------------------------
    // GAME STATE
    // --------------------------
    oss << "\n[GAME] === GAME STATE ===\n";
    oss << engine->toString() << "\n"; // Scores
    if (engine->isGameOver()) {
        oss << "[GAME] State: GAME OVER\n";
    } else {
        oss << "[GAME] Current Round: " << engine->getCurrentRound() << "\n";
    }
    // --------------------------
    // MOVE LIST
    // --------------------------
    oss << "\n[GAME] === AVAILABLE MOVES ===\n";
    auto moves = engine->getAvailableMoves();
    if (moves.empty()) {
        oss << "(No moves available)\n";
    } else {
        for (auto& m : moves) {
            oss << "  - " << m << "\n";
        }
    }
    addPendingMessage(c, oss.str());
}

// ============================================================================
//  TODO: Remove before Final
// ============================================================================

void
GameEngineManager::executeCmdDebugGame(networking::Connection c) {
    if (!isInSession(c)) {
        addPendingMessage(c, "[DEBUG GAME] You are not in a session.");
        return;
    }
    const std::string code = userCurrentSession_.at(c);
    auto it = sessions_.find(code);
    if (it == sessions_.end()) {
        addPendingMessage(c, "[DEBUG GAME] Session vanished.");
        return;
    }
    GameSession& session = it->second;
    GameEngine* engine = getGameEngine(code);
    if (!engine) {
        addPendingMessage(c, "[DEBUG GAME] Engine missing.");
        return;
    }
    std::ostringstream oss;
    // Session metadata ----------------------------------------
    oss << "[DEBUGGAME] === SESSION INFO ===\n";
    oss << " Code:          " << code << "\n";
    oss << " Owner:         " << getUserNameOrDefault(session.owner()) << "\n";
    oss << " Public:        " << (session.getRoomVisibility() ? "yes" : "no") << "\n";
    oss << " Max Players:   " << session.maxPlayers() << "\n";
    oss << " Curr Players:  " << session.playersCount() << "\n";
    oss << " Audience:      " << session.audiencesCount() << "\n\n";
    // Player list ---------------------------------------------
    oss << "=== PLAYERS ===\n";
    for (auto& [name, conn] : getPlayers(session))
        oss << " - " << name << (conn == session.owner() ? " (owner)" : "") << "\n";
    // Game state ----------------------------------------------
    oss << "\n=== ENGINE ===\n";
    oss << " Started:       " << (engine->hasGameStarted() ? "yes" : "no") << "\n";
    oss << " Game Over:     " << (engine->isGameOver() ? "yes" : "no") << "\n";
    if (!engine->isGameOver())
        oss << " Current Round: " << engine->getCurrentRound() << "\n";
    oss << "\n--- Engine Summary ---\n";
    oss << engine->toString() << "\n";
    // Moves ---------------------------------------------------
    oss << "\n=== AVAILABLE MOVES ===\n";
    auto moves = engine->getAvailableMoves();
    if (moves.empty())
        oss << " (none)\n";
    else
        for (auto& m : moves) oss << " /" << m << "\n";
    addPendingMessage(c, oss.str());
}


void
GameEngineManager::executeCmdDebugLobby(networking::Connection c) {
    if (!users_) {
        addPendingMessage(c, "[ERROR] No user map bound.");
        return;
    }
    std::ostringstream oss;
    oss << "[DEBUG] Current User Status\n";
    for (auto& kv : *users_) {
        networking::Connection userConn = kv.first;
        const User& user = kv.second;

        std::string name = user.getName().empty() ? "Unnamed" : user.getName();
        std::string roomID = user.getRoomID();
        std::string location = roomID.empty() ? "Lobby" : ("InRoom(" + roomID + ")");

        bool muted    = isLobbyMuted(userConn);
        bool creating = isCreating(userConn);
        bool joining  = isJoining(userConn);

        oss << " - " << name
            << " | Conn=" << userConn.id
            << " | " << location
            << " | muted=" << (muted ? "yes" : "no");
        // Creation step info
        if (creating) {
            auto& pc = creating_.at(userConn);
            oss << " | CreatingStep = ";
        switch (pc.step) {
            case PendingCreation::Step::ChooseType:      			oss << "Choosing Game"; break;
                case PendingCreation::Step::ChooseMaxPlayers:    	oss << "Choosing Maximum Players"; break;
                case PendingCreation::Step::Configuring:    		oss << "Choosing Number of Rounds"; break;
                case PendingCreation::Step::ChooseVisibility:		oss << "Choosing Session Visibility"; break;
            }
        }
        if (joining) {
            oss << " | Joining = " << joining_.at(userConn);
        }
        oss << "\n";
    }
    addPendingMessage(c, oss.str());
}

void
GameEngineManager::executeCmdDebugCreate(networking::Connection c) {
    if (isInSession(c)) {
        addPendingMessage(c, "[DEBUG] Leave current session first.");
        return;
    }
    TreeInterpreter ti;
	auto spec = ti.createSpecification("RockPaperScissors.txt");
    auto specPtr = std::make_shared<GameSpecification>(spec);
	std::shared_ptr<const GameSpecification> constSpecPtr = specPtr;
    const int maxPlayers = 2;
    const int rounds = 3;
    const bool isPublic = true;
    std::string code = generateSessionCode();
    GameSession gs{
        code,         // room ID
        c,            // owner
        maxPlayers,   // max players
        rounds,       // rounds
        isPublic,     // public
    };
    gs.setAudienceAllowed(false);
    sessions_.emplace(code, std::move(gs));
    userCurrentSession_[c] = code;
    setUserRoom(c, code);
    lobbyMuted_.insert(c);
    try {
        // No dynamic configs for debug → empty map
        GameState state{ constSpecPtr };
        std::unordered_map<std::string, ValueTypeWrapper> emptyConfigs;
        g_sessionEngines[code] =
            std::make_unique<GameEngine>(state, rounds, emptyConfigs);
        g_sessionEngines[code]->setUpRules(specPtr->rules);
        // Add owner to engine
        std::string ownerName = getUserNameOrDefault(c);
        GameOutput out;
        g_sessionEngines[code]->addPlayer(ownerName, out);
        deliverEngineOutput(code, out);
    }
    catch (...) {
        sessions_.erase(code);
        removeUserFromSessionMaps(c);
        addPendingMessage(c, "[DEBUG] ERROR: failed to create engine.");
        return;
    }
    if (isPublic)
        broadcastToLobby("[INFO] New PUBLIC DEBUG session " + code + " created.");
    else if (!isPublic)
        broadcastToLobby("[INFO] New PRIVATE DEBUG session created.");
    addPendingMessage(c, "[DEBUG] RPS session created instantly. Code: " + code);
}

void GameEngineManager::executeCmdDebugAdd(networking::Connection c) {
    if (!isInSession(c)) {
        addPendingMessage(c, "[DEBUG ADD] You are not in a session.");
        return;
    }
    if (!users_) {
        addPendingMessage(c, "[DEBUG ADD] Internal error: users_ pointer not set.");
        return;
    }
    std::string code = userCurrentSession_[c];
    auto& session = sessions_.at(code);
    auto* engine = getGameEngine(code);
    if (!engine) {
        addPendingMessage(c, "[DEBUG ADD] Engine not running for this session.");
        return;
    }
    int maxPlayers = session.maxPlayers();
    int existingPlayers = session.playersCount();
    int freeSlots = maxPlayers - existingPlayers;
    int addedPlayers = 0;
    int addedAudience = 0;
    for (auto& [conn, user] : *users_) {
        if (conn == c) continue;                         // skip owner
        if (userCurrentSession_.contains(conn)) continue; // skip users already in a session
        std::string name = user.getName();
        // Add as PLAYER if possible
        if (freeSlots > 0) {
            session.addPlayer(conn);
            freeSlots--;
            GameOutput out;
            engine->addPlayer(name, out);
            deliverEngineOutput(code, out);
            userCurrentSession_[conn] = code;
            setUserRoom(conn, code);
            lobbyMuted_.insert(conn);
            // tell the user and the room
            addPendingMessage(conn, "[ROOM " + code + "] You were added as PLAYER.");
            broadcastToSession(code, "[ROOM " + code + "] " + name + " joined as a player.");
            addedPlayers++;
            continue;
        }
        // Otherwise add as AUDIENCE (if allowed)
        if (session.audienceAllowed()) {
            session.addAudience(conn);
            userCurrentSession_[conn] = code;
            setUserRoom(conn, code);
            lobbyMuted_.insert(conn);
            addPendingMessage(conn, "[ROOM " + code + "] You were added as AUDIENCE.");
            broadcastToSession(code, "[ROOM " + code + "] " + name + " joined as audience.");
            addedAudience++;
        }
    }
    addPendingMessage(c,
        "[DEBUG ADD] Done. Added " + std::to_string(addedPlayers) +
        " players, " + std::to_string(addedAudience) + " audience.");
}

