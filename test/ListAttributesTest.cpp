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
    List cakes;

    void SetUp() override {
        weapons = WrapList(
            Map{{"name", Wrap("Rock")}, {"beats", Wrap("Scissors")}},
            Map{{"name", Wrap("Paper")}, {"beats", Wrap("Rock")}},
            Map{{"name", Wrap("Scissors")}, {"beats", Wrap("Paper")}}
        );

        numbers = WrapList(1,2,3,4);

        strings = WrapList("apple", "banana", "coconut");

        cakes = WrapList("vanilla", "chocolate", "red velvet", "cookies and cream");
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
TEST_F(ListAttributesTest, CollectFiltersInts) {
    auto result = ListOperations::collect(numbers, [](const ValueTypeWrapper& value) {
        return (boost::variant2::get<int>(value.value)%2) == 0;
    });

    ASSERT_EQ(result.size(), 2);
    EXPECT_EQ(boost::variant2::get<int>(result[0].get().value), 2);
    EXPECT_EQ(boost::variant2::get<int>(result[1].get().value), 4);

}

TEST_F(ListAttributesTest, CollectFiltersStrings) {
    auto result = ListOperations::collect(cakes, [](const ValueTypeWrapper& value) {
        const auto& string = boost::variant2::get<std::string>(value.value);
        return string.starts_with("c");
    });

    ASSERT_EQ(result.size(), 2);
    EXPECT_EQ(boost::variant2::get<std::string>(result[0].get().value), "chocolate");
    EXPECT_EQ(boost::variant2::get<std::string>(result[1].get().value), "cookies and cream");

}

TEST_F(ListAttributesTest, CollectOnEmptyListReturnsEmpty) {
    List empty;
    auto result = ListOperations::collect(empty, [](const ValueTypeWrapper&) {
        return true;
    });

    EXPECT_TRUE(result.empty());
}

TEST_F(ListAttributesTest, CollectReturnsEmptyListIfPredicateIsNull) {
    auto result = ListOperations::collect(numbers, nullptr);

    EXPECT_TRUE(result.empty());
}

TEST_F(ListAttributesTest, CollectReturnsEmptyListIfPredicateFiltersEverythingOut) {
    auto result = ListOperations::collect(numbers, [](const ValueTypeWrapper& value) {
        return boost::variant2::get<int>(value.value) == 0;
    });

    EXPECT_TRUE(result.empty());
}