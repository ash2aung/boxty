#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <unistd.h>
#include "GameCatalog.h"
#include "ServerConfig.h"

namespace fs = std::filesystem;

class CatalogTest : public ::testing::Test {
protected:
    fs::path folder = fs::temp_directory_path() / ("boxty_catalog_" + std::to_string(::getpid()));
    void SetUp() override { fs::create_directories(folder); }
    void TearDown() override { fs::remove_all(folder); }
    void write(const std::string& name, const std::string& text) { std::ofstream(folder / name) << text; }
};

TEST_F(CatalogTest, EveryShippedGameIsValid) {
    GameCatalog catalog;
    catalog.load(SHIPPED_SPECS);
    for (const auto& problem : catalog.problems()) ADD_FAILURE() << problem;
    EXPECT_GE(catalog.games().size(), 6u);
    EXPECT_NE(catalog.find("RockPaperScissors.game"), nullptr);
    EXPECT_NE(catalog.find("RockPaperScissors.json"), nullptr);
    EXPECT_EQ(catalog.find("Nothing.json"), nullptr);
}

TEST_F(CatalogTest, ABrokenGameIsSkippedWithAReason) {
    fs::copy(TEST_SPECS "/CourseExample.json", folder / "Good.json");
    write("Bad.json", "{");
    write("Worse.game", "configuration { }");
    write("notes.txt", "not a game");
    GameCatalog catalog;
    catalog.load(folder);
    EXPECT_EQ(catalog.games().size(), 1u);
    ASSERT_EQ(catalog.problems().size(), 2u);
    EXPECT_TRUE(catalog.problems()[0].starts_with("Bad.json: "));
    EXPECT_TRUE(catalog.problems()[1].starts_with("Worse.game: "));
}

TEST_F(CatalogTest, OnlyTheNamedGames) {
    GameCatalog catalog;
    catalog.load(TEST_SPECS, {"CourseExample.json", "Missing.json"});
    EXPECT_EQ(catalog.games().size(), 1u);
    EXPECT_EQ(catalog.problems().size(), 1u);
}

TEST_F(CatalogTest, ServerConfig) {
    write("server.json", R"({"port": 5000, "page": "p.html", "games": {"folder": "g", "files": ["A.json"]}})");
    const auto config = readServerConfig(folder / "server.json");
    EXPECT_EQ(config.port, 5000);
    EXPECT_EQ(config.page, fs::absolute(folder) / "p.html");
    EXPECT_EQ(config.gamesFolder, fs::absolute(folder) / "g");
    EXPECT_EQ(config.gameFiles, std::vector<std::string>{"A.json"});

    write("empty.json", "{}");
    EXPECT_EQ(readServerConfig(folder / "empty.json").port, 4002);
    for (const char* wrong : {"[]", "{", R"({"port": 0})", R"({"port": "x"})", R"({"prot": 1})", R"({"games": {"files": 3}})"}) {
        write("wrong.json", wrong);
        EXPECT_THROW(readServerConfig(folder / "wrong.json"), std::runtime_error) << wrong;
    }
    EXPECT_THROW(readServerConfig(folder / "none.json"), std::runtime_error);
}
