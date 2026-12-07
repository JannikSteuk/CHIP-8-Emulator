#include "chip8.hpp"
#include <algorithm>
#include <span>

Chip8::Chip8() {

  // ========= init =========
  std::span fontset_dest =
      std::span{memory_}.subspan(kFontStart, kFontSet.size());
  std::ranges::copy(kFontSet, fontset_dest.begin());

  for (std::size_t x = 0; x < kDisplayWidth; ++x) {
    display_[pixelIndex(x, x % kDisplayHeight)] = true; // Diagonale
  }
  bDrawFlag_ = true;

  stack_.reserve(16);
}

// =========== Getter ===========
const Chip8::DisplayBuffer &Chip8::display() const { return display_; }

const std::uint16_t &Chip8::pc() const { return pc_; }

bool Chip8::drawFlag() const { return bDrawFlag_; }

const std::array<std::uint8_t, Chip8::kMemorySize> &Chip8::memory() const {
  return memory_;
}

void Chip8::clearDrawFlag() { bDrawFlag_ = false; }
