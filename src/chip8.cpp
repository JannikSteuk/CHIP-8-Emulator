#include "chip8.hpp"
#include <algorithm>
#include <expected>
#include <filesystem>
#include <fstream>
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

// ========== Functions ===========

std::expected<void, Chip8::LoadError>
Chip8::loadRom(std::span<const std::uint8_t> data) {
  if (data.size() > Chip8::kMaxRomSize) {
    return std::unexpected(Chip8::LoadError::RomTooLarge);
  }
  auto dest_span =
      std::span{Chip8::memory_}.subspan(Chip8::kProgramStart, data.size());
  std::ranges::copy(data, dest_span.begin());
  return {}; // Ist für std::expected == void
}

std::expected<void, Chip8::LoadError>
Chip8::loadRomFromFile(const std::filesystem::path &path) {
  std::ifstream file(path,
                     std::ios::binary |
                         std::ios::ate); // Datei binär und at the end öffnen

  if (!file.is_open()) {
    return std::unexpected(LoadError::FileNotFound);
  }

  const auto raw_size = file.tellg();
  if (raw_size < 0) {
    return std::unexpected(LoadError::ReadError);
  }

  auto file_size = static_cast<size_t>(raw_size);
  if (file_size > kMaxRomSize) {
    return std::unexpected(LoadError::RomTooLarge);
  }
  file.seekg(0, std::ios::beg);

  std::vector<std::uint8_t> file_data(file_size);
  file.read(reinterpret_cast<char *>(file_data.data()),
            static_cast<std::streamsize>(file_size));

  if (!file) {
    return std::unexpected(LoadError::ReadError);
  }

  return loadRom(file_data);
}

std::expected<std::uint16_t, Chip8::FetchError> Chip8::fetchOpcode() {

  // If fetch tries to read out of memorybounds
  if (pc_ >= kMemorySize - 1) {
    return std::unexpected(FetchError::EndOfMemoryReached);
  }

  const auto high_byte = static_cast<std::uint16_t>(memory_[pc_]);
  const auto opcode =
      static_cast<std::uint16_t>((high_byte << 8) | memory_[pc_ + 1]);
  pc_ += 2;

  return opcode;
};

// =========== Getter ===========
const Chip8::DisplayBuffer &Chip8::display() const { return display_; }

std::uint16_t Chip8::pc() const { return pc_; }

bool Chip8::drawFlag() const { return bDrawFlag_; }

const std::array<std::uint8_t, Chip8::kMemorySize> &Chip8::memory() const {
  return memory_;
}

void Chip8::clearDrawFlag() { bDrawFlag_ = false; }
