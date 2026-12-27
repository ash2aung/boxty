#include <gtest/gtest.h>
#include "GameSession.h"
#include "GameState.h"
#include "User.h"
#include "GameSpecification.h"
#include <memory>

TEST(GameStateIntegrationTest, InitializesFromSpecAndHandlesPlayers) {
    // Create a minimal GameSpecification
    auto spec = std::make_shared<GameSpecification>();
    spec->name = "IntegrationTestGame";
    spec->variables = ValueTypeWrapper(
    std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{
        {"round", ValueTypeWrapper(0)}
    });
    spec->perPlayer = ValueTypeWrapper(
        std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{
            {"score", ValueTypeWrapper(0)}
        });
    spec->perAudience = ValueTypeWrapper(
        std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{
            {"viewCount", ValueTypeWrapper(0)}
        });

    GameSession session("INT01", networking::Connection{}, spec, 4, 3);
    session.gameState().initializeFromSpec();

    EXPECT_TRUE(session.gameState().hasSpec());
    EXPECT_EQ(&session.gameState().getSpec(), spec.get());

    auto& vars = session.gameState().getVariables();
    auto& varMap = GameState::getOrCreateMap(vars);
    EXPECT_NE(varMap.find("round"), varMap.end());
    User player("drish");
    User audience("kitty");
    session.gameState().addPlayer(player);
    session.gameState().addAudience(audience);

    auto& pp = session.gameState().getPerPlayer();
    auto& ppMap = GameState::getOrCreateMap(pp);
    EXPECT_NE(ppMap.find("drish"), ppMap.end());

    auto& pa = session.gameState().getPerAudience();
    auto& paMap = GameState::getOrCreateMap(pa);
    EXPECT_NE(paMap.find("kitty"), paMap.end());
}