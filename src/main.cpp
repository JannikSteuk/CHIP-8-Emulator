#include <SDL.h>
#include "chip8.hpp"
#include "display.hpp"
#include <SDL_events.h>
#include <iostream>

int main(int argc, char* argv[]) {
  Chip8 chip8;
  Display display;

  bool running = true;

  if (const auto res = chip8.loadRomFromFile("roms/2-ibm-logo.ch8"); !res) {
    std::cerr << "Konnte ROM nicht laden\n";
    return 1;
  }

  while (running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_QUIT) {
        running = false;
      }
    }
    if (const auto res = chip8.cycle(); !res) {
      std::cerr << "Cycle-Fehler\n";
      running = false;
    }

    if (chip8.drawFlag()) {
      display.draw(chip8.display());
      chip8.clearDrawFlag();
    }

    SDL_Delay(16);
  }

  return 0;
}
