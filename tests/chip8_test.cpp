#include "chip8.hpp"
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <vector>

TEST(Chip8Test, PixelIndexCalculatesRowMajor) {
  EXPECT_EQ(Chip8::pixelIndex(0, 0), 0);
  EXPECT_EQ(Chip8::pixelIndex(1, 1), 65);
}

TEST(Chip8Test, FontSetInRam) {
  const Chip8 chip;
  const auto &chip_memory = chip.memory();
  EXPECT_EQ(chip_memory[Chip8::kFontStart], 0xF0);
  EXPECT_EQ(chip_memory[Chip8::kFontStart + 79], 0x80);
}

TEST(Chip8Test, ProgramCounter) {
  const Chip8 chip;
  EXPECT_EQ(chip.pc(), Chip8::kProgramStart);
}

/// Erstellt ein test rom mit wenigen bytes, lädt es in dem rom und überprüft ob
/// dieser korrekt ist
TEST(Chip8Test, LoadRomCopiesBytesToProgramStart) {
  Chip8 chip;
  constexpr std::array<std::uint8_t, 4> test_rom{0x10, 0x20, 0xAA, 0xF0};

  const std::expected<void, Chip8::LoadError> res = chip.loadRom(test_rom);
  const std::array<uint8_t, Chip8::kMemorySize> &chip_mem = chip.memory();

  // Laden in Rom
  EXPECT_TRUE(res.has_value());
  EXPECT_TRUE(std::ranges::equal(
      test_rom,
      std::span{chip_mem}.subspan<Chip8::kProgramStart, test_rom.size()>()));

  // Edge-Cases
  EXPECT_EQ(chip_mem[Chip8::kProgramStart - 1], 0);
  EXPECT_EQ(chip_mem[Chip8::kProgramStart + test_rom.size()], 0);
}

// Erstellt einen MAX-Size-ROM lädt und checkt ihn im Memory
TEST(Chip8Test, LoadRomAcceptsMaxSizeRom) {
  Chip8 chip;
  std::vector<std::uint8_t> max_size_rom(Chip8::kMaxRomSize, 0xAB);
  const auto res = chip.loadRom(max_size_rom);
  const std::array<std::uint8_t, Chip8::kMemorySize> &chip_mem = chip.memory();

  EXPECT_TRUE(res.has_value());
  EXPECT_TRUE(std::ranges::equal(
      max_size_rom, std::span{chip_mem}.subspan(Chip8::kProgramStart)));
}

// Erstellt einen zu großen ROM und prüft Fehlerabfangen
TEST(Chip8Test, LoadRomRejectsOversizedRom) {
  Chip8 chip;
  std::vector<std::uint8_t> oversized_rom(Chip8::kMaxRomSize + 1, 0xAB);
  const auto res = chip.loadRom(oversized_rom);

  ASSERT_FALSE(res.has_value());
  EXPECT_EQ(res.error(), Chip8::LoadError::RomTooLarge);
}

// Creates dummyFile and tests loading this file
TEST(Chip8Test, LoadRomFromFileLoadsValidFile) {
  Chip8 chip;
  const auto temp_path =
      std::filesystem::temp_directory_path() / "chip8_test_rom.ch8";
  std::ofstream file(temp_path, std::ios::binary);

  constexpr std::array<std::uint8_t, 4> test_rom{0x10, 0x20, 0xAA, 0xF0};
  ASSERT_TRUE(file.is_open());

  file.write(reinterpret_cast<const char *>(test_rom.data()),
             static_cast<std::streamsize>(test_rom.size()));
  file.close();

  const auto res = chip.loadRomFromFile(temp_path);

  EXPECT_TRUE(res.has_value());

  const std::array<std::uint8_t, Chip8::kMemorySize> &chip_mem = chip.memory();
  EXPECT_TRUE(std::ranges::equal(
      test_rom,
      std::span{chip_mem}.subspan(Chip8::kProgramStart, test_rom.size())));
  std::filesystem::remove(temp_path);
}

// Tests if loadRomFromFile throws error when getting a non-existing path
TEST(Chip8Test, loadRomFromFileHandelsFileNotFound) {
  Chip8 chip;

  const auto res = chip.loadRomFromFile("invalid-Path");
  ASSERT_FALSE(res.has_value());
  EXPECT_EQ(res.error(), Chip8::LoadError::FileNotFound);
}

// Tests if opcode is decoded correctly
TEST(Chip8Test, DecodeInstructionExtractsAllFields) {
  constexpr std::uint16_t opcode = 0xD125;
  constexpr Chip8::Instruction ins = Chip8::decodeInstruction(opcode);

  EXPECT_EQ(ins.raw, opcode);
  EXPECT_EQ(ins.first, 0xD);
  EXPECT_EQ(ins.x, 0x1);
  EXPECT_EQ(ins.y, 0x2);
  EXPECT_EQ(ins.n, 0x5);
  EXPECT_EQ(ins.nn, 0x25);
  EXPECT_EQ(ins.nnn, 0x125);
}

TEST(Chip8Test, FetchOpcodeReadBigEndianAndAdvancesPc) {
  Chip8 chip;
  const auto res =
      chip.loadRom(std::array<std::uint8_t, 4>{0x89, 0xAB, 0xCD, 0xEF});
  auto opcode = chip.fetchOpcode();

  ASSERT_TRUE(opcode.has_value());

  EXPECT_EQ(opcode.value(), 0x89AB);

  opcode = chip.fetchOpcode();
  EXPECT_EQ(opcode.value(), 0xCDEF);
}

TEST(Chip8Test, FetchOpcodeReturnsErrorAtEndOfMemory) {
  Chip8 chip;
  for (std::size_t i = 0; i < Chip8::kMaxRomSize / 2; i++) {
    auto opcode = chip.fetchOpcode();
  }

  auto opcode = chip.fetchOpcode();
  ASSERT_FALSE(opcode.has_value());
  EXPECT_EQ(opcode.error(), Chip8::FetchError::EndOfMemoryReached);
}

TEST(Chip8Test, InstructionClearScreen0x00E0) {
  Chip8 chip;
  chip.clearDrawFlag();

  // Loading test instruction into memory
  const auto res = chip.loadRom(std::array<std::uint8_t, 2>{0x00, 0xE0});
  ASSERT_TRUE(res.has_value());

  // cycling obv
  const auto res_cycle = chip.cycle();
  ASSERT_TRUE(res_cycle.has_value());

  Chip8::DisplayBuffer display = chip.display();

  // Checking if all pixels are off
  bool all_false = true;
  for (const auto val : display) {
    if (val) {
      all_false = false;
      break;
    }
  }

  EXPECT_TRUE(all_false);
  EXPECT_TRUE(chip.drawFlag());
}
