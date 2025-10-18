#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <optional>

#include <algorithm>
#include <cctype>
#include <mutex>
#include <sstream>
#include <utility>

#include "GameState.h"
#include "GameSpecification.h"  // spec model (used via IRulebook adapter)

// NOTE: PLEASE Do NOT include NetworkSessionAdapter.h from this header.
// Keep core decoupled; GameEngine.cpp will include the adapter interface.

namespace game {

  class ISessionAdapter; // provided by adapters (by NetworkSessionAdapter.h)

  // Minimal input request contract used by adapters
  struct InputRequest {
    std::string prompt;
    std::vector<std::string> audience; // empty => broadcast
  };

  struct Resolution {
    std::unordered_map<std::string, int> scoreDelta;
    std::string summary;
  };

  class IRulebook {
  public:
    virtual ~IRulebook() = default;
    virtual std::string name() const = 0;
    virtual std::pair<int,int> playerRange() const = 0;
    virtual std::pair<int,int> roundsRange() const = 0;
    virtual std::vector<std::string> legalChoices() const = 0;
    virtual Resolution resolve(const std::unordered_map<std::string,std::string>& choices,
                               GameState& state) = 0;
  };

  class SpecRulebook final : public IRulebook {
  public:
    explicit SpecRulebook(const GameSpecification& spec) : spec_(spec) {}
    std::string name() const override;
    std::pair<int,int> playerRange() const override;
    std::pair<int,int> roundsRange() const override;
    std::vector<std::string> legalChoices() const override;
    Resolution resolve(const std::unordered_map<std::string,std::string>& choices,
                       GameState& state) override;
  private:
    const GameSpecification& spec_;
  };

  class GameEngine {
  public:
    enum class Phase { Lobby, RoundSetup, Collecting, Resolving, PostRound, Finished };

    GameEngine(std::shared_ptr<ISessionAdapter> session,
               std::unique_ptr<IRulebook> rules);

    bool start();
    void stop();

    void onPlayerInput(const std::string& from, const std::string& text);

    GameState& state() noexcept { return state_; }
    const GameState& state() const noexcept { return state_; }
    Phase phase() const noexcept { return phase_; }

    int  currentRound() const;
    int  maxRounds() const;
    void setMaxRounds(int n);

  private:
    void setPhase(Phase p);
    void enterRoundSetup();
    void enterCollecting();
    void enterResolving();
    void enterPostRound();
    void enterFinished();

    bool handleSlash(const std::string& from, const std::string& raw);
    void recordChoice(const std::string& from, const std::string& choice);
    void maybeResolve();
    void announce(const std::string& text);
    void whisper(const std::string& to, const std::string& text);
    void promptAll(const std::string& prompt);

    int  getScore(const std::string& player) const;
    void setScore(const std::string& player, int v);
    void incScore(const std::string& player, int by = 1);

  private:
    std::shared_ptr<ISessionAdapter> session_;
    std::unique_ptr<IRulebook> rules_;
    GameState state_;
    Phase phase_{Phase::Lobby};
    bool running_{false};
    std::unordered_map<std::string, std::string> choiceOf_;
    mutable std::mutex mtx_;
  };

}
