#ifndef STATS_SNAPSHOT_HPP
#define STATS_SNAPSHOT_HPP

#include <cstdint>
#include <cstring>

namespace Stats
{

/** @brief What the face can say about the stats it has. */
enum class State : uint8_t {
  NoStats    = 0,  ///< No stats file: the relay has not written one yet
  Unreadable = 1,  ///< A stats file that cannot be read, and nothing better
  Fresh      = 2,  ///< Stats no older than twice the refresh interval
  Stale      = 3,  ///< Older than that: still shown, dimmed, with their age
};

/**
 * @brief The stats as the face draws them: already formatted, so the GUI only
 *        copies text and sets one arc.
 *
 * Fixed-size and plain, because it travels from the service to the GUI inside
 * a message and has to mean the same on the 32-bit watch and a 64-bit PC.
 */
struct Snapshot {
  State    state = State::NoStats;
  bool     hasRank = false;     ///< score and rankTier are set
  bool     hasPass = false;     ///< passTier and passPermille are set
  uint16_t passPermille = 0;    ///< Share of the current pass tier done, 0..1000
  char     score[8] = {};       ///< Rank score in short form, "718k"
  char     rankTier[24] = {};   ///< Rank tier name, "Murk Beast" (UTF-8)
  char     passTier[8] = {};    ///< Season pass tier label, "T12"
  char     age[8] = {};         ///< Age of the stats, "3h"; empty unless stale

  bool operator==(const Snapshot &o) const
  {
    return (state == o.state) && (hasRank == o.hasRank) &&
           (hasPass == o.hasPass) && (passPermille == o.passPermille) &&
           (std::strcmp(score, o.score) == 0) &&
           (std::strcmp(rankTier, o.rankTier) == 0) &&
           (std::strcmp(passTier, o.passTier) == 0) &&
           (std::strcmp(age, o.age) == 0);
  }

  bool operator!=(const Snapshot &o) const { return !(*this == o); }
};

} // namespace Stats

#endif // STATS_SNAPSHOT_HPP
