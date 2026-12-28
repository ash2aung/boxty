# The driver watches the counters of the other code, so it has none itself
add_library(fuzzdriver OBJECT driver.cpp)
target_compile_options(fuzzdriver PRIVATE -fno-sanitize-coverage=inline-8bit-counters)

foreach(name fuzz_game fuzz_json fuzz_setting fuzz_messages)
  add_executable(${name} ${name}.cpp $<TARGET_OBJECTS:fuzzdriver>)
  target_link_libraries(${name} PRIVATE core adapters)
endforeach()
