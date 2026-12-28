// Inputs that the fuzzers in fuzz/ found, made as small as they go. Each one used to crash the
// server, freeze it, or give a wrong result.
#include <filesystem>
#include <fstream>
#include <unistd.h>
#include "ExpressionParser.h"
#include "Protocol.h"
#include "ServerConfig.h"
#include "TestServer.h"
#include "TreeInterpreter.h"

using nlohmann::json;

namespace {

std::string repeat(const std::string& piece, int times) {
    std::string all;
    for (int i = 0; i < times; ++i) all += piece;
    return all;
}

std::string gameFile(const std::string& rules, const std::string& name = "Test") {
    return "configuration { name: \"" + name + "\" player range: (1, 4) audience: true setup: {} }\n"
           "constants { a: \"left\", b: \"right\" }\nvariables { n: 0 }\nper-player {}\nper-audience {}\nrules {" + rules + "}\n";
}

template <typename F>
std::string problemOf(F f) {
    try {
        f();
    } catch (const std::runtime_error& e) {
        return e.what();
    }
    return "";
}

std::string problemWith(const std::string& file) {
    return problemOf([&] { checkSpecification(TreeInterpreter{}.readSpecification(file)); });
}

} // namespace

TEST(FuzzRegression, ANestedUploadIsRefused) {
    const std::string nested = repeat("[", 100000) + repeat("]", 100000);
    EXPECT_TRUE(contains(problemOf([&] { settingFromText(JsonConfig{}, nested); }), "inside each other"));
    EXPECT_EQ(problemOf([&] { settingFromText(JsonConfig{}, repeat("[", 200) + repeat("]", 200)); }), "");
    // Brackets in text don't count, also after an escaped quote
    EXPECT_EQ(problemOf([&] { settingFromText(JsonConfig{}, "[\"\\\"" + repeat("[", 1000) + "\"]"); }), "");
}

TEST(FuzzRegression, ANestedMessageDoesNotStopTheServer) {
    TestServer server;
    server.connect(1);
    server.sendFrame(1, {{"type", "hello"}});
    server.sendFrame(1, {{"type", "name"}, {"name", "Ann"}});
    server.say(1, R"({"type": "create", "game": "Words.json", "maxPlayers": 2, "settings": {"Rounds": )" +
                  repeat("[", 100000) + repeat("]", 100000) + "}}");
    server.sendFrame(1, {{"type", "list"}});
    EXPECT_FALSE(server.lastFrame(1, "sessions").is_null());
}

TEST(FuzzRegression, ANestedGameIsSkipped) {
    EXPECT_TRUE(contains(problemWith(gameFile(repeat("{", 10000) + repeat("}", 10000))), "inside each other"));
    EXPECT_TRUE(contains(problemWith(gameFile("n <- " + repeat("(", 10000) + "1" + repeat(")", 10000) + ";")), "inside each other"));
    EXPECT_TRUE(contains(problemWith(gameFile("n <- 1" + repeat(" + 1", 10000) + ";")), "inside each other"));
    EXPECT_NE(problemWith(gameFile(repeat("{", 10000) + "?" + repeat("}", 10000))), ""); // and with a syntax error at the bottom
    EXPECT_EQ(problemWith(gameFile(repeat("{", 100) + repeat("}", 100))), "");
    EXPECT_TRUE(contains(problemOf([] { readJsonSpecification(repeat("[", 100000)); }), "inside each other"));
}

TEST(FuzzRegression, ALongExpressionIsRefused) {
    EXPECT_TRUE(contains(problemOf([] { parseExpression("1" + repeat(" + 1", 100000)); }), "too long"));
    EXPECT_TRUE(contains(problemOf([] { parseExpression("a" + repeat(".b", 100000)); }), "too long"));
    EXPECT_NO_THROW(parseExpression("1" + repeat(" + 1", 100)));
}

TEST(FuzzRegression, OnlyASpaceBetweenTwoValuesInAMessage) {
    auto spec = TreeInterpreter{}.readSpecification(gameFile("message all \"{a} {b}\"; message all \"  {a}\";"));
    checkSpecification(spec);
    GameEngine engine(std::make_shared<const GameSpecification>(std::move(spec)));
    engine.start(TimePoint{});
    std::vector<std::string> messages;
    for (const auto& event : engine.takeOutput().events) messages.push_back(eventAsText(event));
    EXPECT_EQ(messages, (std::vector<std::string>{"[GAME] left right", "[GAME]   left", "[GAME] The game is over."}));
}

TEST(FuzzRegression, AGameFileMustBeUtf8) {
    EXPECT_EQ(problemWith(gameFile("", "\xff")), "The file isn't UTF-8 text");
    EXPECT_EQ(problemWith(gameFile("", "Caf\xc3\xa9")), "");
}

TEST(FuzzRegression, LargeUploadedNumbersDoNotBecomeNegative) {
    EXPECT_TRUE(contains(problemOf([] { settingFromText(JsonConfig{}, "18446744073709551615"); }), "too large"));
    EXPECT_TRUE(contains(problemOf([] { settingFromText(JsonConfig{}, "-2147483649"); }), "too large"));
    EXPECT_EQ(static_cast<int>(settingFromText(JsonConfig{}, "2147483647")), 2147483647);
}

TEST(FuzzRegression, ThePortIsAWholeNumber) {
    const auto file = std::filesystem::temp_directory_path() / ("boxty_port_" + std::to_string(::getpid()) + ".json");
    for (const char* port : {"1e308", "4002.5", "4294971298", "-1", "18446744073709551615"}) {
        std::ofstream(file) << "{\"port\": " << port << "}";
        EXPECT_THROW(readServerConfig(file), std::runtime_error) << port;
    }
    std::filesystem::remove(file);
}

TEST(FuzzRegression, DealingMoreCardsThanAnIntCanCount) {
    TestGame game(R"([{"rule": "deal", "from": "deck", "to": "players.hand", "count": 1073741824}])");
    EXPECT_EQ(game.over, "");
    EXPECT_EQ(game.value("players.hand"), "D1, D3, D5, D2, D4");
    EXPECT_EQ(game.value("deck.size"), "0");
}

TEST(FuzzRegression, AMessageFromAClosedConnectionDoesNotTakeASeat) {
    TestServer server;
    server.joinServer(1, "Olive");
    const std::string code = server.createSession(1);
    server.connect(2);
    server.disconnect(2);
    // These were read from the network together with the end of the connection
    server.sendFrame(2, {{"type", "hello"}});
    server.sendFrame(2, {{"type", "name"}, {"name", "Ann"}});
    server.sendFrame(2, {{"type", "join"}, {"code", code}, {"role", "player"}});
    EXPECT_EQ(server.gem.findSession(code)->seats().size(), 1u);
    server.joinServer(3, "Ann"); // the name is still free
    EXPECT_EQ(server.lobby.getName(TestServer::connection(3)), "Ann");
}

TEST(FuzzRegression, PlayersHasToStayAList) {
    TestGame game(R"json([{"rule": "assign", "to": "players", "value": 3}])json");
    EXPECT_EQ(game.over, "'players' has to be a list");
    TestGame flag(R"json([{"rule": "timer", "duration": 5, "mode": "track", "flag": "players", "rules": []}])json");
    EXPECT_EQ(flag.over, "'players' has to be a list");
    game.engine.removePerson("Ann"); // this is what crashed
    TestGame fewer(R"json([{"rule": "assign", "to": "players", "value": "players.collect(p, p.name == 'Bob')"}])json");
    EXPECT_EQ(fewer.over, "");
}

// The rest wasn't found by a fuzzer, but by reading the code around what they found

TEST(FuzzRegression, CountingUpToTheLargestNumberStops) {
    TestGame game(R"json([{"rule": "assign", "to": "list", "value": "2147483647.upfrom(2147483645)"}])json");
    EXPECT_EQ(game.value("list"), "2147483645, 2147483646, 2147483647");
}

TEST(FuzzRegression, LoopsInsideLoopsDoNotFreezeTheServer) {
    const auto start = GameClock::now();
    TestGame game(R"json([{"rule": "foreach", "list": "900.upfrom(1)", "element": "a", "rules": [
        {"rule": "foreach", "list": "900.upfrom(1)", "element": "b", "rules": [
            {"rule": "foreach", "list": "900.upfrom(1)", "element": "c", "rules": [{"rule": "add", "to": "n", "value": 1}]}]}]}])json");
    EXPECT_LT(GameClock::now() - start, std::chrono::seconds(5));
    EXPECT_FALSE(game.over);
    const int before = std::stoi(game.value("n"));
    game.wait(1);
    EXPECT_GT(std::stoi(game.value("n")), before); // it carries on where it was
}

TEST(FuzzRegression, AnEndlessLoopOfMessagesIsSentInParts) {
    TestGame game(R"json([{"rule": "loop", "while": true, "rules": [{"rule": "global-message", "value": "again"}]}])json");
    EXPECT_FALSE(game.over);
    EXPECT_GE(game.messages.size(), 200u);
    EXPECT_LE(game.messages.size(), 1200u);
}

TEST(FuzzRegression, ValuesCannotGrowForever) {
    TestGame list(R"json([{"rule": "assign", "to": "list", "value": "[1]"}, {"rule": "loop", "while": true, "rules": [
        {"rule": "extend", "target": "list", "list": "list"}]}])json");
    TestGame text(R"json([{"rule": "assign", "to": "text", "value": "'ab'"}, {"rule": "loop", "while": true, "rules": [
        {"rule": "assign", "to": "text", "value": "'{text}{text}'"}]}])json");
    TestGame deep(R"json([{"rule": "loop", "while": true, "rules": [{"rule": "assign", "to": "list", "value": "[list]"}]}])json");
    for (int i = 0; i < 200; ++i) for (auto* game : {&list, &text, &deep}) if (!game->over) game->wait(1);
    EXPECT_EQ(list.over, "A value got too large");
    EXPECT_EQ(text.over, "A value got too large");
    EXPECT_EQ(deep.over, "A value has too many lists or maps inside each other");
}

TEST(FuzzRegression, PeopleWhoPointAtEachOtherAreFreed) {
    std::weak_ptr<ValueMap> ann;
    {
        TestGame game(R"json([{"rule": "assign", "to": "players.friends", "value": "players"}])json");
        ann = boost::variant2::get<PersonRef>(game.engine.state().players()[0].get().value).fields;
        EXPECT_FALSE(ann.expired());
    }
    EXPECT_TRUE(ann.expired());
}

TEST(FuzzRegression, OneConnectionHasOneSeat) {
    TestServer server;
    for (int person : {1, 2}) {
        server.connect(person);
        server.sendFrame(person, {{"type", "hello"}});
        server.sendFrame(person, {{"type", "name"}, {"name", person == 1 ? "Olive" : "Ann"}});
    }
    server.sendFrame(1, {{"type", "create"}, {"game", "Words.json"}, {"maxPlayers", 2}});
    const json first = server.lastFrame(1, "session");
    server.sendFrame(2, {{"type", "create"}, {"game", "Words.json"}, {"maxPlayers", 2}});
    const std::string second = server.lastFrame(2, "session")["code"];

    // The second owner moves to the seat of the first, and leaves the own one empty
    server.sendFrame(2, {{"type", "resume"}, {"code", first["code"]}, {"token", first["you"]["token"]}});
    EXPECT_EQ(server.gem.sessionOf(TestServer::connection(2))->code(), first["code"].get<std::string>());
    ASSERT_NE(server.gem.findSession(second), nullptr);
    EXPECT_FALSE(server.gem.findSession(second)->seats()[0].connection);
    server.wait(61);
    EXPECT_EQ(server.gem.findSession(second), nullptr); // nobody came back to it
}
