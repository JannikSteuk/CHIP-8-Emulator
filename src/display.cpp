// display.cpp

#include "display.hpp"

#include <SDL.h>
#include <SDL_render.h>
#include <SDL_video.h>
#include <stdexcept>

Display::Display(int scale) {

  window_.reset(
      SDL_CreateWindow("CHIP-8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                       static_cast<int>(Chip8::kDisplayWidth) * scale,
                       static_cast<int>(Chip8::kDisplayHeight) * scale, 0));

  if (!window_) {
    throw std::runtime_error(SDL_GetError());
  }

  renderer_.reset(
      SDL_CreateRenderer(window_.get(), -1, SDL_RENDERER_ACCELERATED));
  if (!renderer_) {
    throw std::runtime_error(SDL_GetError());
  }

  texture_.reset(SDL_CreateTexture(renderer_.get(), SDL_PIXELFORMAT_RGBA8888,
                                   SDL_TEXTUREACCESS_STREAMING,
                                   static_cast<int>(Chip8::kDisplayWidth),
                                   static_cast<int>(Chip8::kDisplayHeight)));

  if (texture_ == nullptr) {
    throw std::runtime_error(SDL_GetError());
  }
}

void Display::draw(const Chip8::DisplayBuffer &pixels) {
  std::array<std::uint32_t, Chip8::kDisplayWidth * Chip8::kDisplayHeight>
      frame{}; // Leer

  constexpr std::uint32_t kOn = 0xFFFFFFFF;
  constexpr std::uint32_t kOff = 0x00000000;

  for (std::size_t i = 0; i < pixels.size(); ++i) {
    frame[i] = pixels[i] ? kOn : kOff;
  }

  SDL_UpdateTexture(
      texture_.get(), nullptr, frame.data(),
      static_cast<int>(Chip8::kDisplayWidth * sizeof(std::uint32_t)));

  SDL_RenderClear(renderer_.get());
  SDL_RenderCopy(renderer_.get(), texture_.get(), nullptr, nullptr);
  SDL_RenderPresent(renderer_.get());
}
