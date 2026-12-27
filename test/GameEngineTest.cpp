#include "TestGame.h"
#include "ExpressionParser.h"
#include "GameCatalog.h"

using Lines = std::vector<std::string>;

std::string TestGame::value(const std::string& text) {
    const Expression e = parseExpression(text);
    ExpressionEvaluator evaluator(const_cast<GameState&>(engine.state()));
    return ValueTypeWrapper::toDisplay(evaluateExpression(e, evaluator));
}

// ---------------------------------------------------------------------------------------------
// Control structures
// ---------------------------------------------------------------------------------------------

TEST(GameEngine, EmptyGameEndsAtOnce) {
    TestGame game("{}", {});
    EXPECT_EQ(game.over, "");
    EXPECT_TRUE(game.engine.isOver());
}

TEST(GameEngine, Foreach) {
    TestGame game(R"([{"rule": "foreach", "list": "animals", "element": "a", "rules": [
        {"rule": "foreach", "list": "2.upfrom(1) ", "element": "i", "rules": [
            {"rule": "global-message", "value": "{a.name} {i}"}]}]}])");
    EXPECT_EQ(game.messages, (Lines{"screen: Dog 1", "screen: Dog 2", "screen: Bird 1", "screen: Bird 2"}));
    EXPECT_EQ(game.over, "");
}

TEST(GameEngine, LoopWhileAndUntil) {
    TestGame game(R"([
        {"rule": "loop", "while": "n < 3", "rules": [{"rule": "add", "to": "n", "value": 1}]},
        {"rule": "loop", "until": "n >= 5", "rules": [{"rule": "add", "to": "n", "value": 1}]}])");
    EXPECT_EQ(game.value("n"), "5");
}

TEST(GameEngine, EndlessLoopDoesNotFreezeTheServer) {
    TestGame game(R"([{"rule": "loop", "while": true, "rules": [{"rule": "add", "to": "n", "value": 1}]}])");
    game.wait(1);
    EXPECT_FALSE(game.engine.isOver());
    EXPECT_GT(std::stoi(game.value("n")), 0);
}

TEST(GameEngine, WhenRunsTheFirstTrueCase) {
    TestGame game(R"([{"rule": "when", "cases": [
        {"condition": "n == 1", "rules": [{"rule": "global-message", "value": "one"}]},
        {"condition": "n == 0", "rules": [{"rule": "global-message", "value": "zero"}]},
        {"condition": true, "rules": [{"rule": "global-message", "value": "other"}]}]}])");
    EXPECT_EQ(game.messages, Lines{"screen: zero"});
}

TEST(GameEngine, Switch) {
    const std::string cases = R"("cases": [
        {"case": "Dog", "rules": [{"rule": "global-message", "value": "woof"}]},
        {"case": "Bird", "rules": [{"rule": "global-message", "value": "tweet"}]}]}])";
    TestGame game(R"([{"rule": "assign", "to": "text", "value": "'Bird'"},
        {"rule": "switch", "value": "text", "list": "animals.name", )" + cases);
    EXPECT_EQ(game.messages, Lines{"screen: tweet"});

    TestGame wrong(R"([{"rule": "assign", "to": "text", "value": "'Fish'"},
        {"rule": "switch", "value": "text", "list": "animals.name", )" + cases);
    EXPECT_NE(wrong.over->find("Fish"), std::string::npos);
}

TEST(GameEngine, ParallelForLetsEveryoneGoAtTheirOwnPace) {
    TestGame game(R"([{"rule": "parallelfor", "list": "players", "element": "p", "rules": [
        {"rule": "input-text", "to": "p", "prompt": "First", "result": "p.a"},
        {"rule": "input-text", "to": "p", "prompt": "Second", "result": "p.b"}]},
        {"rule": "global-message", "value": "{players.b}"}])");
    EXPECT_EQ(game.prompts.size(), 2u);
    game.answer("Bob", "x");
    EXPECT_EQ(game.prompts.back().prompt, "Second");
    game.answer("Bob", "bob");
    EXPECT_TRUE(game.messages.empty()); // still waiting for Ann
    game.answer("Ann", "y");
    game.answer("Ann", "ann");
    EXPECT_EQ(game.messages, Lines{"screen: ann, bob"});
}

TEST(GameEngine, InParallelRunsEveryRuleAtOnce) {
    TestGame game(R"([{"rule": "foreach", "list": "players.collect(p, p.name == 'Ann') ", "element": "ann", "rules": [
        {"rule": "inparallel", "rules": [
            {"rule": "input-text", "to": "ann", "prompt": "One", "result": "ann.a"},
            {"rule": "input-text", "to": "ann", "prompt": "Two", "result": "ann.b"}]}]}])");
    EXPECT_EQ(game.openQuestions("Ann"), 2);
    EXPECT_EQ(game.engine.answer("Ann", "second", game.prompts[1].id), std::nullopt);
    EXPECT_EQ(game.answer("Ann", "first"), "");
    EXPECT_EQ(game.value("players.a"), "first");
    EXPECT_EQ(game.value("players.b"), "second");
    EXPECT_EQ(game.over, "");
}

// ---------------------------------------------------------------------------------------------
// Lists and variables
// ---------------------------------------------------------------------------------------------

TEST(GameEngine, ListRules) {
    TestGame game(R"([
        {"rule": "extend", "target": "list", "list": [3, 1]},
        {"rule": "extend", "target": "list", "list": "2.upfrom(2) "},
        {"rule": "global-message", "value": "{list}"},
        {"rule": "sort", "list": "list"},
        {"rule": "global-message", "value": "{list}"},
        {"rule": "reverse", "list": "list"},
        {"rule": "global-message", "value": "{list}"},
        {"rule": "discard", "from": "list", "count": 1},
        {"rule": "global-message", "value": "{list}"},
        {"rule": "discard", "from": "list", "count": "list.size"},
        {"rule": "global-message", "value": "{list.size}"}])");
    EXPECT_EQ(game.messages, (Lines{"screen: 3, 1, 2", "screen: 1, 2, 3", "screen: 3, 2, 1", "screen: 2, 1", "screen: 0"}));
}

TEST(GameEngine, SortByKeyAndShuffle) {
    TestGame game(R"([
        {"rule": "extend", "target": "list", "list": "animals"},
        {"rule": "sort", "list": "list", "key": "legs"},
        {"rule": "global-message", "value": "{list.name}"},
        {"rule": "shuffle", "list": "deck"},
        {"rule": "sort", "list": "deck"},
        {"rule": "global-message", "value": "{deck}"}])");
    EXPECT_EQ(game.messages, (Lines{"screen: Bird, Dog", "screen: D1, D2, D3, D4, D5"}));
}

TEST(GameEngine, DealTakesTurnsAndEmptiesTheDeck) {
    TestGame game(R"([{"rule": "deal", "from": "deck", "to": "players.hand", "count": 2}])");
    EXPECT_EQ(game.over, "");
    EXPECT_EQ(game.value("players.collect(p, p.name == 'Ann').hand"), "D1, D3");
    EXPECT_EQ(game.value("players.collect(p, p.name == 'Bob').hand"), "D2, D4");
    EXPECT_EQ(game.value("deck"), "D5");
}

TEST(GameEngine, DealToOneListAndFromAConstant) {
    TestGame game(R"([
        {"rule": "deal", "from": "cards", "to": "list", "count": 2},
        {"rule": "deal", "from": "deck", "to": "list", "count": 99}])");
    EXPECT_EQ(game.value("list"), "C1, C2, D1, D2, D3, D4, D5");
    EXPECT_EQ(game.value("cards.size"), "5");
    EXPECT_EQ(game.value("deck.size"), "0");
}

TEST(GameEngine, ChangingAPlayerChangesThemEverywhere) {
    TestGame game(R"([
        {"rule": "extend", "target": "list", "list": "players.collect(p, p.name == 'Bob') "},
        {"rule": "foreach", "list": "list", "element": "winner", "rules": [
            {"rule": "add", "to": "winner.score", "value": 3}]},
        {"rule": "assign", "to": "players.lives", "value": 9}])");
    EXPECT_EQ(game.value("players.score"), "0, 3");
    EXPECT_EQ(game.value("list.score"), "3");
    EXPECT_EQ(game.value("players.lives"), "9, 9");
}

// ---------------------------------------------------------------------------------------------
// Timers
// ---------------------------------------------------------------------------------------------

const std::string ASK_ANN = R"({"rule": "foreach", "list": "players.collect(p, p.name == 'Ann') ", "element": "ann", "rules": [
    {"rule": "input-text", "to": "ann", "prompt": "Say something", "result": "ann.said"}]})";

TEST(GameEngine, TimerAtMost) {
    const std::string rules = R"([{"rule": "timer", "duration": 5, "mode": "at most", "flag": "late", "rules": [)" + ASK_ANN +
        R"(, {"rule": "global-message", "value": "in time"}]}, {"rule": "global-message", "value": "late: {late}"}])";
    TestGame slow(rules);
    EXPECT_EQ(slow.prompts.at(0).seconds, 5);
    slow.wait(4.9);
    EXPECT_FALSE(slow.over);
    slow.wait(0.2);
    EXPECT_EQ(slow.messages, Lines{"screen: late: true"});
    EXPECT_EQ(slow.openQuestions("Ann"), 0);
    EXPECT_EQ(slow.over, "");

    TestGame quick(rules);
    quick.answer("Ann", "hi");
    EXPECT_EQ(quick.messages, (Lines{"screen: in time", "screen: late: false"}));
}

TEST(GameEngine, TimerExact) {
    TestGame game(R"([{"rule": "timer", "duration": 5, "mode": "exact", "rules": [)" + ASK_ANN +
        R"(]}, {"rule": "global-message", "value": "done"}])");
    game.wait(1);
    game.answer("Ann", "hi");
    game.wait(3);
    EXPECT_TRUE(game.messages.empty()); // pads the time
    game.wait(1.1);
    EXPECT_EQ(game.messages, Lines{"screen: done"});
}

TEST(GameEngine, TimerTrack) {
    TestGame game(R"([{"rule": "timer", "duration": 5, "mode": "track", "flag": "late", "rules": [)" + ASK_ANN +
        R"(, {"rule": "global-message", "value": "late: {late}"}]}])");
    game.wait(6);
    EXPECT_EQ(game.openQuestions("Ann"), 1); // carries on after the time
    EXPECT_EQ(game.value("late"), "true");
    game.answer("Ann", "hi");
    EXPECT_EQ(game.messages, Lines{"screen: late: true"});
}

// ---------------------------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------------------------

TEST(GameEngine, InputChoice) {
    TestGame game(R"([{"rule": "parallelfor", "list": "players", "element": "p", "rules": [
        {"rule": "input-choice", "to": "p", "prompt": "{p.name}, pick", "choices": "animals", "result": "p.pet", "timeout": 10}]}])");
    EXPECT_EQ(game.prompts.at(0).prompt, "Ann, pick");
    EXPECT_EQ(game.prompts.at(0).choices, (Lines{"Dog", "Bird"}));
    EXPECT_EQ(game.prompts.at(0).seconds, 10);
    EXPECT_NE(game.answer("Ann", "Cat"), "");
    EXPECT_NE(game.answer("Ann", "3"), "");
    EXPECT_EQ(game.answer("Ann", " bird "), "");
    EXPECT_NE(game.answer("Ann", "Dog"), ""); // only one answer each
    EXPECT_NE(game.answer("Eve", "Dog"), "");
    game.wait(11);
    EXPECT_EQ(game.over, "");
    EXPECT_EQ(game.value("players.collect(p, p.name == 'Ann').pet.legs"), "2"); // the whole element is stored
    EXPECT_EQ(game.value("players.collect(p, p.pet == '').name"), "Bob");
}

TEST(GameEngine, AnswersFromAnEarlierRoundAreCleared) {
    TestGame game(R"([{"rule": "foreach", "list": [1, 2], "element": "i", "rules": [
        {"rule": "parallelfor", "list": "players", "element": "p", "rules": [
            {"rule": "input-choice", "to": "p", "prompt": "?", "choices": ["a", "b"], "result": "p.pick", "timeout": 5}]},
        {"rule": "global-message", "value": "[{players.pick}]"}]}])", {"Ann"});
    game.answer("Ann", "a");
    game.wait(6);
    EXPECT_EQ(game.messages, (Lines{"screen: [a]", "screen: []"}));
}

TEST(GameEngine, InputRange) {
    TestGame game(R"([{"rule": "foreach", "list": "players", "element": "p", "rules": [
        {"rule": "input-range", "to": "p", "prompt": "Rate", "range": {"min": 1, "max": 5}, "low": "bad", "high": "good", "result": "p.rating"}]}])",
        {"Ann"});
    EXPECT_EQ(game.prompts.at(0).lowLabel, "bad");
    for (const char* wrong : {"0", "6", "3.5", "x", ""}) EXPECT_NE(game.answer("Ann", wrong), "") << wrong;
    EXPECT_EQ(game.answer("Ann", "4"), "");
    EXPECT_EQ(game.value("players.rating"), "4");
}

TEST(GameEngine, InputVoteCountsAndShowsVotes) {
    const auto rules = [](const std::string& extra) {
        return R"([{"rule": "input-vote", "to": ["players", "audience"], "prompt": "Best?", "choices": "animals.name",
                    "result": "votes", "timeout": 10)" + extra + R"(}, {"rule": "global-message", "value": "Dog {votes.Dog}, Bird {votes.Bird}"}])";
    };
    TestGame game(rules(""), {"Ann", "Bob"}, {"Cy"});
    EXPECT_EQ(game.prompts.size(), 3u);
    game.answer("Ann", "Dog");
    game.answer("Cy", "Dog");
    game.wait(11);
    EXPECT_EQ(game.messages, (Lines{"screen: Ann voted for Dog.", "screen: Cy voted for Dog.", "screen: Dog 2, Bird 0"}));

    TestGame secret(rules(R"(, "anonymous": true)"), {"Ann"});
    secret.answer("Ann", "Bird");
    EXPECT_EQ(secret.messages, Lines{"screen: Dog 0, Bird 1"});
}

TEST(GameEngine, GameCarriesOnWhenSomeoneLeaves) {
    TestGame game(R"([{"rule": "parallelfor", "list": "players", "element": "p", "rules": [
        {"rule": "input-text", "to": "p", "prompt": "?", "result": "p.a"}]}, {"rule": "global-message", "value": "{players.name}"}])");
    game.answer("Ann", "x");
    game.engine.removePerson("Bob");
    game.wait(0);
    EXPECT_EQ(game.messages, Lines{"screen: Ann"});
}

// ---------------------------------------------------------------------------------------------
// Output
// ---------------------------------------------------------------------------------------------

TEST(GameEngine, Messages) {
    TestGame game(R"([
        {"rule": "message", "to": "players", "value": "hi {players.size}"},
        {"rule": "message", "to": "audience", "value": "sit"},
        {"rule": "message", "to": "all", "value": "go"},
        {"rule": "foreach", "list": "players", "element": "p", "rules": [{"rule": "message", "to": "p", "value": "you are {p.name}"}]}])",
        {"Ann", "Bob"}, {"Cy"});
    EXPECT_EQ(game.messages, (Lines{"Ann: hi 2", "Bob: hi 2", "Cy: sit", "everyone: go", "Ann: you are Ann", "Bob: you are Bob"}));
}

TEST(GameEngine, Scores) {
    TestGame game(R"([
        {"rule": "foreach", "list": "players.collect(p, p.name == 'Bob') ", "element": "p", "rules": [{"rule": "add", "to": "p.score", "value": 2}]},
        {"rule": "scores", "score": "score", "ascending": false},
        {"rule": "scores", "score": "score", "ascending": true}])");
    ASSERT_EQ(game.scores.size(), 2u);
    EXPECT_EQ(game.scores[0].rows[0].name, "Bob");
    EXPECT_EQ(game.scores[0].rows[0].values, Lines{"2"});
    EXPECT_EQ(game.scores[1].rows[0].name, "Ann");
}

// ---------------------------------------------------------------------------------------------
// Settings and mistakes
// ---------------------------------------------------------------------------------------------

TEST(GameEngine, SettingsReplaceDefaults) {
    const std::string rules = R"([{"rule": "global-message", "value": "{configuration.Rounds} {Rounds}"}])";
    EXPECT_EQ(TestGame(rules, {}, {}, R"({"Rounds": 3})").messages, Lines{"screen: 3 3"});
    EXPECT_EQ(TestGame(rules, {}, {}, R"({"Rounds": 3})", {{"Rounds", ValueTypeWrapper(7)}}).messages, Lines{"screen: 7 7"});
}

TEST(GameEngine, MistakesInRulesStopTheGameWithAReason) {
    EXPECT_NE(TestGame(R"([{"rule": "add", "to": "text", "value": 1}])").over, "");
    EXPECT_NE(TestGame(R"([{"rule": "sort", "list": "n"}])").over, "");
    EXPECT_NE(TestGame(R"([{"rule": "foreach", "list": "players", "element": "p", "rules": [
        {"rule": "assign", "to": "p.name", "value": "'x'"}]}])").over, "");
    EXPECT_NE(TestGame(R"([{"rule": "foreach", "list": [1], "element": "i", "rules": [
        {"rule": "add", "to": "i", "value": 1}]}])").over, "");
}

// ---------------------------------------------------------------------------------------------
// Whole games
// ---------------------------------------------------------------------------------------------

TEST(GameEngine, PlaysTheExampleFromTheCourseDescription) {
    auto spec = std::make_shared<const GameSpecification>(loadGame(TEST_SPECS "/CourseExample.json"));
    GameEngine engine(spec, {{"Rounds", ValueTypeWrapper(3)}});
    engine.addPlayer("Ann");
    engine.addPlayer("Bob");
    TimePoint now{std::chrono::hours(1)};
    engine.start(now);
    auto play = [&](const std::string& ann, const std::string& bob) {
        EXPECT_EQ(engine.answer("Ann", ann), std::nullopt);
        EXPECT_EQ(engine.answer("Bob", bob), std::nullopt);
        engine.tick(now);
    };
    play("Rock", "Scissors");  // Ann wins
    play("Paper", "Paper");    // tie
    play("Paper", "Rock");     // Ann wins
    Lines messages;
    GameScores scores;
    for (const auto& event : engine.takeOutput().events) {
        if (auto* m = std::get_if<GameMessage>(&event)) messages.push_back(m->text);
        if (auto* s = std::get_if<GameScores>(&event)) scores = *s;
        if (auto* o = std::get_if<GameOver>(&event)) EXPECT_EQ(o->error, "");
    }
    // The example adds a winner for every weapon that nobody holds, so with two players each weapon counts once
    EXPECT_EQ(messages, (Lines{"Round 1. Choose your weapon!", "Winners: Ann", "Round 2. Choose your weapon!", "Tie game!",
                               "Round 3. Choose your weapon!", "Winners: Ann"}));
    ASSERT_EQ(scores.rows.size(), 2u);
    EXPECT_EQ(scores.rows[0].name, "Ann");
    EXPECT_EQ(scores.rows[0].values, Lines{"2"});
    EXPECT_TRUE(engine.isOver());
}
