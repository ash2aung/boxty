#include "Protocol.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <climits>
#include <sstream>
#include <stdexcept>
#include "JsonSpecification.h"

using nlohmann::json;

namespace {

std::string join(const std::vector<std::string>& parts) {
    std::string all;
    for (const auto& part : parts) all += (all.empty() ? "" : ", ") + part;
    return all;
}

std::string trimmedLower(std::string s) {
    std::erase_if(s, [](unsigned char c) { return std::isspace(c); });
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

std::string promptAsText(const GamePrompt& p) {
    std::ostringstream out;
    out << "[GAME] " << p.prompt;
    if (p.seconds) out << " (" << *p.seconds << " seconds)";
    switch (p.kind) {
        case GamePrompt::Kind::Choice:
        case GamePrompt::Kind::Vote:
            for (size_t i = 0; i < p.choices.size(); ++i) out << "\n  " << i + 1 << ". " << p.choices[i];
            out << "\n[GAME] Answer with /1 to /" << p.choices.size() << ", or with the choice itself, such as /"
                << p.choices[0];
            break;
        case GamePrompt::Kind::Text:
            out << "\n[GAME] Answer with /answer <your text>";
            break;
        case GamePrompt::Kind::Range:
            out << "\n[GAME] Answer with a number from /" << p.min << " to /" << p.max;
            if (!p.lowLabel.empty()) out << "\n  " << p.min << " = " << p.lowLabel;
            if (!p.highLabel.empty()) out << "\n  " << p.max << " = " << p.highLabel;
            break;
    }
    return out.str();
}

const char* kindName(GamePrompt::Kind kind) {
    switch (kind) {
        case GamePrompt::Kind::Choice: return "choice";
        case GamePrompt::Kind::Text: return "text";
        case GamePrompt::Kind::Range: return "range";
        case GamePrompt::Kind::Vote: return "vote";
    }
    return "";
}

json settingAsJson(const std::string& name, const ConfigVariant& setting) {
    return std::visit([&](const auto& c) {
        json out{{"name", name}, {"kind", c.kind}, {"prompt", c.prompt.empty() ? name : c.prompt}};
        if constexpr (requires { c.defaultValue; }) {
            if (c.defaultValue) out["default"] = *c.defaultValue;
        }
        if constexpr (requires { c.rangeMin; }) {
            if (c.rangeMin != INT_MIN) out["min"] = c.rangeMin;
            if (c.rangeMax != INT_MAX) out["max"] = c.rangeMax;
        }
        if constexpr (requires { c.choiceOrder; }) {
            out["choices"] = json::array();
            for (const auto& key : c.choiceOrder) out["choices"].push_back({{"name", key}, {"text", c.choices.at(key)}});
        }
        return out;
    }, setting);
}

} // namespace

std::string eventAsText(const GameEvent& event) {
    return std::visit(Overload{
        [](const GameMessage& m) { return "[GAME] " + m.text; },
        [](const GamePrompt& p) { return promptAsText(p); },
        [](const GamePromptClosed& c) {
            return std::string(c.timedOut ? "[GAME] Time's up." : "[GAME] Your answer is in.");
        },
        [](const GameScores& s) {
            std::ostringstream out;
            out << "[GAME] Scores (" << join(s.keys) << ")";
            for (size_t i = 0; i < s.rows.size(); ++i) {
                out << "\n  " << i + 1 << ". " << s.rows[i].name << ": " << join(s.rows[i].values);
            }
            return out.str();
        },
        [](const GameOver& o) {
            if (o.error.empty()) return std::string("[GAME] The game is over.");
            return "[GAME] The game stopped because of a mistake in its rules: " + o.error;
        }
    }, event);
}

json eventAsJson(const GameEvent& event) {
    return std::visit(Overload{
        [](const GameMessage& m) {
            const char* to = m.to == GameMessage::To::Everyone ? "everyone" : m.to == GameMessage::To::MainScreen ? "screen" : "you";
            return json{{"type", "message"}, {"to", to}, {"text", m.text}};
        },
        [](const GamePrompt& p) {
            json out{{"type", "prompt"}, {"id", p.id}, {"kind", kindName(p.kind)}, {"prompt", p.prompt}};
            if (p.seconds) out["seconds"] = *p.seconds;
            if (!p.choices.empty()) out["choices"] = p.choices;
            if (p.kind == GamePrompt::Kind::Range) {
                out.update({{"min", p.min}, {"max", p.max}, {"low", p.lowLabel}, {"high", p.highLabel}});
            }
            return out;
        },
        [](const GamePromptClosed& c) { return json{{"type", "promptClosed"}, {"id", c.id}, {"timedOut", c.timedOut}}; },
        [](const GameScores& s) {
            json rows = json::array();
            for (const auto& row : s.rows) rows.push_back({{"name", row.name}, {"values", row.values}});
            return json{{"type", "scores"}, {"keys", s.keys}, {"rows", rows}};
        },
        [](const GameOver& o) { return json{{"type", "over"}, {"error", o.error}}; }
    }, event);
}

json gamesAsJson(const GameCatalog& catalog) {
    json games = json::array();
    for (const auto& [file, spec] : catalog.games()) {
        json settings = json::array();
        for (const auto& name : spec->setupConfigOrder) settings.push_back(settingAsJson(name, spec->setupConfigs.at(name)));
        games.push_back({{"file", file}, {"name", spec->name}, {"min", spec->player_range.first},
                         {"max", spec->player_range.second}, {"audience", spec->audience}, {"settings", settings}});
    }
    return games;
}

json sessionAsJson(const GameSession& session, const Seat& you) {
    json players = json::array(), audience = json::array();
    for (const auto& seat : session.seats()) {
        const json person{{"name", seat.name}, {"away", !seat.connection}};
        if (seat.role == SeatRole::Player) players.push_back(person);
        if (seat.role == SeatRole::Audience) audience.push_back(person);
    }
    const char* role = you.role == SeatRole::Player ? "player" : you.role == SeatRole::Audience ? "audience" : "screen";
    const char* state = session.state() == GameSession::State::Waiting ? "waiting"
        : session.state() == GameSession::State::Playing ? "playing" : "over";
    return {{"type", "session"}, {"code", session.code()}, {"game", session.spec().name}, {"state", state},
            {"min", session.spec().player_range.first}, {"max", session.options().maxPlayers},
            {"allowsAudience", session.spec().audience}, {"players", players}, {"audience", audience},
            {"you", {{"name", you.name}, {"owner", you.isOwner}, {"role", role}, {"token", you.token}}}};
}

std::string settingPrompt(const std::string& name, const ConfigVariant& setting) {
    return std::visit([&](const auto& c) {
        std::vector<std::string> notes;
        std::string choices;
        if constexpr (requires { c.rangeMin; }) {
            if (c.hasRange()) notes.push_back(std::to_string(c.rangeMin) + "-" + std::to_string(c.rangeMax));
        }
        if constexpr (std::is_same_v<std::decay_t<decltype(c)>, BooleanConfig>) notes.push_back("yes/no");
        if constexpr (requires { c.choiceOrder; }) {
            for (const auto& key : c.choiceOrder) choices += "\n  " + key + ": " + c.choices.at(key);
        }
        if constexpr (requires { c.defaultValue; }) {
            if (c.defaultValue) notes.push_back("default " + ValueTypeWrapper::toDisplay(ValueTypeWrapper(*c.defaultValue)));
        } else {
            notes.push_back("paste JSON on one line");
        }
        return (c.prompt.empty() ? name : c.prompt) + (notes.empty() ? "" : " (" + join(notes) + ")") + choices;
    }, setting);
}

ValueTypeWrapper settingFromText(const ConfigVariant& setting, const std::string& text) {
    const std::string word = trimmedLower(text);
    return std::visit([&](const auto& c) -> ValueTypeWrapper {
        using Setting = std::decay_t<decltype(c)>;
        if constexpr (requires { c.defaultValue; }) {
            if (word.empty() && c.defaultValue) return ValueTypeWrapper(*c.defaultValue);
        }
        if (word.empty()) throw std::runtime_error("This setting needs a value.");

        if constexpr (std::is_same_v<Setting, IntegerConfig>) {
            int number = 0;
            const auto [end, error] = std::from_chars(word.data(), word.data() + word.size(), number);
            if (error != std::errc{} || end != word.data() + word.size()) throw std::runtime_error("Enter a whole number.");
            if (number < c.rangeMin || number > c.rangeMax) throw std::runtime_error("That number is out of range.");
            return ValueTypeWrapper(number);
        } else if constexpr (std::is_same_v<Setting, BooleanConfig>) {
            if (word == "y" || word == "yes" || word == "true" || word == "1") return ValueTypeWrapper(true);
            if (word == "n" || word == "no" || word == "false" || word == "0") return ValueTypeWrapper(false);
            throw std::runtime_error("Answer yes or no.");
        } else if constexpr (std::is_same_v<Setting, StringConfig>) {
            return ValueTypeWrapper(text);
        } else if constexpr (std::is_same_v<Setting, EnumConfig>) {
            for (const auto& key : c.choiceOrder) if (trimmedLower(key) == word) return ValueTypeWrapper(key);
            throw std::runtime_error("That isn't one of the choices.");
        } else {
            return readUpload(setting, text);
        }
    }, setting);
}
