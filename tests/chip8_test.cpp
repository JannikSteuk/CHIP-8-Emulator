#include "chip8.hpp"
#include <gtest/gtest.h>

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

TEST(Chip8Test, drawFlag) {
  Chip8 chip;
  EXPECT_TRUE(chip.drawFlag());
  chip.clearDrawFlag();
  EXPECT_FALSE(chip.drawFlag());
}

TEST(Chip8Test, ProgramCounter) {
  const Chip8 chip;
  EXPECT_EQ(chip.pc(), chip.kProgramStart);
}
