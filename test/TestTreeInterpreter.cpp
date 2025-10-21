#include <gtest/gtest.h>
#include "TreeInterpreter.h"
#include <iostream>
#include <string>

class TreeInterpreterTests : public::testing::Test {

    protected:
        TreeInterpreterTests(){
            tree1 = new TreeInterpreter();
            tree2 = new TreeInterpreter();
        }
    
    TreeInterpreter* tree1;
    TreeInterpreter* tree2;
};

TEST_F(TreeInterpreterTests, retrieveSpecificationPath){


    // to minimize the path looked at (tga, October 20)
    std::string newpath = tree2->getGameSpecPath("RockPaperScissors.txt");
    size_t pos = newpath.find("bin/");
    if (pos != std::string::npos) {
        newpath = newpath.substr(pos);
    }
//  std::string newpath =  tree1->getGameSpecPath("RockPaperScissors.txt");

    EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
}
TEST_F(TreeInterpreterTests, parseGameSpecs){


    // to minimize the path looked at (tga, October 20)
    std::string newpath = tree2->getGameSpecPath("RockPaperScissors.txt");
    size_t pos = newpath.find("bin/");
    if (pos != std::string::npos) {
        newpath = newpath.substr(pos);
    }
    //  std::string newpath =  tree2->getGameSpecPath("RockPaperScissors.txt");

    EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
    ts::Tree tree = tree2->parseGameSpec(newpath);
    ts::Node node = tree.getRootNode();
    ts::Extent<uint32_t> range = node.getByteRange();
    uint32_t end = range.end;
    EXPECT_EQ(end, 1294);
}