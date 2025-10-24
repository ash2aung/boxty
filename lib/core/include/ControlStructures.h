#pragma once
#include <vector>
#include <string>
#include <map>
#include <variant>
#include <functional>
#include <optional>
#include "ValueType.h"

/*
Example from the R/P/S gameSpecs file:
for weapon in weapons {
    match !players.elements.weapon.contains(weapon.name) {
    true => {
        extend winners with players.elements.collect(player, player.weapon = weapon.beats);
    }
    }
}
*/

using List = ValueType::List;
using Value = ValueType::Value;

// pair containing a void funciton pointer and its arguments
using Statement = std::pair<const std::function<void(List&)>, std::reference_wrapper<List>>;

// pair containing a bool funciton pointer and its arguments
using BoolCondition = std::pair<const std::function<bool(List&)>, std::reference_wrapper<List>>;

// pair containing a BoolCondition and the sebsequent series of statements that will run if the Bool == True
using MatchCandidate = std::pair<BoolCondition, std::reference_wrapper<std::vector<Statement>>>;

class ControlStructures {
public:

    // body will require each statement to be passed in one at a time
    static void forEach(std::vector<Statement>&, List&);
    static void generalLooping(std::vector<Statement>&, BoolCondition&);
    // TODO: CURRENTLY DOES NOTHING
    static void parallelForEach();
    // TODO: CURRENTLY DOES NOTHING
    static void inParallel();
    static void match(std::vector<MatchCandidate>&);

private:

    // Helper functions
    static void executeBody(std::vector<Statement>&, std::optional<Value>&);
};