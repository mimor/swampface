#include <gtest/gtest.h>
#include "StatsFormat.hpp"

#include <string>

namespace
{

std::string shortScore(uint32_t score)
{
  char buf[8];
  Stats::formatShortScore(score, buf, sizeof(buf));
  return buf;
}

std::string age(uint32_t seconds)
{
  char buf[8];
  Stats::formatAge(seconds, buf, sizeof(buf));
  return buf;
}

std::string passTier(uint32_t tier)
{
  char buf[8];
  Stats::formatPassTier(tier, buf, sizeof(buf));
  return buf;
}

constexpr uint32_t kMinute = 60;
constexpr uint32_t kHour = 60 * kMinute;
constexpr uint32_t kDay = 24 * kHour;

} // namespace

TEST(ShortScore, ThousandsDropTheDecimalFromThreeDigitsOn)
{
  EXPECT_EQ(shortScore(718454), "718k");
}

TEST(ShortScore, MillionsKeepOneDecimalBelowAHundred)
{
  EXPECT_EQ(shortScore(1234567), "1.2M");
  EXPECT_EQ(shortScore(26435292), "26.4M");
  EXPECT_EQ(shortScore(264352920), "264M");
}

TEST(ShortScore, SmallScoresAreWrittenInFull)
{
  EXPECT_EQ(shortScore(0), "0");
  EXPECT_EQ(shortScore(999), "999");
}

TEST(ShortScore, TruncatesRatherThanRoundsUp)
{
  EXPECT_EQ(shortScore(999999), "999k");
  EXPECT_EQ(shortScore(7290), "7.2k");
}

TEST(ShortScore, DropsAZeroDecimal)
{
  EXPECT_EQ(shortScore(1000000), "1M");
  EXPECT_EQ(shortScore(1050000), "1M");
}

TEST(ShortScore, LargestScoreFits)
{
  EXPECT_EQ(shortScore(4294967295u), "4.2G");
}

TEST(ShortScore, NeverOverrunsTheBuffer)
{
  char buf[3] = { 'x', 'x', 'x' };
  Stats::formatShortScore(718454, buf, sizeof(buf));
  EXPECT_STREQ(buf, "71");
}

TEST(Age, MinutesUnderAnHour)
{
  EXPECT_EQ(age(0), "0m");
  EXPECT_EQ(age(25 * kMinute + 59), "25m");
  EXPECT_EQ(age(59 * kMinute), "59m");
}

TEST(Age, HoursUnderTwoDays)
{
  EXPECT_EQ(age(kHour), "1h");
  EXPECT_EQ(age(3 * kHour + 12 * kMinute), "3h");
  EXPECT_EQ(age(47 * kHour + 59 * kMinute), "47h");
}

TEST(Age, DaysFromTwoDaysOn)
{
  EXPECT_EQ(age(2 * kDay), "2d");
  EXPECT_EQ(age(9 * kDay + 23 * kHour), "9d");
  EXPECT_EQ(age(4294967295u), "49710d");
}

TEST(PassTier, IsTheTierNumberAfterAT)
{
  EXPECT_EQ(passTier(1), "T1");
  EXPECT_EQ(passTier(12), "T12");
}
