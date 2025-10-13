set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(adapters)
add_subdirectory(core)

target_compile_features(core PRIVATE cxx_std_23)
target_compile_features(adapters PRIVATE cxx_std_23)
install(
    TARGETS
    core
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
    PUBLIC_HEADER DESTINATION include
)
