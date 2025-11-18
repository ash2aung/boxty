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

using Value = OldValueType::Value;
using List = OldValueType::List;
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
    Func funcPtr;
    RefList refList;

    Func
    getFuncPtr() const noexcept {
        return funcPtr;
    }

    RefList
    getArgs() const noexcept {
        return refList;
    }
};

// pair containing a funciton pointer with 2 args (the second for the varaible being worked on in the passed in list) pointer and its arguments
// used in the for-each loops
struct TwoArgStatement {
    TwoArgFunc funcPtr;
    RefList refList;
    
    TwoArgFunc
    getFuncPtr() const noexcept {
        return funcPtr;
    }

    RefList
    getArgs() const noexcept {
        return refList;
    }

};

// pair containing a Statement and the sebsequent series of statements that will run if the statement returns True
// Statement must have the Func reuturn type == bool
struct MatchCandidate {
    Statement expression;
    std::reference_wrapper<VecStatement> statementList;

    Statement
    getExpression() const noexcept {
        return expression;
    }

    Func
    getExpressionFuncPtr() const noexcept {
        return expression.getFuncPtr();
    }

    RefList
    getExpressionArgs() const noexcept {
        return expression.getArgs();
    }

    std::reference_wrapper<VecStatement>
    getStatementList() const noexcept {
        return statementList;
    }
};

// tuple of a function pointer, its arguments, and whether the call is blocking or not
struct InParallelFunc {
    Func funcPtr;
    RefList refList;
    IsBlocking blocking;

    Func
    getFuncPtr() const noexcept {
        return funcPtr;
    }

    RefList
    getArgs() const noexcept {
        return refList;
    }

    bool
    isBlocking() const noexcept {
        return blocking.isBlocking;
    }
};

// tuple of a 2-arg function pointer, its arguments, and whether the call is blocking or not
struct ParallelForEachFunc {
    TwoArgFunc funcPtr;
    RefList refList;
    IsBlocking blocking;

    TwoArgFunc
    getFuncPtr() const noexcept {
        return funcPtr;
    }

    RefList
    getArgs() const noexcept {
        return refList;
    }

    bool
    isBlocking() const noexcept {
        return blocking.isBlocking;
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