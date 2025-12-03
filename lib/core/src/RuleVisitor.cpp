#include "RuleVisitor.h"
#include "ListOps.h"
#include "ControlStructures.h"
#include "GameEngine.h"
#include <iostream>


// message 
void RuleExecuter::operator()(const MessageRule& rule) {
    ExpressionEvaluator eval(context);
    std::vector<std::string> targetPlayers;

    if (std::holds_alternative<std::string>(rule.target)) {
        std::string t = std::get<std::string>(rule.target);

        if (t == "all") {
            for (auto& [name, p] : engine->getPlayers()) {
                targetPlayers.push_back(name);
            }
        } else {
        }
    } else {
        ValueTypeWrapper listVal = evaluateExpression(std::get<Expression>(rule.target), eval);

        if (auto p = boost::variant2::get_if<List>(&listVal.value)) {
            for (auto& elem : *p) {
                std::string name;
                if (engine->tryGetString(elem.get(), name)) {
                    targetPlayers.push_back(name);
                }
            }
        }
    }

    ValueTypeWrapper msgVal = evaluateExpression(rule.content, eval);
    std::string msg;

    if (auto pStr = boost::variant2::get_if<std::string>(&msgVal.value)) {
        msg = *pStr;
    } else {
        msg = "<invalid message>";
    }

    msg = formatMessageTemplate(*this, msg);
    
    if (msg.find("Choose your weapon!") != std::string::npos ||
        msg.find("Round ") != std::string::npos) {
        return;     // Stop DSL from printing its prompts
    }
    if (!output) {
        // std::cout << "[EXEC] Message: " << msg << std::endl;
        return;
    }

    if (targetPlayers.empty()) {
        output->publicLines.push_back(msg);
    } else {
        for (auto& name : targetPlayers) {
            output->privateLines[name].push_back(msg);
        }
    }
}

// inputs
void RuleExecuter::operator()(const InputChoiceRule& rule) {
    ExpressionEvaluator eval(context);
    
    ValueTypeWrapper& playerVal = context[rule.player];
    ValueTypeWrapper nameVal;
    std::string playerName;

    if (!engine
        || !engine->tryField(playerVal, "name", nameVal)
        || !engine->tryGetString(nameVal, playerName)) {
        // std::cout << "[InputChoice] invalid player variable: " << rule.player << std::endl;
        return;
    }

    if (!output) {
        // std::cout << "[InputChoice] prompt for " << playerName
        //           << " on var " << rule.targetVar << std::endl;
        return;
    }
}



void RuleExecuter::operator()(const InputTextRule& rule) {
    ValueTypeWrapper& playerVal = context[rule.player];
    std::string playerName;

    if (!engine || !engine->tryGetString(playerVal, playerName)) {
        // std::cout << "[InputText] invalid player variable: " << rule.player << std::endl;
        return;
    }

    if (!output) {
        // std::cout << "[InputText] prompt for " << playerName
        //           << " on var " << rule.targetVar << std::endl;
        return;
    }

    std::string prompt = "Please enter text for " + rule.targetVar + ".";
    output->privateLines[playerName].push_back(prompt);
}


void RuleExecuter::operator()(const InputRangeRule& rule) {
    ValueTypeWrapper& playerVal = context[rule.player];
    std::string playerName;

    if (!engine || !engine->tryGetString(playerVal, playerName)) {
        // std::cout << "[InputRange] invalid player variable: " << rule.player << std::endl;
        return;
    }

    if (!output) {
        // std::cout << "[InputRange] prompt for " << playerName
        //           << " on var " << rule.targetVar << std::endl;
        return;
    }

    std::ostringstream oss;
    oss << "Please enter a number in range ["
        << rule.range.first << ", " << rule.range.second
        << "] for " << rule.targetVar << ".";

    output->privateLines[playerName].push_back(oss.str());
}


RuleExecuter::RuleExecuter(GameState& new_context) : context(new_context), evaluator(new_context){
}


void RuleExecuter::operator()(const InputVoteRule& rule) {
    if (!engine || !output) {
        // std::cout << "[InputVote] prompt for everyone on var "
        //           << rule.targetVar << std::endl;
        return;
    }

    for (auto& [name, p] : engine->getPlayers()) {
        std::string prompt = "Please vote for " + rule.targetVar + ".";
        output->privateLines[name].push_back(prompt);
    }
}
void RuleExecuter::operator()(const Extend& extend) {
    // std::cout << "EXTEND VISITED" << std::endl;
    ValueTypeWrapper& variables = context.getVariables();
    
    if (!boost::variant2::holds_alternative<Map>(variables.value)) {
        throw std::runtime_error("Extend: Variables is not a map");
    }
    
    Map& varMap = boost::variant2::get<Map>(variables.value);
    if (varMap.find(extend.list_name) == varMap.end()) {
        throw std::runtime_error("Extend: list '" + extend.list_name + "' not found");
    }
    
    ValueTypeWrapper& targetList = varMap[extend.list_name].get();
    
    if (!boost::variant2::holds_alternative<List>(targetList.value)) {
        throw std::runtime_error("Extend: '" + extend.list_name + "' is not a list");
    }
    
    ExpressionEvaluator eval(context);
    ValueTypeWrapper sourceValue = evaluateExpression(extend.expression, eval);
    
    if (!boost::variant2::holds_alternative<List>(sourceValue.value)) {
        throw std::runtime_error("Extend: expression does not evaluate to a list");
    }
    
    auto& targetListRef = boost::variant2::get<List>(targetList.value);
    const auto& sourceList = boost::variant2::get<List>(sourceValue.value);
    
    ListOperations::extend(targetListRef, sourceList);
}

void RuleExecuter::operator()(const Discard& discard){
    // std::cout << "DISCARD VISITED" << std::endl;
    ValueTypeWrapper& variables = context.getVariables();
    
    if (!boost::variant2::holds_alternative<Map>(variables.value)) {
        throw std::runtime_error("Discard: Variables is not a map");
    }
    Map& varMap = boost::variant2::get<Map>(variables.value);
    if (varMap.find(discard.list_name) == varMap.end()) {
        throw std::runtime_error("Discard: list '" + discard.list_name + "' not found");
    }
    
    ValueTypeWrapper& targetList = varMap[discard.list_name].get();
    
    if (!boost::variant2::holds_alternative<List>(targetList.value)) {
        throw std::runtime_error("Discard: '" + discard.list_name + "' is not a list");
    }
    
    ExpressionEvaluator eval(context);
    ValueTypeWrapper countValue = evaluateExpression(discard.expression, eval);
    
    if (!boost::variant2::holds_alternative<int>(countValue.value)) {
        throw std::runtime_error("Discard: count expression does not evaluate to int");
    }
    
    auto& listRef = boost::variant2::get<List>(targetList.value);
    int count = boost::variant2::get<int>(countValue.value);
    
    ListOperations::discard(count, listRef);
}

void 
RuleExecuter::operator()(const ControlStructs::ForEach& rule) {
    // std::cout << "FOR EACH VISITED" << std::endl;
    ControlStructures controlStructure(context, this);

    Expression expression = rule.expression_;

    ValueTypeWrapper wrapper = evaluateExpression(expression, evaluator);
    ValueList expressionList = wrapper;
    controlStructure.forEach(expressionList, rule.identifier_, rule.ruleList_);
}


void
RuleExecuter::operator()(const ControlStructs::Match& rule) {
    // std::cout << "MATCH VISITED" << std::endl;
    ControlStructures controlStructure(context, this);

    controlStructure.match(rule.expression_, rule.candidates_);
}

void
RuleExecuter::operator()(const ControlStructs::Loop& rule) {
    ControlStructures controlStructure(context, this);

    controlStructure.loop(rule.loopCondition_, rule.ruleList_);
}

void 
RuleExecuter::operator()(const ControlStructs::ParallelForEach& rule) {
    // std::cout << "PARALLEL_FOR VISITED" << std::endl;
    ControlStructures controlStructure(context, this);

    ValueTypeWrapper& wrapper = context[rule.expression_];

    if (!boost::variant2::holds_alternative<List>(wrapper.value)) {
        std::cerr << "[ParallelForEach] '" << rule.expression_
                  << "' is not a list in GameState\n";
        return;
    }

    ValueList expressionList = wrapper;

    controlStructure.parallelForEach(expressionList,
                                     rule.identifier_,
                                     rule.ruleList_);
}

/*Qualified Identifiers are a special kind of identifier, not classified as an expression by the AST*/
ValueTypeWrapper& RuleExecuter::evaluateQualifiedIdentifier(QualifiedIdentifier identifier){
    bool hasValue = false;
    ValueTypeWrapper* curr = &context[identifier[0]];
    for(int i = 1; i < identifier.size()-1; i++){
        curr = &(*curr)[identifier[i]];
    }
    return *curr;
}

void RuleExecuter::operator()(const AssignmentRule& structure){
    QualifiedIdentifier identifier = structure.identifier;
    Expression expression = structure.expression;
    ValueTypeWrapper& base = evaluateQualifiedIdentifier(identifier);
    ValueTypeWrapper rightHand = evaluateExpression(expression, evaluator);

    std::string key = identifier.back();

    Map& m = boost::variant2::get<Map>(base.value);
    m[key] = rightHand;
}

// stubs
void RuleExecuter::operator()(std::monostate mono){
    // std::cout << "No rule found" << std::endl;
}

void execute_rule(RuleStructure& structure, RuleExecuter& exec) {
    std::visit(exec, structure.data);
}

void replaceAll(std::string& s,
                       const std::string& from,
                       const std::string& to) {
    if (from.empty()) return;
    std::size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.length(), to);
        pos += to.length();
    }
}

std::string formatMessageTemplate(RuleExecuter& exec,
                                         std::string raw) {
    if (raw.size() >= 2 && raw.front() == '"' && raw.back() == '"') {
        raw = raw.substr(1, raw.size() - 2);
    }

    GameState& context = exec.context;

    if (raw.find("{round}") != std::string::npos) {
        int roundVal = 0;
        bool found = false;

        try {
            ValueTypeWrapper& rv = context["round"];
            if (auto pInt = boost::variant2::get_if<int>(&rv.value)) {
                roundVal = *pInt;
                found = true;
            }
        } catch (...) {
        }

        if (!found && exec.engine) {
            roundVal = exec.engine->getCurrentRound() + 1;
            found = true;
        }

        if (found) {
            replaceAll(raw, "{round}", std::to_string(roundVal));
        }
    }
    if (raw.find("{winners.elements.name}") != std::string::npos) {
        std::string namesStr;

        try {
            ValueTypeWrapper& vars = context.getVariables();
            if (auto varsMap = boost::variant2::get_if<Map>(&vars.value)) {
                auto it = varsMap->find("winners");
                if (it != varsMap->end()) {
                    ValueTypeWrapper& winnersVal = it->second.get();
                    if (auto winnersList = boost::variant2::get_if<List>(&winnersVal.value)) {

                        bool first = true;
                        for (auto& wwrap : *winnersList) {
                            ValueTypeWrapper& pobj = wwrap.get();
                            ValueTypeWrapper nameV;
                            std::string nm;

                            if (exec.engine &&
                                GameEngine::tryField(pobj, "name", nameV) &&
                                GameEngine::tryGetString(nameV, nm)) {
                                if (!first) {
                                    namesStr += ", ";
                                }
                                namesStr += nm;
                                first = false;
                            }
                        }
                    }
                }
            }
        } catch (...) {
        }

        replaceAll(raw, "{winners.elements.name}", namesStr);
    }

    return raw;
}