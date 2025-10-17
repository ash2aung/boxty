#include <gtest/gtest.h>
#include "ListOps.h"

class ListOperationsTest : public ::testing::Test {
protected:
    ListOperations listOps;

    void SetUp() override {
        listOps.lists.clear();
    }
};

// Extend //
TEST_F(ListOperationsTest, ExtendAppendsItems) {
    listOps.lists["cards"] = {"Ace", "King"};
    listOps.extend("cards", {"Queen", "Jack"});

    auto& cards = listOps.lists["cards"];
    ASSERT_EQ(cards.size(), 4);
    EXPECT_EQ(std::get<std::string>(cards[0]), "Ace");
    EXPECT_EQ(std::get<std::string>(cards[3]), "Jack");
}

// Reverse //
TEST_F(ListOperationsTest, ReverseReversesList) {
    listOps.lists["numbers"] = {1, 2, 3};
    listOps.reverse("numbers");

    auto& nums = listOps.lists["numbers"];
    ASSERT_EQ(std::get<int>(nums[0]), 3);
    ASSERT_EQ(std::get<int>(nums[2]), 1);
}

// Shuffle //
TEST_F(ListOperationsTest, ShuffleChangesOrder) {
    listOps.lists["letters"] = {"A", "B", "C", "D"};
    auto before = listOps.lists["letters"];
    listOps.shuffle("letters");
    auto after = listOps.lists["letters"];

    // Check that shuffling keeps all elements
    std::vector<std::string> beforeStr, afterStr;
    for (auto& v : before) beforeStr.push_back(std::get<std::string>(v));
    for (auto& v : after)  afterStr.push_back(std::get<std::string>(v));

    std::ranges::sort(beforeStr);
    std::ranges::sort(afterStr);
    EXPECT_EQ(beforeStr, afterStr);
}

// Sort //
TEST_F(ListOperationsTest, SortStringsAlphabetically) {
    listOps.lists["cards"] = {"King", "Ace", "Queen"};
    listOps.sort("cards");

    auto& cards = listOps.lists["cards"];
    EXPECT_EQ(std::get<std::string>(cards[0]), "Ace");
    EXPECT_EQ(std::get<std::string>(cards[2]), "Queen");
}

// Sort By Key //
TEST_F(ListOperationsTest, SortByKey) {
    listOps.lists["players"] = {
        std::map<std::string, std::string>{{"name", "Charlie"}},
        std::map<std::string, std::string>{{"name", "Alice"}},
        std::map<std::string, std::string>{{"name", "Bob"}}
    };

    listOps.sort("players", "name");
    auto& players = listOps.lists["players"];

    EXPECT_EQ(players.size(), 3);
    EXPECT_EQ((std::get<std::map<std::string, std::string>>(players[0]).at("name")), "Alice");
    EXPECT_EQ((std::get<std::map<std::string, std::string>>(players[2]).at("name")), "Charlie");
}

// Deal //
TEST_F(ListOperationsTest, DealDistributesCardsToPlayers) {
    listOps.lists["deck"] = {"Ace", "King", "Queen", "Jack"};
    std::vector<std::string> players = {"p1", "p2"};
    listOps.deal(3, players, listOps.lists["deck"]);

    auto& p1 = listOps.lists["p1"];
    auto& p2 = listOps.lists["p2"];

    EXPECT_EQ(p1.size(), 2);
    EXPECT_EQ(p2.size(), 1);
    EXPECT_EQ(std::get<std::string>(p1[0]), "Ace");
}

// Discard //
TEST_F(ListOperationsTest, DiscardRemovesItemsFromFront) {
    listOps.lists["deck"] = {"Ace", "King", "Queen"};
    listOps.discard(2, "deck");

    auto& deck = listOps.lists["deck"];
    ASSERT_EQ(deck.size(), 1);
    EXPECT_EQ(std::get<std::string>(deck[0]), "Queen");
}

TEST_F(ListOperationsTest, DiscardAllClearsList) {
    listOps.lists["deck"] = {"Ace", "King"};
    listOps.discard(5, "deck");

    EXPECT_TRUE(listOps.lists["deck"].empty());
}
