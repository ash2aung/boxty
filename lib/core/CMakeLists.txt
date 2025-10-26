add_library(core
  src/Broadcaster.cpp
  src/GameEngine.cpp
  src/GameEngineManager.cpp
  src/GameSession.cpp
  src/User.cpp
  src/Lobby.cpp
  src/GameState.cpp
<<<<<<< HEAD
<<<<<<< HEAD
=======
>>>>>>> c365b6d39599f1b6bd1a0d25c32f188430a643a4
  src/InputChoice.cpp
  src/InputText.cpp
  src/InputRange.cpp
  src/InputVote.cpp
<<<<<<< HEAD
=======
=======
>>>>>>> c365b6d39599f1b6bd1a0d25c32f188430a643a4
  src/ControlStructures.cpp
  src/ValueType.cpp
  src/ListOps.cpp
  src/Timer.cpp
<<<<<<< HEAD
>>>>>>> origin/Iteration-2(SPR2)
=======
>>>>>>> c365b6d39599f1b6bd1a0d25c32f188430a643a4
)

target_include_directories(core
  PUBLIC
    $<INSTALL_INTERFACE:include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)


target_link_libraries(core PRIVATE adapters)

set_target_properties(core PROPERTIES
    LINKER_LANGUAGE CXX
    CXX_STANDARD 17
)