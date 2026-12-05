cmake_minimum_required(VERSION 3.16)
project(CaracolGame C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(raylib QUIET)
if(NOT TARGET raylib)
    find_path(RAYLIB_INCLUDE_DIR raylib.h)
    find_library(RAYLIB_LIBRARY NAMES raylib)
    if(NOT RAYLIB_INCLUDE_DIR OR NOT RAYLIB_LIBRARY)
        message(FATAL_ERROR
            "raylib was not found. Install raylib and make raylib.h and its library visible to CMake.")
    endif()
    add_library(raylib UNKNOWN IMPORTED)
    set_target_properties(raylib PROPERTIES
        IMPORTED_LOCATION "${RAYLIB_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${RAYLIB_INCLUDE_DIR}")
endif()

set(CARACOL_CORE_SOURCES
    src/core/random.c
    src/race/race.c
    src/persistence/player.c)

add_executable(caracol-game
    main.c
    src/core/game.c
    src/rendering/renderer.c
    ${CARACOL_CORE_SOURCES})
target_link_libraries(caracol-game PRIVATE raylib)

if(WIN32)
    target_link_libraries(caracol-game PRIVATE opengl32 gdi32 winmm)
else()
    target_link_libraries(caracol-game PRIVATE m pthread dl rt X11)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(caracol-game PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(test-race tests/test_race.c src/race/race.c src/core/random.c)
add_executable(test-player tests/test_player.c src/persistence/player.c)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test-race PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(test-player PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME race-rules COMMAND test-race)
add_test(NAME player-persistence COMMAND test-player)
