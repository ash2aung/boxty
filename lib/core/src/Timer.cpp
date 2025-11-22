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
        
    if (!TimerModeHelper::isValid(this->mode.value())) {
        spdlog::warn("Invalid TimerMode value. Falling back to AtMost");
        this->mode = TimerMode::AtMost;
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

    spdlog::info (
        "[Timer] Started for {} seconds in {} mode",
        duration.count(),
        TimerModeHelper::toString(mode.value()));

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
                spdlog::info (
                    "[Timer] (AtMost) Expired after {} seconds",
                    duration.count());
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
                spdlog::info (
                    "[Timer] (AtMost) Completed early after {} seconds",
                    elapsed.count());
            }
            break;
        }

        case TimerMode::Exactly: {
            if (elapsed >= duration) {
                running = false;
                if (namedVar.has_value()) {
                    namedVar = true;
                }
                spdlog::info (
                    "[Timer] (Exactly) finished after {} seconds",
                    duration.count());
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

std::optional<TimerMode> Timer::getMode() const noexcept {
    return mode.value();
}
