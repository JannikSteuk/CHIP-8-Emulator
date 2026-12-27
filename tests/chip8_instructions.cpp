#include "chip8.hpp"
#include <algorithm>
#include <gtest/gtest.h>
//
// ====================== INSTRUCTIONS =========================

TEST(InstructionTest, InstructionMovePc0x1NNN) {
  Chip8 chip;
  const auto res = chip.loadRom(std::array<std::uint8_t, 2>{0x12, 0x34});
  EXPECT_TRUE(res.has_value());

  const auto res_cycle = chip.cycle();
  EXPECT_TRUE(res_cycle.has_value());

  std::uint16_t pc = chip.pc();
  EXPECT_EQ(pc, 0x234);
}

// Test to set the register to given value
TEST(InstructionTest, InstructionSetRegisterToValue0x6XNN) {
  Chip8 chip;
  const auto res = chip.loadRom(std::array<std::uint8_t, 2>{0x60, 0xAB});
  EXPECT_TRUE(res.has_value());

  const auto res_cycle = chip.cycle();
  EXPECT_TRUE(res_cycle.has_value());

  const auto registers = chip.registers();
  EXPECT_EQ(registers[0], 0xAB);
}

// Testing addition if registervalues with overflow
TEST(InstructionTest, InstructionAddValueToRegister0x7XNN) {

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

TEST(InstructionTest, InstructionSetRegisterIndexToValueANNN) {

  Chip8 chip;
  const auto res = chip.loadRom(std::array<std::uint8_t, 2>{0xA1, 0x23});
  EXPECT_TRUE(res.has_value());

  const auto res_cycle = chip.cycle();
  EXPECT_TRUE(res_cycle.has_value());

  std::uint16_t i = chip.i();
  EXPECT_EQ(i, 0x123);
}

TEST(InstructionTest, DrawAndCollision) {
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
TEST(InstructionTest, InstructionCallSubRoutineAndReturn) {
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
TEST(InstructionTest, InstructionSkipIfEqual) {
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

TEST(InstructionTest, InstructionSkipIfNotEqual) {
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

TEST(InstructionTest, InstructionSkipIfRegisterEqual) {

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

TEST(InstructionTest, InstructionSkipIfRegisterNotEqual) {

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
TEST(InstructionTest, InstructionJumpWithOffset) {
  Chip8 chip;
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 4>{0x60, 0x10, 0xB1, 0x00})
                  .has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(chip.registers().at(0), 0x10);
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(chip.pc(), 0x10 + 0x100);
}
