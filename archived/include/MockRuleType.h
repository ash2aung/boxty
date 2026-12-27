#pragma once
#include <string>
#include <vector>
#include <optional>
// mock represents the type of rule parsed from the .game file
struct Rule {
    enum class Type {
        // Only including input-related rules for now
        InputChoice,
        InputText,
        InputRange,
        InputVote,
        Other
    };

    Type type = Type::Other;
    std::string playerId;            // who the rule applies to
    std::string prompt;              // what to ask the player
    std::string target;              // where to store result (variable name)
    std::optional<int> timeout;      // optional time limit for answering

    // Extra fields used by some rules
    std::vector<std::string> choices; // for choice/vote
    int min = 0;                      // for range
    int max = 0;                      // for range
};