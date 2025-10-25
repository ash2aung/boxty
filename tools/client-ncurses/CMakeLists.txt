
add_executable(client-ncurses
  chatclient.cpp
  ChatWindow.cpp
)

set_target_properties(client-ncurses
                      PROPERTIES
                      LINKER_LANGUAGE CXX
                      CXX_STANDARD 17
                      PREFIX ""
)

find_package(Curses REQUIRED)
find_package(Threads REQUIRED)

target_link_libraries(client-ncurses
  adapters
  ${CURSES_LIBRARIES}
  ${CMAKE_THREAD_LIBS_INIT}
)

target_include_directories(chatserver PRIVATE
  ${CMAKE_SOURCE_DIR}/lib/core/include
  ${CMAKE_SOURCE_DIR}/lib/adapters/include
)

install(TARGETS client-ncurses
  RUNTIME DESTINATION bin
)

