#include "TestServer.h"

using nlohmann::json;

class WebTest : public ::testing::Test {
protected:
    TestServer server;

    void open(int person, const std::string& name = "") {
        server.connect(person);
        server.sendFrame(person, {{"type", "hello"}});
        if (!name.empty()) server.sendFrame(person, {{"type", "name"}, {"name", name}});
    }

    std::string create(int owner, json settings = json::object()) {
        server.sendFrame(owner, {{"type", "create"}, {"game", "Words.json"}, {"maxPlayers", 2}, {"public", false}, {"settings", settings}});
        const json session = server.lastFrame(owner, "session");
        return session.is_null() ? "" : session["code"];
    }

    void join(int person, const std::string& code, const std::string& role = "player") {
        server.sendFrame(person, {{"type", "join"}, {"code", code}, {"role", role}});
    }

    std::string token(int person) { return server.lastFrame(person, "session")["you"]["token"]; }
};

TEST_F(WebTest, PlaysAWholeGame) {
    open(1);
    const json welcome = server.lastFrame(1, "welcome");
    EXPECT_EQ(welcome["addresses"][0], "http://10.0.0.1:4002");
    EXPECT_EQ(welcome["games"][0]["name"], "Words");
    EXPECT_EQ(welcome["games"][0]["settings"][0], json({{"name", "Rounds"}, {"kind", "integer"}, {"prompt", "Rounds"}, {"default", 1}}));
    server.sendFrame(1, {{"type", "name"}, {"name", "Olive"}});
    EXPECT_EQ(server.lastFrame(1, "named")["name"], "Olive");

    const std::string code = create(1, {{"Rounds", "1"}});
    ASSERT_EQ(code.size(), 6u);
    json session = server.lastFrame(1, "session");
    EXPECT_EQ(session["you"]["role"], "screen");
    EXPECT_EQ(session["you"]["owner"], true);
    EXPECT_EQ(session["players"].size(), 0u);

    open(2, "Ann");
    server.sendFrame(2, {{"type", "look"}, {"code", code}});
    EXPECT_EQ(server.lastFrame(2, "room")["canPlay"], true);
    join(2, code);
    EXPECT_EQ(server.lastFrame(2, "session")["you"]["role"], "player");
    EXPECT_EQ(server.lastFrame(1, "session")["players"][0]["name"], "Ann");
    open(3, "Cy");
    join(3, code, "audience");

    server.sendFrame(1, {{"type", "start"}});
    EXPECT_EQ(server.lastFrame(1, "message")["text"], "Round 1");
    EXPECT_EQ(server.lastFrame(3, "message")["text"], "Round 1");
    EXPECT_TRUE(server.lastFrame(2, "message").is_null());
    const json prompt = server.lastFrame(2, "prompt");
    EXPECT_EQ(prompt["kind"], "text");
    EXPECT_EQ(prompt["seconds"], 100);

    server.sendFrame(2, {{"type", "answer"}, {"id", prompt["id"]}, {"value", "  "}});
    EXPECT_EQ(server.lastFrame(2, "error")["about"], "answer");
    server.sendFrame(2, {{"type", "answer"}, {"id", prompt["id"]}, {"value", "caf\u00e9"}});
    EXPECT_EQ(server.lastFrame(2, "promptClosed")["timedOut"], false);
    EXPECT_EQ(server.lastFrame(2, "message")["text"], "Words: caf\u00e9");
    EXPECT_EQ(server.lastFrame(1, "scores")["rows"][0]["name"], "Ann");
    EXPECT_EQ(server.lastFrame(1, "over")["error"], "");
    EXPECT_EQ(server.lastFrame(2, "session")["state"], "over");
}

TEST_F(WebTest, WrongRequestsGetAnError) {
    open(1);
    for (const json& frame : {json{{"type", "create"}, {"game", "Words.json"}, {"maxPlayers", 2}}, json{{"type", "join"}, {"code", "X"}},
                              json{{"type", "start"}}, json{{"type", "leave"}}, json{{"type", "answer"}, {"value", "x"}},
                              json{{"type", "name"}, {"name", "not ok!"}}, json{{"type", "name"}, {"name", 5}},
                              json{{"type", "nonsense"}}, json{{"type", 5}}, json::array(), json("hi")}) {
        server.sendFrame(1, frame);
        EXPECT_FALSE(server.lastFrame(1, "error").is_null()) << frame;
    }
    server.say(1, "{broken");
    server.sendFrame(1, {{"type", "name"}, {"name", "Olive"}});
    EXPECT_EQ(create(1, {{"Rounds", "lots"}}), "");
    EXPECT_TRUE(contains(server.lastFrame(1, "error")["text"], "Rounds: "));
    server.sendFrame(1, {{"type", "create"}, {"game", "Words.json"}, {"maxPlayers", 50}});
    EXPECT_FALSE(server.lastFrame(1, "error").is_null());
    server.sendFrame(1, {{"type", "create"}, {"game", "../../etc/passwd"}, {"maxPlayers", 2}});
    EXPECT_FALSE(server.lastFrame(1, "error").is_null());
}

TEST_F(WebTest, APhoneCanComeBack) {
    open(1, "Olive");
    const std::string code = create(1);
    open(2, "Ann");
    join(2, code);
    const std::string secret = token(2);
    server.sendFrame(1, {{"type", "start"}});
    server.disconnect(2);
    EXPECT_EQ(server.lastFrame(1, "session")["players"][0]["away"], true);

    // Nobody else can take the name while Ann is away
    open(3);
    server.sendFrame(3, {{"type", "name"}, {"name", "ann"}});
    EXPECT_FALSE(server.lastFrame(3, "error").is_null());

    server.wait(30);
    open(4);
    server.sendFrame(4, {{"type", "resume"}, {"code", code}, {"token", secret}});
    EXPECT_EQ(server.lastFrame(4, "named")["name"], "Ann");
    EXPECT_EQ(server.lastFrame(4, "session")["you"]["role"], "player");
    const json prompt = server.lastFrame(4, "prompt");
    EXPECT_EQ(prompt["seconds"], 70);
    server.sendFrame(4, {{"type", "answer"}, {"id", prompt["id"]}, {"value", "back"}});
    EXPECT_EQ(server.lastFrame(4, "message")["text"], "Words: back");
}

TEST_F(WebTest, TheMainScreenCanComeBack) {
    open(1, "Olive");
    const std::string code = create(1), secret = token(1);
    open(2, "Ann");
    join(2, code);
    server.sendFrame(1, {{"type", "start"}});
    // The page is opened again before the server notices that the first one is gone
    open(3);
    server.sendFrame(3, {{"type", "resume"}, {"code", code}, {"token", secret}});
    EXPECT_FALSE(server.lastFrame(1, "left").is_null());
    EXPECT_EQ(server.lastFrame(3, "session")["you"]["owner"], true);
    EXPECT_EQ(server.lastFrame(3, "message")["text"], "Round 1");
    server.disconnect(1);
    EXPECT_NE(server.gem.findSession(code), nullptr);
}

TEST_F(WebTest, SomeoneWhoStaysAwayLosesTheirSeat) {
    open(1, "Olive");
    const std::string code = create(1);
    open(2, "Ann");
    join(2, code);
    const std::string secret = token(2);
    server.disconnect(2);
    server.wait(61);
    EXPECT_EQ(server.gem.findSession(code)->count(SeatRole::Player), 0);
    open(3);
    server.sendFrame(3, {{"type", "resume"}, {"code", code}, {"token", secret}});
    EXPECT_FALSE(server.lastFrame(3, "left").is_null());
    server.sendFrame(3, {{"type", "resume"}, {"code", code}, {"token", ""}});
    EXPECT_FALSE(server.lastFrame(3, "left").is_null());

    server.disconnect(1);
    server.wait(61);
    EXPECT_EQ(server.gem.findSession(code), nullptr);
}

TEST_F(WebTest, TextAndWebClientsPlayTogether) {
    open(1, "Olive");
    const std::string code = create(1);
    server.joinServer(2, "Ann");
    server.say(2, "/join " + code);
    server.say(2, "1");
    server.sendFrame(1, {{"type", "start"}});
    EXPECT_TRUE(contains(server.read(2), "A word?"));
    server.say(2, "/hey");
    EXPECT_EQ(server.lastFrame(1, "message")["text"], "Words: hey");
    server.sendFrame(1, {{"type", "chat"}, {"text", "well done"}});
    EXPECT_TRUE(contains(server.read(2), "Olive: well done"));
    EXPECT_EQ(server.lastFrame(1, "chat")["from"], "Olive");
}
