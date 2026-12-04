// display.hpp

#pragma once
#include <SDL.h>
#include <SDL_render.h>
#include <SDL_video.h>
#include <memory>
#include <stdexcept>
#include <string>

#include "chip8.hpp"

struct SDLVideoGuard {
  bool active = false;

  // Konstruktor fängt ab ob Fehler beim initialisieren auftritt
  SDLVideoGuard() {
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
      throw std::runtime_error(
          std::string("SDL_InitSubSystem fehlgeschlagen: ") + SDL_GetError());
    }
    active = true;
  }

  // Destruktor räumt ordentlich auf
  ~SDLVideoGuard() noexcept {
    if (active) {
      SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }
  }

  // Um undefined behavior zu vermeiden werden copyConstructor gelöscht
  SDLVideoGuard(const SDLVideoGuard &) = delete;
  SDLVideoGuard &operator=(const SDLVideoGuard &) = delete;
};

struct SdlWindowDeleter {
  void operator()(SDL_Window *window) const noexcept {
    if (window != nullptr) {
      SDL_DestroyWindow(window);
    }
  }
};

struct SdlTextureDeleter {
  void operator()(SDL_Texture *texture) const noexcept {
    if (texture != nullptr) {
      SDL_DestroyTexture(texture);
    }
  }
};

struct SdlRendererDeleter {
  void operator()(SDL_Renderer *renderer) const noexcept {
    if (renderer != nullptr) {
      SDL_DestroyRenderer(renderer);
    }
  }
};

using UniqueWindow = std::unique_ptr<SDL_Window, SdlWindowDeleter>;
using UniqueRenderer = std::unique_ptr<SDL_Renderer, SdlRendererDeleter>;
using UniqueTexture = std::unique_ptr<SDL_Texture, SdlTextureDeleter>;

class Display {
public:
  explicit Display(int scalce = 10);
  ~Display() = default;
  Display(const Display &) = delete;
  Display &operator=(const Display &) = delete;

  void draw(const Chip8::DisplayBuffer &pixels);

private:
  SDLVideoGuard videoGuard_;
  UniqueWindow window_{nullptr};
  UniqueRenderer renderer_{nullptr};
  UniqueTexture texture_{nullptr};
};
