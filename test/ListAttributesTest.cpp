#include <gtest/gtest.h>
#include "ListOps.h"

using List = ValueTypeWrapper::List;
using Value = ValueType;
using Map = ValueTypeWrapper::Map;

class ListAttributesTest : public ::testing::Test {
protected:
    List weapons;
    List numbers;
    List strings;

    void SetUp() override {
        weapons = WrapList(
            Map{{"name", Wrap("Rock")}, {"beats", Wrap("Scissors")}},
            Map{{"name", Wrap("Paper")}, {"beats", Wrap("Rock")}},
            Map{{"name", Wrap("Scissors")}, {"beats", Wrap("Paper")}}
        );

        numbers = WrapList(1,2,3,4);

        strings = WrapList("apple", "banana", "coconut");
    }
};

// Size //
TEST_F(ListAttributesTest, SizeReturnsListSize) {
    EXPECT_EQ(ListOperations::size(weapons), 3);
    EXPECT_EQ(ListOperations::size(numbers), 4);
    EXPECT_EQ(ListOperations::size({}), 0);
}

// Elements //
TEST_F(ListAttributesTest, ElementsReturnsListElements) {
    auto elements = ListOperations::elements(weapons);
    ASSERT_EQ(elements.size(), 3);

    const auto& firstMap = boost::variant2::get<Map>(elements[0].get().value);
    EXPECT_EQ(boost::variant2::get<std::string>(firstMap.at("name").get().value), "Rock");
}

// Elements By Key //
TEST_F(ListAttributesTest, ElementsByKeyReturnsSublist) {
    List names = ListOperations::elementsByKey(weapons, "name");

    ASSERT_EQ(names.size(), 3);
    EXPECT_EQ(boost::variant2::get<std::string>(names[0].get().value), "Rock");
    EXPECT_EQ(boost::variant2::get<std::string>(names[1].get().value), "Paper");
    EXPECT_EQ(boost::variant2::get<std::string>(names[2].get().value), "Scissors");
}

TEST_F(ListAttributesTest, ElementsByKeyReturnsEmptyListIfKeyNotFound) {
    List invalid = ListOperations::elementsByKey(weapons, "invalid");
    EXPECT_TRUE(invalid.empty());
}

// Contains //
TEST_F(ListAttributesTest, ContainsNumberListReturnsTrueIfPresent) {
    EXPECT_TRUE(ListOperations::contains(numbers, 3));
    EXPECT_FALSE(ListOperations::contains(numbers, 0));
}

TEST_F(ListAttributesTest, ContainsStringListReturnsTrueIfPresent) {
    EXPECT_TRUE(ListOperations::contains(strings, "apple"));
    EXPECT_FALSE(ListOperations::contains(strings, "orange"));
}

TEST_F(ListAttributesTest, ContainsMapListReturnsTrueIfKeyValuePresent) {
    EXPECT_TRUE(ListOperations::contains(weapons, std::string("Scissors")));
    EXPECT_FALSE(ListOperations::contains(weapons, std::string("Pencil")));
}

// Collect //
// TODO: Add test cases for collect