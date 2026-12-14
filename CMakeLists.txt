cmake_minimum_required(VERSION 3.25)
project(Gate9 VERSION 1.0 LANGUAGES C CXX)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "Skip Raylib examples")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Link Raylib statically")
FetchContent_Declare(raylib
    URL https://codeload.github.com/raysan5/raylib/tar.gz/refs/tags/6.0
    URL_HASH SHA256=2b3ee1e2120c7a0796b33062c7e9a694dd8a8caa56a96319ac8c8ecf54a90d0b
    DOWNLOAD_NAME raylib-6.0.tar.gz
    TLS_VERIFY ON
)
FetchContent_MakeAvailable(raylib)

add_library(gate9_rules STATIC src/game.cpp src/devices.cpp src/routes.cpp src/field.cpp src/campaign.cpp)
target_include_directories(gate9_rules PUBLIC src)
target_compile_features(gate9_rules PUBLIC cxx_std_17)

add_executable(gate9 src/main.cpp src/local.cpp src/scene.cpp src/ui.cpp src/city.cpp src/interiors.cpp src/districts.cpp)
target_link_libraries(gate9 PRIVATE gate9_rules raylib)
add_custom_command(TARGET gate9 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/licenses/TransitMono-OFL.txt"
        "${CMAKE_CURRENT_SOURCE_DIR}/licenses/TransitSans-OFL.txt"
        "$<TARGET_FILE_DIR:gate9>"
    VERBATIM)
# Keep the launcher path identical for single- and multi-configuration generators.
set_target_properties(gate9 PROPERTIES RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/bin>")
if(MSVC)
    target_compile_definitions(gate9 PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(rules_tests tests/rules.cpp)
    target_link_libraries(rules_tests PRIVATE gate9_rules)
    add_test(NAME campaign COMMAND rules_tests)
endif()
