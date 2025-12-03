#include "GameEngine.h"
#include "RuleVisitor.h"
#include <algorithm>
#include <charconv>
#include <sstream>
#include <boost/variant2/variant.hpp>
#include <unordered_map>
#include <vector>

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
      maxRounds_(maxRounds),
      initialConfigs_(configs){
        gameState.initializeFromSpec();
        gameState.setPlayerMap(players_);
        setUpConfigs(configs);
        buildFromGameState(state);
}

void GameEngine::setUpConfigs(GatheredConfigs gatheredConfigs){
    gameState.setConfiguration(gatheredConfigs);

    /*To explain whats going on down below, 
    this is to account for when something in 
    rules accesses configuration.rounds*/
    ValueMap map;
    map["rounds"] = ValueTypeWrapper{maxRounds_};
    ValueTypeWrapper config;
    config.value = map;
    gameState.setValue("configuration", config);

    ValueList players;
    ValueTypeWrapper wrappedPlayers;
    wrappedPlayers.value = players;
    gameState.setValue("players", wrappedPlayers);
}

void GameEngine::setUpRules(GameRules rules){
    gameRules = std::move(rules);
}

void GameEngine::buildFromGameState(GameState& gameState) {

    //load constants in
    const ValueTypeWrapper& constants = gameState.getConstants();
    loadOptionsFromConstants(constants);
    if (options_.empty()) {
        options_.push_back("Option");
        hasBeats_ = false;
    }
   
}   

std::shared_ptr<const GameSpecification>
GameEngine::getSpecification() const {
        return gameState.getSpecPtr();
}

GameEngine::GatheredConfigs
GameEngine::getInitialConfigs() const {
    return initialConfigs_;
}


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
    gameStarted_ = true;
    currentRound_ = 0;
    out.publicLines.push_back("Game started. Use /<option> to make a choice.");
    out.publicLines.push_back("The game result will be repeated twice to ensure players see it clearly.");
    emitRoundPrompt(out);
}

bool GameEngine::isGameOver() const {
    return currentRound_ >= maxRounds_;
}

void GameEngine::addPlayer(const std::string& name, GameOutput& out) {
    players_.try_emplace(name, Player{});

    ValueList& list = gameState["players"];

    ValueMap newPlayer;
    newPlayer["name"] = ValueTypeWrapper{name};
    newPlayer["wins"] = ValueTypeWrapper{0};

    ValueTypeWrapper wrapped;
    wrapped.value = newPlayer;
    list.emplace_back(wrapped);

    auto& perP  = gameState.getPerPlayer();
    auto& pmap  = GameState::getOrCreateMap(perP);
    ValueTypeWrapper& playerObj = pmap[name].get();
    if (!boost::variant2::holds_alternative<Map>(playerObj.value)) {
        playerObj.value = Map{};
    }
    auto& playerMap = boost::variant2::get<Map>(playerObj.value);
    playerMap["wins"] = ValueTypeWrapper{0};
}

void GameEngine::removePlayer(const std::string& name, GameOutput& out) {
    players_.erase(name);
}


void GameEngine::executeRules(std::vector<RuleStructure> rules, GameOutput& output){
    RuleExecuter executer{gameState};
    executer.addEngine(*this);
    executer.addGameOutput(output);

    try {
        for (auto& rule : rules) {
            execute_rule(rule, executer);
        }
    }
    catch (RuleFlowSignal signal) {
        if (signal == INPUT_WAITING) {
            return;
        } else {
            std::cout << "Error occurred: " << signal << std::endl;
        }
    }
}

void GameEngine::applyMove(const std::string& name,
                           const std::string& move,
                           GameOutput& out) {
    auto it = players_.find(name);
    if (it == players_.end()) {
        return;
    }

    std::string canonicalMove = move;

    auto ieq = [](char a, char b) {
        return std::tolower(static_cast<unsigned char>(a)) ==
               std::tolower(static_cast<unsigned char>(b));
    };

    for (const auto& opt : options_) {
        if (opt.size() != move.size()) continue;
        bool same = true;
        for (std::size_t i = 0; i < opt.size(); ++i) {
            if (!ieq(opt[i], move[i])) {
                same = false;
                break;
            }
        }
        if (same) {
            canonicalMove = opt;
            break;
        }
    }

    it->second.choice = canonicalMove;

    {
        ValueList& playersList = gameState["players"];
        for (auto& wrapper : playersList) {
            ValueTypeWrapper& obj = wrapper.get();
            ValueTypeWrapper tmp;
            if (tryField(obj, "name", tmp)) {
                std::string n;
                if (tryGetString(tmp, n) && n == name) {
                    obj["weapon"] = ValueTypeWrapper{canonicalMove};
                    break;
                }
            }
        }
    }
    {
        auto& perP  = gameState.getPerPlayer();
        auto& pmap  = GameState::getOrCreateMap(perP);
        ValueTypeWrapper& playerObj = pmap[name].get();
        if (!boost::variant2::holds_alternative<Map>(playerObj.value)) {
            playerObj.value = Map{};
        }
        auto& playerMap = boost::variant2::get<Map>(playerObj.value);
        playerMap["weapon"] = ValueTypeWrapper{canonicalMove};
    }

    out.privateLines[name].push_back("You selected " + canonicalMove);

    bool allChosen = true;
    for (const auto& kv : players_) {
        if (!kv.second.choice.has_value()) {
            allChosen = false;
            break;
        }
    }
    if (!allChosen) {
        return;
    }

    executeRules(gameRules, out);
    updateScoresFromWinners();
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
}



void GameEngine::clearChoices() {
    {
        ValueList& playersList = gameState["players"];
        for (auto& wrapper : playersList) {
            ValueTypeWrapper& obj = wrapper.get();
            if (auto mapPtr = boost::variant2::get_if<Map>(&obj.value)) {
                mapPtr->erase("weapon");
            }
        }
    }

    {
        auto& perP = gameState.getPerPlayer();
        auto* mapPtr = boost::variant2::get_if<Map>(&perP.value);
        if (mapPtr) {
            for (auto& [name, valWrap] : *mapPtr) {
                if (auto objMap = boost::variant2::get_if<Map>(&valWrap.get().value)) {
                    objMap->erase("weapon");
                }
            }
        }
    }

    for (auto& [name, player] : players_) {
        player.choice.reset();
    }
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

void GameEngine::updateScoresFromWinners() {
    try {
        ValueTypeWrapper& vars = gameState.getVariables();
        auto* varsMap = boost::variant2::get_if<Map>(&vars.value);
        if (!varsMap) return;

        auto it = varsMap->find("winners");
        if (it == varsMap->end()) return;

        ValueTypeWrapper& winnersVal = it->second.get();
        auto* winnersList = boost::variant2::get_if<List>(&winnersVal.value);
        if (!winnersList) return;

        int numWinners = winnersList->size();
        int numPlayers = players_.size();

        if (numWinners == 0 || numWinners == numPlayers) {
            return;
        }

        for (auto& wwrap : *winnersList) {
            ValueTypeWrapper& pobj = wwrap.get();
            ValueTypeWrapper nameV;
            std::string nm;

            if (GameEngine::tryField(pobj, "name", nameV) &&
                GameEngine::tryGetString(nameV, nm)) {
                auto pit = players_.find(nm);
                if (pit != players_.end()) {
                    pit->second.wins += 1;
                }
            }
        }
    } catch (...) {
    }
}
