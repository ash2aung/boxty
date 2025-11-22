#include "ControlStructures.h"
#include <algorithm>

void 
ControlStructures::forEach(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list,
                           std::string key, 
                           const Rules& ruleList) {
    if (ruleList.empty()) {
        return;
    }

    // auto& map = boost::variant2::get<std::unordered_map<std::string, 
    //                                  boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
    
    std::for_each(list.begin(), list.end(), [&](auto& item) {
        // map[key] = item;

        // TODO: How do we pass the item to the execution?
        ControlStructures::executeBody(ruleList);
    });
}

void
ControlStructures::match(RuleStructure& expression, const std::vector<MatchPair>& candidates) {
    if (candidates.empty()) {
        return;
    }

    // auto& map = boost::variant2::get<std::unordered_map<std::string, 
    //                                  boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
    
    // Evaluate the expression
        // TODO: Placeholder for Eshean's EvaluateRule function
    auto result = ControlStructures::ifStatement(expression);

    // Find the first MatchCandidate that evaluates to the same value as the condition
    auto it = std::find_if(candidates.begin(), candidates.end(), [&](const MatchPair& candidate) {
        return result.value == ControlStructures::ifStatement(candidate.first).value;
    });

    // Execute that candidate's rules
    if (it != candidates.end()) {
        ControlStructures::executeBody(it->second);
    }

}


void
ControlStructures::loop(RuleStructure &loopCondition, const Rules& ruleList) {
    if (ruleList.empty()) {
        return;
    }

    auto result = ControlStructures::ifStatement(loopCondition);

    while (result.getType<bool>()) {
        ControlStructures::executeBody(ruleList);

        // Revaluate the loopCondition
        result = ControlStructures::ifStatement(loopCondition).value;
    }
}

// Assumption: this funciton will only be executed on players: "parallel for player in players"
void
ControlStructures::parallelForEach(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list,
                                   std::string key,
                                   const ParallelRules& ruleList) {
    
    if (ruleList.empty()) {
        return;
    }

    // auto& map = boost::variant2::get<std::unordered_map<std::string, 
    //                                  boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
    
    size_t numPlayers = list.size(); // TODO: Validate this gets the correct number of players

    std::vector<std::vector<ParallelRules::const_iterator>> rulePtrs = 
        ControlStructures::initializeBlockingPointers(ruleList, numPlayers);

    size_t ruleIdx = 0;
    while (!rulePtrs.empty()) {
        std::for_each(list.begin(), list.end(), [&](auto& item) {
            // map[key] = item;

            // TODO: Convert item into a (player) number to be used as the index to replace ruleIdx
                // Waiting on rule and gamestate implementation
            auto& rules = rulePtrs[ruleIdx];
            for (auto it = rules.begin(); it != rules.end(); ) {
                auto& rule = **it;

                if (!rule.second) {
                    // Run as normal
                    // RuleVisitor::execute_statement(rule, exec); // TODO: How do we pass the item to the execution?

                    // remove the pointer for this player
                    it = rules.erase(it);
                } else {
                    bool hasInput = true; // TODO: Actually check if the user has inputed anything

                    if (!hasInput) {
                        // No input ready => move to the next player
                        break;
                    }
                    
                    // Run as normal
                    // RuleVisitor::execute_statement(rule, exec); // TODO: How do we pass the item to the execution?

                    // remove the pointer for this player
                    it = rules.erase(it);
                }
            }
        });

        ruleIdx++; // TODO: See how this works with the players
            // Waiting on rule and gamestate implementation
    }
}

void
ControlStructures::inParallel(const ParallelRules& ruleList) {
    size_t numPlayers = 4; // TODO: figure out how to get numPlayers from GameState
        // Waiting on rule and gamestate implementation

    if (ruleList.empty()) {
        return;
    }

    std::vector<std::vector<ParallelRules::const_iterator>> rulePtrs = 
        ControlStructures::initializeBlockingPointers(ruleList, numPlayers);
    
    size_t ruleIdx = numPlayers - 1; // Setup so when incrememnted, it'll start at 0
    while (!rulePtrs.empty()) {
        ruleIdx = (ruleIdx + 1) % numPlayers;
        if (rulePtrs[ruleIdx].empty()) {
            continue;
        }

        ControlStructures::executeParallelBody(rulePtrs[ruleIdx]);
    }
}


// Placeholder for Eshean's rule
ValueTypeWrapper
ControlStructures::ifStatement(const RuleStructure& expression) {
    return {true};
}

void
ControlStructures::executeBody(const Rules& ruleList) {
    std::for_each(ruleList.begin(), ruleList.end(), [&](const RuleStructure& rule) {
        // RuleVisitor::execute_statement(rule, exec);
    });
}

void
ControlStructures::executeParallelBody(std::vector<ParallelRules::const_iterator>& rulePtrs) {
    
    for (auto it = rulePtrs.begin(); it != rulePtrs.end(); ) {
        auto& rule = **it;

        // Check if the rule requires input
        if (rule.second) {
            // Run as normal
            // RuleVisitor::execute_statement(rule, exec);
        } else {
            bool hasInput = true; // TODO: CHECK FOR ACTUAL INPUT
            // Get the current player's connection
            // Check their queue if there's anything there

            if (!hasInput) {
                continue;
            }

            // Run as normal
            // RuleVisitor::execute_statement(rule, exec);
        }

        // remove the pointer for this player
        rulePtrs.erase(rulePtrs.begin());
    }
}

std::vector<std::vector<ParallelRules::const_iterator>>
ControlStructures::initializeBlockingPointers(const ParallelRules& ruleList, 
                                              const size_t numPlayers) {
    std::vector<std::vector<ParallelRules::const_iterator>> rulePtrs(numPlayers);

    for (size_t player = 0; player < ruleList.size(); ++player) {
        for (auto it = ruleList.begin(); it != ruleList.end(); ++it) {
            rulePtrs[player].push_back(it);
        }
    }

    return rulePtrs;
}