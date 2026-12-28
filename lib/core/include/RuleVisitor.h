#pragma once
#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "ExpressionEval.h"
#include "GameOutput.h"
#include "GameSpecification.h"
#include "ListOps.h"
#include "RuleStructure.hpp"
#include "Task.h"

using GameClock = std::chrono::steady_clock;
using TimePoint = GameClock::time_point;

// What the rules need from the game around them. GameEngine provides it.
class RuleHost {
public:
    virtual ~RuleHost() = default;
    virtual TimePoint now() const = 0;
    virtual void show(GameEvent event) = 0;
    // True when the rules have run long enough, and should let the other games have a turn
    virtual bool needsBreak() = 0;
    // Asks a question and returns its id
    virtual int ask(GamePrompt prompt, std::optional<TimePoint> until) = 0;
    // True while the question has no answer and the person is still in the game
    virtual bool isWaiting(int id) const = 0;
    // Takes the question away, and returns the answer if there was one
    virtual std::optional<std::string> finish(int id) = 0;
};

// Runs rules against a GameState. The rules that finish at once are visited directly. The ones
// that can wait, for a player or a timer, run as Tasks through run().
struct RuleExecuter{
    GameState& context;
    RuleHost* host = nullptr;
    std::shared_ptr<const Scope> scope = nullptr;
    std::optional<TimePoint> deadline = std::nullopt; // set inside a timer that cuts its rules off

    explicit RuleExecuter(GameState& new_context, RuleHost* new_host = nullptr)
        : context(new_context), host(new_host) {}

    // Rules and expressions belong to the GameSpecification, which must outlive the Task.
    Task run(const RuleStructure& rule);
    Task runAll(const Rules& rules);

    void operator()(std::monostate) {}
    void operator()(const Extend& rule);
    void operator()(const Reverse& rule);
    void operator()(const Shuffle& rule);
    void operator()(const Sort& rule);
    void operator()(const Deal& rule);
    void operator()(const Discard& rule);
    void operator()(const AssignmentRule& rule);
    void operator()(const MessageRule& rule);
    void operator()(const Scores& rule);

    Task start(const ControlStructs::Block& rule);
    Task start(const ControlStructs::ForEach& rule);
    Task start(const ControlStructs::Match& rule);
    Task start(const ControlStructs::Loop& rule);
    Task start(const ControlStructs::ParallelForEach& rule);
    Task start(const ControlStructs::InParallel& rule);
    Task start(const ControlStructs::Timed& rule);
    Task start(const InputChoiceRule& rule);
    Task start(const InputTextRule& rule);
    Task start(const InputRangeRule& rule);
    Task start(const InputVoteRule& rule);

private:
    using Target = std::vector<std::string>;

    ExpressionEvaluator evaluator() const { return ExpressionEvaluator(context, scope); }
    ValueTypeWrapper evaluate(const Expression& e) const;
    std::string text(const Expression& e) const;
    RuleHost& screen() const;
    bool timeIsUp() const;
    bool needsBreak() const;
    RuleExecuter withName(const std::string& name, const ValueTypeWrapper& value) const;

    // The places a dotted name refers to. "players.hand" is one place for each player.
    std::vector<ValueTypeWrapper*> places(const Target& target) const;
    void assign(const Target& target, const ValueTypeWrapper& value) const;
    ValueList& listAt(const std::string& name, const char* rule) const;

    std::vector<std::string> peopleIn(const ValueTypeWrapper& value) const;
    std::vector<std::string> askedPeople(const Recipients& recipients) const;
    std::string onePerson(const std::string& name) const;
    std::optional<TimePoint> answerBy(const std::optional<Expression>& timeout) const;
    // Asks one person and stores the answer, once `convert` has turned it into a value
    template <typename Convert>
    Task askOne(GamePrompt prompt, std::string targetVar,
                const std::optional<Expression>& timeout, Convert convert);
};

// Runs a rule to its end at once. Throws if it would have to wait for something.
void execute_rule(const RuleStructure& structure, RuleExecuter& exec);
