add_library(core
  src/Broadcaster.cpp
  src/GameEngine.cpp
  src/GameEngineManager.cpp
  src/GameSession.cpp
  src/User.cpp
  src/Lobby.cpp
  src/InputChoice.cpp
  src/InputText.cpp
  src/InputRange.cpp
  src/InputVote.cpp
  src/ControlStructures.cpp
  src/ValueType.cpp
  src/ListOps.cpp
  src/Timer.cpp
  src/RuleVisitor.cpp
  src/ExpressionEval.cpp
  src/GameState.cpp
        src/IOManager.cpp
        src/CommandRouter.cpp
)

target_include_directories(core
  PUBLIC
    $<INSTALL_INTERFACE:include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${boost_variant_SOURCE_DIR}/include
    ${boost_variant2_SOURCE_DIR}/include
)


target_link_libraries(core PRIVATE adapters)
target_link_libraries(core PRIVATE spdlog::spdlog fmt::fmt)

set_target_properties(core PROPERTIES
    LINKER_LANGUAGE CXX
    CXX_STANDARD 17
)