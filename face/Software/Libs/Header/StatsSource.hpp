#ifndef STATS_SOURCE_HPP
#define STATS_SOURCE_HPP

#include "StatsSnapshot.hpp"
#include "SDK/Kernel/Kernel.hpp"

#include <cstddef>
#include <cstdint>

namespace Stats
{

/**
 * @brief Reads the stats file the relay writes and says what the face should
 *        show. The file format is docs/stats-file.md.
 *
 * The file is read whole on every poll; it is a few hundred bytes. Unknown
 * fields are ignored, so the relay can add some without breaking the face.
 * A file that cannot be read does not wipe stats already shown: the last good
 * ones stay, judged against the clock as before, because a half-written file
 * says nothing about the stats themselves.
 */
class StatsSource
{
public:
  /// Files above this are refused; the relay writes well under it.
  static constexpr size_t kMaxFileSize = 2048;

  /// The only format version this face reads.
  static constexpr uint32_t kVersion = 1;

  StatsSource(const SDK::Kernel &kernel, const char *path);

  /**
   * @brief Re-read the stats file and judge it against the wall clock.
   * @param nowUtc Seconds since the Unix epoch, UTC.
   */
  Snapshot poll(uint32_t nowUtc);

  /** @brief The stats as the file last held them, with Stats::State decided. */
  struct Parsed {
    uint32_t fetchedAt = 0;      ///< ts: Unix seconds, UTC
    uint32_t intervalMin = 0;    ///< interval: refresh interval in minutes
    bool     hasRank = false;
    uint32_t score = 0;
    char     rankTier[24] = {};
    bool     hasPass = false;
    uint32_t passTier = 0;
    uint32_t passTiers = 0;
    uint32_t passInto = 0;
    uint32_t passSpan = 0;
  };

private:
  enum class Read { Ok, Missing, Malformed };

  Read readFile(size_t &len);

  const SDK::Kernel &mKernel;
  const char        *mPath;
  char               mBuf[kMaxFileSize];
  Parsed             mLast;
  bool               mHaveLast;
};

/**
 * @brief Parse the text of a stats file.
 * @return false when it is not a stats file this face can read.
 */
bool parseStats(const char *text, size_t len, StatsSource::Parsed &out);

/** @brief Stale: older than twice the refresh interval. */
bool isStale(uint32_t fetchedAt, uint32_t intervalMin, uint32_t nowUtc);

} // namespace Stats

#endif // STATS_SOURCE_HPP
