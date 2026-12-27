#include <gtest/gtest.h>
#include <fstream>
#include <filesystem>
#include <unistd.h>
#include "GameState.h"
#include "RuleVisitor.h"
#include "TreeInterpreter.h"

using namespace ControlStructs;

namespace {

// Wraps rules or settings in the rest of a game file, and reads it
GameSpecification readGame(const std::string& rules, const std::string& setup = "",
                           const std::string& variables = "list: [], result: 0, late: false") {
    const auto file = std::filesystem::temp_directory_path() / ("boxty_" + std::to_string(::getpid()) + ".game");
    std::ofstream(file) << "configuration {\n name: \"Test\"\n player range: (1, 4)\n audience: true\n setup: {" << setup
                        << "}\n}\nconstants { cards: [1, 2, 3] }\nvariables {" << variables
                        << "}\nper-player { hand: [] }\nper-audience {}\nrules {" << rules << "}\n";
    TreeInterpreter interpreter;
    try {
        GameSpecification spec = interpreter.createSpecification(file.string());
        std::filesystem::remove(file);
        return spec;
    } catch (...) {
        std::filesystem::remove(file);
        throw;
    }
}

template <typename T>
T onlyRule(const std::string& rules) {
    GameSpecification spec = readGame(rules);
    EXPECT_EQ(spec.rules.size(), 1u);
    return std::get<T>(spec.rules.at(0).data);
}

std::string problemWith(const std::string& rules, const std::string& setup = "") {
    try {
        readGame(rules, setup);
    } catch (const std::exception& e) {
        return e.what();
    }
    return "";
}

} // namespace

TEST(TreeInterpreterTests, ReadsRockPaperScissors) {
    TreeInterpreter interpreter;
    GameSpecification spec = interpreter.createSpecification(TEST_SPECS "/RockPaperScissors.game");
    EXPECT_EQ(spec.name, "Rock, Paper, Scissors");
    EXPECT_EQ(spec.audience, false);
    EXPECT_EQ(spec.player_range, std::make_pair(2, 4));

    ASSERT_EQ(spec.setupConfigs.size(), 1u); //only rounds should exist
    IntegerConfig rounds = std::get<IntegerConfig>(spec.setupConfigs["rounds"]);
    EXPECT_EQ(rounds.prompt, "The number of rounds to play");
    EXPECT_EQ(rounds.rangeMin, 1);
    EXPECT_EQ(rounds.rangeMax, 20);
    EXPECT_FALSE(rounds.defaultValue);

    std::vector<std::string> names = {"Rock", "Paper", "Scissors"};
    std::vector<std::string> beats = {"Scissors", "Rock", "Paper"};
    for (int i = 0; i < 3; i++) {
        EXPECT_EQ(std::string(spec.constants["weapons"][i]["name"]), names[i]);
        EXPECT_EQ(std::string(spec.constants["weapons"][i]["beats"]), beats[i]);
    }
    EXPECT_EQ(static_cast<int>(spec.perPlayer["wins"]), 0);

    ASSERT_EQ(spec.rules.size(), 2u);
    const auto& loop = std::get<ForEach>(spec.rules[0].data);
    EXPECT_EQ(loop.identifier_, "round");
    ASSERT_EQ(loop.ruleList_.size(), 5u);
    EXPECT_EQ(std::get<CallingExpression>(loop.expression_.type).method_name, "upfrom");
    const auto& parallel = std::get<ParallelForEach>(loop.ruleList_[2]->data);
    const auto& input = std::get<InputChoiceRule>(parallel.ruleList_.at(0)->data);
    EXPECT_EQ(input.player, "player");
    EXPECT_EQ(input.targetVar, "player.weapon");
    EXPECT_EQ(std::get<Number>(input.timeout->type), 10);
    EXPECT_EQ(std::get<Scores>(spec.rules[1].data).keys, std::vector<std::string>{"wins"});
}

TEST(TreeInterpreterTests, AssignmentRule) {
    TreeInterpreter interpreter;
    GameSpecification spec = interpreter.createSpecification(TEST_SPECS "/Rules.game");
    GameState gs{std::make_shared<const GameSpecification>(spec)};

    ValueMap winner;
    winner["wins"] = ValueTypeWrapper{2};
    gs.setValue("winner", ValueTypeWrapper(winner));

    RuleExecuter executer{gs};
    execute_rule(spec.rules[0], executer);
    EXPECT_EQ(static_cast<int>(gs["winner"]["wins"]), 3);
}

// Every player holds Rock, so the rules find that Rock beats nobody
TEST(TreeInterpreterTests, RulesRunFromAFile) {
    TreeInterpreter interpreter;
    GameSpecification spec = interpreter.createSpecification(TEST_SPECS "/Rules2.game");
    GameState gs{std::make_shared<const GameSpecification>(spec)};
    gs.setConfiguration({{"rounds", ValueTypeWrapper{1}}});
    gs.addPlayer(User("Josh"));
    (*gs.players()[0].get().fields())["weapon"] = ValueTypeWrapper("Rock");
    // Messages need a running game, so only run the rules that pick the winners
    const auto& loop = std::get<ForEach>(spec.rules[0].data);
    RuleExecuter executer{gs};
    execute_rule(*loop.ruleList_[2], executer);
    ValueList winners = gs["winners"];
    ASSERT_EQ(winners.size(), 1u);
    EXPECT_EQ(std::string(winners[0].get()["name"]), "Josh");
}

TEST(TreeInterpreterTests, Setup) {
    GameSpecification spec = readGame("", R"(
        fast { kind: boolean prompt: "Fast?" default: true }
        title { kind: string prompt: "Title" default: "Hi" }
        mode { kind: enum prompt: "Mode" choices: { easy: "Slow questions", hard: "Quick questions" } default: "hard" }
        pack { kind: multiple-choice prompt: "Questions" }
        quiz { kind: question-answer prompt: "Quiz" }
        data { kind: json prompt: "Data" }
        count { kind: integer prompt: "How many" range: (1, 9) default: 4 }
    )");
    EXPECT_EQ(spec.setupConfigOrder, (std::vector<std::string>{"fast", "title", "mode", "pack", "quiz", "data", "count"}));
    EXPECT_EQ(std::get<BooleanConfig>(spec.setupConfigs["fast"]).defaultValue, true);
    EXPECT_EQ(std::get<StringConfig>(spec.setupConfigs["title"]).defaultValue, "Hi");
    EXPECT_EQ(std::get<EnumConfig>(spec.setupConfigs["mode"]).defaultValue, "hard");
    EXPECT_EQ(std::get<EnumConfig>(spec.setupConfigs["mode"]).choices["easy"], "Slow questions");
    EXPECT_TRUE(std::holds_alternative<MultipleChoiceConfig>(spec.setupConfigs["pack"]));
    EXPECT_TRUE(std::holds_alternative<QuestionAnswerConfig>(spec.setupConfigs["quiz"]));
    EXPECT_TRUE(std::holds_alternative<JsonConfig>(spec.setupConfigs["data"]));
    EXPECT_EQ(std::get<IntegerConfig>(spec.setupConfigs["count"]).defaultValue, 4);
}

TEST(TreeInterpreterTests, EveryRuleHasItsOwnType) {
    EXPECT_EQ(onlyRule<Loop>("while result < 3 { result <- result + 1; }").ruleList_.size(), 1u);
    EXPECT_EQ(onlyRule<InParallel>("in parallel { message all \"a\"; message all \"b\"; }").ruleList_.size(), 2u);
    EXPECT_EQ(onlyRule<Block>("{ message all \"a\"; }").ruleList_.size(), 1u);
    EXPECT_EQ(onlyRule<Match>("match result { 1 => { } 2 => { } }").candidates_.size(), 2u);
    EXPECT_EQ(onlyRule<Reverse>("reverse list;").list_name, "list");
    EXPECT_EQ(onlyRule<Shuffle>("shuffle list;").list_name, "list");
    EXPECT_FALSE(onlyRule<Sort>("sort list;").key);
    EXPECT_EQ(onlyRule<Sort>("sort list by value;").key, "value");
    EXPECT_EQ(onlyRule<Deal>("deal 2 to players.hand from list;").targets, "players.hand");
    EXPECT_EQ(onlyRule<Deal>("deal 2 to all from list;").targets, "all");
    EXPECT_EQ(onlyRule<Scores>("scores [\"wins\", health];").keys, (std::vector<std::string>{"wins", "health"}));

    EXPECT_EQ(onlyRule<Timed>("time for 5 { }").mode_, Timed::Mode::Track);
    EXPECT_EQ(onlyRule<Timed>("time for 5 at most { }").mode_, Timed::Mode::AtMost);
    Timed exact = onlyRule<Timed>("time for 5 exactly in late { message all \"a\"; }");
    EXPECT_EQ(exact.mode_, Timed::Mode::Exactly);
    EXPECT_EQ(exact.flag_, "late");
    EXPECT_EQ(exact.ruleList_.size(), 1u);
}

TEST(TreeInterpreterTests, Inputs) {
    InputTextRule text = onlyRule<InputTextRule>("input text to player { prompt: \"Say\" target: result }");
    EXPECT_EQ(text.player, "player");
    EXPECT_FALSE(text.timeout);

    InputRangeRule range = onlyRule<InputRangeRule>(
        "input range to player { prompt: \"Rate\" range: (1, 5) low: \"bad\" high: \"good\" target: result timeout: 3 }");
    EXPECT_EQ(range.range, std::make_pair(1, 5));
    EXPECT_EQ(std::get<StringLiteralExpression>(range.lowLabel->type).rawText, "bad");
    EXPECT_EQ(std::get<StringLiteralExpression>(range.highLabel->type).rawText, "good");
    EXPECT_FALSE(onlyRule<InputRangeRule>("input range to player { prompt: \"Rate\" range: (1, 5) target: result }").lowLabel);

    InputVoteRule vote = onlyRule<InputVoteRule>(
        "input vote to all anonymously { prompt: \"Vote\" choices: cards target: result }");
    EXPECT_TRUE(vote.anonymous);
    EXPECT_EQ(vote.players.kind, Recipients::Kind::Everyone);
    vote = onlyRule<InputVoteRule>("input vote to players { prompt: \"Vote\" choices: cards target: result }");
    EXPECT_FALSE(vote.anonymous);
    EXPECT_EQ(vote.players.kind, Recipients::Kind::People);
}

TEST(TreeInterpreterTests, CommentsAreIgnored) {
    GameSpecification spec = readGame("\n// first\nmessage all \"a\"; // second\n// third\nmessage all \"b\";\n");
    EXPECT_EQ(spec.rules.size(), 2u);
}

TEST(TreeInterpreterTests, MistakesNameTheirLine) {
    // The rules start on line 10
    EXPECT_NE(problemWith("\nmessage all \"a\";\nmessage \"b\"\n").find("Line 1"), std::string::npos);
    EXPECT_NE(problemWith("", "x { kind: integer prompt: \"X\" range: (5, 1) }").find("Line 5"), std::string::npos);
    EXPECT_NE(problemWith("", "x { kind: string prompt: \"X\" range: (1, 5) }").find("only an integer"), std::string::npos);
    EXPECT_NE(problemWith("", "x { kind: integer prompt: \"X\" default: \"no\" }").find("whole number"), std::string::npos);
    EXPECT_THROW(TreeInterpreter{}.createSpecification("/no/such/file.game"), std::runtime_error);
}
