#include <gtest/gtest.h>
#include "ListOps.h"

using List = ValueTypeWrapper::List;
using Value = ValueType;
using Map = ValueTypeWrapper::Map;

class ListOperationsTest : public ::testing::Test {
protected:
    List cards;
    List cardsExtend;
    List deck;
    List letters;
    List numbers;
    List players;


    void SetUp() override {
        cards = WrapList(
            Map{{"rank", Wrap(2)}, {"suit", Wrap("hearts")}},
            Map{{"rank", Wrap(1)}, {"suit", Wrap("spades")}},
            Map{{"rank", Wrap(3)}, {"suit", Wrap("clubs")}}
        );

        deck = WrapList("Ace", "King", "Queen", "Jack");

        letters = WrapList("A", "B", "C", "D");

        numbers = WrapList(1,2,3,4,5);

        players = WrapList(
            Map{{"name", Wrap("Charlie")}},
            Map{{"name", Wrap("Alice")}},
            Map{{"name", Wrap("Bob")}}
        );

    }
};

// Extend //
TEST_F(ListOperationsTest, ExtendAppendsItems) {
    List list = WrapList("Ace", "King");
    List extend = WrapList("Queen", "Jack");
    ListOperations::extend(list, extend);

    ASSERT_EQ(list.size(), 4);
    EXPECT_EQ(boost::variant2::get<std::string>(list[0].get().value), "Ace");
    EXPECT_EQ(boost::variant2::get<std::string>(list[3].get().value), "Jack");
}

TEST_F(ListOperationsTest, ExtendEmptyListAddsElements) {
    List empty;
    ListOperations::extend(empty, numbers);

    ASSERT_EQ(empty.size(), numbers.size());
    EXPECT_EQ(empty, numbers);
}

// Reverse //
TEST_F(ListOperationsTest, ReverseReversesList) {
    ListOperations::reverse(numbers);

    ASSERT_EQ(boost::variant2::get<int>(numbers[0].get().value), 5);
    ASSERT_EQ(boost::variant2::get<int>(numbers[4].get().value), 1);
}

TEST_F(ListOperationsTest, ReverseListWithOneItem) {
    int value = 1;
    List oneItem = WrapList(value);
    ListOperations::reverse(oneItem);

    ASSERT_EQ(oneItem.size(), 1);
    EXPECT_EQ(boost::variant2::get<int>(oneItem[0].get().value), value);
}

// Shuffle //
TEST_F(ListOperationsTest, ShuffleWithoutSeedIsRandom) {
    auto original = letters;

    ListOperations::shuffle(letters);
    EXPECT_EQ(letters.size(), original.size());

    // Check that shuffling keeps all elements
    std::vector<std::string> originalStr, shuffledStr;
    for (auto& v : original) originalStr.push_back(boost::variant2::get<std::string>(v.get().value));
    for (auto& v : letters)  shuffledStr.push_back(boost::variant2::get<std::string>(v.get().value));

    std::ranges::sort(originalStr);
    std::ranges::sort(shuffledStr);
    EXPECT_EQ(originalStr, shuffledStr);
}

TEST_F(ListOperationsTest, ShuffleWithSeedIsDeterministic) {
    // The order itself depends on the standard library, but a seed always gives the same one
    List again = numbers;

    ListOperations::shuffle(numbers, 42);
    ListOperations::shuffle(again, 42);

    EXPECT_EQ(numbers, again);
}

// Sort //
TEST_F(ListOperationsTest, SortNumbersAscending) {
    List unsorted = WrapList(5, 3, 1, 4, 2);
    List sorted = WrapList(1, 2, 3, 4, 5);
    ListOperations::sort(unsorted);

    EXPECT_EQ(unsorted, sorted);
}

TEST_F(ListOperationsTest, SortStringsAlphabetically) {
    List unsorted = WrapList("King", "Ace", "Queen");
    List sorted = WrapList("Ace", "King", "Queen");
    ListOperations::sort(unsorted);

    EXPECT_EQ(unsorted, sorted);
}

// Sort By Key //
TEST_F(ListOperationsTest, SortByKeyString) {
    List expected = WrapList (
        Map{{"name", Wrap("Alice")}},
        Map{{"name", Wrap("Bob")}},
        Map{{"name", Wrap("Charlie")}}
    );

    ListOperations::sort(players, "name");

    EXPECT_EQ(players, expected);
}

TEST_F(ListOperationsTest, SortByKeyInt) {
    List expected = WrapList (
        Map{{"rank", Wrap(1)}, {"suit", Wrap("spades")}},
        Map{{"rank", Wrap(2)}, {"suit", Wrap("hearts")}},
        Map{{"rank", Wrap(3)}, {"suit", Wrap("clubs")}}
    );

    ListOperations::sort(cards, "rank");

    EXPECT_EQ(cards, expected);
}

// Deal //
TEST_F(ListOperationsTest, DealDistributesCardsToPlayers) {
    List aExpected = WrapList("Ace", "Queen");
    List bExpected = WrapList("King", "Jack");
    std::vector<std::string> players = {"Alice", "Bob"};
    std::map<std::string, List> lists;

    ListOperations::deal(lists, 2, players, deck);

    EXPECT_EQ(lists["Alice"].size(), 2);
    EXPECT_EQ(lists["Bob"].size(), 2);
    EXPECT_EQ(lists["Alice"], aExpected);
    EXPECT_EQ(lists["Bob"], bExpected);
}

TEST_F(ListOperationsTest, DealThrowsOnNegativeCount) {
    std::vector<std::string> players = {"Alice", "Bob"};
    std::map<std::string, List> lists;

    EXPECT_THROW(ListOperations::deal(lists, -1, players, deck), std::invalid_argument);
}

// Discard //
TEST_F(ListOperationsTest, DiscardRemovesItemsFromFront) {
    auto originalSize = deck.size();
    ListOperations::discard(2, deck);

    ASSERT_EQ(deck.size(), originalSize-2);
    EXPECT_EQ(boost::variant2::get<std::string>(deck[0].get().value), "Queen");
}

TEST_F(ListOperationsTest, DiscardAllClearsList) {
    ListOperations::discard(deck.size(), deck);

    EXPECT_TRUE(deck.empty());
}

TEST_F(ListOperationsTest, DiscardThrowsOnNegativeCount) {
    EXPECT_THROW(ListOperations::discard(-1, deck), std::invalid_argument);
}

TEST_F(ListOperationsTest, DiscardZeroDoesNothing) {
   auto originalSize = deck.size();
   ListOperations::discard(0, deck);
   EXPECT_EQ(deck.size(), originalSize);
}
