add_library(core
  src/CommandRouter.cpp
  src/ExpressionEval.cpp
  src/ExpressionParser.cpp
  src/GameEngine.cpp
  src/GameEngineManager.cpp
  src/GameSession.cpp
  src/GameState.cpp
  src/ListOps.cpp
  src/Lobby.cpp
  src/Protocol.cpp
  src/RuleVisitor.cpp
  src/User.cpp
  src/ValueType.cpp
  src/WebCommands.cpp
)

target_include_directories(core
  PUBLIC
    $<INSTALL_INTERFACE:include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(core
  PUBLIC
    adapters
    Boost::headers
    nlohmann_json::nlohmann_json
  PRIVATE
    spdlog::spdlog
    fmt::fmt
)

set_target_properties(core PROPERTIES LINKER_LANGUAGE CXX)
