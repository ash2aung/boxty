#pragma once

#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "GameEngine.h"
#include "Server.h"

// What somebody does in a session. The owner creates and controls the game on the main screen
// without being a player. They can join their own game as well if they want to play.
enum class SeatRole { MainScreen, Player, Audience };

struct Seat {
    std::string name;
    SeatRole role = SeatRole::Player;
    bool isOwner = false;
    std::optional<networking::Connection> connection; // empty while they are reconnecting
    std::string token;                                // proves who they are when they reconnect
    TimePoint awaySince{};
    std::deque<std::string> recent;                   // what a web client shows again after reconnecting

    bool seesMainScreen() const { return isOwner || role == SeatRole::Audience; }
};

// What the owner picks when they create a game
struct SessionOptions {
    std::string gameFile;
    std::shared_ptr<const GameSpecification> spec;
    int maxPlayers = 0;
    bool isPublic = true;
    GameEngine::Settings settings;
};

// One room, found by its invite code. It holds the people and the game they are playing.
class GameSession {
public:
    using Connection = networking::Connection;
    enum class State { Waiting, Playing, Over };

    GameSession(std::string code, SessionOptions options)
        : code_(std::move(code)), options_(std::move(options)) {}

    const std::string& code() const { return code_; }
    const SessionOptions& options() const { return options_; }
    const GameSpecification& spec() const { return *options_.spec; }
    State state() const;
    GameEngine* engine() { return engine_.get(); }

    std::vector<Seat>& seats() { return seats_; }
    const std::vector<Seat>& seats() const { return seats_; }
    Seat* find(Connection c);
    Seat* find(const std::string& name);
    Seat* owner();
    int count(SeatRole role) const;

    // These return what went wrong, or nothing when it worked
    std::optional<std::string> whyCantJoin(SeatRole role) const;
    std::optional<std::string> start(TimePoint now);

    Seat& add(Seat seat);
    // Gives the owner a second role, so they can play their own game
    void setRole(Seat& seat, SeatRole role);
    // Returns true when the game had to stop, because too few players are left
    bool remove(const std::string& name);
    // Ends the current game, so a new one can start with the same people and settings
    void reset() { engine_.reset(); }

private:
    std::string code_;
    SessionOptions options_;
    std::vector<Seat> seats_;
    std::unique_ptr<GameEngine> engine_; // empty until the owner starts the game
};
