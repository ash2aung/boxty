#include "GameEngineManager.h"
#include <random>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iostream>
//#include "NetworkSessionAdapter.h"
#include "TimeStamp.h"

// Updates:
// Restrict use of the /create command within a game session room.
// The room will be destroyed if the owner disconnects.
// The room will be destroyed if the owner use /leave command.
// Lobby chats are not displayed by default after user entering a room. Add a new command to toggle it on and off. /mute on|off
// When a user uses /join in one room to join another, they will exit the current room and then rejoin the corresponding room.
// The user's name will be displayed when they join a session (and also when they leave).

static std::string trimWhitespace(std::string s) {
    auto not_space = [](unsigned char ch){ return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

bool GameEngineManager::isInSession(networking::Connection c) const {
    return inSessionOf_.count(c) > 0;
}

bool GameEngineManager::isCreating(networking::Connection c) const {
    return creating_.count(c) > 0;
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

void GameEngineManager::beginCreateFlow(networking::Connection c) {
    creating_[c] = PendingCreation{};
    if (addPendingMessage)
        addPendingMessage(c, "[CREATE] Please select the game type: enter 1 = game1 or 2 = game2"); // Again game1 and game2 are placeholder
    // A condition for canceling the creation process can be added here.
}

void GameEngineManager::continueCreateFlow(networking::Connection c, const std::string& input) {
    auto it = creating_.find(c);
    if (it == creating_.end()) return;
    auto& pc = it->second;

    if (pc.step == PendingCreation::Step::ChooseType) {
        std::string t = trimWhitespace(input);
        if (t == "1" || t == "2") {
            pc.gameType = t;
            pc.step = PendingCreation::Step::ChooseMaxPlayers;
            if (addPendingMessage)
                addPendingMessage(c, "[CREATE] Please enter the maximum number of players (any number will do, no verification is required NOW): ");
            // Max players ...
            // ...
            // ...

        } else {
            if (addPendingMessage)
                addPendingMessage(c, "[CREATE] Invalid selection, please enter 1 or 2: ");
        }
        return;
    }

    if (pc.step == PendingCreation::Step::ChooseMaxPlayers) {
        pc.maxPlayers = 0; // Placeholder
        pc.step = PendingCreation::Step::ChooseRounds;
        if (addPendingMessage)
            addPendingMessage(c, "[CREATE] Please enter the number of rounds (any number will do, no verification is required NOW): ");
        // Max rounds ...
        // ...
        // ...

        return;
    }

    if (pc.step == PendingCreation::Step::ChooseRounds) {
        pc.rounds = 0; // Placeholder
        std::string code = generateSessionCode();
        GameSession gs{code, c}; // Owner will automatically joins the player set
        
        // --- BEGIN MODIFICATION ---
        // Initialize the GameState for a new RPS game
        auto& state = gs.gameState();
        state = game::rps::createRPSGameState(5); // 5 rounds for now
        game::rps::registerRPSRules(state);
        
        // Add the owner to the GameState
        if (getUserName) {
            if (auto name = getUserName(c)) {
                state.initializePlayer(*name);
            }
        }
        // --- END MODIFICATION ---

        sessions_.emplace(code, std::move(gs));
        inSessionOf_[c] = code;
        lobbyMuted_.insert(c); // The default mute lobby is set when entering the room
        creating_.erase(it);

        std::string ownerName = "A user";
        if (getUserName) {
            if (auto n = getUserName(c)) ownerName = *n;
        }
        TIMESTAMP_OUT("[LOBBY] User:" << ownerName << " | Create Session | Session Code:" << code); // Server side output

        if (addPendingMessage)
            addPendingMessage(c, "[CREATE] Session created, your role: Owner. Session code: " + code +
                                   "\n[Tip] Other players can join in the room with /join " + code);
        if (broadcastToLobby)
            broadcastToLobby("[LOBBY] New game session created, code: " + code);
        return;
    }
}

// Join a session, if user uses /join in one room to join another room, they will exit the current room and then rejoin the corresponding room.
void GameEngineManager::joinSession(networking::Connection c, const std::string& code) {
    auto session_it = sessions_.find(code);
    if (session_it == sessions_.end()) {
        if (addPendingMessage) addPendingMessage(c, "[JOIN] Session not found: " + code);
        return;
    }
    if (isInSession(c)) leaveSession(c);
    inSessionOf_[c] = code;
    session_it->second.addPlayer(c);

    // --- BEGIN MODIFICATION ---
    // Add the new player to the GameState and sync them
    auto& state = session_it->second.gameState();
    std::string name = "A user";
    if (getUserName) {
        if (auto n = getUserName(c)) {
            name = *n;
            state.initializePlayer(name);
        }
    }
    if (addPendingMessage) {
        addPendingMessage(c, "[SYNC] Current game state:\n" + state.toString());
    }
    // --- END MODIFICATION ---

    if (addPendingMessage)
        addPendingMessage(c, "[JOIN] Joined the session " + code + ". Please select your role (1=player/2=audience) (not implemented here yet).");
    // Choose roles
    
    TIMESTAMP_OUT("[ROOM] User:" << name << " | Join Session | Session Code:" << code); // Server side output

    // Broadcast the user's name to all members in the session and notify them that the user has joined.
    sendToSession(code, "[ROOM " + code + "] " + name + " has joined the room."); 

    lobbyMuted_.insert(c);
}

// leave the session by /leave
void GameEngineManager::leaveSession(networking::Connection c) {
    if (!isInSession(c)) return;
    auto code = inSessionOf_[c];
    auto it = sessions_.find(code);
    if (it != sessions_.end()) {
        std::string name = "A user";
        if (getUserName) {
            if (auto n = getUserName(c)) {
                name = *n;
            }
        }
        
        // --- BEGIN MODIFICATION ---
        // Remove player from GameState
        it->second.gameState().removePlayer(name);
        // --- END MODIFICATION ---

        it->second.remove(c);

        TIMESTAMP_OUT("[ROOM] User:" << name << " | Leave Session | Session Code:" << code); // Server side output

        // Broadcast the user's name to all members in the session and notify them that the user has left.
        sendToSession(it->second, "[ROOM " + code + "] " + name + " has left the room.");

        if (it->second.empty()) {
            sessions_.erase(it);
            if (broadcastToLobby) broadcastToLobby("[LOBBY] Session " + code + " has been closed");
        }
    }
    inSessionOf_.erase(c);
    lobbyMuted_.erase(c); // When user leave session, automatically unmute
}

// If the user is the owner, close the session and return all members to the lobby.
void GameEngineManager::closeSessionIfOwner(networking::Connection c) {
    if (!isInSession(c)) return;
    auto code = inSessionOf_[c];
    auto it = sessions_.find(code);
    if (it == sessions_.end()) return;

    if (it->second.owner() == c) {
        sendToSession(it->second, "[ROOM " + code + "] Session closed by Owner, return to LOBBY");
        std::vector<networking::Connection> toMove;
        toMove.reserve(inSessionOf_.size());
        for (const auto& kv : inSessionOf_) {
            if (kv.second == code) toMove.push_back(kv.first);
        }
        for (auto cc : toMove) {
            inSessionOf_.erase(cc);
            lobbyMuted_.erase(cc); // When user leave session, automatically unmute
        }
        sessions_.erase(it);
        //sessionAdapters_.erase(code); // also remove the adapter for this session

        std::string ownerName = "A user";
        if (getUserName) {
            if (auto n = getUserName(c)) ownerName = *n;
        }
        TIMESTAMP_OUT("[LOBBY] User:" << ownerName << " | Close Session | Session Code:" << code); // Server side output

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
                "  /move    - (Make a move in the game,            TESTING)\n"
                "  /start   - (As owner, start the session,        PLACEHOLDER)");
        return;
    }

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
    }

    if (text == "/create") {
        TIMESTAMP_OUT("User:" << name << " | Use command | /create"); // Server side output
        if (isInSession(c)) {
            if (addPendingMessage) addPendingMessage(c, "[ERROR] You are already in a session. Please return to LOBBY before creating a new one.");
            return;
        }
        beginCreateFlow(c);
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
            joinSession(c, code);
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

            sendToSession(it->second, "[ROOM " + code + "] (placeholder) Game session start requested by Owner.");
            // start game engine here
            // network adapter
        //     auto adapter = std::make_shared<NetworkSessionAdapter>(
        //         addPendingMessage,
        //         broadcastToLobby,
        //         getUserName,
        //         namedUsers_
        //     );
        //    sessionAdapters_[code] = adapter;    
           // Create the game engine
        //    auto engine = std::make_shared<GameEngine>(adapter);
           // loads the specifications from gamepsecification 
           //  if (parsedSpec_) engine->loadSpec(parsedSpec_);
           // for now, waiting for eshean
           // TEMP: run a single round for now (mock execution)
           // instantiates the game engine
        //    engine->runOneRound();  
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

    if (addPendingMessage) addPendingMessage(c, "[ERROR] Unknown command. Type /help to view help.");
}

//std::shared_ptr<NetworkSessionAdapter> GameEngineManager::getAdapterForSession(const std::string& room_id) {
//     auto it = sessionAdapters_.find(room_id);
//     if (it != sessionAdapters_.end()) {
//         return it->second;
//     }
//     return nullptr;
// }
// void GameEngineManager::setNamedUsers(
//     std::unordered_map<networking::Connection, User, networking::ConnectionHash>* users
// ) {
//     namedUsers_ = users;
// }