#pragma once
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "ExpressionEval.h"

struct RuleStructure;

using Rules = std::vector<std::shared_ptr<RuleStructure>>;
using MatchPair = std::pair<SharedExp, Rules>;

namespace ControlStructs {

// { ... } on its own: the rules run one after another
struct Block {
    Rules ruleList_;
};

/*
    for winner in winners { winner.wins <- winner.wins + 1; }
        expression_ is "winners", the list we iterate over
        identifier_ is "winner", the name each element gets inside the body
*/
struct ForEach {
    Expression expression_;
    std::string identifier_;
    Rules ruleList_;
};

/*
    match true {
        winners.size() = 0 => { message all "Tie game!"; }
        true               => { message all "Winners: {winners.elements.name}"; }
    }
        Runs the rules of the first candidate whose value equals expression_.
        allowed_ is the optional list of values that expression_ may have.
*/
struct Match {
    SharedExp expression_;
    std::vector<MatchPair> candidates_;
    std::optional<Expression> allowed_ = std::nullopt;
};

/*
    Repeats ruleList_ while loopCondition_ is true. The condition is checked before each pass.
*/
struct Loop {
    SharedExp loopCondition_;
    Rules ruleList_;
};

/*
    parallel for player in players { ... }
        Every element runs through ruleList_ at its own pace, so one slow player doesn't hold up
        the others. The rule ends when all of them have finished.
*/
struct ParallelForEach {
    Expression expression_;
    std::string identifier_;
    Rules ruleList_;
};

/*
    in parallel { ... }
        Every rule in ruleList_ starts at once. The rule ends when all of them have finished.
*/
struct InParallel {
    Rules ruleList_;
};

/*
    time for 30 at most { ... }
        AtMost:  stops the rules, and any input they are waiting for, when the time is up
        Exactly: the same, and also waits out the rest of the time if the rules finish early
        Track:   lets the rules carry on, and only reports that the time is up through flag_
    flag_ is the optional variable that is false until the time is up, and then true.
*/
struct Timed {
    enum class Mode { AtMost, Exactly, Track };
    Expression duration_; // seconds
    Mode mode_ = Mode::Track;
    std::optional<std::string> flag_;
    Rules ruleList_;
};

} // namespace ControlStructs
