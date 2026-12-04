#include "chip8.hpp"
#include <gtest/gtest.h>

TEST(Chip8Test, PixelIndexCalculatesRowMajor) {
  EXPECT_EQ(Chip8::pixelIndex(0, 0), 0);
}
