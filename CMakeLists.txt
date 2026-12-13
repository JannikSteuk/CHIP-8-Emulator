cmake_minimum_required(VERSION 3.25)
project(chip8 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # wichtig für clangd

include(FetchContent)

find_package(SDL2 REQUIRED)

# Gemeinsame Compiler-Flags & Sanitizer als wiederverwendbares INTERFACE-Target
# (gilt nur für unsere eigenen Targets, nicht für GoogleTest)
add_library(chip8_options INTERFACE)
if(MSVC)
    target_compile_options(chip8_options INTERFACE /W4)
else()
    target_compile_options(chip8_options INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow
        -Wconversion -Wsign-conversion
        -Wold-style-cast -Wnull-dereference
    )
endif()

# Sanitizer fangen Speicherfehler und undefiniertes Verhalten zur Laufzeit
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  target_compile_options(chip8_options INTERFACE
      -fsanitize=address,undefined -fno-omit-frame-pointer
  )
  target_link_options(chip8_options INTERFACE -fsanitize=address,undefined)
endif()

# 1. Emulator-Kern (ohne SDL2 -> direkt testbar)
add_library(chip8_core STATIC src/chip8.cpp)
target_include_directories(chip8_core PUBLIC src)
target_link_libraries(chip8_core PRIVATE chip8_options)

# 2. Eigentliche SDL2-Anwendung
add_executable(chip8
    src/main.cpp
    src/display.cpp
)
target_link_libraries(chip8 PRIVATE 
  chip8_core 
  SDL2::SDL2main 
  SDL2::SDL2
  chip8_options)

# 3. GoogleTest & Unit-Tests
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(googletest)

enable_testing()
include(GoogleTest)

add_executable(chip8_tests tests/chip8_test.cpp)
target_link_libraries(chip8_tests PRIVATE chip8_core GTest::gtest_main chip8_options)
gtest_discover_tests(chip8_tests)
