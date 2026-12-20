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

// ====================== INSTRUCTIONS =========================

TEST(Chip8Test, InstructionMovePc0x1NNN) {
  Chip8 chip;
  const auto res = chip.loadRom(std::array<std::uint8_t, 2>{0x12, 0x34});
  EXPECT_TRUE(res.has_value());

  const auto res_cycle = chip.cycle();
  EXPECT_TRUE(res_cycle.has_value());

  std::uint16_t pc = chip.pc();
  EXPECT_EQ(pc, 0x234);
}

// Test to set the register to given value
TEST(Chip8Test, InstructionSetRegisterToValue0x6XNN) {
  Chip8 chip;
  const auto res = chip.loadRom(std::array<std::uint8_t, 2>{0x60, 0xAB});
  EXPECT_TRUE(res.has_value());

  const auto res_cycle = chip.cycle();
  EXPECT_TRUE(res_cycle.has_value());

  const auto registers = chip.registers();
  EXPECT_EQ(registers[0], 0xAB);
}

// Testing addition if registervalues with overflow
TEST(Chip8Test, InstructionAddValueToRegister0x7XNN) {

  Chip8 chip;
  const auto res =
      chip.loadRom(std::array<std::uint8_t, 4>{0x60, 0xFF, 0x70, 0x01});
  EXPECT_TRUE(res.has_value());

  // Loading Value into Register
  const auto res_cycle1 = chip.cycle();
  EXPECT_TRUE(res_cycle1.has_value());

  const auto &registers = chip.registers();
  EXPECT_EQ(registers[0], 0xFF);

  // Adding Value to register
  const auto res_cycle2 = chip.cycle();
  EXPECT_TRUE(res_cycle2.has_value());

  EXPECT_EQ(registers[0], 0x00);
}

TEST(Chip8Test, InstructionSetRegisterIndexToValueANNN) {

  Chip8 chip;
  const auto res = chip.loadRom(std::array<std::uint8_t, 2>{0xA1, 0x23});
  EXPECT_TRUE(res.has_value());

  const auto res_cycle = chip.cycle();
  EXPECT_TRUE(res_cycle.has_value());

  std::uint16_t i = chip.i();
  EXPECT_EQ(i, 0x123);
}

TEST(Chip8Test, DrawAndCollision) {
  Chip8 chip;
  const auto res = chip.loadRom(std::array<std::uint8_t, 8>{
      0x00, 0xE0, 0xA0, 0x50, 0xD0, 0x15, 0xD0, 0x15});
  EXPECT_TRUE(res.has_value());

  // clear display
  auto val = chip.cycle();

  // setting register index
  val = chip.cycle();

  // drawing sprite to screen
  val = chip.cycle();

  const auto &registers = chip.registers();

  // Expects no collisions, because screen is empty
  EXPECT_EQ(registers[0xF], 0);

  // Checking if screen-bits are set correclty
  constexpr std::array<std::string_view, 5> expected = {"####", "#..#", "#..#",
                                                        "#..#", "####"};
  for (std::size_t row = 0; row < 5; row++) {
    for (std::size_t col = 0; col < 4; col++) {
      EXPECT_EQ(chip.display()[Chip8::pixelIndex(col, row)],
                expected[row][col] == '#');
    }
  }

  // For clearing written font
  val = chip.cycle();

  // none_of checks all display_values and tests if they are negative
  EXPECT_TRUE(std::ranges::none_of(chip.display(), [](bool p) { return p; }));

  EXPECT_EQ(registers.at(0xF), 1);
}

// SubRoutineCallAndReturn
TEST(Chip8Test, InstructionCallSubRoutineAndReturn) {
  Chip8 chip;
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 6>{0x22, 0x04, 0x00, 0x00,
                                                       0x00, 0xEE})
                  .has_value());
  EXPECT_EQ(chip.pc(), Chip8::kProgramStart);
  ASSERT_TRUE(chip.cycle());
  EXPECT_EQ(chip.pc(), 0x204);

  ASSERT_TRUE(chip.cycle());
  EXPECT_EQ(chip.pc(), 0x202);
}

// Tests InstructionSkipIfEqualFunction
TEST(Chip8Test, InstructionSkipIfEqual) {
  Chip8 chip;

  // Equal Case
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 4>{0x60, 0x10, 0x30, 0x10})
                  .has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  const auto &registers = chip.registers();
  ASSERT_EQ(registers.at(0), 0x10);
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(chip.pc(), Chip8::kProgramStart + 6);

  // Not-Equal Case
  Chip8 chip2;
  ASSERT_TRUE(chip2.loadRom(std::array<std::uint8_t, 4>{0x60, 0x10, 0x30, 0x20})
                  .has_value());
  ASSERT_TRUE(chip2.cycle().has_value());
  const auto &registers2 = chip2.registers();
  ASSERT_EQ(registers2.at(0), 0x10);
  ASSERT_TRUE(chip2.cycle().has_value());
  EXPECT_EQ(chip2.pc(), Chip8::kProgramStart + 4);
}

TEST(Chip8Test, InstructionSkipIfNotEqual) {
  Chip8 chip;

  // Equal Case
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 4>{0x60, 0x10, 0x40, 0x10})
                  .has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  const auto &registers = chip.registers();
  ASSERT_EQ(registers.at(0), 0x10);
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(chip.pc(), Chip8::kProgramStart + 4);

  // Not-Equal Case
  Chip8 chip2;
  ASSERT_TRUE(chip2.loadRom(std::array<std::uint8_t, 4>{0x60, 0x10, 0x40, 0x20})
                  .has_value());
  ASSERT_TRUE(chip2.cycle().has_value());
  const auto &registers2 = chip2.registers();
  ASSERT_EQ(registers2.at(0), 0x10);
  ASSERT_TRUE(chip2.cycle().has_value());
  EXPECT_EQ(chip2.pc(), Chip8::kProgramStart + 6);
}

TEST(Chip8Test, InstructionSkipIfRegisterEqual) {

  // Equal Case

  Chip8 chip;
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 6>{0x60, 0x10, 0x61, 0x10,
                                                       0x50, 0x10})
                  .has_value());

  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());

  const auto &registers = chip.registers();

  EXPECT_EQ(registers.at(0), 0x10);
  EXPECT_EQ(registers.at(1), 0x10);

  ASSERT_TRUE(chip.cycle().has_value());

  EXPECT_EQ(chip.pc(), Chip8::kProgramStart + 8);

  Chip8 chip2;
  ASSERT_TRUE(chip2
                  .loadRom(std::array<std::uint8_t, 6>{0x60, 0x10, 0x61, 0x20,
                                                       0x50, 0x10})
                  .has_value());

  ASSERT_TRUE(chip2.cycle().has_value());
  ASSERT_TRUE(chip2.cycle().has_value());

  const auto &registers2 = chip2.registers();

  EXPECT_EQ(registers2.at(0), 0x10);
  EXPECT_EQ(registers2.at(1), 0x20);

  ASSERT_TRUE(chip2.cycle().has_value());

  EXPECT_EQ(chip2.pc(), Chip8::kProgramStart + 6);
}

TEST(Chip8Test, InstructionSkipIfRegisterNotEqual) {

  // Equal Case

  Chip8 chip;
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 6>{0x60, 0x10, 0x61, 0x10,
                                                       0x90, 0x10})
                  .has_value());

  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());

  const auto &registers = chip.registers();

  EXPECT_EQ(registers.at(0), 0x10);
  EXPECT_EQ(registers.at(1), 0x10);

  ASSERT_TRUE(chip.cycle().has_value());

  EXPECT_EQ(chip.pc(), Chip8::kProgramStart + 6);

  Chip8 chip2;
  ASSERT_TRUE(chip2
                  .loadRom(std::array<std::uint8_t, 6>{0x60, 0x10, 0x61, 0x20,
                                                       0x90, 0x10})
                  .has_value());

  ASSERT_TRUE(chip2.cycle().has_value());
  ASSERT_TRUE(chip2.cycle().has_value());

  const auto &registers2 = chip2.registers();

  EXPECT_EQ(registers2.at(0), 0x10);
  EXPECT_EQ(registers2.at(1), 0x20);

  ASSERT_TRUE(chip2.cycle().has_value());

  EXPECT_EQ(chip2.pc(), Chip8::kProgramStart + 8);
}

// Instruction Jump with Offset
TEST(Chip8Test, InstructionJumpWithOffset) {
  Chip8 chip;
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 4>{0x60, 0x10, 0xB1, 0x00})
                  .has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(chip.registers().at(0), 0x10);
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(chip.pc(), 0x10 + 0x100);
}
