#include <gtest/gtest.h>
#include <optional>
#include <deque>
#include <thread>
#include "Timer.h"

using namespace std::chrono_literals;

class TimerTest : public ::testing::Test {
protected:
    std::optional<bool> namedVar;
    int calls;
    void SetUp() override {
        namedVar = false;
        calls = 0;
    }
};

// AtMost //
TEST_F(TimerTest, AtMostCompletesEarly) {
    std::deque<Timer::Statement> statementList = {
        [&] { calls++; },
        [&] { calls++; }
    };

    Timer timer(1s, statementList, namedVar, TimerMode::AtMost);
    timer.start();

    // Queue should be empty after these calls
    timer.update();
    timer.update();

    EXPECT_EQ(calls, 2);
    EXPECT_TRUE(timer.hasExecuted());
    EXPECT_FALSE(timer.isRunning());
    EXPECT_TRUE(namedVar.has_value());
    EXPECT_TRUE(namedVar.value());
}

TEST_F(TimerTest, AtMostStopsOnTimeout) {
    std::deque<Timer::Statement> statementList = {
        [&] { calls++; },
        [&] { calls++; },
        [&] { calls++; }
    };

    Timer timer(1s, statementList, namedVar, TimerMode::AtMost);
    timer.start();

    // Run long enough to expire
    std::this_thread::sleep_for(1s);
    timer.update();

    // Only first Statement should have executed
    EXPECT_LE(calls, 2);
    EXPECT_FALSE(timer.isRunning());
    EXPECT_TRUE(namedVar.value());
}

TEST_F(TimerTest, ModeDefaultsToAtMostWhenNotProvided) {
    std::deque<Timer::Statement> statementList = {
        [&] { calls++; }
    };

    Timer timer(1s, statementList, namedVar);
   
    EXPECT_EQ(timer.getMode(), TimerMode::AtMost);
}

TEST_F(TimerTest, ModeDefaultsToAtMostWhenModeIsInvalid) {
    std::deque<Timer::Statement> statementList = {
        [&] { calls++; }
    };
    
    TimerMode invalidMode = static_cast<TimerMode>(999);

    Timer timer(1s, statementList, namedVar, invalidMode);
   
    EXPECT_EQ(timer.getMode(), TimerMode::AtMost);
}

// Exactly //
TEST_F(TimerTest, ExactlyWaitsUntilDurationEnds) {
    std::deque<Timer::Statement> statementList = {
        [&] { calls++; }
    };

    Timer timer(1s, statementList, namedVar, TimerMode::Exactly);
    timer.start();

    timer.update();
    EXPECT_EQ(calls, 1);
    // Finished executing but waiting for timer to expire
    EXPECT_TRUE(timer.hasExecuted());
    EXPECT_TRUE(timer.isRunning());

    // Wait until timer expires
    std::this_thread::sleep_for(1s);
    timer.update();

    EXPECT_FALSE(timer.isRunning());
    EXPECT_TRUE(namedVar.value());
    EXPECT_TRUE(timer.hasExecuted());
}

// NamedVar //
TEST_F(TimerTest, NamedVarUpdatesCorrectly) {
    std::deque<Timer::Statement> statementList = {
        [&] { calls++; }
    };

    Timer timer(1s, statementList, namedVar, TimerMode::AtMost);
    timer.start();

    // Should be false when timer starts and true when it expires
    EXPECT_FALSE(namedVar.value());

    std::this_thread::sleep_for(1s);
    timer.update();

    EXPECT_TRUE(namedVar.value());
}

// Update //
TEST_F(TimerTest, UpdateDoesNothingWhenStopped) {
    int calls = 0;

    std::deque<Timer::Statement> statementList = {
        [&] { calls++; }
    };

    Timer timer(1s, statementList, namedVar, TimerMode::AtMost);
    timer.start();

    timer.update();

    EXPECT_EQ(calls, 1);
    EXPECT_FALSE(timer.isRunning());

    // Should not execute another statement
    timer.update(); 
    EXPECT_EQ(calls, 1);
}

// Misc
TEST_F(TimerTest, ThrowOnNegativeDuration) {
    std::deque<Timer::Statement> statementList = {
        [&] { calls++; }
    };

    EXPECT_THROW (
        Timer(-1s, statementList, namedVar, TimerMode::AtMost),
        std::invalid_argument
    );
}