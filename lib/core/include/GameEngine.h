#pragma once
#include "GameEngine.h"
#include "HumanInput.h"
#include "InputChoice.h"
#include "InputText.h"
#include "InputRange.h"
#include "InputVote.h"
#include "MockRuleType.h"
#include <iostream>
#include <memory>
#include <string>
#include <vector>

// The GameEngine class is responsible for interpreting a list of rules
// (parsed from a .game file) and executing their logic. For this iteration,
// we only focus on rules that request player input (e.g., input choice/text/range/vote).
// Each rule is translated into the correct HumanInput-derived object,
// which builds the message (prompt) and handles player responses.
//
// Later, GameEngine will integrate with GameEngineManager to send and
// receive messages over the network.
class GameEngine {
public:
    explicit GameEngine(std::vector<Rule> rules);

    // Main function that runs through rules and handles inputs
    // - For each rule that is a human input type, creates the correct input object.
   //Prints or sends the message (for now, console output).
    void processRules();
    // make this temporarily public so tests can call it
    std::unique_ptr<HumanInput> createInputFromRule(const Rule& rule);

private:
    std::vector<Rule> rules_; // // List of rules (e.g., parsed from .game file)

    // // Helper: builds appropriate input object based on rule type
    // std::unique_ptr<HumanInput> createInputFromRule(const Rule& rule);
};