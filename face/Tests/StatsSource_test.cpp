#include <gtest/gtest.h>
#include "KernelTestDoubles.hpp"
#include "StatsSource.hpp"

#include <string>

using SDK::TestSupport::KernelFixture;
using Stats::Snapshot;
using Stats::State;
using Stats::StatsSource;

namespace
{

constexpr uint32_t kFetched = 1765814280;  // 2025-12-15 16:58 UTC
constexpr uint32_t kMinute = 60;
constexpr uint32_t kHour = 60 * kMinute;

/// The example in docs/stats-file.md.
const char kExample[] =
  R"({"v":1,"ts":1765814280,"interval":10,"member":"mimor",)"
  R"("rank":{"score":718454,"tier":"Murk Beast"},)"
  R"("pass":{"tier":12,"of":15,"into":240,"span":750}})";

Snapshot pollAt(KernelFixture &fixture, uint32_t now)
{
  StatsSource source(fixture.kernel, "stats.json");
  return source.poll(now);
}

} // namespace

TEST(StatsSource, FreshStatsShowRankAndPass)
{
  KernelFixture fixture;
  fixture.fileSystem.seedFile("stats.json", kExample);

  const Snapshot s = pollAt(fixture, kFetched + 4 * kMinute);

  EXPECT_EQ(s.state, State::Fresh);
  ASSERT_TRUE(s.hasRank);
  EXPECT_STREQ(s.score, "718k");
  EXPECT_STREQ(s.rankTier, "Murk Beast");
  ASSERT_TRUE(s.hasPass);
  EXPECT_STREQ(s.passTier, "T12");
  EXPECT_EQ(s.passPermille, 320);  // 240 of 750
  EXPECT_STREQ(s.age, "");
}

TEST(StatsSource, StatsOlderThanTwiceTheIntervalAreStaleWithTheirAge)
{
  KernelFixture fixture;
  fixture.fileSystem.seedFile("stats.json", kExample);

  const Snapshot s = pollAt(fixture, kFetched + 3 * kHour + 12 * kMinute);

  EXPECT_EQ(s.state, State::Stale);
  EXPECT_STREQ(s.age, "3h");
  EXPECT_STREQ(s.score, "718k");   // still shown
  EXPECT_STREQ(s.passTier, "T12");
}

TEST(StatsSource, ExactlyTwiceTheIntervalIsStillFresh)
{
  KernelFixture fixture;
  fixture.fileSystem.seedFile("stats.json", kExample);

  EXPECT_EQ(pollAt(fixture, kFetched + 20 * kMinute).state, State::Fresh);
  EXPECT_EQ(pollAt(fixture, kFetched + 20 * kMinute + 1).state, State::Stale);
}

TEST(StatsSource, AFetchTimeAheadOfTheClockIsFresh)
{
  KernelFixture fixture;
  fixture.fileSystem.seedFile("stats.json", kExample);

  EXPECT_EQ(pollAt(fixture, kFetched - kHour).state, State::Fresh);
}

TEST(StatsSource, NoFileMeansNoStats)
{
  KernelFixture fixture;

  const Snapshot s = pollAt(fixture, kFetched);

  EXPECT_EQ(s.state, State::NoStats);
  EXPECT_FALSE(s.hasRank);
  EXPECT_FALSE(s.hasPass);
}

TEST(StatsSource, MalformedFilesAreUnreadableNotGarbage)
{
  const char *bad[] = {
    "",
    R"({"v":1,"ts":1765814280,"interval":10,"rank":{"score":718)",   // cut short
    "not json at all",
    R"({"ts":1765814280,"interval":10})",                            // no version
    R"({"v":2,"ts":1765814280,"interval":10})",                      // newer format
    R"({"v":1,"ts":"yesterday","interval":10})",                     // wrong type
    R"({"v":1,"ts":1765814280,"interval":0})",                       // no interval
    R"({"v":1,"ts":-5,"interval":10})",
    R"({"v":1,"ts":1765814280,"interval":10,"rank":{"score":718454}})",  // half a rank
    R"({"v":1,"ts":1765814280,"interval":10,"pass":{"tier":12,"of":15,"into":2.5,"span":750}})",
  };

  for (const char *text : bad) {
    KernelFixture fixture;
    fixture.fileSystem.seedFile("stats.json", text);

    const Snapshot s = pollAt(fixture, kFetched);

    EXPECT_EQ(s.state, State::Unreadable) << text;
    EXPECT_FALSE(s.hasRank) << text;
    EXPECT_FALSE(s.hasPass) << text;
  }
}

TEST(StatsSource, AFileOverTwoKilobytesIsRefused)
{
  KernelFixture fixture;
  std::string big(kExample);
  big.insert(1, R"("pad":")" + std::string(2048, 'x') + R"(",)");
  fixture.fileSystem.seedFile("stats.json", big);

  EXPECT_EQ(pollAt(fixture, kFetched).state, State::Unreadable);
}

TEST(StatsSource, UnknownFieldsAreIgnored)
{
  KernelFixture fixture;
  fixture.fileSystem.seedFile("stats.json",
    R"({"v":1,"ts":1765814280,"interval":10,"theme":{"accent":[1,2,3]},)"
    R"("rank":{"score":718454,"tier":"Murk Beast","ordinal":10},)"
    R"("pass":{"campaign":"genesis","tier":12,"of":15,"into":240,"span":750,"canClaim":false}})");

  const Snapshot s = pollAt(fixture, kFetched);

  EXPECT_EQ(s.state, State::Fresh);
  EXPECT_STREQ(s.score, "718k");
  EXPECT_STREQ(s.rankTier, "Murk Beast");
  EXPECT_EQ(s.passPermille, 320);
}

TEST(StatsSource, RankAndPassAreEachOptional)
{
  KernelFixture fixture;
  fixture.fileSystem.seedFile("stats.json",
    R"({"v":1,"ts":1765814280,"interval":10,"rank":{"score":718454,"tier":"Murk Beast"}})");

  Snapshot s = pollAt(fixture, kFetched);
  EXPECT_EQ(s.state, State::Fresh);
  EXPECT_TRUE(s.hasRank);
  EXPECT_FALSE(s.hasPass);

  fixture.fileSystem.seedFile("stats.json",
    R"({"v":1,"ts":1765814280,"interval":10,"pass":{"tier":3,"of":15,"into":0,"span":400}})");

  s = pollAt(fixture, kFetched);
  EXPECT_EQ(s.state, State::Fresh);
  EXPECT_FALSE(s.hasRank);
  EXPECT_TRUE(s.hasPass);
  EXPECT_EQ(s.passPermille, 0);
}

TEST(StatsSource, TheTopPassTierIsAFullRing)
{
  KernelFixture fixture;
  fixture.fileSystem.seedFile("stats.json",
    R"({"v":1,"ts":1765814280,"interval":10,"pass":{"tier":15,"of":15,"into":980,"span":0}})");

  const Snapshot s = pollAt(fixture, kFetched);

  EXPECT_STREQ(s.passTier, "T15");
  EXPECT_EQ(s.passPermille, 1000);
}

TEST(StatsSource, ALongTierNameIsCutToFit)
{
  KernelFixture fixture;
  fixture.fileSystem.seedFile("stats.json",
    R"({"v":1,"ts":1765814280,"interval":10,)"
    R"("rank":{"score":1,"tier":"The Quite Unreasonably Long Tier Name"}})");

  const Snapshot s = pollAt(fixture, kFetched);

  EXPECT_STREQ(s.rankTier, "The Quite Unreasonably ");
}

TEST(StatsSource, AnUnreadableFileKeepsTheLastGoodStats)
{
  KernelFixture fixture;
  StatsSource source(fixture.kernel, "stats.json");

  fixture.fileSystem.seedFile("stats.json", kExample);
  ASSERT_EQ(source.poll(kFetched).state, State::Fresh);

  // The relay was cut off half way through a write.
  fixture.fileSystem.seedFile("stats.json", R"({"v":1,"ts":17658)");

  Snapshot s = source.poll(kFetched + kMinute);
  EXPECT_EQ(s.state, State::Fresh);
  EXPECT_STREQ(s.score, "718k");

  s = source.poll(kFetched + 2 * kHour);
  EXPECT_EQ(s.state, State::Stale);
  EXPECT_STREQ(s.age, "2h");
}

TEST(StatsSource, ADeletedFileClearsTheStats)
{
  KernelFixture fixture;
  StatsSource source(fixture.kernel, "stats.json");

  fixture.fileSystem.seedFile("stats.json", kExample);
  ASSERT_EQ(source.poll(kFetched).state, State::Fresh);

  fixture.fileSystem.remove("stats.json");

  EXPECT_EQ(source.poll(kFetched).state, State::NoStats);
}
