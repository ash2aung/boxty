#include <gtest/gtest.h>
#include "GameState.h"
#include "User.h"
#include "GameSpecification.h"
#include "TreeInterpreter.h"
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

TEST_F(GameStateTests, PerPlayerDefaultsCopiedIntoState)
{
    User p("Drish");
    gameState->addPlayer(p);
    auto& perPlayerMap = GameState::getOrCreateMap(gameState->getPerPlayer());
    ASSERT_TRUE(perPlayerMap.contains("Drish"));
    auto& entry = perPlayerMap["Drish"].get();
    ASSERT_TRUE(entry.isPerson());
    auto& innerMap = *entry.fields();
    ASSERT_TRUE(innerMap.contains("wins"));
    auto& winsWrapper = innerMap["wins"].get();
    ASSERT_TRUE(boost::variant2::holds_alternative<int>(winsWrapper.value));
    EXPECT_EQ(boost::variant2::get<int>(winsWrapper.value), 0);
}

TEST_F(GameStateTests, VariablesAreDeepCopiedFromSpec)
{
    gameState = std::make_unique<GameState>(spec);

    using MapType  = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>;
    using ListType = std::vector<boost::recursive_wrapper<ValueTypeWrapper>>;

    auto& stateVarsMap = GameState::getOrCreateMap(gameState->getVariables());
    ASSERT_TRUE(stateVarsMap.contains("winners"));
    auto& winnersList = boost::variant2::get<ListType>(stateVarsMap["winners"].get().value);
    winnersList.push_back(ValueTypeWrapper(60)); 

    // check the spec’s original variables are untouched 
    auto& specVarsMap = boost::variant2::get<MapType>(spec->variables.value);
    auto& specWinnersList = boost::variant2::get<ListType>(specVarsMap.at("winners").get().value);

    EXPECT_EQ(specWinnersList.size(), 0);
}

TEST_F(GameStateTests, AddAudienceUsesDefaultsWithoutMutatingSpec)
{
    using MapType = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>;
    gameState = std::make_unique<GameState>(spec);
    User viewer("kitty");
    gameState->addAudience(viewer);

    auto& audMap = GameState::getOrCreateMap(gameState->getPerAudience());
    ASSERT_TRUE(audMap.contains("kitty"));
    // each audience member should get a copy of the perAudienceDefaults_ , which only adds a name here
    ASSERT_TRUE(audMap["kitty"].get().isPerson());
    auto& kittyMap = *audMap["kitty"].get().fields();
    EXPECT_EQ(kittyMap.size(), 1);
    EXPECT_EQ(std::string(kittyMap["name"].get()), "kitty");

    // makes sure spec's perAudience is untouched 
    auto& specAudMap = boost::variant2::get<MapType>(spec->perAudience.value);
    EXPECT_TRUE(specAudMap.empty());
}


TEST_F(GameStateTests, VerifyVariablesInitialization)
{
    auto& varsMap = GameState::getOrCreateMap(gameState->getVariables());
    EXPECT_TRUE(varsMap.contains("winners"));
    EXPECT_TRUE(boost::variant2::holds_alternative<
        std::vector<boost::recursive_wrapper<ValueTypeWrapper>>
    >(varsMap["winners"].get().value));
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
TEST_F(GameStateTests, ConstructorConvertsNonMapValuesToEmptyMap)
{
    // spec->variables = "roseWater", wrong type
    spec->variables = ValueTypeWrapper(std::string("roseWater"));
    spec->perPlayer = ValueTypeWrapper(42);  // also wrong type
    spec->perAudience = ValueTypeWrapper(true);
    gameState = std::make_unique<GameState>(spec);

    auto& varsMap = GameState::getOrCreateMap(gameState->getVariables());
    EXPECT_TRUE(varsMap.empty());
    auto& perPlayerMap = GameState::getOrCreateMap(gameState->getPerPlayer());
    EXPECT_TRUE(perPlayerMap.empty());
    auto& perAudienceMap = GameState::getOrCreateMap(gameState->getPerAudience());
    EXPECT_TRUE(perAudienceMap.empty());
}

// config tests
TEST_F(GameStateTests, ConfigInitializesWithSpecDefaults)
{
    spec->setupConfigs.clear();
    spec->setupConfigOrder.clear();
    IntegerConfig ic;
    ic.prompt = "Rounds";
    ic.rangeMin = 1;
    ic.rangeMax = 10;
    ic.defaultValue = 3;

    spec->setupConfigs["rounds"] = ic;
    spec->setupConfigOrder = {"rounds"};
    gameState = std::make_unique<GameState>(spec);
    auto& map = GameState::getOrCreateMap(gameState->getConfiguration());
    ASSERT_TRUE(map.contains("rounds"));
    EXPECT_EQ(boost::variant2::get<int>(map["rounds"].get().value), 3);
}

TEST_F(GameStateTests, ConfigMutationDoesNotAffectSpec)
{
    IntegerConfig ic;
    ic.prompt = "Rounds";
    ic.rangeMin = 1;
    ic.rangeMax = 10;
    ic.defaultValue = 3;

    spec->setupConfigs["rounds"] = ic;
    spec->setupConfigOrder = {"rounds"};

    gameState = std::make_unique<GameState>(spec);
    // mutate config
    gameState->setConfiguration({{"rounds", ValueTypeWrapper(4)}});
    auto& stateMap = GameState::getOrCreateMap(gameState->getConfiguration());
    EXPECT_EQ(boost::variant2::get<int>(stateMap["rounds"].get().value), 4);

    const auto& specCfg = std::get<IntegerConfig>(spec->setupConfigs["rounds"]);
    EXPECT_EQ(specCfg.defaultValue.value(), 3);
}

// setConfiguration ignores entries whose type does not match the spec's config kind
TEST_F(GameStateTests, InvalidConfigurationTypeIsRejected)
{
    IntegerConfig ic;
    ic.prompt = "Rounds";
    ic.rangeMin = 1;
    ic.rangeMax = 10;
    ic.defaultValue = 3;

    spec->setupConfigs.clear();
    spec->setupConfigOrder.clear();
    spec->setupConfigs["rounds"] = ic;
    spec->setupConfigOrder = {"rounds"};

    gameState = std::make_unique<GameState>(spec);
    gameState->setConfiguration({{"rounds", ValueTypeWrapper(std::string("wrong-type"))}});

    auto& cfgMap = GameState::getOrCreateMap(gameState->getConfiguration());
    ASSERT_TRUE(cfgMap.contains("rounds"));
    //still be the original default 3, not the invalid string
    EXPECT_TRUE(boost::variant2::holds_alternative<int>(cfgMap["rounds"].get().value));
    EXPECT_EQ(boost::variant2::get<int>(cfgMap["rounds"].get().value), 3);
}

TEST_F(GameStateTests, SetConfigurationMergesWithDefaults)
{
    IntegerConfig ic;
    ic.defaultValue = 3;
    spec->setupConfigs["rounds"] = ic;

    BooleanConfig bc;
    bc.defaultValue = true;
    spec->setupConfigs["publicVoting"] = bc;

    spec->setupConfigOrder = {"rounds", "publicVoting"};
    gameState = std::make_unique<GameState>(spec);

    gameState->setConfiguration({{"rounds", ValueTypeWrapper(5)}});
    auto& map = GameState::getOrCreateMap(gameState->getConfiguration());

    EXPECT_EQ(boost::variant2::get<int>(map["rounds"].get().value), 5);
    EXPECT_EQ(boost::variant2::get<bool>(map["publicVoting"].get().value), true);
}

TEST_F(GameStateTests, InvalidConfigKeyDoesNotOverride)
{
    // One valid config
    IntegerConfig ic;
    ic.defaultValue = 3;
    spec->setupConfigs["rounds"] = ic;
    spec->setupConfigOrder = {"rounds"};

    gameState = std::make_unique<GameState>(spec);

    // Invalid config entry
    gameState->setConfiguration({{"nonsense", ValueTypeWrapper(100)}});

    auto& map = GameState::getOrCreateMap(gameState->getConfiguration());

    // default rounds should still exist
    EXPECT_TRUE(map.contains("rounds"));
    EXPECT_FALSE(map.contains("nonsense"));
}

TEST_F(GameStateTests, JsonLikeConfigsCreateEmpty)
{
    JsonConfig jc;
    jc.prompt = "Enter JSON";

    spec->setupConfigs["jsondata"] = jc;
    spec->setupConfigOrder = {"jsondata"};

    gameState = std::make_unique<GameState>(spec);

    auto& map = GameState::getOrCreateMap(gameState->getConfiguration());
    ASSERT_TRUE(map.contains("jsondata"));

    // to check ValueMap, should be nothing else
    using MapType = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>;
    EXPECT_TRUE(boost::variant2::holds_alternative<MapType>(map["jsondata"].get().value));
}

TEST_F(GameStateTests, EnumConfigInitializesDefault)
{
    EnumConfig ec;
    ec.prompt = "Choose mode";
    ec.choices = {{"fast", "Fast mode"}, {"standard", "Standard mode"}};
    ec.defaultValue = "fast";

    spec->setupConfigs["mode"] = ec;
    spec->setupConfigOrder = {"mode"};

    gameState = std::make_unique<GameState>(spec);

    auto& map = GameState::getOrCreateMap(gameState->getConfiguration());
    EXPECT_EQ(boost::variant2::get<std::string>(map["mode"].get().value), "fast");
}

// getConfiguration returns a map type ValueTypeWrapper and that we can access&modify entries
TEST_F(GameStateTests, ConfigMapisAccessibleAndMutable)
{
    IntegerConfig ic;
    ic.prompt = "Rounds";
    ic.rangeMin = 1;
    ic.rangeMax = 10;
    ic.defaultValue = 3;

    spec->setupConfigs.clear();
    spec->setupConfigOrder.clear();
    spec->setupConfigs["rounds"] = ic;
    spec->setupConfigOrder = {"rounds"};
    gameState = std::make_unique<GameState>(spec);
    ValueTypeWrapper& cfgWrapper = gameState->getConfiguration();
    auto& cfgMap = GameState::getOrCreateMap(cfgWrapper);

    ASSERT_TRUE(cfgMap.contains("rounds"));
    EXPECT_EQ(boost::variant2::get<int>(cfgMap["rounds"].get().value), 3);
    cfgMap["rounds"] = ValueTypeWrapper(5);
    EXPECT_EQ(boost::variant2::get<int>(cfgMap["rounds"].get().value), 5);
}

TEST_F(GameStateTests, InitializeFromGameSpec)
{
    TreeInterpreter interpreter;
    GameSpecification spec = interpreter.createSpecification(TEST_SPECS "/RockPaperScissors.game");
    GameState gs{std::make_shared<const GameSpecification>(spec)};

    //testing constants value access
    std::string rock = gs["weapons"][0]["name"];
    std::string paper = gs["weapons"][1]["name"];
    std::string scissors = gs["weapons"][2]["name"];
    EXPECT_EQ(rock, "Rock");
    EXPECT_EQ(paper, "Paper");
    EXPECT_EQ(scissors, "Scissors");

    //testing variables value access
    ValueList list = gs["winners"];
    EXPECT_EQ(list.size(), 0);

    //wins belongs to each player, so it is not a name of its own
    EXPECT_THROW(gs["wins"], std::runtime_error);
}

TEST_F(GameStateTests, SetValuesInGameSpec){
    TreeInterpreter interpreter;
    GameSpecification spec = interpreter.createSpecification(TEST_SPECS "/RockPaperScissors.game");
    GameState gs{std::make_shared<const GameSpecification>(spec)};
    ValueTypeWrapper v{"skibidi"};
    gs.setValue("dog", v);
    std::string found = gs["dog"];
    EXPECT_EQ(found, "skibidi");

}

// Everything that refers to a player refers to the same player
TEST_F(GameStateTests, PlayersAreShared)
{
    gameState->addPlayer(User("Ann"));
    ValueList copyOfPlayers = gameState->players();
    (*copyOfPlayers.at(0).get().fields())["wins"] = ValueTypeWrapper(5);
    EXPECT_EQ(static_cast<int>((*gameState)["players"][0]["wins"]), 5);
}

TEST_F(GameStateTests, ConstantsCannotBeChanged)
{
    std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> constants;
    constants["limit"] = ValueTypeWrapper(3);
    spec->constants = ValueTypeWrapper(constants);
    gameState = std::make_unique<GameState>(spec);
    EXPECT_EQ(static_cast<int>((*gameState)["limit"]), 3);
    EXPECT_THROW(gameState->changeable("limit"), std::runtime_error);
    EXPECT_NO_THROW(gameState->changeable("winners"));
}
