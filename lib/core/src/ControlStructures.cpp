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
    while (std::get<bool>( loopCondition.getFuncPtr()(loopCondition.getArgs()) )) {
                            // Function pointer          Function args
        ControlStructures::executeBody(body);
    }
}

void 
ControlStructures::parallelForEach(List& expressions, std::vector<ParallelForEachFunc>& body) { // TODO: Implement clock
    // Iterators to where each loop (per expression in expressions) stops so it can continue from there later
    std::vector<std::vector<ParallelForEachFunc>::iterator> iterators;
    iterators.reserve(expressions.size());
    
    // Initialize the Iterators
    {
        size_t initializerIdx = 0;
        std::for_each(expressions.begin(), expressions.end(), [&body, &iterators, &initializerIdx]() {
            iterators[initializerIdx] = body.begin();
            initializerIdx++;
        });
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
                        // If no message from them exists:
                        iterators[itIdx] = body.begin() + statementIdx;
                        return;
                    }
                    statement.getFuncPtr()(statement.getArgs(), expression); // Run the line of code
                    statementIdx++;
                }
            );
            itIdx++;
        }

        // check if all statements have run for all expressions
        {
            size_t i = 0;
            for (; i < expressions.size(); i++) {
                if (iterators[i] != body.end()) {
                    break;
                }
            }

            if (i >= expressions.size()) {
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
    {
        size_t initializerIdx = 0;
        std::for_each(body.begin(), body.end(), [&body, &statementPointers, &initializerIdx]() {
            statementPointers[initializerIdx] = &body[initializerIdx];
            initializerIdx++;
        });
    }

    bool done = false;

    while (!done) {
        size_t statementIdx = 0;
        std::for_each(statementPointers.begin(), statementPointers.end(), [&statementPointers, &statementIdx](InParallelFunc& statement) {
            if (statement.isBlocking()) { // if the call is blocking, check if there's a response ready
                // TODO: Check if a result is available
                statementIdx++;
            } else {                      // else, run the instruction as normal and remove it from the list
                statement.getFuncPtr()(statement.getArgs());
                statementPointers.erase(statementPointers.begin() + statementIdx);
            }
        });
    }
}

void 
ControlStructures::match(std::vector<MatchCandidate>& matches) {
    // Find the first true statement out of all passed in
    auto it = std::find_if(matches.begin(), matches.end(), 
        [] (MatchCandidate& match) { return match.getExpresionFuncPtr()(match.getExpressionArgs()); 
    });                                 // (function pointer)           (funciton args)

    if (it != matches.end()) {
        ControlStructures::executeBody(it->getStatementList());
    }
}


void 
ControlStructures::executeBody(VecStatement& body) {
    
    std::for_each(body.begin(), body.end(), [](Statement& statement) { 
        statement.getFuncPtr()(statement.getArgs()); 
    });
}