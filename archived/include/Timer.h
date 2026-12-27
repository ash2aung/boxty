#pragma once
#include <chrono>
#include <deque>
#include <functional>
#include <optional>
#include <string>
#include <iostream>
#include <stdexcept>

/*
The different modes a timer can have

AtMost:
    - Runs the timer for, at most, a number of seconds
    - Timer stops early if statement list finishes before timer ends
    - Timer stops once given amount of time has passed, even if statement list has not finished executing

Exactly:
    - Runs the timer for a number of seconds exactly
    - Even if statement list finishes before timer ends, 
      timer pads the time until duration has passed
*/
enum class TimerMode {
    AtMost,
    Exactly
};

struct TimerModeHelper {
    static bool isValid(TimerMode mode) noexcept {
        switch (mode) {
            case TimerMode::AtMost:
            case TimerMode::Exactly:
                return true;
            default:
                return false;
        }
    }

    static const char* toString(TimerMode mode) noexcept {
        switch (mode) {
            case TimerMode::AtMost: return "AtMost";
            case TimerMode::Exactly: return "Exactly";
            default: return "Unknown";
        }
    }
};

class Timer {
public:
    using Clock = std::chrono::steady_clock;
    using Duration = std::chrono::seconds;
    using Statement = std::function<void()>;    

    Timer() = default;

    /*
    Parameters:
        - duration: how many seconds the timer runs for
        - mode: the timer can have two modes: 'at most' or 'exactly'
        - namedVar: optional argument for a variable that's false before the timer expires and set to true after
        - statementList: list of statements that are to be executed while the timer runs
    */
    Timer(
        Duration duration,
        std::deque<Statement> statementList,
        std::optional<bool>& namedVar,
        std::optional<TimerMode> mode = std::nullopt
    );

    // Start timer
    bool start();

    // Update method that would ideally be called by GameEngine's tick loop
    void update();

    // Is the timer still running
    bool isRunning() const noexcept;

    // Have the list of statements been executed
    bool hasExecuted() const noexcept;

    // Accessors
    std::optional<TimerMode> getMode() const noexcept;

private:
    std::deque<Statement> statementList;
    std::optional<bool>& namedVar;
    std::optional<TimerMode> mode;
    Clock::time_point startTime;
    Duration duration;
    bool running;
    bool executed;
};