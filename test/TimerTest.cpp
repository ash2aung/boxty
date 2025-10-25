#include <gtest/gtest.h>
#include <optional>
#include <deque>
#include <thread>
#include "Timer.h"

using namespace std::chrono_literals;

class TimerTest : public ::testing::Test {
protected:
    std::optional<bool> namedVar;
    void SetUp() override {
        namedVar = false;
    }
};

// AtMost //
TEST_F(TimerTest, AtMostCompletesEarly) {
    int counter = 0;

    std::deque<Timer::Statement> statementList = {
        [&] { counter++; },
        [&] { counter++; }
    };

    Timer timer(500ms, TimerMode::AtMost, namedVar, statementList);
    timer.start();

    // Queue should be empty after these calls
    timer.update();
    timer.update();

    EXPECT_EQ(counter, 2);
    EXPECT_TRUE(timer.hasExecuted());
    EXPECT_FALSE(timer.isRunning());
    EXPECT_TRUE(namedVar.has_value());
    EXPECT_TRUE(namedVar.value());
}

TEST_F(TimerTest, AtMostStopsOnTimeout) {
    int counter = 0;

    std::deque<Timer::Statement> statementList = {
        [&] { counter++; },
        [&] { counter++; },
        [&] { counter++; }
    };

    Timer timer(100ms, TimerMode::AtMost, namedVar, statementList);
    timer.start();

    // Run long enough to expire
    std::this_thread::sleep_for(500ms);
    timer.update();

    // Only first Statement should have executed
    EXPECT_LE(counter, 2);
    EXPECT_FALSE(timer.isRunning());
    EXPECT_TRUE(namedVar.value());
}

// Exactly //
TEST_F(TimerTest, ExactlyWaitsUntilDurationEnds) {
    int counter = 0;

    std::deque<Timer::Statement> statementList = {
        [&] { counter++; }
    };

    Timer timer(100ms, TimerMode::Exactly, namedVar, statementList);
    timer.start();

    timer.update();
    EXPECT_EQ(counter, 1);
    // Finished executing but waiting for timer to expire
    EXPECT_TRUE(timer.hasExecuted());
    EXPECT_TRUE(timer.isRunning());

    // Wait until timer expires
    std::this_thread::sleep_for(500ms);
    timer.update();

    EXPECT_FALSE(timer.isRunning());
    EXPECT_TRUE(namedVar.value());
    EXPECT_TRUE(timer.hasExecuted());
}

// NamedVar //
TEST_F(TimerTest, NamedVarUpdatesCorrectly) {
    int count = 0;

    std::deque<Timer::Statement> statementList = {
        [&] { count++; }
    };

    Timer timer(100ms, TimerMode::AtMost, namedVar, statementList);
    timer.start();

    // Should be false when timer starts and true when it expires
    EXPECT_FALSE(namedVar.value());

    std::this_thread::sleep_for(500ms);
    timer.update();

    EXPECT_TRUE(namedVar.value());
}

// Update //
TEST_F(TimerTest, UpdateDoesNothingWhenStopped) {
    int calls = 0;

    std::deque<Timer::Statement> statementList = {
        [&] { calls++; }
    };

    Timer timer(100ms, TimerMode::AtMost, namedVar, statementList);
    timer.start();

    timer.update();

    EXPECT_EQ(calls, 1);
    EXPECT_FALSE(timer.isRunning());

    // Should not execute another statement
    timer.update(); 
    EXPECT_EQ(calls, 1);
}
