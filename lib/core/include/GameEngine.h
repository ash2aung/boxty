#pragma once
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "GameOutput.h"
#include "GameState.h"
#include "RuleVisitor.h"
#include "Task.h"

// Runs one game from its first rule to its last. It knows nothing about connections: people are
// names, what they should see comes out of takeOutput(), and the caller says what time it is.
class GameEngine : private RuleHost {
public:
    using Settings = std::unordered_map<std::string, ValueTypeWrapper>;

    explicit GameEngine(std::shared_ptr<const GameSpecification> spec, const Settings& settings = {});
    ~GameEngine() override;
    GameEngine(const GameEngine&) = delete;
    GameEngine& operator=(const GameEngine&) = delete;

    void addPlayer(const std::string& name);
    void addAudience(const std::string& name);
    void removePerson(const std::string& name);

    void start(TimePoint now);
    // Carries on with every rule that no longer has to wait. Call this often.
    void tick(TimePoint now);
    // Answers a person's oldest open question, or the one with the given id.
    // Returns what was wrong with the answer, or nothing when it was accepted.
    std::optional<std::string> answer(const std::string& name, const std::string& text,
                                      std::optional<int> id = std::nullopt);

    bool hasStarted() const { return started_; }
    bool isOver() const { return over_; }
    // The questions a person still has to answer, with the time that is left
    std::vector<GamePrompt> openPrompts(const std::string& name) const;
    GameOutput takeOutput();
    const GameState& state() const { return state_; }

private:
    struct Question {
        GamePrompt prompt;
        std::optional<TimePoint> until;
        std::optional<std::string> answer;
    };

    TimePoint now() const override { return now_; }
    void show(GameEvent event) override { output_.events.push_back(std::move(event)); }
    bool needsBreak() override;
    int ask(GamePrompt prompt, std::optional<TimePoint> until) override;
    bool isWaiting(int id) const override;
    std::optional<std::string> finish(int id) override;

    Task play();
    std::optional<int> secondsLeft(const Question& question) const;
    Question* findQuestion(int id);
    const Question* findQuestion(int id) const;

    std::shared_ptr<const GameSpecification> spec_;
    GameState state_;
    TimePoint now_{};
    bool started_ = false;
    bool over_ = false;
    int nextId_ = 1;
    int rulesThisTick_ = 0;
    GameClock::time_point tickStarted_; // by the real clock, unlike now_
    std::vector<Question> questions_; // oldest first
    GameOutput output_;
    RuleExecuter executer_;
    Task task_; // last, because it uses everything above
};
