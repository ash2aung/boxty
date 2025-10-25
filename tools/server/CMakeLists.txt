add_executable(chatserver
  chatserver.cpp
)

set_target_properties(chatserver
                      PROPERTIES
                      LINKER_LANGUAGE CXX
                      CXX_STANDARD 17
                      PREFIX ""
)

find_package(Threads REQUIRED)

target_link_libraries(chatserver
  core
  adapters
  ${CMAKE_THREAD_LIBS_INIT}
)

target_include_directories(chatserver PRIVATE
  ${CMAKE_SOURCE_DIR}/lib/core/include
  ${CMAKE_SOURCE_DIR}/lib/adapters/include
)

install(TARGETS chatserver
  RUNTIME DESTINATION bin
)
