#include "GameEngine.h"
#include <algorithm>
#include <charconv>
#include <sstream>
#include <boost/variant2/variant.hpp>
#include <unordered_map>
#include <vector>

// At the moment, the GameEngine code is only for testing and contains some hard-coded logic. 
// It will be updated once the parser and rule are implemented.
using Vec = std::vector<boost::recursive_wrapper<ValueTypeWrapper>>;
using Map = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>;

bool GameEngine::tryGetString(const ValueTypeWrapper& v, std::string& out) {
    if (auto p = boost::variant2::get_if<std::string>(&v.value)) { out = *p; return true; }
    return false;
}

bool GameEngine::tryIndex(const ValueTypeWrapper& v, size_t i, ValueTypeWrapper& out) {
    if (auto p = boost::variant2::get_if<Vec>(&v.value)) {
        if (i >= p->size()) return false;
        out = (*p)[i].get();
        return true;
    }
    return false;
}

bool GameEngine::tryField(const ValueTypeWrapper& v, const std::string& key, ValueTypeWrapper& out) {
    if (auto p = boost::variant2::get_if<Map>(&v.value)) {
        auto it = p->find(key);
        if (it == p->end()) return false;
        out = it->second.get();
        return true;
    }
    return false;
}


GameEngine::GameEngine(GameState state, int maxRounds, GatheredConfigs configs)
    : gameState(state), 
      maxRounds_(maxRounds){
        gameState.initializeFromSpec();
        setUpConfigs(configs);
        // buildFromGameState(state);
}

void GameEngine::setUpConfigs(GatheredConfigs gatheredConfigs){
    gameState.setConfiguration(gatheredConfigs);
}
void GameEngine::setUpRules(GameRules rules){
    gameRules = rules;
}

// GameEngine::GameEngine(const GameSpecification& spec, int maxRounds) {
//     buildFromSpec(spec, maxRounds);
// }

void GameEngine::buildFromGameState(GameState& gameState) {

    //load constants in
    const ValueTypeWrapper& constants = gameState.getConstants();
    loadOptionsFromConstants(constants);
    if (options_.empty()) {
        options_.push_back("Option");
        hasBeats_ = false;
    }
}   

// void GameEngine::buildFromSpec(const GameSpecification& spec, int maxRounds) {
//     maxRounds_ = maxRounds;

//     bool gotPrompt = false;
//     if (!gotPrompt) {
//         ValueTypeWrapper t;
//         if (tryField(spec.constants, "setup", t)) {
//             ValueTypeWrapper rounds;
//             if (tryField(t, "rounds", rounds)) {
//                 ValueTypeWrapper p;
//                 std::string s;
//                 if (tryField(rounds, "prompt", p) && tryGetString(p, s)) {
//                     roundsPrompt_ = s; gotPrompt = true;
//                 }
//             }
//         }
//     }
//     if (!gotPrompt) {
//         ValueTypeWrapper t;
//         std::string s;
//         if (tryField(spec.constants, "prompts", t) && tryField(t, "rounds", t) && tryGetString(t, s)) {
//             roundsPrompt_ = s; gotPrompt = true;
//         }
//     }
//     if (!gotPrompt) {
//         roundsPrompt_ = "Choose your option";
//     }

//     loadOptionsFromConstants(spec.constants);
//     if (options_.empty()) {
//         options_.push_back("Option");
//         hasBeats_ = false;
//     }
// }



void GameEngine::loadOptionsFromConstants(const ValueTypeWrapper& constants) {
    ValueTypeWrapper arr;
    if (!tryField(constants, "weapons", arr)) {
        hasBeats_ = false;
        return;
    }

    for (size_t i = 0;; ++i) {
        ValueTypeWrapper item;
        if (!tryIndex(arr, i, item)) break;

        ValueTypeWrapper nameV, beatsV;
        std::string nameStr;
        if (!tryField(item, "name", nameV) || !tryGetString(nameV, nameStr)) continue;

        options_.push_back(nameStr);

        std::string beatsStr;
        if (tryField(item, "beats", beatsV) && tryGetString(beatsV, beatsStr)) {
            beats_[nameStr] = beatsStr;
        }
    }

    hasBeats_ = !beats_.empty();
}

void GameEngine::start(GameOutput& out) {
    currentRound_ = 0;
    out.publicLines.push_back("Game started. Use /<option> to make a choice.");
    emitRoundPrompt(out);
}

bool GameEngine::isGameOver() const {
    return currentRound_ >= maxRounds_;
}

void GameEngine::addPlayer(const std::string& name, GameOutput& out) {
    players_.try_emplace(name, Player{});
}

void GameEngine::removePlayer(const std::string& name, GameOutput& out) {
    players_.erase(name);
}


void GameEngine::executeRules(std::vector<RuleStructure> rules){
    try {
        RuleExecuter executer{gameState};
        for(auto rule : rules){
            execute_rule(rule, executer);
        }
    }
    catch (int errorCode) {
        std::cout << "Error occurred: " << errorCode << std::endl;
    }
    //TODO: Replacement for applyMove
    
}


void GameEngine::applyMove(const std::string& name, const std::string& move, GameOutput& out) {
    auto it = players_.find(name);
    if (it == players_.end()) {
        return;
    }
    std::string mv = move;
    std::transform(mv.begin(), mv.end(), mv.begin(), ::tolower);
    std::vector<std::string> optionsLower;
    optionsLower.reserve(options_.size());
    for (const auto& opt : options_) {
        std::string low = opt;
        std::transform(low.begin(), low.end(), low.begin(), ::tolower);
        optionsLower.push_back(low);
    }
    auto itOpt = std::find(optionsLower.begin(), optionsLower.end(), mv);
    if (itOpt == optionsLower.end()) {
        std::ostringstream oss;
        oss << "Invalid option. Use one of: ";
        for (size_t i = 0; i < options_.size(); ++i) {
            if (i) oss << ", ";
            oss << "/" << options_[i];   // prefix '/' and use lowercase
        }
        out.privateLines[name].push_back(oss.str());
        return;
    }
    std::string canonicalMove = options_[std::distance(optionsLower.begin(), itOpt)];
    it->second.choice = canonicalMove;
    std::string confirmLine = "You selected " + canonicalMove;
    bool allChosen = true;
    for (const auto& kv : players_) {
        const auto& player = kv.second;
        if (!player.choice.has_value()) {
            allChosen = false;
            break;
        }
    }
    if (!allChosen) {
        out.privateLines[name].push_back(confirmLine);
        return;
    }
    // All players have chosen
    out.privateLines[name].push_back(confirmLine);
    // Finish round and emit outcome
    tallyRound(out);
    // Next round (or game over)
    clearChoices();
    ++currentRound_;
    if (isGameOver()) {
        out.publicLines.push_back("--- GAME OVER ---");
        out.publicLines.push_back(toString());
    } else {
        emitRoundPrompt(out);
    }
}

void GameEngine::timer(GameOutput&) {
}

// TODO Hardcoded logic at the moment
// TODO Public Lines should be only players
void GameEngine::emitRoundPrompt(GameOutput& out) {
    winners_.clear();
    {   // ---- PUBLIC ROUND PROMPT ----
        std::ostringstream oss;
        oss <<  "--- ROUND " << (currentRound_ + 1) << " START ---";
        out.publicLines.push_back(oss.str());
    }
        // ---- PRIVATE PLAYER PROMPTS ----
    for (auto& [name, p] : players_) {
        std::ostringstream oss;
        oss << name << ", Choose your weapon! [choices: ";
        for (size_t i = 0; i < options_.size(); ++i) {
            if (i) oss << ", ";
            oss << options_[i];
        }
        oss << "]";
        // send only to that player
        out.privateLines[name].push_back(oss.str());
    }
}


void GameEngine::tallyRound(GameOutput& out) {
    out.publicLines.push_back("--- ROUND " + std::to_string(currentRound_ + 1) + " END ---");
    std::unordered_map<std::string, std::vector<std::string>> whoChose;
    for (auto& [name, p] : players_) {
        if (p.choice) whoChose[*p.choice].push_back(name);
    }
    if (whoChose.size() != 2 || beats_.empty()) {
        out.publicLines.push_back("Tie game!");
        return;
    }

    auto it = whoChose.begin();
    const std::string a = it->first; const auto playersA = it->second; ++it;
    const std::string b = it->first; const auto playersB = it->second;

    std::vector<std::string> winners;
    auto beat = [&](const std::string& x, const std::string& y) {
        auto it = beats_.find(x);
        return it != beats_.end() && it->second == y;
    };

    if (beat(a, b)) winners = playersA;
    else if (beat(b, a)) winners = playersB;

    if (winners.empty()) {
        out.publicLines.push_back("Tie game!");
        return;
    }

    std::ostringstream oss;
    oss << "Winners: ";
    for (size_t i = 0; i < winners.size(); ++i) {
        if (i) oss << ", ";
        oss << winners[i];
        players_[winners[i]].wins += 1;
    }
    out.publicLines.push_back(oss.str());
}



void GameEngine::clearChoices() {
    for (auto& kv : players_) kv.second.choice.reset();
}

std::string GameEngine::toString() const {
    std::vector<std::pair<std::string,int>> table;
    table.reserve(players_.size());
    for (auto& kv : players_) table.push_back({kv.first, kv.second.wins});
    std::sort(table.begin(), table.end(),
              [](auto& a, auto& b){ return a.second > b.second || (a.second==b.second && a.first<b.first); });

    std::ostringstream oss;
    oss << "Scores (wins): ";
    for (size_t i = 0; i < table.size(); ++i) {
        if (i) oss << " | ";
        oss << table[i].first << "=" << table[i].second;
    }
    return oss.str();
}
