#include <gtest/gtest.h>
#include "ListOperations.h"

using List = ListOperations::List;
using Value = ListOperations::Value;
using MapType = ListOperations::MapType;

class ListOperationsTest : public ::testing::Test {
};

// Extend //
TEST_F(ListOperationsTest, ExtendAppendsItems) {
    List cards = {"Ace", "King"};
    ListOperations::extend(cards, {"Queen", "Jack"});

    ASSERT_EQ(cards.size(), 4);
    EXPECT_EQ(std::get<std::string>(cards[0]), "Ace");
    EXPECT_EQ(std::get<std::string>(cards[3]), "Jack");
}

TEST_F(ListOperationsTest, ExtendEmptyListAddsElements) {
    List empty;
    List intList = {1,2,3};
    ListOperations::extend(empty, intList);

    ASSERT_EQ(empty.size(), intList.size());
    EXPECT_EQ(empty, intList);
}

// Reverse //
TEST_F(ListOperationsTest, ReverseReversesList) {
    List numbers = {1, 2, 3};
    ListOperations::reverse(numbers);

    ASSERT_EQ(std::get<int>(numbers[0]), 3);
    ASSERT_EQ(std::get<int>(numbers[2]), 1);
}

TEST_F(ListOperationsTest, ReverseListWithOneItem) {
    int value = 1;
    List oneItem = {value};
    ListOperations::reverse(oneItem);

    ASSERT_EQ(oneItem.size(), 1);
    EXPECT_EQ(std::get<int>(oneItem[0]), value);
}

// Shuffle //
TEST_F(ListOperationsTest, ShuffleWithoutSeedIsRandom) {
    List letters = {"A", "B", "C", "D"};
    auto original = letters;

    ListOperations::shuffle(letters);
    EXPECT_EQ(letters.size(), original.size());

    // Check that shuffling keeps all elements
    std::vector<std::string> originalStr, shuffledStr;
    for (auto& v : original) originalStr.push_back(std::get<std::string>(v));
    for (auto& v : letters)  shuffledStr.push_back(std::get<std::string>(v));

    std::ranges::sort(originalStr);
    std::ranges::sort(shuffledStr);
    EXPECT_EQ(originalStr, shuffledStr);
}

TEST_F(ListOperationsTest, ShuffleWithSeedIsDeterministic) {
    List list = {1, 2, 3, 4, 5};
    List expected = {5, 1, 3, 4, 2};

    ListOperations::shuffle(list, 42);

    EXPECT_EQ(list, expected);
}

// Sort //
TEST_F(ListOperationsTest, SortNumbersAscending) {
    List unsorted = {5, 3, 1, 4, 2};
    List sorted = {1, 2, 3, 4, 5};
    ListOperations::sort(unsorted);

    EXPECT_EQ(unsorted, sorted);
}

TEST_F(ListOperationsTest, SortStringsAlphabetically) {
    List unsorted = {"King", "Ace", "Queen"};
    List sorted = {"Ace", "King", "Queen"};
    ListOperations::sort(unsorted);

    EXPECT_EQ(unsorted, sorted);
}

// Sort By Key //
TEST_F(ListOperationsTest, SortByKeyString) {
    List players = {
        MapType{{"name", "Charlie"}},
        MapType{{"name", "Alice"}},
        MapType{{"name", "Bob"}}
    };

    List expected = {
        MapType{{"name", "Alice"}},
        MapType{{"name", "Bob"}},
        MapType{{"name", "Charlie"}}
    };

    ListOperations::sort(players, "name");

    EXPECT_EQ(players, expected);
}

TEST_F(ListOperationsTest, SortByKeyInt) {
    List cards = {
        MapType{{"rank", 2}, {"suit", "hearts"}},
        MapType{{"rank", 1}, {"suit", "spades"}},
        MapType{{"rank", 3}, {"suit", "clubs"}}
    };

    List expected = {
        MapType{{"rank", 1}, {"suit", "spades"}},
        MapType{{"rank", 2}, {"suit", "hearts"}},
        MapType{{"rank", 3}, {"suit", "clubs"}}
    };

    ListOperations::sort(cards, "rank");

    EXPECT_EQ(cards, expected);
}

// Deal //
TEST_F(ListOperationsTest, DealDistributesCardsToPlayers) {
    List deck = {"Ace", "King", "Queen", "Jack"};
    List aExpected = {"Ace", "Queen"};
    List bExpected = {"King", "Jack"};
    std::vector<std::string> players = {"Alice", "Bob"};
    std::map<std::string, List> lists;

    ListOperations::deal(lists, 2, players, deck);

    EXPECT_EQ(lists["Alice"].size(), 2);
    EXPECT_EQ(lists["Bob"].size(), 2);
    EXPECT_EQ(lists["Alice"], aExpected);
    EXPECT_EQ(lists["Bob"], bExpected);
}

TEST_F(ListOperationsTest, DealThrowsOnNegativeCount) {
    List deck = {"Ace", "King", "Queen", "Jack"};
    std::vector<std::string> players = {"Alice", "Bob"};
    std::map<std::string, List> lists;

    EXPECT_THROW(ListOperations::deal(lists, -1, players, deck), std::invalid_argument);
}

// Discard //
TEST_F(ListOperationsTest, DiscardRemovesItemsFromFront) {
    List deck = {"Ace", "King", "Queen"};
    ListOperations::discard(2, deck);

    ASSERT_EQ(deck.size(), 1);
    EXPECT_EQ(std::get<std::string>(deck[0]), "Queen");
}

TEST_F(ListOperationsTest, DiscardAllClearsList) {
    List deck = {"Ace", "King", "Queen"};
    ListOperations::discard(5, deck);

    EXPECT_TRUE(deck.empty());
}

TEST_F(ListOperationsTest, DiscardThrowsOnNegativeCount) {
    List deck = {"Ace", "King", "Queen"};
    EXPECT_THROW(ListOperations::discard(-1, deck), std::invalid_argument);
}

TEST_F(ListOperationsTest, DiscardZeroDoesNothing) {
    List deck = {"Ace", "King", "Queen"};
   auto originalSize = deck.size();
   ListOperations::discard(0, deck);
   EXPECT_EQ(deck.size(), originalSize);
}
