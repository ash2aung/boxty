#pragma once
#include <optional>
#include <string>
#include <variant>
#include <vector>

// What a running game wants people to see, in the order it happened. The engine says what to
// show and to whom; how it looks is up to whoever delivers it.

struct GameMessage {
    enum class To { Everyone, MainScreen, Person } to = To::Everyone;
    std::string person; // when `to` is Person
    std::string text;
};

// A question for one person
struct GamePrompt {
    enum class Kind { Choice, Text, Range, Vote } kind = Kind::Choice;
    int id = 0;
    std::string person;
    std::string prompt;
    std::vector<std::string> choices; // Choice and Vote
    int min = 0, max = 0;             // Range
    std::string lowLabel, highLabel;  // Range, both optional
    std::optional<int> seconds;       // time left to answer
};

// A question that no longer needs an answer
struct GamePromptClosed {
    int id = 0;
    std::string person;
    bool timedOut = false;
};

struct GameScores {
    struct Row { std::string name; std::vector<std::string> values; };
    std::vector<std::string> keys;
    std::vector<Row> rows; // best first
};

struct GameOver {
    std::string error; // empty when the rules ran to the end
};

using GameEvent = std::variant<GameMessage, GamePrompt, GamePromptClosed, GameScores, GameOver>;

struct GameOutput {
    std::vector<GameEvent> events;
};
