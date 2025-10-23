#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <variant>
#include <optional>
#include <functional>
#include <memory>
#include <chrono>
#include "RoomVisibility.h"
#include <mutex>
#include "../../adapters/include/Server.h"

namespace networking { struct Message; }

/* *********** Session (IO) adapter *********** */

struct InputRequest {
  std::string prompt;
  std::vector<std::string> choices; // empty => free text
  std::string target;               // player id/name
  int timeoutSeconds = 10;
};

class ISessionAdapter {
public:
  virtual ~ISessionAdapter() = default;

  virtual bool start() = 0;
  virtual void stop()  = 0;

  virtual std::vector<std::string> players() const = 0;

  virtual void messageAll(const std::string&) = 0;
  virtual void messageTo(const std::string&, const std::string&) = 0;

  virtual void requestInput(const InputRequest& req) = 0;
  virtual std::optional<std::string> readLatestInput(const std::string&) = 0;
};

/* *********** Domain Specific Language data model *********** */

// Simple JSON-like value 
struct J;
using JMap  = std::unordered_map<std::string, J>;
using JList = std::vector<J>;
using JVal  = std::variant<std::nullptr_t, bool, int, double, std::string, JList, JMap>;
struct J { JVal v{}; };

// configuration.setup.rounds
struct RoundsConfig {
  std::string kind = "integer";
  std::string prompt = "The number of rounds to play";
  int rangeMin = 1;
  int rangeMax = 1;
};

// top-level configuration
struct Configuration {
  std::string name = "";
  std::pair<int,int> playerRange{2,2};
  bool audience = false;
  RoundsConfig rounds;
};

// { name: "...", beats: "..." }
struct Weapon {
std::string name; std::string beats;
};

// constants
struct Constants {
  std::vector<Weapon> weapons;
  JMap extras; 
};

// per-player state
// Temporary mock structure for session player states.
// TODO: Replace with or integrate into User::PlayerState
struct PlayerState1 {
  int wins = 0;
  JMap extras;
};

struct Player {
  // Keeping this field as a string because we don't know the possible groups of all possible games
  std::string groupName;
  std::string displayName;
  PlayerState1 state;
};

// global variables
struct Variables {
  std::vector<std::string> winners; // stores player names
  JMap extras;
};

// Complete specification (must be produced by the parser, "Eashan")
struct GameSpec {
  Configuration configuration;
  Constants     constants;
  Variables     variablesTemplate;
  PlayerState1  perPlayerTemplate;
};

/* *********** Engine state & events *********** */

struct EngineEvent {
  std::string type; // "round_start","round_end","final_scores","message"
  std::unordered_map<std::string,std::string> meta;
};

struct EngineStateSnapshot {
  int roundIndex = 0;                    // 0-based
  int roundCount = 1;                    // total rounds
  std::vector<std::string> players;      // player names/ids
  Variables variables;                   // global vars (winners, etc.)
  std::unordered_map<std::string, PlayerState1> perPlayer; // per-player
  std::unordered_map<networking::Connection, Player, networking::ConnectionHash> playersGroup; // player -> group mapping
};

struct StepResult {
  EngineStateSnapshot state;
  std::vector<EngineEvent> events;
};

/* *********** GameEngine *********** */

class GameEngine {
public:
  explicit GameEngine(std::shared_ptr<ISessionAdapter>);

  void loadSpec(const GameSpec& );
  void instantiate();              
  EngineStateSnapshot& state();
  StepResult runOneRound();         // executes one iteration of the Domain Specific Language rules
  void runToCompletion(std::function<void(const StepResult&)>);
  void updateState(const EngineStateSnapshot& );
  void concatenateState(const EngineStateSnapshot& );

  /* for testing multicast messaging*/
  void messageAllTest(const std::string&);
  void messageTest(const std::string&, const std::string&);
  void messageGroupTest(const std::string&, const std::string&);

  RoomVisibility getRoomVisibility() const;
  void setRoomVisibility(const RoomVisibility &visibility);
private:
  // Domain Specific Language helper functions
  void discardWinners();
  void messageAll(const std::string&);
  void message(const std::string&, const std::string&);
  void messageGroup(const std::string&, const std::string&);
  void promptAllForChoice(const std::vector<std::string>& , int);
  void computeWinnersFromWeapons();
  void tallyOrTie();
  static std::string join(const std::vector<std::string>&, const char* sep = ", ");
  static std::string fmt(const std::string&, const std::unordered_map<std::string,std::string>&);
  std::unordered_map<std::string,std::string> collectLastMoves() const;
  std::shared_ptr<ISessionAdapter> session_;
  GameSpec spec_;
  EngineStateSnapshot state_;
  mutable std::mutex mtx_;
  RoomVisibility visibility_;
  bool instantiated_ = false;
};