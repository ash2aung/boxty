#include "GameEngineManager.h"
#include "GameSpecification.h"
#include "Protocol.h"
#include "TimeStamp.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <memory>
#include <random>
#include <sstream>

namespace {

constexpr auto RECONNECT_TIME = std::chrono::seconds(60);
constexpr size_t LONGEST_CHAT = 500;
constexpr size_t RECENT_EVENTS = 20;

std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    return s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::toupper(c); });
    return s;
}

std::optional<int> toNumber(const std::string& text) {
    int number = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    if (text.empty() || error != std::errc{} || end != text.data() + text.size()) return std::nullopt;
    return number;
}

std::string newToken() {
    static const char* digits = "0123456789abcdef";
    std::random_device random;
    std::string token;
    for (int i = 0; i < 32; ++i) token += digits[random() % 16];
    return token;
}

const char* roleName(SeatRole role) { return role == SeatRole::Audience ? "audience" : "player"; }

const char* const NOT_IN_SESSION = "You are not in a session.";

} // namespace

// ===========================================================
// Helpers
// ===========================================================

void GameEngineManager::send(Connection c, const std::string& text) {
    if (addPendingMessage) addPendingMessage(c, text);
}

void GameEngineManager::sendProblem(Connection c, const std::string& label, const Problem& problem) {
    if (problem) send(c, "[" + label + "] " + *problem);
}

std::string GameEngineManager::userName(Connection c) const {
    if (getUserName) if (auto name = getUserName(c)) return *name;
    return "";
}

GameSession* GameEngineManager::findSession(const std::string& code) {
    const auto it = sessions_.find(toUpper(trim(code)));
    return it == sessions_.end() ? nullptr : &it->second;
}

GameSession* GameEngineManager::sessionOf(Connection c) {
    const auto it = whereabouts_.find(c);
    return it == whereabouts_.end() ? nullptr : findSession(it->second);
}

bool GameEngineManager::isNameReserved(const std::string& name) const {
    for (const auto& [code, session] : sessions_) {
        for (const auto& seat : session.seats()) if (toLower(seat.name) == toLower(name)) return true;
    }
    return false;
}

std::string GameEngineManager::roomOf(Connection c) const {
    const auto it = whereabouts_.find(c);
    if (it == whereabouts_.end()) return "Lobby";
    return sessions_.at(it->second).options().isPublic ? it->second : "Private";
}

std::string GameEngineManager::newCode() const {
    // Without the letters and digits that are easy to mix up when reading a code across a room
    static const std::string alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    static std::mt19937 random{std::random_device{}()};
    std::uniform_int_distribution<size_t> pick(0, alphabet.size() - 1);
    std::string code;
    do {
        code.clear();
        for (int i = 0; i < 6; ++i) code += alphabet[pick(random)];
    } while (sessions_.contains(code));
    return code;
}

void GameEngineManager::forget(Connection c) {
    whereabouts_.erase(c);
    muted_.erase(c);
    conversations_.erase(c);
}

// ===========================================================
// Delivery
// ===========================================================

void GameEngineManager::tell(Seat& seat, const GameEvent& event) {
    const bool isWeb = !seat.token.empty();
    if (!isWeb) {
        if (seat.connection) send(*seat.connection, eventAsText(event));
        return;
    }
    const std::string frame = eventAsJson(event).dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
    // Questions are asked again when somebody reconnects, so they aren't part of what gets repeated
    if (!std::holds_alternative<GamePrompt>(event) && !std::holds_alternative<GamePromptClosed>(event)) {
        seat.recent.push_back(frame);
        if (seat.recent.size() > RECENT_EVENTS) seat.recent.pop_front();
    }
    if (seat.connection) send(*seat.connection, frame);
}

void GameEngineManager::announce(GameSession& session, const std::string& text) {
    for (auto& seat : session.seats()) {
        if (seat.connection && seat.token.empty()) send(*seat.connection, "[ROOM " + session.code() + "] " + text);
    }
}

void GameEngineManager::sendState(GameSession& session) {
    for (auto& seat : session.seats()) {
        if (seat.connection && !seat.token.empty()) send(*seat.connection, sessionAsJson(session, seat).dump());
    }
}

void GameEngineManager::deliver(GameSession& session) {
    if (!session.engine()) return;
    bool isOver = false;
    for (const auto& event : session.engine()->takeOutput().events) {
        std::string person;
        bool mainScreenOnly = false;
        if (auto* m = std::get_if<GameMessage>(&event)) {
            if (m->to == GameMessage::To::Person) person = m->person;
            mainScreenOnly = m->to == GameMessage::To::MainScreen;
        }
        if (auto* p = std::get_if<GamePrompt>(&event)) person = p->person;
        if (auto* p = std::get_if<GamePromptClosed>(&event)) person = p->person;
        if (std::holds_alternative<GameScores>(event)) mainScreenOnly = true;
        if (std::holds_alternative<GameOver>(event)) isOver = true;

        for (auto& seat : session.seats()) {
            if (!person.empty() && seat.name != person) continue;
            if (mainScreenOnly && !seat.seesMainScreen()) continue;
            tell(seat, event);
        }
    }
    if (isOver) sendState(session);
}

void GameEngineManager::update(TimePoint now) {
    now_ = now;
    std::vector<std::pair<std::string, std::string>> gone; // invite code and name
    for (auto& [code, session] : sessions_) {
        if (session.state() == GameSession::State::Playing) session.engine()->tick(now);
        deliver(session);
        for (const auto& seat : session.seats()) {
            if (!seat.connection && now - seat.awaySince >= RECONNECT_TIME) gone.emplace_back(code, seat.name);
        }
    }
    for (const auto& [code, name] : gone) {
        if (auto* session = findSession(code)) removeFrom(*session, name);
    }
}

// ===========================================================
// Sessions
// ===========================================================

GameEngineManager::Problem
GameEngineManager::create(Connection owner, const std::string& gameFile, int maxPlayers, bool isPublic,
                          const std::map<std::string, std::string>& settings) {
    if (isInSession(owner)) return "You are already in a session. Leave it before creating a new one.";
    const auto* game = catalog_.find(gameFile);
    if (!game) return "There is no such game on this server.";
    const auto [fewest, most] = game->spec->player_range;
    if (maxPlayers < fewest || maxPlayers > most) {
        return "The number of players should be from " + std::to_string(fewest) + " to " + std::to_string(most) + ".";
    }

    SessionOptions options{gameFile, game->spec, maxPlayers, isPublic, {}};
    for (const auto& name : game->spec->setupConfigOrder) {
        const auto given = settings.find(name);
        try {
            options.settings[name] = settingFromText(game->spec->setupConfigs.at(name),
                                                     given == settings.end() ? "" : given->second);
        } catch (const std::exception& e) {
            return name + ": " + e.what();
        }
    }

    const std::string code = newCode();
    auto& session = sessions_.emplace(code, GameSession(code, std::move(options))).first->second;
    Seat seat{userName(owner), SeatRole::MainScreen, true, owner, "", {}, {}};
    if (isWebClient && isWebClient(owner)) seat.token = newToken();
    session.add(std::move(seat));
    whereabouts_[owner] = code;
    muted_.insert(owner);
    TIMESTAMP_OUT("[ROOM] Created " << code << " (" << gameFile << ")");
    if (isPublic && broadcastToLobby) {
        broadcastToLobby("[LOBBY] New public session: " + code + " (" + session.spec().name + ")");
    }
    sendState(session);
    return std::nullopt;
}

GameEngineManager::Problem
GameEngineManager::join(Connection c, const std::string& code, SeatRole role) {
    auto* session = findSession(code);
    if (!session) return "There is no session with that code.";
    Seat* seat = session->find(c);
    if (seat && seat->role != SeatRole::MainScreen) return "You are already in this session.";
    if (!seat && isInSession(c)) return "You are in another session. Leave it first.";
    if (auto problem = session->whyCantJoin(role)) return problem;

    const std::string name = userName(c);
    if (seat) {
        session->setRole(*seat, role); // the owner wants to play too
    } else {
        Seat added{name, role, false, c, "", {}, {}};
        if (isWebClient && isWebClient(c)) added.token = newToken();
        session->add(std::move(added));
        whereabouts_[c] = session->code();
        muted_.insert(c);
    }
    announce(*session, name + " has joined as " + roleName(role) + ".");
    sendState(*session);
    return std::nullopt;
}

GameEngineManager::Problem
GameEngineManager::resume(Connection c, const std::string& code, const std::string& token) {
    auto* session = findSession(code);
    if (!session || token.empty()) return "That session has ended.";
    const auto seat = std::find_if(session->seats().begin(), session->seats().end(),
                                   [&](const Seat& s) { return s.token == token; });
    if (seat == session->seats().end()) return "You are no longer in that session.";
    if (auto* before = sessionOf(c)) {
        // This connection already has a seat, here or in another session, and can only have one
        if (Seat* old = before->find(c); old != &*seat) {
            forget(c);
            leaveSeatFree(*before, *old);
        }
    }
    if (seat->connection && *seat->connection != c) {
        // The same person opened the page again before the old connection was noticed to be dead
        send(*seat->connection, nlohmann::json{{"type", "left"}, {"reason", "This game is now open somewhere else."}}.dump());
        forget(*seat->connection);
    }
    seat->connection = c;
    whereabouts_[c] = session->code();
    muted_.insert(c);
    sendState(*session);
    for (const auto& frame : seat->recent) send(c, frame);
    if (session->state() == GameSession::State::Playing) {
        for (const auto& prompt : session->engine()->openPrompts(seat->name)) tell(*seat, prompt);
    }
    return std::nullopt;
}

void GameEngineManager::leaveSeatFree(GameSession& session, Seat& seat) {
    seat.connection.reset();
    seat.awaySince = now_;
    sendState(session);
}

GameEngineManager::Problem GameEngineManager::start(Connection c) {
    auto* session = sessionOf(c);
    if (!session) return NOT_IN_SESSION;
    if (!session->find(c)->isOwner) return "Only the owner can start the game.";
    if (auto problem = session->start(now_)) return problem;
    TIMESTAMP_OUT("[ROOM] Started " << session->code());
    for (auto& seat : session->seats()) seat.recent.clear();
    sendState(*session);
    deliver(*session);
    return std::nullopt;
}

GameEngineManager::Problem GameEngineManager::restart(Connection c) {
    auto* session = sessionOf(c);
    if (!session) return NOT_IN_SESSION;
    if (!session->find(c)->isOwner) return "Only the owner can restart the game.";
    if (session->state() == GameSession::State::Waiting) return "The game has not started yet.";
    session->reset();
    for (auto& seat : session->seats()) seat.recent.clear();
    announce(*session, "The game has been reset. The owner can /start it again.");
    sendState(*session);
    return std::nullopt;
}

GameEngineManager::Problem GameEngineManager::leave(Connection c) {
    auto* session = sessionOf(c);
    if (!session) return NOT_IN_SESSION;
    removeFrom(*session, session->find(c)->name);
    return std::nullopt;
}

void GameEngineManager::removeFrom(GameSession& session, std::string name) {
    Seat* seat = session.find(name);
    if (!seat) return;
    if (seat->isOwner) {
        closeSession(session.code(), name + " closed the session.");
        return;
    }
    if (seat->connection) {
        if (!seat->token.empty()) send(*seat->connection, nlohmann::json{{"type", "left"}, {"reason", ""}}.dump());
        forget(*seat->connection);
    }
    const bool stopped = session.remove(name);
    announce(session, name + " has left the session.");
    if (stopped) {
        const GameEvent news = GameMessage{GameMessage::To::Everyone, "", "The game stopped, because there are not enough players left."};
        for (auto& other : session.seats()) tell(other, news);
    }
    sendState(session);
}

void GameEngineManager::closeSession(const std::string& code, const std::string& reason) {
    auto* session = findSession(code);
    if (!session) return;
    announce(*session, reason + " Everyone is back in the lobby.");
    for (const auto& seat : session->seats()) {
        if (!seat.connection) continue;
        if (!seat.token.empty()) send(*seat.connection, nlohmann::json{{"type", "left"}, {"reason", reason}}.dump());
        forget(*seat.connection);
    }
    TIMESTAMP_OUT("[ROOM] Closed " << code);
    sessions_.erase(sessions_.find(session->code()));
}

GameEngineManager::Problem
GameEngineManager::answer(Connection c, const std::string& text, std::optional<int> id) {
    auto* session = sessionOf(c);
    if (!session) return NOT_IN_SESSION;
    if (session->state() == GameSession::State::Waiting) return "The game has not started yet.";
    if (session->state() == GameSession::State::Over) return "The game is over.";
    if (auto problem = session->engine()->answer(session->find(c)->name, text, id)) return problem;
    session->engine()->tick(now_);
    deliver(*session);
    return std::nullopt;
}

GameEngineManager::Problem GameEngineManager::chat(Connection c, const std::string& text) {
    auto* session = sessionOf(c);
    if (!session) return NOT_IN_SESSION;
    const std::string message = trim(text);
    if (message.empty()) return std::nullopt;
    if (message.size() > LONGEST_CHAT) return "That message is too long.";
    const std::string from = session->find(c)->name;
    announce(*session, from + ": " + message);
    const std::string frame = nlohmann::json{{"type", "chat"}, {"from", from}, {"text", message}}
        .dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
    for (const auto& seat : session->seats()) {
        if (seat.connection && !seat.token.empty()) send(*seat.connection, frame);
    }
    return std::nullopt;
}

void GameEngineManager::onDisconnect(Connection c) {
    if (auto* session = sessionOf(c)) {
        Seat* seat = session->find(c);
        if (seat->token.empty()) {
            removeFrom(*session, seat->name);
        } else {
            // Phones drop their connection whenever the screen locks
            leaveSeatFree(*session, *seat);
        }
    }
    forget(c);
}

// ===========================================================
// Text commands
// ===========================================================

void GameEngineManager::continueConversation(Connection c, const std::string& reply) {
    // Taken out first, because handling the reply can start another conversation
    auto conversation = std::move(conversations_.at(c));
    conversations_.erase(c);
    if (!conversation(trim(reply))) conversations_[c] = std::move(conversation);
}

void GameEngineManager::askYesNo(Connection c, const std::string& question, std::function<void()> onYes) {
    send(c, question + " (yes/no)");
    conversations_[c] = [this, c, onYes = std::move(onYes)](const std::string& reply) {
        const std::string word = toLower(reply);
        if (word == "yes" || word == "y") { onYes(); return true; }
        if (word == "no" || word == "n") { send(c, "[INFO] Cancelled."); return true; }
        send(c, "[INFO] Please answer yes or no.");
        return false;
    };
}

void GameEngineManager::executeCmdCreate(Connection c) {
    if (isInSession(c)) {
        send(c, "[CREATE] You are already in a session. Use /leave before creating a new one.");
        return;
    }
    if (catalog_.games().empty()) {
        send(c, "[CREATE] This server has no games.");
        return;
    }

    struct Draft {
        const GameCatalog::Entry* game = nullptr;
        int maxPlayers = 0;
        std::map<std::string, std::string> settings;
        size_t nextSetting = 0;
        bool knowsPlayers = false;
    };
    auto draft = std::make_shared<Draft>();

    auto askNext = [this, c, draft] {
        const auto& spec = *draft->game->spec;
        if (!draft->knowsPlayers) {
            send(c, "[CREATE] What is the largest number of players? (" + std::to_string(spec.player_range.first) +
                    "-" + std::to_string(spec.player_range.second) + ")");
        } else if (draft->nextSetting < spec.setupConfigOrder.size()) {
            const auto& name = spec.setupConfigOrder[draft->nextSetting];
            send(c, "[CREATE] " + settingPrompt(name, spec.setupConfigs.at(name)));
        } else {
            send(c, "[CREATE] Should the session be listed for everyone on the server? (public/private)");
        }
    };

    std::ostringstream list;
    list << "[CREATE] Which game?";
    for (size_t i = 0; i < catalog_.games().size(); ++i) list << "\n  " << i + 1 << ". " << catalog_.games()[i].spec->name;
    send(c, list.str());

    conversations_[c] = [this, c, draft, askNext](const std::string& reply) {
        const std::string word = toLower(reply);
        if (word == "/cancel") { send(c, "[CREATE] Cancelled."); return true; }

        if (!draft->game) {
            const auto number = toNumber(reply);
            if (!number || *number < 1 || *number > static_cast<int>(catalog_.games().size())) {
                send(c, "[CREATE] Enter a number from the list, or /cancel.");
                return false;
            }
            draft->game = &catalog_.games()[*number - 1];
            askNext();
            return false;
        }

        const auto& spec = *draft->game->spec;
        if (!draft->knowsPlayers) {
            const auto number = toNumber(reply);
            if (!number || *number < spec.player_range.first || *number > spec.player_range.second) {
                send(c, "[CREATE] That number is out of range.");
                return false;
            }
            draft->maxPlayers = *number;
            draft->knowsPlayers = true;
            askNext();
            return false;
        }
        if (draft->nextSetting < spec.setupConfigOrder.size()) {
            const auto& name = spec.setupConfigOrder[draft->nextSetting];
            try {
                settingFromText(spec.setupConfigs.at(name), reply);
            } catch (const std::exception& e) {
                send(c, std::string("[CREATE] ") + e.what());
                return false;
            }
            draft->settings[name] = reply;
            ++draft->nextSetting;
            askNext();
            return false;
        }
        if (word != "public" && word != "private") {
            send(c, "[CREATE] Please enter public or private.");
            return false;
        }
        if (auto problem = create(c, draft->game->file, draft->maxPlayers, word == "public", draft->settings)) {
            sendProblem(c, "CREATE", problem);
            return true;
        }
        const std::string code = sessionOf(c)->code();
        send(c, "[CREATE] Session created. The invite code is " + code + "."
                "\n[CREATE] You are the owner and see the main screen. To play as well, use /join " + code + "."
                "\n[CREATE] Use /start when everyone is here.");
        return true;
    };
}

void GameEngineManager::executeCmdJoin(Connection c, const std::string& input) {
    const std::string code = toUpper(trim(input));
    if (code.empty()) {
        send(c, "[JOIN] Usage: /join <invite code>");
        return;
    }
    auto* session = findSession(code);
    auto joinAs = [this, c, code](SeatRole role) {
        if (auto problem = join(c, code, role)) sendProblem(c, "JOIN", problem);
        else send(c, "[JOIN] Joined " + code + " as " + roleName(role) + ".");
    };
    if (session && isInSession(c) && sessionOf(c) != session) {
        askYesNo(c, "[JOIN] You are in session " + sessionOf(c)->code() + ". Leave it and join " + code + "?", [this, c, code] {
            leave(c);
            executeCmdJoin(c, code);
        });
        return;
    }
    const Seat* seat = session ? session->find(c) : nullptr;
    const bool alreadyJoined = seat && seat->role != SeatRole::MainScreen;
    if (!session || alreadyJoined || !session->spec().audience) {
        joinAs(SeatRole::Player);
        return;
    }
    if (const auto problem = session->whyCantJoin(SeatRole::Player)) {
        send(c, "[JOIN] " + *problem + " Joining as audience instead.");
        joinAs(SeatRole::Audience);
        return;
    }
    send(c, "[JOIN] Choose: 1 = player, 2 = audience");
    conversations_[c] = [this, c, joinAs](const std::string& reply) {
        if (reply != "1" && reply != "2") {
            send(c, "[JOIN] Enter 1 for player or 2 for audience.");
            return false;
        }
        joinAs(reply == "1" ? SeatRole::Player : SeatRole::Audience);
        return true;
    };
}

void GameEngineManager::executeCmdStart(Connection c) {
    auto* session = sessionOf(c);
    if (session && session->find(c)->isOwner && session->state() == GameSession::State::Playing) {
        executeCmdRestart(c);
        return;
    }
    sendProblem(c, "START", start(c));
}

void GameEngineManager::executeCmdRestart(Connection c) {
    auto* session = sessionOf(c);
    if (session && session->find(c)->isOwner && session->state() == GameSession::State::Playing) {
        askYesNo(c, "[RESTART] A game is being played. Stop it and go back to the start?",
                 [this, c] { sendProblem(c, "RESTART", restart(c)); });
        return;
    }
    sendProblem(c, "RESTART", restart(c));
}

void GameEngineManager::executeCmdLeave(Connection c) {
    if (auto problem = leave(c)) sendProblem(c, "LEAVE", problem);
    else send(c, "[LEAVE] You are back in the lobby.");
}

void GameEngineManager::executeCmdClose(Connection c) {
    auto* session = sessionOf(c);
    if (session && !session->find(c)->isOwner) {
        send(c, "[CLOSE] Only the owner can close a session. Use /leave to return to the lobby.");
        return;
    }
    sendProblem(c, "CLOSE", leave(c));
}

std::vector<const GameSession*> GameEngineManager::publicSessions() const {
    std::vector<const GameSession*> found;
    for (const auto& [_, session] : sessions_) if (session.options().isPublic) found.push_back(&session);
    return found;
}

void GameEngineManager::executeCmdList(Connection c) {
    std::ostringstream list;
    list << "[LIST] Public sessions:";
    const auto sessions = publicSessions();
    for (const auto* session : sessions) {
        list << "\n  - " << session->code() << ": " << session->spec().name
             << " (players " << session->count(SeatRole::Player) << "/" << session->options().maxPlayers
             << ", audience " << session->count(SeatRole::Audience) << ")";
    }
    send(c, list.str() + (sessions.empty() ? " (none)" : ""));
}

void GameEngineManager::executeCmdGame(Connection c) {
    auto* session = sessionOf(c);
    if (!session) {
        send(c, std::string("[GAME] ") + NOT_IN_SESSION);
        return;
    }
    static const char* states[] = {"waiting to start", "being played", "over"};
    std::ostringstream info;
    info << "[GAME] " << session->spec().name << ", " << states[static_cast<int>(session->state())]
         << "\n  Invite code: " << session->code();
    for (const auto& seat : session->seats()) {
        info << "\n  - " << seat.name << (seat.isOwner ? " (owner)" : "")
             << (seat.role == SeatRole::Player ? " (player)" : seat.role == SeatRole::Audience ? " (audience)" : "");
    }
    send(c, info.str());
    if (session->state() != GameSession::State::Playing) return;
    for (const auto& prompt : session->engine()->openPrompts(session->find(c)->name)) send(c, eventAsText(prompt));
}

void GameEngineManager::executeCmdMute(Connection c, const std::string& onOrOff) {
    if (!isInSession(c)) {
        send(c, std::string("[MUTE] ") + NOT_IN_SESSION);
    } else if (onOrOff == "on") {
        muted_.insert(c);
        send(c, "[MUTE] Lobby messages are hidden while you are in a session.");
    } else if (onOrOff == "off") {
        muted_.erase(c);
        send(c, "[MUTE] Lobby messages are visible while you are in a session.");
    } else {
        send(c, "[MUTE] Usage: /mute on or /mute off");
    }
}

void GameEngineManager::executeCmdAnswer(Connection c, const std::string& text) {
    if (!isInSession(c)) {
        send(c, "[ERROR] Unknown command. Type /help to see the commands.");
        return;
    }
    sendProblem(c, "GAME", answer(c, text));
}

void GameEngineManager::executeCmdRoomChat(Connection c, const std::string& text) {
    sendProblem(c, "ERROR", chat(c, text));
}

void GameEngineManager::executeCmdGameHelp(Connection c) {
    send(c, "[HELP] Commands in a session:\n"
    "  /1, /Rock or /answer <text>  - Answer the question the game asked you\n"
    "  /game                        - Show the game, who is in it and your open question\n"
    "  /leave                       - Leave the session\n"
    "  /mute on, /mute off          - Hide or show lobby messages\n"
    "  /lobby <message>             - Send a message to the lobby\n"
    " For the owner:\n"
    "  /start                       - Start the game\n"
    "  /restart                     - Go back to before the game started\n"
    "  /join <invite code>          - Play in your own game\n"
    "  /close                       - End the session for everyone");
}
