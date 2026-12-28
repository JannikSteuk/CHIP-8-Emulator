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
}

std::expected<void, Chip8::FetchError> Chip8::cycle() {
  const auto opcode = fetchOpcode();
  if (!opcode.has_value()) {
    return std::unexpected(opcode.error());
  }

  Instruction ins = decodeInstruction(opcode.value());
  executeInstruction(ins);

  return {};
}

// ============== Private Functions ===============

void Chip8::executeALUInstruction(const Instruction &ins) {
  // 8XYN
  switch (ins.n) {
  case 0x0: // Set 8XY0
    v_.at(ins.x) = v_.at(ins.y);
    break;
  case 0x1: // OR
    v_.at(ins.x) |= v_.at(ins.y);
    break;
  case 0x2: // AND
    v_.at(ins.x) &= v_.at(ins.y);
    break;
  case 0x3: // XOR
    v_.at(ins.x) ^= v_.at(ins.y);
    break;

  case 0x4: { // Addition with carry
    const std::uint8_t vx = v_.at(ins.x);
    const std::uint8_t vy = v_.at(ins.y);
    v_.at(ins.x) = static_cast<std::uint8_t>(vx + vy);
    if (static_cast<std::uint8_t>(vx + vy) >= vx) {
      v_.at(0xF) = 0;
    } else {
      v_.at(0xF) = 1;
    }
    break;
  }
  case 0x5: { // Substraction VX-VY
    const std::uint8_t vx = v_.at(ins.x);
    const std::uint8_t vy = v_.at(ins.y);
    v_.at(ins.x) = static_cast<std::uint8_t>(vx - vy);
    if (vx >= vy) {
      v_.at(0xF) = 1;
    } else {
      v_.at(0xF) = 0;
    }
    break;
  }
  case 0x6: { // Bit-Shift-Right 1
    const auto res = static_cast<std::uint8_t>(v_.at(ins.y) >> 1);
    std::uint8_t shifted_val = v_.at(ins.y) & 0x01;
    v_.at(ins.x) = res;
    v_.at(0xF) = shifted_val;
    break;
  }

  case 0x7: { // Substraction VY-VX
    const std::uint8_t vx = v_.at(ins.x);
    const std::uint8_t vy = v_.at(ins.y);
    v_.at(ins.x) = static_cast<std::uint8_t>(vy - vx);
    if (vy >= vx) {
      v_.at(0xF) = 1;
    } else {
      v_.at(0xF) = 0;
    }
    break;
  }

  case 0xE: { // Bit-Shift-Left 1
    const auto res = static_cast<std::uint8_t>(v_.at(ins.y) << 1);
    const auto shifted_val =
        static_cast<std::uint8_t>((v_.at(ins.y) >> 7) & 0x01);
    v_.at(ins.x) = res;
    v_.at(0xF) = shifted_val;
    break;
  }
  }
};

void Chip8::executeInstruction(const Instruction &ins) {
  switch (ins.first) {
  case 0x0:
    if (ins.raw == 0x00E0) {
      display_.fill(false);
      bDrawFlag_ = true;
    }
    if (ins.raw == 0x00EE) {
      if (stack_.empty()) {
        break;
      }
      const std::uint16_t adr = stack_.back();
      stack_.pop_back();
      pc_ = adr;
    }
    break;
  case 0x1:
    pc_ = ins.nnn;
    break;
  case 0x2:
    stack_.push_back(pc_);
    pc_ = ins.nnn;
    break;
  case 0x3:
    if (v_.at(ins.x) == ins.nn) {
      pc_ += 2;
    }
    break;
  case 0x4:
    if (v_.at(ins.x) != ins.nn) {
      pc_ += 2;
    }
    break;
  case 0x5:
    if (ins.n == 0 && v_.at(ins.x) == v_.at(ins.y)) {
      pc_ += 2;
    }
    break;
  case 0x6: // set register
    v_.at(ins.x) = ins.nn;
    break;
  case 0x7:
    v_.at(ins.x) += ins.nn;
    break;
  case 0x8:
    executeALUInstruction(ins);
    break;
  case 0x9:
    if (ins.n == 0 && v_.at(ins.x) != v_.at(ins.y)) {
      pc_ += 2;
    }
    break;
  case 0xA:
    i_ = ins.nnn;
    break;
  case 0xB:
    pc_ = ins.nnn + v_.at(0);
    break;
  case 0xD:
    drawSprite(ins.x, ins.y, ins.n);
    break;

  case 0xF:
    executeMiscInstruction(ins);
    break;
  case 0xC:
    v_.at(ins.x) = static_cast<std::uint8_t>(randByte_(rng_) & ins.nn);
    break;
  default:
    break; // Not implemented
  }
}

void Chip8::executeMiscInstruction(const Instruction &ins) {
  switch (ins.nn) {
  case 0x07: {
    v_.at(ins.x) = delayTimer_;
  } break;
  case 0x15: {
    delayTimer_ = v_.at(ins.x);
  } break;
  case 0x18: {
    soundTimer_ = v_.at(ins.x);
  } break;
  case 0x1E: {
    i_ += v_.at(ins.x);
  } break;
  case 0x29: {
    i_ = static_cast<std::uint16_t>(kFontStart + ((v_.at(ins.x) & 0x0F) * 5));
  } break;
  case 0x33: {
    const std::uint8_t value = v_.at(ins.x);
    const std::uint8_t h = value / 100;
    const std::uint8_t t = (value / 10) % 10;
    const std::uint8_t o = value % 10;

    if (i_ + 2uz >= kMemorySize) {
      break;
    }
    memory_.at(i_) = h;
    memory_.at(i_ + 1) = t;
    memory_.at(i_ + 2) = o;

  } break;
  case 0x55: {
    if (i_ + ins.x >= kMemorySize) {
      break;
    }
    for (std::size_t i = 0; i <= ins.x; i++) {
      memory_.at(i_ + i) = v_.at(i);
    }
    i_ += static_cast<std::uint16_t>(ins.x + 1);
  } break;
  case 0x65: {
    if (i_ + ins.x >= kMemorySize) {
      break;
    }
    for (std::uint8_t reg = 0; reg <= ins.x; ++reg) {
      v_.at(reg) = memory_.at(i_ + reg);
    }
    i_ += static_cast<std::uint16_t>(ins.x + 1);
  } break;
  }
};

void Chip8::drawSprite(std::uint8_t x_reg, std::uint8_t y_reg,
                       std::uint8_t height) {
  std::size_t start_x = v_[x_reg] % kDisplayWidth;
  std::size_t start_y = v_[y_reg] % kDisplayHeight;

  v_[0xF] = 0; // Collision-Flag reset

  for (std::size_t row = 0; static_cast<std::uint8_t>(row) < height; ++row) {
    const std::size_t y = start_y + row;
    if (y >= kDisplayHeight) {
      break;
    }
    if (i_ + row >= kMemorySize) {
      break;
    }
    const std::uint8_t sprite_byte = memory_[i_ + row];
    for (std::size_t col = 0; col < 8; ++col) {
      const std::size_t x = start_x + col;
      if (x >= kDisplayWidth) {
        break;
      }
      if ((sprite_byte & (0x80u >> col)) != 0) {
        bool &pixel = display_[pixelIndex(x, y)];
        if (pixel) {
          v_[0xF] = 1;
        }
        pixel = !pixel;
      }
    }
  }
  bDrawFlag_ = true;
}

// =========== Getter ===========
const Chip8::DisplayBuffer &Chip8::display() const { return display_; }

std::uint16_t Chip8::pc() const { return pc_; }

bool Chip8::drawFlag() const { return bDrawFlag_; }

std::uint16_t Chip8::i() const { return i_; }

const std::array<std::uint8_t, Chip8::kRegisterCount> &
Chip8::registers() const {
  return v_;
}

const std::array<std::uint8_t, Chip8::kMemorySize> &Chip8::memory() const {
  return memory_;
}

void Chip8::clearDrawFlag() { bDrawFlag_ = false; }
