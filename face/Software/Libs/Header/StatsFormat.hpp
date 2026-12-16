#ifndef STATS_FORMAT_HPP
#define STATS_FORMAT_HPP

#include <cstddef>
#include <cstdint>

namespace Stats
{

/**
 * @brief Write a score in short form: 718454 -> "718k", 1234567 -> "1.2M".
 */
void formatShortScore(uint32_t score, char *buf, size_t size);

/**
 * @brief Write how old the stats are, in the largest unit that reads well:
 *        "25m" under an hour, "3h" under two days, "4d" from then on.
 *        Always rounded down.
 */
void formatAge(uint32_t seconds, char *buf, size_t size);

/** @brief Write a Season pass tier as its label: 12 -> "T12". */
void formatPassTier(uint32_t tier, char *buf, size_t size);

} // namespace Stats

#endif // STATS_FORMAT_HPP
