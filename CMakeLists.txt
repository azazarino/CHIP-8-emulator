cmake_minimum_required(VERSION 3.16)

project(chip8_emulator LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED CONFIG)

add_executable(chip8 main.c chip8.c)
target_link_libraries(chip8 PRIVATE SDL3::SDL3)
