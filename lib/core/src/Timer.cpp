#include "Timer.h"
#include <iostream>
#include <spdlog/spdlog.h>

Timer::Timer(
    Duration duration,
    std::deque<Statement> statementList,
    std::optional<bool>& namedVar,
    std::optional<TimerMode> mode
)
    : statementList(std::move(statementList)),
      namedVar(namedVar),
      mode(mode.value_or(TimerMode::AtMost)),
      startTime(),
      duration(duration),
      running(false),
      executed(false)
{
    if (duration.count() <= 0)
        throw std::invalid_argument("Timer duration must be positive");
    if (mode.has_value()) {
        if (!TimerModeHelper::isValid(*mode)) {
            spdlog::warn("Invalid TimerMode value provided.");
            this->mode = TimerMode::AtMost; // fallback
        } else {
            this->mode = *mode;
        }
    } else {
        // Default to AtMost if mode wasn't provided
        this->mode = TimerMode::AtMost;
    }

    if (!TimerModeHelper::isValid(mode.value())){
            throw std::invalid_argument("Unsupported timer mode");
    }
}

bool Timer::start() {
    if (running){
        return false;
    }

    running = true;
    executed = false;
    startTime = Clock::now();

    if (namedVar.has_value()) {
        namedVar = false;
    }

    std::cout << "[Timer] Started for " << duration
              << " in " << TimerModeHelper::toString(mode.value()) << " mode\n";

    return true;
}

void Timer::update() {
    if (!running)
        return;

    auto now = Clock::now();
    auto elapsed = std::chrono::duration_cast<Duration>(now - startTime);

    switch (mode.value()) {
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
            if (elapsed >= duration) {
                running = false;
                if (namedVar.has_value()) {
                    namedVar = true;
                }
                std::cout << "[Timer] (Exactly) finished after "
                          << duration << "\n";
            }

            if (!statementList.empty()) {
                statementList.front()();
                statementList.pop_front();
            } 

            if (statementList.empty()) {
                executed = true;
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
