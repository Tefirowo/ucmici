cmake_minimum_required(VERSION 3.16)
project(CaracolGame C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# --- Motor matematico (Etapa 2): sin graficos, probable por separado ---
add_library(engine STATIC
    src/core/random.c src/race/snail.c src/race/race.c
    src/race/ranking.c src/race/report.c)
target_include_directories(engine PUBLIC ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/src)
if(MSVC)
  target_compile_options(engine PRIVATE /W4)
else()
  target_compile_options(engine PRIVATE -Wall -Wextra -pedantic)
endif()

add_executable(test_engine tests/test_engine.c)
target_link_libraries(test_engine engine)
add_executable(cli_demo tools/cli_demo.c)
target_link_libraries(cli_demo engine)

enable_testing()
add_test(NAME engine COMMAND test_engine)

# Etapa 3+: aqui se anadira el ejecutable grafico con find_package(raylib).
