#include "chip8.hpp"
#include <gtest/gtest.h>

TEST(ALUTest, SetAndBitWiseOps) {
  Chip8 chip;
  const auto &v = chip.registers();
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 12>{
                               0x61,
                               0x10, // Setting Register
                               0x82,
                               0x10, // Setting Register 2 = 1
                               0x61,
                               0x05, // Setting Register 1 = 0xF3
                               0x82,
                               0x11, // v[2] = v[2] OR v[1]
                               0x82,
                               0x12, // v[2] = v[2] AND v[1]
                               0x82,
                               0x13, // v[2] = v[2] XOR v[1]
                           })
                  .has_value());

  // Sets register 1 = 0x10
  ASSERT_TRUE(chip.cycle().has_value());

  // v[2] = v[1]
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(1), v.at(2));

  // Sets reigster 1 = 0xF3
  ASSERT_TRUE(chip.cycle().has_value());

  // v[2] |= v[1]
  const std::uint8_t or_res = v.at(2) | v.at(1);
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(or_res, v.at(2));

  // v[2] &= v[1]
  const std::uint8_t and_res = v.at(2) & v.at(1);
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(and_res, v.at(2));

  // v[2] ^= v[1]
  const std::uint8_t xor_res = v.at(2) ^ v.at(1);
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(xor_res, v.at(2));
}

TEST(ALUTest, AdditionOverflowAndNoOverflow) {
  Chip8 chip;
  ASSERT_TRUE(
      chip.loadRom(std::array<std::uint8_t, 14>{
                       0x61,
                       0x01, // v[1] = 0x01
                       0x62,
                       0x02, // v[2] = 0x02
                       0x82,
                       0x14, // v[2] = v[2] + v[1] NO OVERFLOW
                       0x61,
                       0xFD, // v[1] = 0xFD
                       0x82,
                       0x14, // v[2] = v[2] + v[1] OVERFLOW
                       0x61,
                       0x00, // v[1] = 0x00
                       0x82,
                       0x14, // v[2] = v[2] + v[1] (0 + 0, resets VF 1 -> 0)
                   })
          .has_value());

  const auto &v = chip.registers();

  // Setting Regsiters
  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());

  // No-Overflow Addition
  EXPECT_EQ(v.at(0xF),
            0x0); // Overflow Flag should be 0, new chip initializes with 0
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0x2), 0x03);
  EXPECT_EQ(v.at(0xF), 0x0); // Without overlow it should still be 0

  // Setting register 1 to high value for overflow
  ASSERT_TRUE(chip.cycle().has_value());

  // Overflow Addition
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0xF), 1); // Overflow flag should be set
  EXPECT_EQ(v.at(0x2), 0x00);

  // Resetting v[1] = 0x00 and adding again (VF 1 -> 0, vy == 0 edge case)
  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0x2), 0x00);
  EXPECT_EQ(v.at(0xF), 0x0);
}

TEST(ALUTest, SubstractionBorrowAndNoBorrow) {
  Chip8 chip;
  const auto &v = chip.registers();
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 16>{
                               0x61,
                               0x01, // v[1] = 0x01
                               0x62,
                               0x01, // v[2] = 0x01
                               0x81,
                               0x25, // v[1] = v[1] - v[2] // no borrow
                               0x62,
                               0xF2, // v[2] = 0xF2
                               0x81,
                               0x25, // v[1] = v[1] - v[2] // borrow
                               0x62,
                               0x01, // v[2] = 0xF2
                               0x61,
                               0x01, // v[2] = 0xF2
                               0x81,
                               0x25, // v[1] = v[1] - v[2] // no borrow
                           })
                  .has_value());

  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());

  // Substraction with borrow v[x] - v[y]
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0xF), 0x01);
  EXPECT_EQ(v.at(0x01), static_cast<std::uint8_t>(0x01 - 0x01));

  // Setting Register v2 to high value
  ASSERT_TRUE(chip.cycle().has_value());

  // v[1] = v[1] - v[2]
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0xF), 0x00);
  EXPECT_EQ(v.at(0x01), static_cast<std::uint8_t>(0x00 - 0xF2));

  // v[1] = 0x01
  ASSERT_TRUE(chip.cycle().has_value());

  // v[2] = 0x01
  ASSERT_TRUE(chip.cycle().has_value());

  // v[1] = v[1] - v[2]
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0xF), 0x01);
  EXPECT_EQ(v.at(0x01), static_cast<std::uint8_t>(0x01 - 0x01));
}

TEST(ALUTest, SubstractionReverseBorrowAndNoBorrow) {
  Chip8 chip;
  const auto &v = chip.registers();
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 16>{
                               0x61,
                               0x01, // v[1] = 0x01
                               0x62,
                               0x01, // v[2] = 0x01
                               0x81,
                               0x27, // v[1] = v[2] - v[1] (equal, no borrow)
                               0x61,
                               0xF2, // v[1] = 0xF2
                               0x81,
                               0x27, // v[1] = v[2] - v[1] (borrow)
                               0x62,
                               0x05, // v[2] = 0x05
                               0x61,
                               0x01, // v[1] = 0x01
                               0x81,
                               0x27, // v[1] = v[2] - v[1] (vy > vx, no borrow)
                           })
                  .has_value());

  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());

  // Equal: v[1] = 0x01 - 0x01 = 0x00, VF = 1
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0xF), 0x01);
  EXPECT_EQ(v.at(0x01), 0x00);

  // Set v[1] = 0xF2, then borrow: v[1] = 0x01 - 0xF2 = 0x0F, VF = 0
  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0xF), 0x00);
  EXPECT_EQ(v.at(0x01), static_cast<std::uint8_t>(0x01 - 0xF2));

  // Set v[2] = 0x05, v[1] = 0x01, then no borrow: v[1] = 0x05 - 0x01 = 0x04,
  // VF = 1
  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0xF), 0x01);
  EXPECT_EQ(v.at(0x01), 0x04);
}

TEST(ALUTest, BitShiftRight) {
  Chip8 chip;
  const auto &v = chip.registers();
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 4>{
                               0x62,
                               0xFF, // v[2] = 0xFF
                               0x81,
                               0x26, // v[1] = v[2] >> 1
                           })
                  .has_value());

  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0xF), 0x1);
  EXPECT_EQ(v.at(0x1), 0x7F);
}

TEST(ALUTest, BitShiftLeft) {
  Chip8 chip;
  const auto &v = chip.registers();
  ASSERT_TRUE(chip.loadRom(std::array<std::uint8_t, 8>{
                               0x62,
                               0xFF, // v[2] = 0xFF (MSB = 1)
                               0x81,
                               0x2E, // v[1] = v[2] << 1 -> 0xFE, VF = 1
                               0x62,
                               0x7F, // v[2] = 0x7F (MSB = 0)
                               0x81,
                               0x2E, // v[1] = v[2] << 1 -> 0xFE, VF = 0
                           })
                  .has_value());

  // MSB = 1: v[1] = 0xFE, VF = 1
  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0xF), 0x1);
  EXPECT_EQ(v.at(0x1), 0xFE);

  // MSB = 0: v[1] = 0xFE, VF = 0 (resets VF 1 -> 0)
  ASSERT_TRUE(chip.cycle().has_value());
  ASSERT_TRUE(chip.cycle().has_value());
  EXPECT_EQ(v.at(0xF), 0x0);
  EXPECT_EQ(v.at(0x1), 0xFE);
}
