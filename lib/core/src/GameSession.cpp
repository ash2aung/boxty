#include "GameSession.h"
#include <algorithm>
#include "GameSpecification.h"

GameSession::State GameSession::state() const {
    if (!engine_) return State::Waiting;
    return engine_->isOver() ? State::Over : State::Playing;
}

Seat* GameSession::find(Connection c) {
    const auto it = std::find_if(seats_.begin(), seats_.end(), [&](const Seat& s) { return s.connection == c; });
    return it == seats_.end() ? nullptr : &*it;
}

Seat* GameSession::find(const std::string& name) {
    const auto it = std::find_if(seats_.begin(), seats_.end(), [&](const Seat& s) { return s.name == name; });
    return it == seats_.end() ? nullptr : &*it;
}

Seat* GameSession::owner() {
    const auto it = std::find_if(seats_.begin(), seats_.end(), [](const Seat& s) { return s.isOwner; });
    return it == seats_.end() ? nullptr : &*it;
}

int GameSession::count(SeatRole role) const {
    return static_cast<int>(std::count_if(seats_.begin(), seats_.end(), [&](const Seat& s) { return s.role == role; }));
}

std::optional<std::string> GameSession::whyCantJoin(SeatRole role) const {
    if (role == SeatRole::Audience) {
        if (!spec().audience) return "This game doesn't allow an audience.";
        return std::nullopt;
    }
    if (state() == State::Playing) return "The game has already started. You can join as a player when it is over.";
    if (count(SeatRole::Player) >= options_.maxPlayers) return "The game is full.";
    return std::nullopt;
}

std::optional<std::string> GameSession::start(TimePoint now) {
    if (state() == State::Playing) return "The game has already started.";
    const int fewest = spec().player_range.first;
    if (count(SeatRole::Player) < fewest) {
        return "Not enough players to start. This game needs at least " + std::to_string(fewest) + ".";
    }
    engine_ = std::make_unique<GameEngine>(options_.spec, options_.settings);
    for (const auto& seat : seats_) {
        if (seat.role == SeatRole::Player) engine_->addPlayer(seat.name);
        if (seat.role == SeatRole::Audience) engine_->addAudience(seat.name);
    }
    engine_->start(now);
    return std::nullopt;
}

Seat& GameSession::add(Seat seat) {
    if (engine_ && seat.role == SeatRole::Audience) engine_->addAudience(seat.name);
    seats_.push_back(std::move(seat));
    return seats_.back();
}

void GameSession::setRole(Seat& seat, SeatRole role) {
    seat.role = role;
    if (engine_ && role == SeatRole::Audience) engine_->addAudience(seat.name);
}

bool GameSession::remove(const std::string& name) {
    if (engine_) engine_->removePerson(name);
    std::erase_if(seats_, [&](const Seat& s) { return s.name == name; });
    if (state() != State::Playing || count(SeatRole::Player) >= spec().player_range.first) return false;
    reset();
    return true;
}
