cmake_minimum_required(VERSION 3.16)
project(CaracolGame C)

option(CARACOL_BUILD_GAME "Compilar el juego grafico (necesita raylib)" ON)

# --- Motor matematico: sin graficos, probable por separado ---------------
add_library(engine STATIC
    src/core/random.c src/core/pacing.c src/race/snail.c src/race/race.c
    src/race/ranking.c src/race/report.c)
target_include_directories(engine PUBLIC ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/src)
set_target_properties(engine PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(MSVC)
  target_compile_options(engine PRIVATE /W4)
else()
  target_compile_options(engine PRIVATE -Wall -Wextra -pedantic)
endif()

foreach(t test_engine test_pacing)
  add_executable(${t} tests/${t}.c)
  target_link_libraries(${t} engine)
  set_target_properties(${t} PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
endforeach()
add_executable(cli_demo tools/cli_demo.c)
target_link_libraries(cli_demo engine)
set_target_properties(cli_demo PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)

enable_testing()
add_test(NAME engine COMMAND test_engine)
add_test(NAME pacing COMMAND test_pacing)

# --- Juego grafico (raylib) ------------------------------------------------
if(CARACOL_BUILD_GAME)
  find_package(raylib 5.0 QUIET)
  if(NOT raylib_FOUND)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib
      GIT_REPOSITORY https://github.com/raysan5/raylib.git
      GIT_TAG 5.5
      GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(raylib)
  endif()

  add_executable(caracol
    main.c
    src/audio/audio_manager.c
    src/core/assets.c src/rendering/leaf.c src/rendering/camera.c src/rendering/environment.c
    src/rendering/sprites.c src/rendering/placeholders.c src/rendering/snail_actor.c
    src/rendering/gnomes.c src/rendering/crowd.c src/rendering/renderer.c
    src/rendering/galeria.c)
  target_link_libraries(caracol PRIVATE engine raylib)
  set_target_properties(caracol PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
  if(NOT MSVC)
    target_compile_options(caracol PRIVATE -Wall -Wextra)
  endif()
endif()
