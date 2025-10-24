#include "ControlStructures.h"
#include <algorithm>

void ControlStructures::forEach(std::vector<Statement>& body, List& forEachExpression) {
    for (Value& var : forEachExpression) {
        std::optional<Value> varOpt = var;
        ControlStructures::executeBody(body, varOpt);
    }
}

void ControlStructures::generalLooping(std::vector<Statement>& body, BoolCondition& loopCondition) {
    while ((loopCondition.first)(loopCondition.second)) {
        std::optional<Value> varOpt = std::nullopt;
        ControlStructures::executeBody(body, varOpt);
    }
}

void ControlStructures::parallelForEach() {
    // TODO: CURRENTLY DOES NOTHING
}

void ControlStructures::inParallel() {
    // TODO: CURRENTLY DOES NOTHING
}

void ControlStructures::match(std::vector<MatchCandidate>& matches) {
    // Find the first true statement out of all passed in
    auto it = std::find_if(matches.begin(), matches.end(), 
        [] (MatchCandidate& match) { return match.first.first(match.first.second); });
                                            // (function pointer)(funciton args)
    if (it != matches.end()) {
        std::optional<Value> varOpt = std::nullopt;
        ControlStructures::executeBody(it->second, varOpt);
    }
}


void ControlStructures::executeBody(std::vector<Statement>& body, std::optional<Value>& var) {
    std::for_each(body.begin(), body.end(), 
        [] (Statement& statement) { statement.first(statement.second); });
}