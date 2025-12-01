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
#include "ControlStructureRules.hpp"

// Forward declarations to avoid circular dependecies
struct RuleExecuter;
struct RuleStructure;

void
execute_rule(RuleStructure& rule, RuleExecuter& exec);
// End forward declarations

class ControlStructures {
public:
    ControlStructures(std::shared_ptr<GameState> context, RuleExecuter* executer);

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
                    ParallelRules ruleList);

    void
    inParallel(const ParallelRules ruleList);

private:
    std::shared_ptr<GameState> context_;
    RuleExecuter* executer_;
    const std::unordered_map<std::string, GameEngine::Player>* playerMap_;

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


    /*
        For parallel ControlStructures, each player must have an iterator or pointer to their 
        current rule in the list. This initializes those.
    */
    std::vector<ParallelRules::const_iterator>
    initializeBlockingPointers(const ParallelRules ruleList, const size_t numPlayers);

    bool
    playerHasInput(const std::string& playerName);
};