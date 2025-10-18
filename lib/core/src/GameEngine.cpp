#include "GameEngine.h"
#include "../../adapters/include/NetworkSessionAdapter.h"  

namespace game {

  // ---- SpecRulebook defaults (stubbed; map these to our actual spec) ----
  std::string SpecRulebook::name() const               { return "Game"; }                 // TODO
  std::pair<int,int> SpecRulebook::playerRange() const { return {2,4}; }                  // TODO
  std::pair<int,int> SpecRulebook::roundsRange() const { return {1,10}; }                 // TODO
  std::vector<std::string> SpecRulebook::legalChoices() const {
    return {"rock","paper","scissors"};                                                    // TODO
  }

  Resolution SpecRulebook::resolve(const std::unordered_map<std::string,std::string>& choices,
                                   GameState& /*state*/) {
    auto beats = [](const std::string& a, const std::string& b){
      if (a==b) return 0;
      if ((a=="rock"&&b=="scissors")||(a=="paper"&&b=="rock")||(a=="scissors"&&b=="paper")) return 1;
      return -1;
    };
    Resolution out;
    for (const auto& [pa, ca] : choices) {
      for (const auto& [pb, cb] : choices) {
        if (pa==pb) continue;
        if (beats(ca,cb) > 0) out.scoreDelta[pa] += 1;
      }
    }
    std::ostringstream oss;
    oss << "Round results:\n";
    for (const auto& [p, c] : choices) {
      oss << " - " << p << " chose " << c << "\n";
    }
    out.summary = oss.str();
    return out;
  }

  // ---- GameEngine ----
  GameEngine::GameEngine(std::shared_ptr<ISessionAdapter> session,
                         std::unique_ptr<IRulebook> rules)
    : session_(std::move(session)),
      rules_(std::move(rules)),
      state_(rules_ ? rules_->name() : std::string{"Game"})
  {
    // Seed public vars for UI
    state_.setVariable("round",      VariableValue{0});
    state_.setVariable("phase",      VariableValue{std::string("Lobby")});

    if (session_) {
      session_->onInput([this](const std::string& from, const std::string& text){
        this->onPlayerInput(from, text);
      });
    }
  }

  bool GameEngine::start() {
    std::scoped_lock lk(mtx_);
    if (running_ || !session_ || !rules_) return false;

    const auto players = session_->players();
    const auto pr = rules_->playerRange();
    if (players.size() < static_cast<size_t>(pr.first) ||
        players.size() > static_cast<size_t>(pr.second)) {
      std::ostringstream oss;
      oss << "[ERROR] Player count " << players.size()
          << " outside allowed range [" << pr.first << ", " << pr.second << "].";
      announce(oss.str());
      return false;
    }

    running_ = true;
    state_.setVariable("round", VariableValue{1});
    for (const auto& p : players) setScore(p, 0);

    setPhase(Phase::RoundSetup);
    enterRoundSetup();
    return true;
  }

  void GameEngine::stop() {
    std::scoped_lock lk(mtx_);
    if (!running_) return;
    running_ = false;
    choiceOf_.clear();
    setPhase(Phase::Finished);
    announce("[SYSTEM] Game stopped.");
  }

  int GameEngine::currentRound() const {
    if (auto v = state_.getVariable("round")) {
      if (auto p = std::get_if<int>(&v->data)) return *p;
    }
    return 0;
  }

  int GameEngine::maxRounds() const {
    auto rr = rules_->roundsRange();
    return std::max(rr.first, rr.second);
  }

  void GameEngine::setMaxRounds(int n) {
    auto rr = rules_->roundsRange();
    if (n < rr.first) n = rr.first;
    state_.setVariable("rounds.max", VariableValue{n});
  }

  void GameEngine::setPhase(Phase p) {
    phase_ = p;
    switch (p) {
      case Phase::Lobby:      state_.setVariable("phase", VariableValue{std::string("Lobby")}); break;
      case Phase::RoundSetup: state_.setVariable("phase", VariableValue{std::string("RoundSetup")}); break;
      case Phase::Collecting: state_.setVariable("phase", VariableValue{std::string("Collecting")}); break;
      case Phase::Resolving:  state_.setVariable("phase", VariableValue{std::string("Resolving")}); break;
      case Phase::PostRound:  state_.setVariable("phase", VariableValue{std::string("PostRound")}); break;
      case Phase::Finished:   state_.setVariable("phase", VariableValue{std::string("Finished")}); break;
    }
  }

  void GameEngine::enterRoundSetup() {
    if (!running_) return;
    choiceOf_.clear();
    std::ostringstream oss;
    oss << "[" << state_.name() << "] Round " << currentRound() << "/" << maxRounds();
    announce(oss.str());
    setPhase(Phase::Collecting);
    enterCollecting();
  }

  void GameEngine::enterCollecting() {
    if (!running_) return;
    std::ostringstream prompt;
    const auto opts = rules_->legalChoices();
    prompt << "Your move? (";
    for (size_t i = 0; i < opts.size(); ++i) {
      prompt << opts[i] << (i + 1 < opts.size() ? "/" : "");
    }
    prompt << ") — or type /stop";
    promptAll(prompt.str());
  }

  void GameEngine::enterResolving() {
    if (!running_) return;
    auto res = rules_->resolve(choiceOf_, state_);
    if (!res.summary.empty()) announce(res.summary);
    for (const auto& [p, delta] : res.scoreDelta) incScore(p, delta);
    setPhase(Phase::PostRound);
    enterPostRound();
  }

  void GameEngine::enterPostRound() {
    if (!running_) return;

    std::vector<std::pair<std::string,int>> board;
    for (const auto& p : session_->players()) board.emplace_back(p, getScore(p));
    std::sort(board.begin(), board.end(), [](auto& a, auto& b){ return a.second > b.second; });

    std::ostringstream oss;
    oss << "Scores after round " << currentRound() << ":\n";
    for (auto& [p, s] : board) {
      oss << " - " << p << ": " << s << "\n";
    }
    announce(oss.str());

    const int r = currentRound();
    const int mx = maxRounds();
    if (r >= mx) {
      setPhase(Phase::Finished);
      enterFinished();
      stop();
      return;
    }
    state_.setVariable("round", VariableValue{r + 1});
    setPhase(Phase::RoundSetup);
    enterRoundSetup();
  }

  void GameEngine::enterFinished() {
    if (!session_) return;

    std::vector<std::pair<std::string,int>> board;
    for (const auto& p : session_->players()) board.emplace_back(p, getScore(p));
    std::sort(board.begin(), board.end(), [](auto& a, auto& b){ return a.second > b.second; });

    std::ostringstream fin;
    fin << "Final scores:\n";
    for (auto& [p, s] : board) {
      fin << " - " << p << ": " << s << "\n";
    }
    announce(fin.str());
  }

  bool GameEngine::handleSlash(const std::string& from, const std::string& raw) {
    if (raw.empty() || raw.front() != '/') return false;
    if (raw == "/stop")  { stop();  return true; }
    if (raw == "/start") { start(); return true; }
    whisper(from, "Unknown command. Try /start or /stop.");
    return true;
  }

  void GameEngine::onPlayerInput(const std::string& from, const std::string& text) {
    if (handleSlash(from, text)) return;
    std::scoped_lock lk(mtx_);
    if (!running_) {
      whisper(from, "Game is not running. Type /start.");
      return;
    }

    std::string t; t.reserve(text.size());
    for (char c : text) t.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));

    if (phase_ == Phase::Collecting) {
      const auto opts = rules_->legalChoices();
      bool ok = std::find(opts.begin(), opts.end(), t) != opts.end();
      if (ok) { recordChoice(from, t); maybeResolve(); }
      else    { whisper(from, "Please send a legal choice (or /stop)."); }
      return;
    }
    whisper(from, "Please wait for the prompt or type /start.");
  }

  void GameEngine::recordChoice(const std::string& from, const std::string& choice) {
    choiceOf_[from] = choice;
    std::ostringstream oss;
    oss << "Got it: " << choice;
    whisper(from, oss.str());
  }

  void GameEngine::maybeResolve() {
    if (!session_) return;
    if (choiceOf_.size() < session_->players().size()) return;
    setPhase(Phase::Resolving);
    enterResolving();
  }

  void GameEngine::announce(const std::string& text) {
    if (session_) session_->messageAll(text);
  }

  void GameEngine::whisper(const std::string& to, const std::string& text) {
    if (session_) session_->messageTo(to, text);
  }

  void GameEngine::promptAll(const std::string& prompt) {
    if (!session_) return;
    InputRequest req{prompt, session_->players()};
    session_->requestInput(req);
  }

  int GameEngine::getScore(const std::string& player) const {
    const auto key = std::string("score/") + player;
    if (auto v = state_.getVariable(key)) {
      if (auto p = std::get_if<int>(&v->data)) return *p;
    }
    return 0;
  }

  void GameEngine::setScore(const std::string& player, int v) {
    state_.setVariable(std::string("score/") + player, VariableValue{v});
  }

  void GameEngine::incScore(const std::string& player, int by) {
    setScore(player, getScore(player) + by);
  }

} 
