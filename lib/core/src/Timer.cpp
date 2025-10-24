#include "Timer.h"
#include <iostream>

Timer::Timer(
    Duration duration,
    TimerMode mode,
    std::optional<bool>& namedVar,
    std::deque<Statement> statementList
)
    : statementList(std::move(statementList)),
      namedVar(namedVar),
      mode(mode),
      startTime(),
      duration(duration),
      running(false),
      executed(false)
{
    if (duration.count() <= 0)
        throw std::invalid_argument("Timer duration must be positive");

    if (!TimerModeHelper::isValid(mode)){
            throw std::invalid_argument("Unsupported timer mode");
    }
}

void Timer::start() {
    if (running)
        throw std::runtime_error("Timer already running");

    running = true;
    executed = false;
    startTime = Clock::now();

    if (namedVar.has_value()) {
        namedVar = false;
    }

    std::cout << "[Timer] Started for " << duration
              << " in " << TimerModeHelper::toString(mode) << " mode\n";
}

void Timer::update() {
    if (!running)
        return;

    auto now = Clock::now();
    auto elapsed = std::chrono::duration_cast<Duration>(now - startTime);

    switch (mode) {
        case TimerMode::AtMost: {
            if (elapsed >= duration) {
                running = false;
                if (namedVar.has_value()) {
                    namedVar = true;
                }
                std::cout << "[Timer] (AtMost) Expired after " 
                          << duration << "\n";
                return;
            }

            if (!statementList.empty()) {
                statementList.front()();
                statementList.pop_front();
            } 

            if (statementList.empty()) {
                executed = true;
                running = false;
                if (namedVar.has_value()) {
                    namedVar = true;
                }
                std::cout << "[Timer] (AtMost) Completed early after "
                          << elapsed << "\n";
            }
            break;
        }

        case TimerMode::Exactly: {
            if (!statementList.empty()) {
                statementList.front()();
                statementList.pop_front();
            } 
            if (statementList.empty()) {
                executed = true;
            }

            if (elapsed >= duration) {
                running = false;
                if (namedVar.has_value()) {
                    namedVar = true;
                }
                std::cout << "[Timer] (Exactly) finished after "
                          << duration << "\n";
            }
            break;
        }
    }
}

bool Timer::isRunning() const noexcept { 
    return running; 
}

bool Timer::hasExecuted() const noexcept { 
    return executed; 
}
