#include "ControlStructures.h"
#include <algorithm>

void 
ControlStructures::forEach(std::vector<TwoArgStatement>& body, List& expressions) {
    std::for_each(expressions.begin(), expressions.end(), [&body](Value &expression) {
        std::for_each(body.begin(), body.end(), [&expression] (TwoArgStatement& statement) { 
            statement.getFuncPtr()(statement.getArgs(), expression); 
        });
    });
}

void 
ControlStructures::generalLooping(VecStatement& body, Statement& loopCondition) {
           // Ensure bool is returned
    try {
        while (getFuncReturnType<bool>( loopCondition.getFuncPtr()(loopCondition.getArgs()) )) {
            ControlStructures::executeBody(body);
        }
    } catch (const std::runtime_error& e) {
        std::cerr << "Found an error in generalLooping: " << e.what() << std::endl;
    }
}

void 
ControlStructures::parallelForEach(List& expressions, std::vector<ParallelForEachFunc>& body) { // TODO: Implement clock
    // Iterators to where each loop (per expression in expressions) stops so it can continue from there later
    std::vector<std::vector<ParallelForEachFunc>::iterator> iterators;
    iterators.reserve(expressions.size());
    
    // Initialize the Iterators
    for (size_t i = 0; i < expressions.size(); i++) {
        iterators[i] = body.begin();
    }

    bool done = false; // if (body has run for each expression || time runs out) done = true
    
    while (!done) {
        size_t itIdx = 0;
        for (auto& expression : expressions) {
            if (iterators[itIdx] == body.end()) {
                // All statements have ran for this expression
                itIdx++;
                continue;
            }

            // Run each statement (line of code as a function pointer)
            size_t statementIdx = itIdx;
            std::for_each(iterators[itIdx], body.end(), 
                [&iterators, &itIdx, &body, &statementIdx, &expression] (ParallelForEachFunc& statement) {
                    if (statement.isBlocking() == true) { // Check if call is blocking. Bool set by calling code
                        // Yes => Check if there's a message from the user for us

                        // TODO: Are user inputs the only blocking calls?



                        // Current implementation (UNFINISHED):

                        // Partial future implementation:
                        // if (queue.peak == expression) ...
                            // iterators[itIdx] = body.begin() + statementIdx;
                            // return;
                    }
                    statement.getFuncPtr()(statement.getArgs(), expression); // Run the line of code
                    statementIdx++;
                }
            );
            itIdx++;
        }

        // check if all statements have run for all expressions
        {
            size_t numExpressionsFinished = 0;
            for (size_t i = 0; i < expressions.size(); i++) {
                if (iterators[i] == body.end()) {
                    numExpressionsFinished++;
                }
            }

            if (numExpressionsFinished >= expressions.size()) {
                done = true;
            }
        }
    }
}

void 
ControlStructures::inParallel(std::vector<InParallelFunc>& body) { // TODO: Implement clock
    std::vector<InParallelFunc*> statementPointers;
    statementPointers.reserve(body.size());

    // Initialize the statementPointers
    for (size_t i = 0; i < body.size(); i++) {
        statementPointers[i] = &body[i];
    }

    bool done = false;

    while (!done) {
        size_t statementIdx = 0;
        std::for_each(statementPointers.begin(), statementPointers.end(), [&statementPointers, &statementIdx](InParallelFunc* statement) {
            if (statement->isBlocking()) {
                // TODO: Check if a result is available
                statementIdx++; // Currently just skips over this instruction
            } else {
                statement->getFuncPtr()(statement->getArgs());
                statementPointers.erase(statementPointers.begin() + statementIdx);
            }
        });
    }
}

void 
ControlStructures::match(std::vector<MatchCandidate>& matches) {
    // Find the first true statement out of all passed in
    auto it = std::find_if(matches.begin(), matches.end(), [] (MatchCandidate& match) { 
            return getFuncReturnType<bool>(match.getExpresionFuncPtr()(match.getExpressionArgs())); 
    });                                 // (function pointer)           (funciton args)

    if (it != matches.end()) {
        ControlStructures::executeBody(it->getStatementList());
    }
}

template <typename T> 
T
ControlStructures::getFuncReturnType(const FuncReturn& ret) {
    if (std::holds_alternative<Value>(ret)) {
        const Value& v = std::get<Value>(ret);
        return std::get<T>(v);
    }

    throw std::runtime_error("FuncReturn was monostate");
}

void 
ControlStructures::executeBody(VecStatement& body) {
    
    std::for_each(body.begin(), body.end(), [](Statement& statement) { 
        statement.getFuncPtr()(statement.getArgs()); 
    });
}