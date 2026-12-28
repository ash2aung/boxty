#include "WebCommands.h"
#include <climits>
#include <map>
#include <nlohmann/json.hpp>
#include "GameEngineManager.h"
#include "GameSpecification.h"
#include "JsonSpecification.h"
#include "Lobby.h"
#include "Protocol.h"

using networking::Connection;
using nlohmann::json;

namespace {

std::string text(const json& message, const char* key) {
    const auto it = message.find(key);
    return it != message.end() && it->is_string() ? it->get<std::string>() : "";
}

std::optional<int> number(const json& message, const char* key) {
    const auto it = message.find(key);
    if (it == message.end() || !it->is_number_integer() || *it < INT_MIN || *it > INT_MAX) return std::nullopt;
    return it->get<int>();
}

} // namespace

bool WebCommands::isHello(const std::string& raw) {
    if (!raw.starts_with('{')) return false;
    const json message = json::parse(raw, nullptr, false);
    return message.is_object() && text(message, "type") == "hello";
}

WebCommands::WebCommands(Lobby& lobby, GameEngineManager& gem, std::vector<std::string> addresses)
    : lobby_(lobby), gem_(gem), addresses_(std::move(addresses)) {

    // Wraps an action that can fail, and tells the client what went wrong
    auto attempt = [this](const char* type, auto action) {
        handlers_[type] = [this, type, action](Connection c, const json& message) {
            if (auto problem = action(c, message)) send(c, {{"type", "error"}, {"about", type}, {"text", *problem}});
        };
    };

    handlers_["hello"] = [this](Connection c, const json&) {
        send(c, {{"type", "welcome"}, {"addresses", addresses_}, {"games", gamesAsJson(gem_.catalog())}});
    };
    attempt("name", [this](Connection c, const json& message) {
        const std::string name = text(message, "name");
        auto problem = name.empty() ? std::optional<std::string>("Please enter a name.") : lobby_.requestName(c, name);
        if (!problem) send(c, {{"type", "named"}, {"name", name}});
        return problem;
    });
    handlers_["list"] = [this](Connection c, const json&) {
        json sessions = json::array();
        for (const auto* session : gem_.publicSessions()) {
            sessions.push_back({{"code", session->code()}, {"game", session->spec().name},
                                {"players", session->count(SeatRole::Player)}, {"max", session->options().maxPlayers},
                                {"canPlay", !session->whyCantJoin(SeatRole::Player)},
                                {"allowsAudience", session->spec().audience}});
        }
        send(c, {{"type", "sessions"}, {"sessions", sessions}});
    };
    // What a phone needs to know about a session before joining it
    attempt("look", [this](Connection c, const json& message) -> GameEngineManager::Problem {
        auto* session = gem_.findSession(text(message, "code"));
        if (!session) return "There is no session with that code.";
        const auto problem = session->whyCantJoin(SeatRole::Player);
        send(c, {{"type", "room"}, {"code", session->code()}, {"game", session->spec().name},
                 {"canPlay", !problem}, {"reason", problem.value_or("")}, {"allowsAudience", session->spec().audience}});
        return std::nullopt;
    });
    attempt("create", [this](Connection c, const json& message) -> GameEngineManager::Problem {
        if (!lobby_.getName(c)) return "Please enter a name first.";
        std::map<std::string, std::string> settings;
        if (message.contains("settings") && message["settings"].is_object()) {
            for (const auto& [name, value] : message["settings"].items()) {
                settings[name] = value.is_string() ? value.get<std::string>() : value.dump();
            }
        }
        const auto isPublic = message.find("public");
        return gem_.create(c, text(message, "game"),
                           number(message, "maxPlayers").value_or(-1),
                           isPublic != message.end() && *isPublic == true, settings);
    });
    attempt("join", [this](Connection c, const json& message) -> GameEngineManager::Problem {
        if (!lobby_.getName(c)) return "Please enter a name first.";
        return gem_.join(c, text(message, "code"), text(message, "role") == "audience" ? SeatRole::Audience : SeatRole::Player);
    });
    handlers_["resume"] = [this](Connection c, const json& message) {
        const std::string code = text(message, "code"), token = text(message, "token");
        if (auto* session = gem_.findSession(code); session && !token.empty()) {
            for (const auto& seat : session->seats()) {
                if (seat.token != token) continue;
                const std::string name = seat.name;
                lobby_.restoreName(c, name);
                send(c, {{"type", "named"}, {"name", name}});
                break;
            }
        }
        if (auto problem = gem_.resume(c, code, token)) send(c, {{"type", "left"}, {"reason", *problem}});
    };
    attempt("start", [this](Connection c, const json&) { return gem_.start(c); });
    attempt("restart", [this](Connection c, const json&) { return gem_.restart(c); });
    attempt("leave", [this](Connection c, const json&) { return gem_.leave(c); });
    attempt("chat", [this](Connection c, const json& message) { return gem_.chat(c, text(message, "text")); });
    attempt("answer", [this](Connection c, const json& message) -> GameEngineManager::Problem {
        const auto id = number(message, "id");
        if (!id) return "That answer doesn't say which question it is for.";
        return gem_.answer(c, text(message, "value"), id);
    });
}

void WebCommands::handle(Connection c, const std::string& raw) {
    const json message = isNestedTooDeeply(raw) ? json() : json::parse(raw, nullptr, false);
    const auto handler = message.is_object() ? handlers_.find(text(message, "type")) : handlers_.end();
    if (handler == handlers_.end()) {
        send(c, {{"type", "error"}, {"about", ""}, {"text", "The server didn't understand that message."}});
        return;
    }
    handler->second(c, message);
}

void WebCommands::send(Connection c, const json& message) {
    lobby_.addPendingMessage(c, message.dump(-1, ' ', false, json::error_handler_t::replace));
}
