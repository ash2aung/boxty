#include <gtest/gtest.h>
#include "ControlStructures.h"

// Utility function -- may move to ValueType.h
template <typename T>
T& getType(Value& v) {
    return std::get<T>(v);
}


class ControlStructuresTest : public ::testing::Test {
protected:
    List testList;
    void SetUp() override {
        testList = {1, 2, 3, 4, 5};
    }
};

TEST_F(ControlStructuresTest, ForEach) {
    TwoArgFunc multiplyTwoInts = [](List& args, Value& expression) {
        getType<int>(expression) *= getType<int>(args[0]); 
        return std::monostate();
    };
    TwoArgFunc addTwoInts = [](List& args, Value& expression) { 
        getType<int>(expression) += getType<int>(args[0]);
        return std::monostate();
    };
    
    List args = {2};
    RefList argList = args;
    TwoArgStatement multiply {multiplyTwoInts, argList};
    TwoArgStatement add {addTwoInts, argList};
    std::vector<TwoArgStatement> body = {multiply, add};

    ControlStructures::forEach(body, testList);

    EXPECT_EQ(getType<int>(testList[0]), 4);
    EXPECT_EQ(getType<int>(testList[1]), 6);
    EXPECT_EQ(getType<int>(testList[2]), 8);
    EXPECT_EQ(getType<int>(testList[3]), 10);
    EXPECT_EQ(getType<int>(testList[4]), 12);
}

TEST_F(ControlStructuresTest, GeneralLooping) {
    int counter = 0; // used in the capture to make sure the lambda has run twice

    Func incrementFirst = [&counter](List& list) {
        list[0] = getType<int>(list[0]) + 1;
        counter++;
        return std::monostate();
    };
    RefList intList = testList;

    Statement incStmt{incrementFirst, intList};
    VecStatement body = {incStmt};

    Func condition = [](List& list) { return getType<int>(list[0]) < 3; };

    Statement loopCond{condition, intList};

    ControlStructures::generalLooping(body, loopCond);

    EXPECT_EQ(getType<int>(testList[0]), 3);
    EXPECT_EQ(counter, 2); // make sure the lambda runs twice
}

TEST_F(ControlStructuresTest, MatchExecutes) {
    int ranIndex = -1;

    Func isOne = [](List& args) { return getType<int>(args[0]) == 1; };
    Func isTwo = [](List& args) { return getType<int>(args[0]) == 2; };
    Func isThree = [](List& args) { return getType<int>(args[0]) == 3; };

    Func setOne = [&ranIndex](List&) { 
        ranIndex = 1; 
        return true; 
    };

    Func setTwo = [&ranIndex](List&) { 
        ranIndex = 2; 
        return true; 
    };

    Func setThree = [&ranIndex](List&) { 
        ranIndex = 3; 
        return true; 
    };

    List val1 = {1};
    RefList v1 = val1;

    List val2 = {2};
    RefList v2 = val2;

    List val3 = {3};
    RefList v3 = val3;

    VecStatement body0 = { Statement{setOne, v1} };
    VecStatement body1 = { Statement{setTwo, v2} };
    VecStatement body2 = { Statement{setThree, v3} };

    std::vector<MatchCandidate> matches = {
        { Statement{isOne, v1}, body0 },
        { Statement{isTwo, v2}, std::ref(body1) },
        { Statement{isThree, v3}, std::ref(body2) }
    };

    ControlStructures::match(matches);
    EXPECT_EQ(ranIndex, 1);


    val1 = {-1};
    ranIndex = -1;
    ControlStructures::match(matches);
    EXPECT_EQ(ranIndex, 2);
}