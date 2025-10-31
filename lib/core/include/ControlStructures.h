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

struct Statement;

using Value = ValueType::Value;
using List = ValueType::List;
using RefList = std::reference_wrapper<List>;
using FuncReturn = std::variant<Value, std::monostate>;
using Func = std::function<FuncReturn(List&)>;
using TwoArgFunc = std::function<FuncReturn(List&, Value&)>;
using VecStatement = std::vector<Statement>;

template <typename first, typename second>
using pair = std::pair<first, second>;

struct IsBlocking {
    bool isBlocking;

    bool 
    operator==(const bool &other) {
        return this->isBlocking == other;
    }
};

/* wrapper structs for clearer field accessing */

// pair containing a void funciton pointer and its arguments
struct Statement {
    pair<Func, RefList> funcArgsPair;

    Func
    getFuncPtr() {
        return std::get<0>(funcArgsPair);
    }

    RefList
    getArgs() {
        return std::get<1>(funcArgsPair);
    }
};

// pair containing a funciton pointer with 2 args (the second for the varaible being worked on in the passed in list) pointer and its arguments
// used in the for-each loops
struct TwoArgStatement {
    pair<TwoArgFunc, RefList> funcArgsPair;
    
    TwoArgFunc
    getFuncPtr() {
        return std::get<0>(funcArgsPair);
    }

    RefList
    getArgs() {
        return std::get<1>(funcArgsPair);
    }

};

// pair containing a Statement and the sebsequent series of statements that will run if the statement returns True
// Statement must have the Func reuturn type == bool
struct MatchCandidate {
    pair<Statement, std::reference_wrapper<VecStatement>> matchCandidate;

    Statement
    getExpression() {
        return std::get<0>(matchCandidate);
    }

    Func
    getExpresionFuncPtr() {
        return std::get<0>(matchCandidate).getFuncPtr();
    }

    RefList
    getExpressionArgs() {
        return std::get<0>(matchCandidate).getArgs();
    }

    std::reference_wrapper<VecStatement>
    getStatementList() {
        return std::get<1>(matchCandidate);
    }
};

// tuple of a function pointer, its arguments, and whether the call is blocking or not
struct InParallelFunc {
    std::tuple<Func, RefList, IsBlocking> funcDescriptor;

    Func
    getFuncPtr() {
        return std::get<0>(funcDescriptor);
    }

    RefList
    getArgs() {
        return std::get<1>(funcDescriptor);
    }

    bool
    isBlocking() {
        return std::get<2>(funcDescriptor) == true;
    }
};

// tuple of a 2-arg function pointer, its arguments, and whether the call is blocking or not
struct ParallelForEachFunc {
    std::tuple<TwoArgFunc, RefList, IsBlocking> funcDescriptor;

    TwoArgFunc
    getFuncPtr() {
        return std::get<0>(funcDescriptor);
    }

    RefList
    getArgs() {
        return std::get<1>(funcDescriptor);
    }

    bool
    isBlocking() {
        return std::get<2>(funcDescriptor) == true;
    }
};


/* actual control structure functions from the project description */

class ControlStructures {
public:

    // body will require each statement to be passed in one at a time
    static void 
    forEach(std::vector<TwoArgStatement>&, List&);

    static void 
    generalLooping(VecStatement&, Statement&);

    static void 
    parallelForEach(List&, std::vector<ParallelForEachFunc>&);

    static void 
    inParallel(std::vector<InParallelFunc>&);

    static void 
    match(std::vector<MatchCandidate>&);

    template <typename T> 
    static T
    getFuncReturnType(const FuncReturn& ret);

private:

    // Helper functions
    static void 
    executeBody(VecStatement&);
};