#include <gtest/gtest.h>
#include "ListOps.h"

using List = OldValueType::List;
using Value = OldValueType::Value;
using MapType = OldValueType::MapType;

class ListAttributesTest : public ::testing::Test {
protected:
    List weapons;
    List numbers;
    List strings;

    void SetUp() override {
        weapons = {
            MapType{{"name", std::string("Rock")}, {"beats", std::string("Scissors")}},
            MapType{{"name", std::string("Paper")}, {"beats", std::string("Rock")}},
            MapType{{"name", std::string("Scissors")}, {"beats", std::string("Paper")}}
        };

        numbers = {1,2,3,4};

        strings = {"apple", "banana", "coconut"};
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

    const auto& firstMap = std::get<MapType>(elements[0]);
    EXPECT_EQ(std::get<std::string>(firstMap.at("name")), "Rock");
}

// Elements By Key //
TEST_F(ListAttributesTest, ElementsByKeyReturnsSublist) {
    List names = ListOperations::elementsByKey(weapons, "name");

    ASSERT_EQ(names.size(), 3);
    EXPECT_EQ(std::get<std::string>(names[0]), "Rock");
    EXPECT_EQ(std::get<std::string>(names[1]), "Paper");
    EXPECT_EQ(std::get<std::string>(names[2]), "Scissors");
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