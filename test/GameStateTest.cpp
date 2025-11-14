#include <gtest/gtest.h>
#include "GameState.h"
#include "User.h"
#include "GameSpecification.h"
#include <iostream>

class GameStateTests : public ::testing::Test
{
protected:
    GameStateTests()
    {
        spec = std::make_shared<GameSpecification>();
        spec->name = "RockPaperScissors";
        spec->player_range = {2, 4};
        spec->audience = false;
        spec->variables = ValueTypeWrapper(
            std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{});
        spec->constants = ValueTypeWrapper(
            std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{});
        spec->perPlayer = ValueTypeWrapper(
            std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{});
        spec->perAudience = ValueTypeWrapper(
            std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{});

        // variables { winners: [] }
        std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> vars;
        vars["winners"] = ValueTypeWrapper(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>{});
        spec->variables = ValueTypeWrapper(vars);

        // per-player { wins: 0 }
        std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> perPlayer;
        perPlayer["wins"] = ValueTypeWrapper(0);
        spec->perPlayer = ValueTypeWrapper(perPlayer);

        // per-audience {}
        std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> perAudience;
        spec->perAudience = ValueTypeWrapper(perAudience);

        gameState = std::make_unique<GameState>(spec);
    }

    void TearDown() override{
         gameState.reset();
    }

    std::shared_ptr<GameSpecification> spec;
    std::unique_ptr<GameState> gameState;
};

TEST_F(GameStateTests, VerifySpecificationAttachment)
{
    EXPECT_EQ(gameState->getSpec().name, "RockPaperScissors");
    EXPECT_EQ(gameState->getSpec().player_range.first, 2);
    EXPECT_EQ(gameState->getSpec().player_range.second, 4);
}

TEST_F(GameStateTests, VerifyVariablesInitialization)
{
    auto& varsMap = GameState::getOrCreateMap(gameState->getVariables());
    EXPECT_TRUE(varsMap.contains("winners"));
    EXPECT_TRUE(boost::variant2::holds_alternative<
        std::vector<boost::recursive_wrapper<ValueTypeWrapper>>
    >(varsMap["winners"].get().value));
}

TEST_F(GameStateTests, DeepCopyOfVariables)
{
    auto& varsMap = GameState::getOrCreateMap(gameState->getVariables());
    varsMap["winners"] = ValueTypeWrapper(
        std::vector<boost::recursive_wrapper<ValueTypeWrapper>>{
            ValueTypeWrapper(std::string("Drish"))
        }
    );

    const auto& specVars = boost::variant2::get<
        std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(spec->variables.value);
    auto& gsList = boost::variant2::get<
        std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(varsMap["winners"].get().value);
    auto& specList = boost::variant2::get<
        std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(specVars.at("winners").get().value);

    EXPECT_EQ(gsList.size(), 1);
    EXPECT_TRUE(specList.empty());
}

TEST_F(GameStateTests, AddAndRemovePlayer)
{
    User player("Drish");
    gameState->addPlayer(player);

    auto& perPlayerMap = GameState::getOrCreateMap(gameState->getPerPlayer());
    EXPECT_TRUE(perPlayerMap.contains("Drish"));

    gameState->removePlayer("Drish");
    EXPECT_FALSE(perPlayerMap.contains("Drish"));
}

TEST_F(GameStateTests, VerifyAudienceIsEmptyByDefault)
{
    auto& audMap = GameState::getOrCreateMap(gameState->getPerAudience());
    EXPECT_TRUE(audMap.empty());
}