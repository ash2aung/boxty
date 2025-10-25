#include "ControlStructures.h"
#include <algorithm>

void ControlStructures::forEach(std::vector<ForEachStatement>& body, List& forEachExpression) {
    for (Value& var : forEachExpression) {
        std::for_each(body.begin(), body.end(), 
            [&var] (ForEachStatement& statement) { statement.first(statement.second, var); });
    }
}

void ControlStructures::generalLooping(std::vector<Statement>& body, BoolCondition& loopCondition) {
    while ((loopCondition.first)(loopCondition.second)) {
        ControlStructures::executeBody(body);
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
        ControlStructures::executeBody(it->second);
    }
}


void ControlStructures::executeBody(std::vector<Statement>& body) {
    
    std::for_each(body.begin(), body.end(), 
        [] (Statement& statement) { statement.first(statement.second); });
}