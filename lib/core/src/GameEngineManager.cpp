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
#include <variant>
#include <boost/variant2/variant.hpp>
// Updates:
// Restrict use of the /create command within a game session room.
// The room will be destroyed if the owner disconnects.
// The room will be destroyed if the owner use /leave command.
// Lobby chats are not displayed by default after user entering a room. Add a new command to toggle it on and off. /mute on|off
// When a user uses /join in one room to join another, they will exit the current room and then rejoin the corresponding room.
// The user's name will be displayed when they join a session (and also when they leave).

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

static std::string trimWhitespace(std::string s) {
    auto not_space = [](unsigned char ch){ return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

struct GameCatalogEntry { std::string displayName; std::string filename; };

static std::vector<GameCatalogEntry> discoverGamesViaParser() {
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

bool GameEngineManager::isInSession(networking::Connection c) const {
    return inSessionOf_.count(c) > 0;
}

bool GameEngineManager::isCreating(networking::Connection c) const {
    return creating_.count(c) > 0;
}

bool GameEngineManager::isJoining(networking::Connection c) const {
    return joinAwaitingRole_.count(c) > 0;
}

std::string GameEngineManager::sessionOf(networking::Connection c) const {
    if (auto it = inSessionOf_.find(c); it != inSessionOf_.end()) return it->second;
    return {};
}

std::vector<std::string> GameEngineManager::listActiveSessionsCodes() const {
    std::vector<std::string> out;
    out.reserve(sessions_.size());
    for (auto& kv : sessions_) out.push_back(kv.first);
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::string> GameEngineManager::listActivePublicSessionCodes() const {
    std::vector<std::string> out;
    out.reserve(sessions_.size());
    for (auto& kv : sessions_) {
        if (kv.second.visibility() == RoomVisibility::PUBLIC) {
            out.push_back(kv.first);
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::string GameEngineManager::generateSessionCode() const {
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

void GameEngineManager::sendToSession(const std::string& code, const std::string& text) {
    auto it = sessions_.find(code);
    if (it == sessions_.end() || !addPendingMessage) return;
    sendToSession(it->second, text);
}

void GameEngineManager::sendToSession(const GameSession& gs, const std::string& text) {
    if (!addPendingMessage) return;
    for (const auto& kv : inSessionOf_) {
        if (kv.second == gs.code()) {
            addPendingMessage(kv.first, text);
        }
    }
}

void GameEngineManager::handleCreateFlow(networking::Connection c, const std::optional<std::string>& inputOpt) {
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

        pc.step = PendingCreation::Step::Configuring;
        pc.configKeys.clear();
        for(const auto& [key, _] : pc.spec.setupConfigs) {
            pc.configKeys.push_back(key);
        }
        std::sort(pc.configKeys.begin(), pc.configKeys.end());
        pc.configIndex = 0;
        
        if (!pc.configKeys.empty()) {
            const std::string& nextKey = pc.configKeys[pc.configIndex];
            const auto& nextVariant = pc.spec.setupConfigs.at(nextKey);
            std::string prompt = std::visit(PromptVisitor(), nextVariant);
            if (addPendingMessage) addPendingMessage(c, "[CREATE] " + prompt + ":");
            return; 
        }
    }

    if (pc.step == PendingCreation::Step::Configuring) {
        if (pc.configIndex < pc.configKeys.size()) {
            const std::string& key = pc.configKeys[pc.configIndex];
            const auto& variant = pc.spec.setupConfigs.at(key);
            if (inputOpt) {
                auto result = std::visit(ParseVisitor(*inputOpt), variant);
                if (result) {
                    pc.gatheredConfigs[key] = *result;
                    pc.configIndex++; // Next item
                } else {
                    if (addPendingMessage) addPendingMessage(c, "[CREATE] Invalid input. Please try again.");
                    // Re-prompt current
                    if (addPendingMessage) {
                        std::string prompt = std::visit(PromptVisitor(), variant);
                        addPendingMessage(c, "[CREATE] " + prompt + ":");
                    }
                    return;
                }
            }

            if (pc.configIndex < pc.configKeys.size()) {
                const std::string& nextKey = pc.configKeys[pc.configIndex];
                const auto& nextVariant = pc.spec.setupConfigs.at(nextKey);
                std::string prompt = std::visit(PromptVisitor(), nextVariant);
                if (addPendingMessage) addPendingMessage(c, "[CREATE] " + prompt + ":");
                return;
            }
        }
        
        if (pc.gatheredConfigs.count("rounds")) {
            try {
                auto& val = pc.gatheredConfigs.at("rounds");
                if (auto pVal = boost::variant2::get_if<int>(&val.value)) {
                    pc.rounds = *pVal;
                }
            } catch(...) {}
        }
        if (pc.rounds == 0) pc.rounds = 1; // Default

        std::shared_ptr<const GameSpecification> specPtr = std::make_shared<GameSpecification>(pc.spec);
        std::string code = generateSessionCode();
        
        GameSession gs{code, c, specPtr, pc.maxPlayers, pc.rounds};
        auto [sessionIt, ok] = sessions_.emplace(code, std::move(gs));
        
        GameState& state = sessionIt->second.gameState();
        state.initializeFromSpec();
        
        if (!pc.gatheredConfigs.empty()) {
            ValueTypeWrapper configWrapper;
            std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> mapForState;
            for(const auto& [k, v] : pc.gatheredConfigs) {
                mapForState[k] = v;
            }
            configWrapper.value = mapForState;
            state.getVariables()["configuration"] = configWrapper;
        }

        inSessionOf_[c] = code;
        lobbyMuted_.insert(c);
        std::string ownerName = "A user";
        if (getUserName) { if (auto n = getUserName(c)) ownerName = *n; }

        try {
            g_sessionEngines[code] = std::make_unique<GameEngine>(pc.spec, pc.rounds);
            GameOutput out;
            g_sessionEngines[code]->addPlayer(ownerName, out);
            for (auto& line : out.lines) sendToSession(code, "[ROOM " + code + "] " + line);
        } catch (...) {
            if (addPendingMessage) addPendingMessage(c, "[CREATE] Failed to create game engine.");
            sessions_.erase(code); inSessionOf_.erase(c); lobbyMuted_.erase(c); creating_.erase(it);
            return;
        }

        creating_.erase(it);

        TIMESTAMP_OUT("[LOBBY] User:" << ownerName << " | Create Session | Session Code:" << code);
        if (addPendingMessage)
            addPendingMessage(c, "[CREATE] Session created! Role: Owner. Code: " + code +
                                   "\n[Tip] Others can /join " + code);
        if (broadcastToLobby)
            broadcastToLobby("[LOBBY] New game session created: " + code + " (" + pc.gameType + ")");
        return;
    }
}

// Join a session, if user uses /join in one room to join another room, they will exit the current room and then rejoin the corresponding room.
void GameEngineManager::joinSession(networking::Connection c, const std::string& code, const std::optional<std::string>& roleInput) {
    auto session_it = sessions_.find(code);
    if (session_it == sessions_.end()) {
        if (addPendingMessage) addPendingMessage(c, "[JOIN] Session not found: " + code);
        return;
    }

    if (isInSession(c)) leaveSession(c);

    if (!roleInput.has_value()) {
        if (addPendingMessage) {
            addPendingMessage(c, "[JOIN] Choose your role: 1 = player, 2 = audience");
        }
        joinAwaitingRole_[c] = code;
        return;
    }

    auto trimWhitespace = [](const std::string& s) -> std::string {
        auto l = s.begin(), r = s.end();
        while (l != r && std::isspace(static_cast<unsigned char>(*l))) ++l;
        while (r != l && std::isspace(static_cast<unsigned char>(*(r-1)))) --r;
        return std::string(l, r);
    };

    std::string t = trimWhitespace(*roleInput);
    if (t.empty() || !std::all_of(t.begin(), t.end(),
                                  [](unsigned char ch){ return std::isdigit(ch); })) {
        if (addPendingMessage) addPendingMessage(c, "[JOIN] Invalid selection. Enter 1 or 2.");
        return;
    }

    const std::size_t idx = std::stoul(t);
    if (idx == 0 || idx > 2) {
        if (addPendingMessage) addPendingMessage(c, "[JOIN] Out of range. Enter 1 or 2.");
        return;
    }

    if (idx == 1) {
        if (session_it->second.playersCount() >= session_it->second.maxPlayers()) {
            if (addPendingMessage) {
                addPendingMessage(c, "[JOIN] Session is full. Please /join again if you want to enter as audience.");
            }
            joinAwaitingRole_.erase(c);
            return;
        }
        inSessionOf_[c] = code;
        session_it->second.addPlayer(c);
        
        std::string name = "A user";
        if (getUserName) { if (auto n = getUserName(c)) { name = *n; } }
        session_it->second.gameState().addPlayer(User(name));

        if (auto itE = g_sessionEngines.find(code); itE != g_sessionEngines.end()) {
            GameOutput out; itE->second->addPlayer(name, out);
            for (auto& line : out.lines) if (addPendingMessage) addPendingMessage(c, "[TEST] " + line);
        }

        if (addPendingMessage)
            addPendingMessage(c, "[JOIN] Joined " + code + ". (role player)");
        TIMESTAMP_OUT("[ROOM] User:" << name << " | Join Session | Session Code:" << code);
        sendToSession(code, "[ROOM " + code + "] " + name + " has joined the room as player.");
        lobbyMuted_.insert(c);
        joinAwaitingRole_.erase(c);

    } else {
        inSessionOf_[c] = code;
        session_it->second.addAudience(c);
        
        std::string name = "A user";
        if (getUserName) { if (auto n = getUserName(c)) { name = *n; } }
        session_it->second.gameState().addAudience(User(name));

        if (addPendingMessage)
            addPendingMessage(c, "[JOIN] Joined " + code + ". (role audience, you cannot play game but watch)");
        TIMESTAMP_OUT("[ROOM] User:" << name << " | Join Session | Session Code:" << code);
        sendToSession(code, "[ROOM " + code + "] " + name + " has joined the room as audience.");
        lobbyMuted_.insert(c);
        joinAwaitingRole_.erase(c);
    }
}

void GameEngineManager::handleJoinFlow(networking::Connection c, const std::string& text) {
    auto it = joinAwaitingRole_.find(c);
    if (it == joinAwaitingRole_.end()) return;

    const std::string& code = it->second;
    joinSession(c, code, text);
}

// leave the session by /leave
void GameEngineManager::leaveSession(networking::Connection c) {
    if (!isInSession(c)) return;
    auto code = inSessionOf_[c];
    auto it = sessions_.find(code);
    if (it != sessions_.end()) {
        std::string name = "A user";
        if (getUserName) { if (auto n = getUserName(c)) name = *n; }

        if (auto itE = g_sessionEngines.find(code); itE != g_sessionEngines.end()) {
            GameOutput out; itE->second->removePlayer(name, out);
            it->second.gameState().removePlayer(name);
            for (auto& line : out.lines) sendToSession(it->second, "[ROOM " + code + "] " + line);
        }

        it->second.remove(c);
        TIMESTAMP_OUT("[ROOM] User:" << name << " | Leave Session | Session Code:" << code);
        sendToSession(it->second, "[ROOM " + code + "] " + name + " has left the room.");

        if (it->second.empty()) {
            sessions_.erase(it);
            g_sessionEngines.erase(code);
            if (broadcastToLobby) broadcastToLobby("[LOBBY] Session " + code + " has been closed");
        }
    }
    inSessionOf_.erase(c);
    lobbyMuted_.erase(c);
}

// If the user is the owner, close the session and return all members to the lobby.
void GameEngineManager::closeSessionIfOwner(networking::Connection c) {
    if (!isInSession(c)) return;
    auto code = inSessionOf_[c];
    auto it = sessions_.find(code);
    if (it == sessions_.end()) return;

    if (it->second.owner() == c) {
        std::vector<networking::Connection> toMove;
        toMove.reserve(inSessionOf_.size());
        for (const auto& kv : inSessionOf_) {
            if (kv.second == code) toMove.push_back(kv.first);
        }

        if (auto itE = g_sessionEngines.find(code); itE != g_sessionEngines.end()) {
            GameOutput out;
            for (auto cc : toMove) {
                std::string pname = "A user";
                if (getUserName) {
                    if (auto n = getUserName(cc)) pname = *n;
                }
                itE->second->removePlayer(pname, out);
            }
            for (auto& line : out.lines) {
                sendToSession(it->second, "[ROOM " + code + "] " + line);
            }
            g_sessionEngines.erase(itE);
        }

        sendToSession(it->second, "[ROOM " + code + "] Session closed by Owner, return to LOBBY");

        for (auto cc : toMove) {
            inSessionOf_.erase(cc);
            lobbyMuted_.erase(cc); // leaving session -> unmute lobby
        }

        sessions_.erase(it);

        std::string ownerName = "A user";
        if (getUserName) {
            if (auto n = getUserName(c)) ownerName = *n;
        }
        TIMESTAMP_OUT("[LOBBY] User:" << ownerName << " | Close Session | Session Code:" << code);
        if (broadcastToLobby) broadcastToLobby("[LOBBY] Session " + code + " has closed");
    } else {
        if (addPendingMessage) addPendingMessage(c, "[ERROR] Only Owner can close the current session");
    }
}

// /list
std::string GameEngineManager::listSessionsText() const {
    std::ostringstream oss;
    oss << "[LIST] Active sessions：" << (sessions_.empty() ? " (none)" : "") << "\n";
    for (const auto& kv : sessions_) {
        oss << "  - " << kv.first << " (Players = " << kv.second.playersCount()
            << ", Audiences = " << kv.second.audiencesCount() << ")\n";
    }
    return oss.str();
}

// Lobby mute query and setting
bool GameEngineManager::isLobbyMuted(networking::Connection c) const {
    return lobbyMuted_.count(c) > 0;
}
void GameEngineManager::setLobbyMute(networking::Connection c, bool m) {
    if (m) lobbyMuted_.insert(c);
    else   lobbyMuted_.erase(c);
}

void GameEngineManager::handleCommand(networking::Connection c, const std::string& cmdline) {
    std::istringstream iss(cmdline);
    std::string text; iss >> text;

    std::string name = "A user";
    if (getUserName) {
        if (auto n = getUserName(c)) name = *n;
    }

    if (text == "/help") {
        TIMESTAMP_OUT("User:" << name << " | Use command | /help"); // Server side output
        if (addPendingMessage)
            addPendingMessage(c,
                "[LOBBY] Commands:\n"
                "  /help    - Show help message\n"
                "  /create  - (Create a game session room,         TESTING)\n"
                "  /list    - (List all active game session rooms, TESTING)\n"
                "  /join    - (Join in a game session room,        TESTING)\n"
                "  /leave   - (Leave current game session room,    TESTING)\n"
                "  /close   - (As owner, close current session,    TESTING)\n"
                "  /mute    - (As user, mute looby message,        TESTING)\n"
              /*"  /move    - (Make a move in the game,            TESTING)\n"*/
                "  /start   - (As owner, start the session,        PLACEHOLDER)");
        return;
    }
    /*
    if (text == "/move") {
        if (!isInSession(c)) {
            if (addPendingMessage) addPendingMessage(c, "[ERROR] You are not in a session.");
            return;
        }
        std::string move; iss >> move;
        if (move.empty()) {
            if (addPendingMessage) addPendingMessage(c, "[MOVE] Usage: /move <rock|paper|scissors>");
            return;
        }

        int move_id = -1;
        if (move == "rock") move_id = 0;
        else if (move == "paper") move_id = 1;
        else if (move == "scissors") move_id = 2;

        if (move_id == -1) {
            if (addPendingMessage) addPendingMessage(c, "[MOVE] Invalid move. Use rock, paper, or scissors.");
            return;
        }

        const std::string code = inSessionOf_.at(c);
        auto& session = sessions_.at(code);
        auto& state = session.gameState();
        std::string playerName = "A User";
        if (getUserName) { if(auto name = getUserName(c)) playerName = *name; }

        state.setPlayerState(playerName, "choice", move_id);
        if (addPendingMessage) addPendingMessage(c, "[MOVE] You chose " + move);

        // Check if all players have made a move
        bool all_moved = true;
        for (const auto& p_name : state.players()) {
            if (!state.getPlayerState(p_name, "choice")) {
                all_moved = false;
                break;
            }
        }

        if (all_moved) {
            sendToSession(session, "--- Round " + std::to_string(state.currentRound() + 1) + " ---");
            auto tallyResult = state.enforceRule("tallyScores");
            if (!tallyResult.success) {
                sendToSession(session, "Error tallying scores: " + tallyResult.message);
                return;
            }

            auto winnerResult = state.enforceRule("checkWinner");
            if (!winnerResult.success) {
                sendToSession(session, "Error checking winner: " + winnerResult.message);
                return;
            }
            state.incrementRound();
            sendToSession(session, state.toString());
            state.clearPlayerVariable("choice");

            if (state.isGameOver()) {
                sendToSession(session, "--- GAME OVER ---");
            }
        }
        return;
    }*/

    if (text == "/create") {
        TIMESTAMP_OUT("User:" << name << " | Use command | /create"); // Server side output
        if (isInSession(c)) {
            if (addPendingMessage) addPendingMessage(c, "[ERROR] You are already in a session. Please return to LOBBY before creating a new one.");
            return;
        }
        handleCreateFlow(c, std::nullopt);
        return;
    }

    if (text == "/list")   { 
        TIMESTAMP_OUT("User:" << name << " | Use command | /list"); // Server side output
        if (addPendingMessage) addPendingMessage(c, listSessionsText()); 
        return; 
    }

    if (text == "/join") {
        std::string code; iss >> code;
        if (code.empty()) {
            if (addPendingMessage) addPendingMessage(c, "[JOIN] Usage：/join <Session Code>");
        } else {
            TIMESTAMP_OUT("User:" << name << " | Use command | /join"); // Server side output
            joinSession(c, code, std::nullopt);
        }
        return;
    }

    if (text == "/leave") {
        if (isInSession(c)) {
            const std::string code = inSessionOf_[c];
            auto it = sessions_.find(code);
            if (it != sessions_.end() && it->second.owner() == c) {
                closeSessionIfOwner(c); // If the user issuing the /leave command is the owner, the session will be destroyed as well
                return;
            }
            TIMESTAMP_OUT("User:" << name << " | Use command | /leave"); // Server side output
            leaveSession(c);
            if (addPendingMessage) addPendingMessage(c, "[LEAVE] Returned to LOBBY.");
        }
        return;
    }

    if (text == "/close") { 
        TIMESTAMP_OUT("User:" << name << " | Use command | /close"); // Server side output
        closeSessionIfOwner(c); 
        return; 
    }

    if (text == "/start") {
        if (!isInSession(c)) {
            if (addPendingMessage) addPendingMessage(c, "[ERROR] You are not in a session.");
            return;
        }
        const std::string code = inSessionOf_[c];
        auto it = sessions_.find(code);
        if (it == sessions_.end()) {
            if (addPendingMessage) addPendingMessage(c, "[ERROR] Session not found.");
            return;
        }
        if (it->second.owner() == c) {
            TIMESTAMP_OUT("User:" << name << " | Use command | /start"); // Server side output
            std::string ownerName = "A user";
            if (getUserName) {
                if (auto n = getUserName(c)) ownerName = *n;
            }
            TIMESTAMP_OUT("[ROOM] User:" << ownerName << " | Start Session | Session Code:" << code); // Server side output

            if (auto itE = g_sessionEngines.find(code); itE != g_sessionEngines.end()) {
                GameOutput out;
                itE->second->start(out);
                for (auto& line : out.lines) sendToSession(code, "[ROOM " + code + "] " + line);
            }

        } else {
            if (addPendingMessage) addPendingMessage(c, "[ERROR] Only Owner can start the session.");
            return;
        }
        return;
    }

    // Under the defined conditions, only users who are inside a room and have mute enabled will not receive any messages from the Lobby.
    // Currently, our project only has two "locations": the main lobby and the rooms.
    if (text == "/mute") { 
        std::string arg; iss >> arg;
        if (arg == "on") {
            setLobbyMute(c, true);
            TIMESTAMP_OUT("User:" << name << " | Use command | /mute on"); // Server side output
            if (addPendingMessage) addPendingMessage(c, "[MUTE] Lobby messages will be hidden while you are in a room.");
        } else if (arg == "off") {
            setLobbyMute(c, false);
            TIMESTAMP_OUT("User:" << name << " | Use command | /mute off"); // Server side output
            if (addPendingMessage) addPendingMessage(c, "[MUTE] Lobby messages will be visible while you are in a room.");
        } else {
            if (addPendingMessage) addPendingMessage(c, "[MUTE] Usage: /mute on|off");
        }
        return;
    }

    if (!cmdline.empty() && cmdline[0] == '/') {
        if (!isInSession(c)) {
            if (addPendingMessage) addPendingMessage(c, "[ERROR] Unknown command. Type /help to view help.");
            return;
        }

        std::string move = cmdline.substr(1);
        move = trimWhitespace(move);
        if (move.empty()) {
            if (addPendingMessage) addPendingMessage(c, "[MOVE] Usage: /<option>, e.g. /Rock");
            return;
        }

        const std::string code = inSessionOf_.at(c);
        auto itE = g_sessionEngines.find(code);
        if (itE == g_sessionEngines.end()) {
            if (addPendingMessage) addPendingMessage(c, "[ERROR] Engine not started.");
            return;
        }

        std::string playerName = "A user";
        if (getUserName) { if (auto n = getUserName(c)) playerName = *n; }

        GameOutput out;
        itE->second->applyMove(playerName, move, out);
        for (auto& line : out.lines) {
            sendToSession(code, "[ROOM " + code + "] " + line);
        }
        return;
    }

    if (addPendingMessage) addPendingMessage(c, "[ERROR] Unknown command. Type /help to view help.");
}

void GameEngineManager::setNamedUsers(
    std::unordered_map<networking::Connection, User, networking::ConnectionHash>* users
) {
    namedUsers_ = users;
}

// ============================================================================
//  These will be fully implemented next week
//	IOManager will receive inputs from User, delegate them to appropriate object
//		`/help` will call Lobby::executeCmdHelp() which uses IOManager to output the help list
//		'/create' will call GameEngineManager::executeCmdCreate() which progresses through creating a Game Session
// ============================================================================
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
