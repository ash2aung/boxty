#include "ControlStructures.h"
#include <algorithm>

ControlStructures::ControlStructures(std::shared_ptr<GameState> context, RuleExecuter* executer)
    : context_(context),
      executer_(executer) { 
        
    playerMap_ = context_->getPlayerMap();
}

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
ControlStructures::parallelForEach(ValueList& players,
                                   std::string playerStr,
                                   ParallelRules ruleList) {
    
    if (ruleList.empty() || players.empty()) {
        return;
    }
    
    std::vector<size_t> playerRuleIdx(players.size(), 0);
    bool anyPending = true;
    
    while (anyPending) {
        size_t i = 0;
        while (i < players.size()) {            
            size_t& currRuleIdx = playerRuleIdx[i];

            if (currRuleIdx >= ruleList.size()) {
                i++;
                continue;
            }

            context_->setValue(playerStr, players[i].get());

            // Run rules
            if (!ruleList[currRuleIdx].second) { // !blocking
                execute_rule(*(ruleList[currRuleIdx].first), *executer_);
            } else { // blocking
                // TODO: Test me!
                if (playerHasInput((*context_)[playerStr])) {
                    // Input exists => execute rule
                    execute_rule(*(ruleList[currRuleIdx].first), *executer_);
                } else {
                    // User hasn't given input => go to next player
                    i++;
                    continue;
                }
            }

            currRuleIdx++;
        }

        // Check if all players are done
        anyPending = std::find_if(playerRuleIdx.begin(), playerRuleIdx.end(), 
            [&ruleList](size_t currIdx) {
                return currIdx < ruleList.size();
            }
        ) != playerRuleIdx.end();
    }
}

void
ControlStructures::inParallel(const ParallelRules ruleList) {
    // size_t numPlayers = 4; // TODO: figure out how to get numPlayers from GameState
    //     // Waiting on rule and gamestate implementation

    // if (ruleList.empty()) {
    //     return;
    // }

    // std::vector<ParallelRules::const_iterator> rulePtrs = 
    //     ControlStructures::initializeBlockingPointers(ruleList, numPlayers);
    
    // size_t ruleIdx = numPlayers - 1; // Setup so when incrememnted, it'll start at 0
    // while (!rulePtrs.empty()) {
    //     ruleIdx = (ruleIdx + 1) % numPlayers;
    //     if (rulePtrs[ruleIdx].empty()) {
    //         continue;
    //     }

    //     ControlStructures::executeParallelBody(rulePtrs[ruleIdx]);
    // }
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

std::vector<ParallelRules::const_iterator>
ControlStructures::initializeBlockingPointers(const ParallelRules ruleList, 
                                              const size_t numPlayers) {
    // std::vector<std::vector<ParallelRules::const_iterator>> rulePtrs(numPlayers);
    std::vector<ParallelRules::const_iterator> rulePtrs(numPlayers);

    std::for_each(rulePtrs.begin(), rulePtrs.end(), [&ruleList](ParallelRules::const_iterator ptr) { 
        ptr = ruleList.begin();
    });

    return rulePtrs;
}

bool
ControlStructures::playerHasInput(const std::string& playerName) {
    return playerMap_->at(playerName).choice.has_value();
}