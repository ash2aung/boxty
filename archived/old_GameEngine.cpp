#include "GameEngine.h"
#include <algorithm>
#include <sstream>
#include <thread>

EngineStateSnapshot& GameEngine::state() { 
    return state_; 
}
std::string GameEngine::join(const std::vector<std::string> &v, const char *sep) {
    std::ostringstream oss;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i)
            oss << sep;
        oss << v[i];
    }
    return oss.str();
}

std::string GameEngine::fmt(const std::string &tpl,
                            const std::unordered_map<std::string, std::string> &kv) {
    std::string out = tpl;
    for (const auto &[k, v] : kv) {
        const std::string needle = "{" + k + "}";
        if (auto pos = out.find(needle); pos != std::string::npos) {
             out.replace(pos, needle.size(), v);
        }
    }
    return out;
}

// *********** ctor / load / instantiate ***********
GameEngine::GameEngine(std::shared_ptr<ISessionAdapter> session)
    : session_(std::move(session)) {}

void GameEngine::loadSpec(const GameSpec &spec) {
    std::scoped_lock lk(mtx_);
    spec_ = spec;
    state_.variables = spec.variablesTemplate;
    int lo = std::max(1, spec.configuration.rounds.rangeMin);
    int hi = std::max(lo, spec.configuration.rounds.rangeMax);
    state_.roundCount = hi;
    state_.roundIndex = 0;
}

void GameEngine::instantiate() {
    std::scoped_lock lk(mtx_);
    auto roster = session_->players();
    if ((int)roster.size() < spec_.configuration.playerRange.first ||
        (int)roster.size() > spec_.configuration.playerRange.second) {
        throw std::runtime_error("Player count out of configured range");
    }
    state_.players = roster;
    state_.perPlayer.clear();
    for (const auto &p : roster) {
        state_.perPlayer.emplace(p, spec_.perPlayerTemplate);
    }
    instantiated_ = true;
}

// *********** Domain Specific Language helpers ***********
void GameEngine::discardWinners() {
    state_.variables.winners.clear();
}

void GameEngine::messageAll(const std::string &text) {
    session_->messageAll(text);
}

void GameEngine::message(const std::string &player, const std::string &text) {
    session_->messageTo(player, text);
}

void GameEngine::messageGroup(const std::string &group, const std::string &text) {
    for (const auto &p : state_.playersGroup) {
        if (p.second.displayName == group) {
            session_->messageTo(p.second.displayName, text);
        }
    }
}

void GameEngine::messageAllTest(const std::string &text) {
    messageAll(text);
}

void GameEngine::messageTest(const std::string &player, const std::string &text) {
    message(player, text);
}

void GameEngine::messageGroupTest(const std::string &group, const std::string &text) {
    messageGroup(group, text);
}

void GameEngine::promptAllForChoice(const std::vector<std::string> &choices, int timeoutSeconds) {
    // fanout input requests
    for (const auto &player : state_.players) {
        session_->requestInput(InputRequest{
            .prompt = fmt("{player.name}, choose your weapon!", {{"player.name", player}}),
            .choices = choices,
            .target = player,
            .timeoutSeconds = timeoutSeconds});
    }
    // simple wait window 
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(timeoutSeconds);
    while (std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

std::unordered_map<std::string, std::string> GameEngine::collectLastMoves() const {
    std::unordered_map<std::string, std::string> moves;
    for (const auto &p : state_.players) {
        if (auto m = session_->readLatestInput(p)) {
             moves[p] = *m;
        }
    }
    return moves;
}

void GameEngine::computeWinnersFromWeapons() {
    /* Implements:
     for weapon in weapons {
       match !players.elements.weapon.contains(weapon.name) {
         true => extend winners with players.elements.collect(player, player.weapon = weapon.beats)
       }
    }*/
    const auto moves = collectLastMoves();

    for (const auto &w : spec_.constants.weapons) {
        bool anyPickedThisWeapon = false;
        for (const auto &kv : moves) {
            if (kv.second == w.name) {
                anyPickedThisWeapon = true;
                break;
            }
        }
        if (!anyPickedThisWeapon) {
            for (const auto &kv : moves) {
                if (kv.second == w.beats) {
                    state_.variables.winners.push_back(kv.first);
                }
            }
        }
    }
}

void GameEngine::tallyOrTie() {
    const size_t W = state_.variables.winners.size();
    if (W == 0 || W == state_.players.size()) {
        messageAll("Tie game!");
    }
    else {
        messageAll("Winners: " + join(state_.variables.winners));
        for (const auto &name : state_.variables.winners) {
            state_.perPlayer[name].wins += 1;
        }
    }
}

// *********** round execution ***********
StepResult GameEngine::runOneRound() {
    std::scoped_lock lk(mtx_);

    if (!instantiated_) {
           instantiate();

    }
    StepResult out {
        state_, {}
    };

    if (state_.roundIndex >= state_.roundCount) {
        // already finished; emit final_scores
        out.events.push_back({"final_scores", {}});
        return out;
    }

    // discard winners
    discardWinners();

    // announce round
    messageAll(fmt("Round {round}. Choose your weapon!",
                   {{"round", std::to_string(state_.roundIndex + 1)}}));
    out.events.push_back({"round_start", {{"round", std::to_string(state_.roundIndex + 1)}}});

    // input phase
    std::vector<std::string> names;
    names.reserve(spec_.constants.weapons.size());
    for (const auto &w : spec_.constants.weapons) {
                names.push_back(w.name);
    }
    promptAllForChoice(names, 10);

    // compute winners
    computeWinnersFromWeapons();
    tallyOrTie();

    out.events.push_back({"round_end", {{"winners_count", std::to_string(state_.variables.winners.size())}}});

    // advance
    state_.roundIndex++;

    // are they final scores?
    if (state_.roundIndex >= state_.roundCount) {
        out.events.push_back({"final_scores", {}});
        // also dumps a compact score table to the room
        std::ostringstream s;
        bool first = true;
        for (const auto &p : state_.players) {
            if (!first)
                s << " | ";
            first = false;
            s << p << ":" << state_.perPlayer[p].wins;
        }
        messageAll(s.str());
    }
    out.state = state_;
    return out;
}

void GameEngine::runToCompletion(std::function<void(const StepResult &)> onTick) {
    if (!session_->start()) {
        throw std::runtime_error("Session start failed");
    }        

    while (true) {
        auto res = runOneRound();
        if (onTick) {
            onTick(res);
        }

        if (state_.roundIndex >= state_.roundCount) {
            break;
        }
    }
    session_->stop();
}

void GameEngine::updateState(const EngineStateSnapshot& newState) {
    state_ = newState;
}

void GameEngine::concatenateState(const EngineStateSnapshot& newState) {
    // Merge players
    for (const auto& player : newState.players) {
        if (std::find(state_.players.begin(), state_.players.end(), player) == state_.players.end()) {
            state_.players.push_back(player);
        }
    }

    // Merge perPlayer states
    for (const auto& [playerName, playerState] : newState.perPlayer) {
        state_.perPlayer[playerName] = playerState;
    }

    // Merge playersGroup
    for (const auto& [connection, player] : newState.playersGroup) {
        state_.playersGroup[connection] = player;
    }

    // Update round information
    state_.roundIndex = newState.roundIndex;
    state_.roundCount = newState.roundCount;
}