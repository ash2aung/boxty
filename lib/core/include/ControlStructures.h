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
// #include "RuleVisitor.h"

struct ForEach;
struct Match;
struct Loop;
struct ParallelForEach;
struct InParallel;
struct IfStatement;

using RuleStructure = std::variant<std::monostate, 
                                   ForEach, 
                                   Match, 
                                   Loop, 
                                   InParallel, 
                                   ParallelForEach, 
                                   IfStatement>;

using Rules = std::vector<RuleStructure>;
using MatchPair = std::pair<RuleStructure, Rules>;
using ParallelRules = std::vector<std::pair<RuleStructure, bool>>;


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
    Rules& ruleList_;
    // TODO: Add a key member to be used to access the identifiers

    ForEach(std::string expression, std::string identifier, Rules& ruleList) 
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
    RuleStructure& expression_;
    std::vector<MatchPair>& candidates_;

    Match(RuleStructure& expression, std::vector<MatchPair>& candidates)
    : expression_(expression), 
      candidates_(candidates) { }
};


/*
    loopCondition_ is checked at the beginning of each loop: if true, loop again
    ruleList_ is the series of rules to be ran in the for-each loop
*/
struct Loop {
    std::string loopCondition_;
    Rules& ruleList_;

    Loop(std::string loopCondition, Rules& ruleList)
    : loopCondition_(std::move(loopCondition)),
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
    std::string expression_;
    std::string identifier_;
    ParallelRules& ruleList_;
    // TODO: Add a key member to be used to access the identifiers

    ParallelForEach(std::string expression, 
                    std::string identifier, 
                    ParallelRules& ruleList)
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
    ParallelRules& ruleList_;

    InParallel(ParallelRules& ruleList) : ruleList_(ruleList) { }
};


/* Placeholder for Eshean's evaluator that returns a bool */
struct IfStatement {
    RuleStructure& espression_;

    IfStatement(RuleStructure& espression) : espression_(espression) { }
};


class ControlStructures {
public:
    ControlStructures(GameState& context): context_(context) { }

    void 
    forEach(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list,
            std::string key, 
            const Rules& ruleList);
    
    void
    match(RuleStructure& expression, const std::vector<MatchPair>& candidates);

    void
    loop(RuleStructure& loopCondition, const Rules& ruleList);

    void
    parallelForEach(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list,
                                   std::string key,
                                   const ParallelRules& ruleList);

    void
    inParallel(const ParallelRules& ruleList);

    /* Placeholder for Eshean's Evaluator that returns bool */
    ValueTypeWrapper
    ifStatement(const RuleStructure& expression);

private:
    GameState& context_;

    /*
        Used by the above functions to execute a series of rules
    */
    void
    executeBody(const Rules& ruleList);

    /*
        Same as the above function, but with ParallelRules and a pointer to the blocking calls
    */
    void
    executeParallelBody(std::vector<ParallelRules::const_iterator>& rulePtrs);


    std::vector<std::vector<ParallelRules::const_iterator>>
    initializeBlockingPointers(const ParallelRules& ruleList, const size_t numPlayers);
};