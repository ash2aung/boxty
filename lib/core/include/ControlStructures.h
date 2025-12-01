#pragma once
#include <vector>
#include <string>
#include <map>
#include <variant>
#include <functional>
#include <optional>
#include <iostream>
#include <stdexcept>
#include "ValueType.h"
#include "GameState.h"
#include "ExpressionEval.h"
// #include "ControlStructureRules.hpp"

struct RuleStructure;
struct Expression;
using SharedExp = std::shared_ptr<Expression>;

using Rules = std::vector<std::shared_ptr<RuleStructure>>;
using MatchPair = std::pair<SharedExp, Rules>;
using ParallelRule = std::pair<std::shared_ptr<RuleStructure>, bool>;
using ParallelRules = std::vector<ParallelRule>;

namespace ControlStructs {

/*
    expression_ is the list of variables we iterate over
        In "for (weapon : weapons) {...}", expression_ is "weapons"
    identifier_ is a single element in the list we iterate over
        In "for (weapon : weapons) {...}", identifier_ is "weapon"
    ruleList_ is the series of rules to be ran in the for-each loop
        In 
            "for winner in winners {
                winner.wins <- winner.wins + 1;
            }"
        ruleList_ = { winner.wins <- winner.wins + 1 }
*/
struct ForEach {
    std::string expression_;
    std::string identifier_;
    Rules ruleList_;

    ForEach(std::string expression,
            std::string identifier,
            Rules ruleList)
    : expression_(std::move(expression)),
      identifier_(std::move(identifier)),
      ruleList_(ruleList) { }
};


/*
    expression_ is the value we're trying to find the first intance of
        In "match true {...}", expression_ is "true"
    candidates_ is the possible branches that can be taken
        It is a pair of an expression to be evaluated (like "x == 5") 
            The resulting list of rules to be run if that candidate == expression_
        In     
            "match true {
                winners.size() = players.size() || winners.size() = 0 => {
                    message all "Tie game!";
                }
                true => {
                    message all "Winners: {winners.elements.name}";
                    for winner in winners {
                    winner.wins <- winner.wins + 1;
                    }
                }
            }"
        candidates_[0].first = "winners.size() = players.size() || winners.size() = 0 => {...}"
        candidates_[0].second = "message all "Tie game!";"
*/
struct Match {
    SharedExp expression_;
    std::vector<MatchPair> candidates_;

    Match(SharedExp expression, std::vector<MatchPair> candidates)
    : expression_(expression), 
      candidates_(candidates) { }
};


/*
    loopCondition_ is checked at the beginning of each loop: if true, loop again
    ruleList_ is the series of rules to be ran in the for-each loop
*/
struct Loop {
    SharedExp loopCondition_;
    Rules ruleList_;

    Loop(SharedExp loopCondition, Rules ruleList)
    : loopCondition_(loopCondition),
      ruleList_(ruleList) { }
};


/*
    expression_ is the list of variables we iterate over
        in "for (weapon : weapons) {...}", expression_ is "weapons"
    identifier_ is a single element in the list we iterate over
        in "for (weapon : weapons) {...}", identifier_ is "weapon"
    ruleList_ is a pair of (the series of rules to be ran in the loop) and (if the rule is blocking)
        in 
            "for winner in winners {
                winner.wins <- winner.wins + 1;
            }"
        ruleList_ = { winner.wins <- winner.wins + 1 }
*/
struct ParallelForEach {
    std::string expression_; // TODO: Should this be of type ValueList?
    std::string identifier_;
    ParallelRules ruleList_;

    ParallelForEach(std::string expression, 
                    std::string identifier, 
                    ParallelRules ruleList)
    : expression_(std::move(expression)),
      identifier_(std::move(identifier)),
      ruleList_(ruleList) { }
};


/*
    ruleList_ is a pair of (the series of rules to be ran in the loop) and (if the rule is blocking)
        in 
            "for winner in winners {
            winner.wins <- winner.wins + 1;
            }"
        ruleList_ = { winner.wins <- winner.wins + 1 }
*/
struct InParallel {
    ParallelRules ruleList_;

    InParallel(ParallelRules ruleList) : ruleList_(ruleList) { }
};

} // namespace ControlStructs



class ControlStructures {
public:
    ControlStructures(std::shared_ptr<GameState> context)
        : context_(context) { }

    void 
    forEach(ValueList& expressions,
            std::string identifier,
            const Rules ruleList);
    
    void
    match(SharedExp expression, const std::vector<MatchPair> candidates);

    void
    loop(SharedExp loopCondition, const Rules ruleList);

    void
    parallelForEach(ValueList& expressions,
                    std::string identifier,
                    const ParallelRules ruleList);

    void
    inParallel(const ParallelRules ruleList);

private:
    std::shared_ptr<GameState> context_;

    // TODO: Figure out a better way than having each ControlStructure having its own Executer
    // RuleExecuter* exec_;

    /*
        Used by the above functions to execute a series of rules
    */
    void
    executeBody(const Rules ruleList);

    /*
        Same as the above function, but with ParallelRules and a pointer to the blocking calls
    */
    void
    executeParallelBody(std::vector<ParallelRules::const_iterator>& rulePtrs);


    std::vector<std::vector<ParallelRules::const_iterator>>
    initializeBlockingPointers(const ParallelRules ruleList, const size_t numPlayers);
};