#include "GameEngineManager.h"
#include <random>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iostream>
#include "TimeStamp.h"

#include <dirent.h>
#include <sys/types.h>
#include <cstring>
#include <optional>

#include "TreeInterpreter.h"
#include "GameEngine.h"
#include <unordered_map>
#include <memory>
#include <variant>
#include <boost/variant2/variant.hpp>

namespace {
    std::unordered_map<std::string, std::unique_ptr<GameEngine>> g_sessionEngines;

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
}

// ===========================================================
// Helper Functions (refactored repeated code blocks)
// ===========================================================
static std::string
toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    return s;
}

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
GameEngineManager::sessionExists(const std::string& code) const {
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
        } catch (...) {}
    }
    closedir(dir);
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { 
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

GameEngineManager::CreateResult
GameEngineManager::handleChooseGame(PendingCreation& pc, const std::string& input) {
    CreateResult r;
    if (input.empty() || !std::all_of(input.begin(), input.end(), ::isdigit)) {
        r.status = CreateResult::Status::Error;
        r.error = "[CREATE] Enter a number.";
        return r;
    }
    size_t idx = std::stoul(input);
    if (idx == 0 || idx > pc.catalog.size()) {
        r.status = CreateResult::Status::Error;
        r.error = "[CREATE] Out of range.";
        return r;
    }
    pc.gameType = pc.catalog[idx - 1];
    TreeInterpreter ti;
    pc.spec = ti.createSpecification(pc.gameType);
    pc.step = PendingCreation::Step::ChooseMaxPlayers;
    std::ostringstream oss;
    oss << "[CREATE] Enter maximum number of players (range "
        << pc.spec.player_range.first << "-" << pc.spec.player_range.second << "):";
    r.status = CreateResult::Status::Prompt;
    r.prompt = oss.str();
    return r;
}

GameEngineManager::CreateResult
GameEngineManager::handleChooseMaxPlayers(PendingCreation& pc, const std::string& input) {
    CreateResult r;
    if (input.empty() || !std::all_of(input.begin(), input.end(), ::isdigit)) {
        r.status = CreateResult::Status::Error;
        r.error = "[ERROR] Enter a valid number.";
        return r;
    }
    int chosenMax = std::stoi(input);
    auto [minAllowed, maxAllowed] = pc.spec.player_range;

    if (chosenMax < minAllowed || chosenMax > maxAllowed) {
        r.status = CreateResult::Status::Error;
        r.error = "[ERROR] MAX players must be in range "
                  + std::to_string(minAllowed) + "-"
                  + std::to_string(maxAllowed) + ".";
        return r;
    }
    pc.maxPlayers = chosenMax;
    pc.step = PendingCreation::Step::ChooseRounds;
    std::ostringstream oss;
    oss << "[CREATE] Enter number of rounds (range "
        << pc.spec.num_rounds.first << "-" << pc.spec.num_rounds.second << "):";
    r.status = CreateResult::Status::Prompt;
    r.prompt = oss.str();
    return r;
}

GameEngineManager::CreateResult
GameEngineManager::handleChooseRounds(PendingCreation& pc, const std::string& input) {
    CreateResult r;
    if (input.empty() || !std::all_of(input.begin(), input.end(), ::isdigit)) {
        r.status = CreateResult::Status::Error;
        r.error = "[ERROR] Enter a valid number.";
        return r;
    }
    int value = std::stoi(input);
    auto [minRounds, maxRounds] = pc.spec.num_rounds;
    if (value < minRounds || value > maxRounds) {
        r.status = CreateResult::Status::Error;
        r.error = "[ERROR] Out of range (" +
                  std::to_string(minRounds) + "-" +
                  std::to_string(maxRounds) + ").";
        return r;
    }
    pc.rounds = value;

    // Bypasses Audience and Room Visibility for now
    //pc.audienceAllowed = true;
    //pc.roomVisibility = true;
    //r.status = CreateResult::Status::Complete;

    // Uncomment this when active
    pc.step = PendingCreation::Step::ChooseAudience;
    r.status = CreateResult::Status::Prompt;
    r.prompt = "[CREATE] Allow audience? (yes/no)";
    return r;
}

GameEngineManager::CreateResult
GameEngineManager::handleChooseAudience(PendingCreation& pc, const std::string& input) {
    CreateResult r;
    std::string reply = toLower(trimWhitespace(input));
    if (reply.empty()) {
        r.status = CreateResult::Status::Error;
        r.error = "[ERROR] Please type 'yes' or 'no'.";
        return r;
    }
    if (reply == "yes" || reply[0] == 'y') {
        pc.audienceAllowed = true;
    }
    else if (reply == "no" || reply[0] == 'n') {
        pc.audienceAllowed = false;
    }
    else {
        r.status = CreateResult::Status::Error;
        r.error = "[ERROR] Please type 'yes' or 'no'.";
        return r;
    }
    pc.step = PendingCreation::Step::ChooseVisibility;
    r.status = CreateResult::Status::Prompt;
    r.prompt = "[CREATE] Make session PUBLIC or PRIVATE?";
    return r;
}

GameEngineManager::CreateResult
GameEngineManager::handleChooseVisibility(PendingCreation& pc, const std::string& input) {
    CreateResult r;
    std::string reply = toLower(input);
    if (reply == "public") {
        pc.roomVisibility = true;
    }
    else if (reply == "private") {
        pc.roomVisibility = false;
    }
    else {
        r.status = CreateResult::Status::Error;
        r.error = "[ERROR] Please enter 'public' or 'private'.";
        return r;
    }
    r.status = CreateResult::Status::Complete;
    return r;
}

std::string GameEngineManager::finalizeCreation(networking::Connection c, PendingCreation& pc) {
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
        specPtr,
        //pc.minPlayers,
        pc.maxPlayers,
        pc.rounds,
        pc.roomVisibility
    };
    
    auto [sessionIt, ok] = sessions_.emplace(code, std::move(gs));
    GameState& state = sessionIt->second.gameState();
    state.initializeFromSpec();
    
    // Inject gathered dynamic configs into GameState variables
    if (!pc.gatheredConfigs.empty()) {
        ValueTypeWrapper configWrapper;
        std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> mapForState;
        for(const auto& [k, v] : pc.gatheredConfigs) {
            mapForState[k] = v;
        }
        configWrapper.value = mapForState;
        state.getVariables()["configuration"] = configWrapper;
    }

    // 4. Update Infrastructure Mappings
    userCurrentSession_[c] = code;
    setUserRoom(c, code);
    lobbyMuted_.insert(c);
    auto owner = getUserNameOrDefault(c);
    g_sessionEngines[code] = std::make_unique<GameEngine>(pc.spec, pc.rounds);
    GameOutput out;
    g_sessionEngines[code]->addPlayer(owner, out);
    for (auto& line : out.publicLines)
        sendToGameSession(sessions_.at(code), "[GAME] " + line);
    if (broadcastToLobby && pc.roomVisibility)
        broadcastToLobby("[INFO] New PUBLIC session " + code + " created.");
    return code;
}

// ===========================================================
// TODO - IO
// ===========================================================
void
GameEngineManager::deliverToSession(const GameSession& gs, const std::string& text) {
    if (!addPendingMessage) return;
    for (auto& kv : userCurrentSession_)
        if (kv.second == gs.code())
            addPendingMessage(kv.first, text);
}

void  // Room Chat
GameEngineManager::sendToRoom(const std::string& code, const std::string& text) {
    auto it = sessions_.find(code);
    if (it == sessions_.end()) return;
    deliverToSession(it->second, text);
}

void GameEngineManager::sendToSession(const std::string& code, const std::string& text) {
    sendToRoom(code, text);
}

void // Game play
GameEngineManager::sendToGameSession(const GameSession& gs, const std::string& text) {
    deliverToSession(gs, text);
}
// TODO END

void
GameEngineManager::deliverEngineOutput(const std::string& code, const GameOutput& out) {
    auto it = sessions_.find(code);
    if (it == sessions_.end()) return;
    const GameSession& sess = it->second;
// Send all PRIVATE lines
    for (const auto& kv : out.privateLines) {
        const std::string& playerName = kv.first;
        const auto& lines = kv.second;
        networking::Connection targetConn{};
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
        sendToRoom(code, "[GAME] " + line);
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

void GameEngineManager::closeSessionIfOwner(networking::Connection c) {
    if (!isInSession(c)) return;
    std::string code = userCurrentSession_[c];
    if (isOwnerOfSession(c, code)) {
        executeCmdLeave(c);
    } else {
        if (addPendingMessage) addPendingMessage(c, "[ERROR] Only owner can close session.");
    }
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

std::vector<std::string>
GameEngineManager::listActiveSessionsCodes() const {
    std::vector<std::string> out;
    for (auto& kv : sessions_) out.push_back(kv.first);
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
    auto it = sessions_.find(r.code);
    if (it == sessions_.end()) {
        r.error = "[ERROR] Session not found.";
        return r;
    }
    if (it->second.owner() != c) {
        r.error = "[ERROR] Only the Owner can start the session.";
        return r;
    }
    int currPlayers = it->second.playersCount();
    int minPlayers = it->second.spec().player_range.first;
    if (currPlayers < minPlayers) {
        r.error = "[ERROR] Not enough players to start. "
                  "Need at least " + std::to_string(minPlayers) + ".";
        return r;
    }
    if (auto itE = g_sessionEngines.find(r.code); itE != g_sessionEngines.end()) {
        GameOutput out;
        itE->second->start(out);
        r.engineLines = std::move(out);
    }
    r.success = true;
    return r;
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
        sendToRoom(r.code, "[ROOM " + r.code + "] " + line);
    sendToRoom(r.code, "[ROOM " + r.code + "] Session closed by owner — returning to lobby.");
    broadcastToLobby("[INFO] " + r.leaveCaller + " closed session " + r.code + ".");
    TIMESTAMP_OUT("[INFO] User:" << r.leaveCaller << " | Closed Session | Code:" << r.code);
}


void
GameEngineManager::executeCmdLeave(networking::Connection c) {
    ExitResult r = leaveSession(c);
    if (!r.wasInSession) {
        addPendingMessage(c, "[LEAVE] You are not in a session.");
        return;
    }
    for (auto& line : r.engineMessages)
        sendToRoom(r.code, "[ROOM " + r.code + "] " + line);
    if (r.wasOwnerOfSession && r.sessionClosed) {
        sendToRoom(r.code, "[ROOM " + r.code + "] Session closed by owner — returning to lobby.");
        addPendingMessage(c, "[LEAVE] Returned to lobby.");
        broadcastToLobby("[INFO] " + r.leaveCaller + " closed session " + r.code + ".");
        TIMESTAMP_OUT("[INFO] User:" << r.leaveCaller << " | Closed Session | Code:" << r.code);
        return;
    }
    sendToRoom(r.code, "[ROOM " + r.code + "] " + r.leaveCaller + " has left the session.");
    addPendingMessage(c, "[LEAVE] Returned to lobby.");
    TIMESTAMP_OUT("[INFO] User:" << r.leaveCaller << " | Left Session | Code:" << r.code);
    if (r.sessionClosed && broadcastToLobby)
        broadcastToLobby("[INFO] Session " + r.code + " has been closed.");
}

void
GameEngineManager::executeCmdClose(networking::Connection c) {
    closeSessionIfOwner(c);
}

void
GameEngineManager::executeCmdStart(networking::Connection c) {
    auto r = startSession(c);
    if (!r.success) {
        addPendingMessage(c, r.error);
        return;
    }
    deliverEngineOutput(r.code, r.engineLines);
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
        bool isPublic = sess.getRoomVisibility();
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
    sendToRoom(code, "[ROOM " + code + "] " + speaker + ": " + msg);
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
    if (isInSession(c)) {
        addPendingMessage(c, "[CREATE] You are already in a game. Please '/leave' to be able to create a game.");
        return;
    }
    if (!isCreating(c)) {
        PendingCreation pc;
        auto cats = discoverGamesViaParser();
        if (cats.empty()) {
            addPendingMessage(c, "[CREATE] No games available.");
            return;
        }
        for (auto& e : cats)
            pc.catalog.push_back(e.filename);
        pc.step = PendingCreation::Step::ChooseGame;
        creating_[c] = std::move(pc);
        std::ostringstream oss;
        oss << "[CREATE] Select a game:\n";
        for (size_t i = 0; i < cats.size(); ++i)
            oss << "  " << (i+1) << ". " << cats[i].displayName << "\n";
        oss << "[CREATE] Enter a number:";
        addPendingMessage(c, oss.str());
        return;
    }
    auto& pc = creating_.at(c);
    std::string trimmed = trimWhitespace(input);
    CreateResult r;
    switch (pc.step) {
        case PendingCreation::Step::ChooseGame:
            r = handleChooseGame(pc, trimmed);
            break;
        case PendingCreation::Step::ChooseMaxPlayers:
            r = handleChooseMaxPlayers(pc, trimmed);
            break;
        case PendingCreation::Step::ChooseRounds:
            r = handleChooseRounds(pc, trimmed);
            break;
        case PendingCreation::Step::ChooseAudience:
            r = handleChooseAudience(pc, trimmed);
            break;
        case PendingCreation::Step::ChooseVisibility:
            r = handleChooseVisibility(pc, trimmed);
            break;
    }
    if (r.status == CreateResult::Status::Error) {
        addPendingMessage(c, r.error);
        return;
    }
    if (r.status == CreateResult::Status::Prompt) {
        addPendingMessage(c, r.prompt);
        return;
    }
    if (r.status == CreateResult::Status::Complete) {
        std::string code = finalizeCreation(c, pc);
        creating_.erase(c);
        addPendingMessage(c, "[CREATE] Session created! Code: " + code);
        return;
    }
}

void
GameEngineManager::executeCmdJoin(networking::Connection c, const std::string& arg) {
    if (auto waiting = joining_.find(c); waiting != joining_.end()) {
        auto r = joinSession(c, waiting->second, trimWhitespace(arg) == "1");
        joining_.erase(c);
        if (!r.success) {
            addPendingMessage(c, r.error);
            return;
        }
        sendToRoom(r.code, "[ROOM " + r.code + "] " + r.username +
            " has joined as " + (trimWhitespace(arg) == "1" ? "player." : "audience."));
        addPendingMessage(c, "[JOIN] Joined " + r.code + ".");
        return;
    }
    // waiting on leave confirmation?
    if (auto confirm = joinConfirm_.find(c); confirm != joinConfirm_.end()) {
        std::string reply = toLower(arg);
        std::string target = confirm->second;
        if (reply == "yes" || reply == "y") {
            joinConfirm_.erase(c);
            leaveSession(c);
            executeCmdJoin(c, target);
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
    if (arg.empty()) {
        addPendingMessage(c, "[JOIN] Usage: /join <SessionCode>");
        return;
    }
    auto r = joinSession(c, arg, std::nullopt);
    if (r.alreadyInSession) {
        std::string current = userCurrentSession_[c];
        addPendingMessage(c,
            "[JOIN] You are currently in session " + current +
            ". Leave and join " + r.code + "? (yes/no)"
        );
       joinConfirm_[c] = r.code;
        return;
    }
    if (r.needsRoleChoice) {
        addPendingMessage(c, "[JOIN] Choose: 1 = player, 2 = audience");
        joining_[c] = r.code;
        return;
    }
    if (!r.success) {
        addPendingMessage(c, r.error);
        return;
    }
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
    oss << "[GAME] === SESSION INFO ===\n";
    oss << "[GAME] Code: " << code << "\n";
    oss << "[GAME] Players in session:\n";

    for (auto& [name, conn] : getPlayers(session)) {
        oss << " - " << name << "\n";
    }
    // --------------------------
    // GAME STATE
    // --------------------------
    oss << "\n[GAME] === GAME STATE ===\n";
    oss << engine->toString() << "\n";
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
    sendToRoom(code, oss.str());
}

// TODO Remove for final
void
GameEngineManager::executeCmdDebug(networking::Connection c) {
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
        bool muted   = isLobbyMuted(userConn);
        bool creating = isCreating(userConn);
        bool joining  = isJoining(userConn);

        oss << " - " << name
            << " | Conn=" << userConn.id
            << " | " << location
            << " | muted=" << (muted ? "yes" : "no");

        // Creation step info
        if (creating) {
            auto& pc = creating_.at(userConn);
            oss << " | CreatingStep=";
            switch (pc.step) {
                case PendingCreation::Step::ChooseGame:      oss << "ChooseGame"; break;
                case PendingCreation::Step::ChooseMaxPlayers:    oss << "ChooseMaxPlayers"; break;
                case PendingCreation::Step::ChooseRounds:    oss << "ChooseRounds"; break;
                case PendingCreation::Step::ChooseAudience:  oss << "ChooseAudience"; break;
                case PendingCreation::Step::ChooseVisibility:oss << "ChooseVisibility"; break;
            }
        }
        if (joining) {
            oss << " | Joining=" << joining_.at(userConn);
        }
        oss << "\n";
    }
    addPendingMessage(c, oss.str());
}

// TODO Remove for final
void GameEngineManager::executeCmdDebugCreate(networking::Connection c) {
    if (isInSession(c)) {
        addPendingMessage(c, "[DEBUGCREATE] Leave current session first.");
        return;
    }
    TreeInterpreter ti;
    GameSpecification spec = ti.createSpecification("RockPaperScissors.txt");
    PendingCreation pc;
    pc.spec = spec;
    pc.maxPlayers = 2;
    pc.rounds = 3;
    pc.audienceAllowed = true;
    pc.roomVisibility = true;
    std::string code = finalizeCreation(c, pc);
    addPendingMessage(c, "[DEBUGCREATE] Created debug session " + code);
}
