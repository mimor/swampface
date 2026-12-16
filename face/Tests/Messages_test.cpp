#include <gtest/gtest.h>
#include "Commands.hpp"

// Commands.hpp static_asserts every message against the 256-byte pool. This
// test compiles it on the 64-bit host, where the header is 40 bytes rather
// than the watch's 32, and records the actual size of the largest one.
TEST(Messages, StatsFitTheKernelPoolWithRoomToSpare)
{
  EXPECT_LE(sizeof(CustomMessage::StatsShown), 256u);
  EXPECT_LE(sizeof(Stats::Snapshot), 216u);
}
