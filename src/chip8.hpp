#pragma once
#include <array>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <random>
#include <span>
#include <vector>

class Chip8 {
public:
  Chip8();

  // ========== Structs ============
  struct Instruction {
    std::uint16_t raw;
    std::uint16_t nnn;
    std::uint8_t first;
    std::uint8_t x;
    std::uint8_t y;
    std::uint8_t n;
    std::uint8_t nn;
  };

  // ========== Enums ==========
  enum class LoadError { FileNotFound, RomTooLarge, ReadError };
  enum class FetchError { EndOfMemoryReached };

  // ============ Constants of a chip8 ================0
  static constexpr std::size_t kMemorySize = 4096;
  static constexpr std::uint16_t kProgramStart = 0x200;
  static constexpr std::uint16_t kFontStart = 0x050;
  static constexpr std::size_t kDisplayWidth = 64;
  static constexpr std::size_t kDisplayHeight = 32;
  static constexpr std::size_t kRegisterCount = 16; // 16 registers
  static constexpr std::size_t kKeyCount = 16; // 16 Buttons for Chip8-Input
  static constexpr std::size_t kMaxRomSize = kMemorySize - kProgramStart;

  // ================== Alias ========================
  using DisplayBuffer = std::array<bool, kDisplayWidth * kDisplayHeight>;

  // ============== Public functions ============
  [[nodiscard]] static constexpr std::size_t pixelIndex(std::size_t x,
                                                        std::size_t y) {
    return (y * kDisplayWidth) + x;
  }

  void clearDrawFlag();

  [[nodiscard]]
  std::expected<void, LoadError> loadRom(std::span<const std::uint8_t> data);

  [[nodiscard]]
  std::expected<void, LoadError>
  loadRomFromFile(const std::filesystem::path &path);

  [[nodiscard]]
  std::expected<std::uint16_t, Chip8::FetchError> fetchOpcode();

  [[nodiscard]]
  static constexpr Chip8::Instruction decodeInstruction(std::uint16_t opcode) {
    Chip8::Instruction ins;
    ins.raw = opcode;
    ins.first = static_cast<std::uint8_t>((opcode & 0xF000u) >> 12);
    ins.x = static_cast<std::uint8_t>((opcode & 0x0F00u) >> 8);
    ins.y = static_cast<std::uint8_t>((opcode & 0x00F0u) >> 4);
    ins.n = static_cast<std::uint8_t>(opcode & 0x000Fu);
    ins.nn = static_cast<std::uint8_t>(opcode & 0x00FFu);
    ins.nnn = static_cast<std::uint16_t>(opcode & 0x0FFFu);

    return ins;
  }

  [[nodiscard]]
  std::expected<void, Chip8::FetchError> cycle();
  // ============= Getter ==========
  [[nodiscard]]
  bool drawFlag() const;

  [[nodiscard]]
  const std::array<std::uint8_t, kMemorySize> &memory() const;

  [[nodiscard]] const DisplayBuffer &display() const;

  [[nodiscard]] std::uint16_t pc() const;
  [[nodiscard]] std::uint16_t i() const;
  [[nodiscard]] const std::array<std::uint8_t, kRegisterCount> &
  registers() const;

private:
  // ============== Helpers ===============
  void executeInstruction(const Instruction &ins);
  void executeALUInstruction(const Instruction &ins);
  void executeMiscInstruction(const Instruction &ins);
  void drawSprite(std::uint8_t x_reg, std::uint8_t y_reg, std::uint8_t height);

  // ================= Memebers ===============
  std::mt19937 rng_{std::random_device{}()};
  std::uniform_int_distribution<uint> randByte_{0, 255};

  // === FLAGS ===
  bool bDrawFlag_ = false;

  // ========= internal variables ============
  std::uint16_t pc_ = kProgramStart;
  std::uint16_t i_ = 0;
  std::array<std::uint8_t, kRegisterCount> v_{};
  std::vector<std::uint16_t> stack_;
  std::uint8_t delayTimer_ = 0;
  std::uint8_t soundTimer_ = 0;
  std::array<bool, kKeyCount> keyPad_ = {};

  std::array<std::uint8_t, kMemorySize> memory_{};

  std::array<bool, kDisplayHeight * kDisplayWidth> display_{};

  static constexpr std::array<std::uint8_t, 80> kFontSet{
      0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
      0x20, 0x60, 0x20, 0x20, 0x70, // 1
      0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
      0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
      0x90, 0x90, 0xF0, 0x10, 0x10, // 4
      0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
      0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
      0xF0, 0x10, 0x20, 0x40, 0x40, // 7
      0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
      0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
      0xF0, 0x90, 0xF0, 0x90, 0x90, // A
      0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
      0xF0, 0x80, 0x80, 0x80, 0xF0, // C
      0xE0, 0x90, 0x90, 0x90, 0xE0, // D
      0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
      0xF0, 0x80, 0xF0, 0x80, 0x80, // F
  };
};
