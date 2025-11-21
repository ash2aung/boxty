#include "ControlStructures.h"
#include <algorithm>

void 
ControlStructures::forEach(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list,
                           std::string key, 
                           const Rules& ruleList) {
    if (ruleList.empty()) {
        return;
    }

    auto& map = boost::variant2::get<std::unordered_map<std::string, 
                                     boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
    
    std::for_each(list.begin(), list.end(), [&map, &key, &ruleList](auto& item) {
        map[key] = item;

        // TODO: How do we pass the item to the execution?
        ControlStructures::executeBody(ruleList);
    });
}

void
ControlStructures::match(RuleStructure& expression, const std::vector<MatchPair>& candidates) {
    if (candidates.empty()) {
        return;
    }

    auto& map = boost::variant2::get<std::unordered_map<std::string, 
                                     boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
    
    // Evaluate the expression
        // TODO: How do we get the boo
    ValueTypeWrapper result = ControlStructures::ifStatement(expression);

    // Find the first MatchCandidate that results to the same value as the condition
    auto it = std::find_if(candidates.begin(), candidates.end(), [&](MatchPair& candidate) {
        return result == ControlStructures::ifStatement(candidate.first);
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

    bool result = ControlStructures::ifStatement(loopCondition).value;

    while (result) {
        ControlStructures::executeBody(ruleList);

        // Revaluate the loopCondition in case it has changed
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

    auto& map = boost::variant2::get<std::unordered_map<std::string, 
                                     boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
    
    size_t numPlayers = list.size(); // TODO: Validate this gets the correct number of players

    std::vector<std::vector<ParallelRules::iterator>> rulePtrs = 
        ControlStructures::initializeBlockingPointers(ruleList, numPlayers);

    size_t ruleIdx;
    while (!rulePtrs.empty()) {
        std::for_each(list.begin(), list.end(), [&map, &key, &ruleList](auto& item) {
            map[key] = item;

            std::for_each(rulePtrs[ruleIdx].begin(), rulePtrs[ruleIdx].end(), 
                [&](std::pair<RuleStructure, bool>& rule) {
                    if (rule.second) {
                        bool hasInput = true; // TODO: Actually check if the user has inputed anything

                        if (hasInput) {
                            // Run as normal
                            // RuleVisitor::execute_statement(rule, exec); // TODO: How do we pass the item to the execution?

                            // remove the pointer for this player
                            rulePtrs[ruleIdx].erase(*rulePtrs.begin());
                        }
                    } else {
                        // Run as normal
                        // RuleVisitor::execute_statement(rule, exec); // TODO: How do we pass the item to the execution?

                        // remove the pointer for this player
                        rulePtrs[ruleIdx].erase(*rulePtrs.begin());
                    }
                }
            );
        });
    }
}

void
ControlStructures::inParallel(const ParallelRules& ruleList) {
    size_t numPlayers = 4; // TODO: figure out how to get numPlayers from GameState

    if (ruleList.empty()) {
        return;
    }

    std::vector<std::vector<ParallelRules::iterator>> rulePtrs = 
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


ValueTypeWrapper
ControlStructures::ifStatement(RuleStructure& expression) {

}

void
ControlStructures::executeBody(const Rules& ruleList) {
    std::for_each(ruleList.begin(), ruleList.end(), [&](RuleStructure& rule) {
        RuleVisitor::execute_statement(rule, exec);
    });
}

void
ControlStructures::executeParallelBody(std::vector<ParallelRules::iterator>& rulePtrs) {
    std::for_each(rulePtrs.begin(), rulePtrs.end(), [&](std::pair<RuleStructure, bool>& rule) {

        // Check if the rule requires input
        if (rule.second) {
            bool hasInput = true; // TODO: CHECK FOR ACTUAL INPUT
            // Get the current player's connection
            // Check their queue if there's anything there

            if (hasInput) {
                // Run as normal
                // RuleVisitor::execute_statement(rule, exec);

                // remove the pointer for this player
                rulePtrs.erase(*rulePtrs.begin());
            }
            

        } else {
            // Run as normal
            // RuleVisitor::execute_statement(rule, exec);

            // remove the pointer for this player
            rulePtrs.erase(*rulePtrs.begin());
        }
    });
}

std::vector<std::vector<ParallelRules::iterator>>
ControlStructures::initializeBlockingPointers(const ParallelRules& ruleList, const size_t numPlayers) {
    std::vector<std::vector<ParallelRules::iterator>> rulePtrs;

    for (size_t i = 0; i < ruleList.size(); i++) {
        for (size_t i = 0; i < numPlayers; i++) {
            rulePtrs[i].emplace_back(ruleList.begin() + i);
        }
    }

    return rulePtrs;
}