#include "ControlStructures.h"
#include <algorithm>

ControlStructures::ControlStructures(std::shared_ptr<GameState> context, RuleExecuter* executer)
    : context_(context),
      executer_(executer) { }

void 
ControlStructures::forEach(ValueList& expressions,
                           std::string identifier, 
                           Rules ruleList) {
    if (ruleList.empty()) {
        return;
    }
    
    std::for_each(expressions.begin(), expressions.end(), [&](auto& item) {
        context_->setValue(identifier, item.get());

        ControlStructures::executeBody(ruleList);
    });
}

void
ControlStructures::match(SharedExp expression, const std::vector<MatchPair> candidates) {
    if (candidates.empty()) {
        return;
    }

    ExpressionEvaluator evaluator(*context_);
    
    // Evaluate the expression
    auto result = evaluateExpression(*expression, evaluator);

    // Find the first MatchCandidate that evaluates to the same value as the condition
    auto it = std::find_if(candidates.begin(), candidates.end(), [&](const MatchPair& candidate) {
        return result == evaluateExpression(*expression, evaluator);

    });

    // Execute that candidate's rules
    if (it != candidates.end()) {
        ControlStructures::executeBody(it->second);
    }

}


void
ControlStructures::loop(SharedExp loopCondition, const Rules ruleList) {
    if (ruleList.empty()) {
        return;
    }

    ExpressionEvaluator evaluator(*context_);
    auto result = evaluateExpression(*loopCondition, evaluator);

    while (result.getType<bool>()) {
        ControlStructures::executeBody(ruleList);

        // Revaluate the loopCondition
        result = evaluateExpression(*loopCondition, evaluator);
    }
}

// Assumption: this funciton will only be executed on players: "parallel for player in players"
void
ControlStructures::parallelForEach(ValueList& expressions,
                                   std::string identifier,
                                   ParallelRules ruleList) {
    
    if (ruleList.empty()) {
        return;
    }
    
    size_t numPlayers = expressions.size(); // TODO: Validate this gets the correct number of players

    std::vector<std::vector<ParallelRules::const_iterator>> rulePtrs = 
        ControlStructures::initializeBlockingPointers(ruleList, numPlayers);

    size_t ruleIdx = 0;
    while (!rulePtrs.empty()) {
        std::for_each(expressions.begin(), expressions.end(), [&](auto& item) {
            context_->setValue(identifier, item.get());

            // TODO: Convert item into a (player) number to be used as the index to replace ruleIdx
                // Waiting on rule and gamestate implementation
            auto& rules = rulePtrs[ruleIdx];
            for (auto it = rules.begin(); it != rules.end(); ) {
                auto& rule = **it;

                if (!rule.second) {
                    // Run as normal
                    execute_rule(*(rule.first), *executer_);

                    // remove the pointer for this player
                    it = rules.erase(it);
                } else {
                    bool hasInput = true; // TODO: Actually check if the user has inputed anything

                    if (!hasInput) {
                        // No input ready => move to the next player
                        break;
                    }
                    
                    // Run as normal
                    execute_rule(*(rule.first), *executer_); // TODO: How do we pass the item to the execution?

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
ControlStructures::inParallel(const ParallelRules ruleList) {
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

void
ControlStructures::executeBody(const Rules ruleList) {
    std::for_each(ruleList.begin(), ruleList.end(), [&](const std::shared_ptr<RuleStructure> rule) {
        execute_rule(*rule, *executer_);
    });
}

void
ControlStructures::executeParallelBody(std::vector<ParallelRules::const_iterator>& rulePtrs) {
    
    for (auto it = rulePtrs.begin(); it != rulePtrs.end(); ) {
        auto& rule = **it;

        // Check if the rule requires input
        if (rule.second) {
            // Run as normal
            execute_rule(*(rule.first), *executer_);
        } else {
            bool hasInput = true; // TODO: CHECK FOR ACTUAL INPUT
            // Get the current player's connection
            // Check their queue if there's anything there

            if (!hasInput) {
                continue;
            }

            // Run as normal
            execute_rule(*(rule.first), *executer_);
        }

        // remove the pointer for this player
        rulePtrs.erase(rulePtrs.begin());
    }
}

std::vector<std::vector<ParallelRules::const_iterator>>
ControlStructures::initializeBlockingPointers(const ParallelRules ruleList, 
                                              const size_t numPlayers) {
    std::vector<std::vector<ParallelRules::const_iterator>> rulePtrs(numPlayers);

    for (size_t player = 0; player < ruleList.size(); ++player) {
        for (auto it = ruleList.begin(); it != ruleList.end(); ++it) {
            rulePtrs[player].push_back(it);
        }
    }

    return rulePtrs;
}