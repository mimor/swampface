/**
 ******************************************************************************
 * @file    Commands.hpp
 * @brief   Messages exchanged between the Swampface service and GUI.
 ******************************************************************************
 */

#ifndef COMMANDS_HPP
#define COMMANDS_HPP

#include "SDK/Messages/MessageBase.hpp"
#include "SDK/Messages/MessageTypes.hpp"

#include "StatsSnapshot.hpp"

#include <cstdint>

// Force 4-byte alignment for all message structures
#pragma pack(push, 4)

namespace CustomMessage {

// Service --> GUI
constexpr SDK::MessageType::Type TIME         = 0x00000003;
constexpr SDK::MessageType::Type CLOCK_FORMAT = 0x00000005;
constexpr SDK::MessageType::Type STATS        = 0x00000006;

// GUI --> Service
constexpr SDK::MessageType::Type REFRESH      = 0x00000010;

/**
 * @brief The local time, to the minute, and the date that goes with it.
 *
 * The face draws nothing finer than a minute, so nothing finer is carried.
 * Sent when the minute turns.
 */
struct Time : public SDK::MessageBase {
  uint8_t hour;       ///< 0..23, always; the GUI is what folds it to 12
  uint8_t minute;     ///< 0..59
  uint8_t mday;       ///< Day of month, 1..31
  uint8_t wday;       ///< Day of week, 0 = Sunday, as std::tm::tm_wday
  uint8_t mon;        ///< Month, 0 = January, as std::tm::tm_mon

  Time()
    : SDK::MessageBase(TIME)
    , hour(0)
    , minute(0)
    , mday(0)
    , wday(0)
    , mon(0)
  {}

  Time(uint8_t hour, uint8_t minute, uint8_t mday, uint8_t wday, uint8_t mon)
    : Time()
  {
    this->hour   = hour;
    this->minute = minute;
    this->mday   = mday;
    this->wday   = wday;
    this->mon    = mon;
  }
};

/**
 * @brief How the watch is set to write the time and the date.
 *
 * Both are read from the kernel's system settings, which are pull-only: there
 * is no event when either changes, so the service re-reads them when the GUI
 * starts, whenever the GUI asks with @ref Refresh, and on a slow poll.
 */
struct ClockFormat : public SDK::MessageBase {
  bool is12h;
  bool monthFirst;

  ClockFormat()
    : SDK::MessageBase(CLOCK_FORMAT)
    , is12h(false)
    , monthFirst(false)
  {}

  ClockFormat(bool is12h, bool monthFirst)
    : ClockFormat()
  {
    this->is12h      = is12h;
    this->monthFirst = monthFirst;
  }
};

/**
 * @brief The stats, ready to draw.
 *
 * A whole snapshot every time, never a delta: the GUI's queue is ten deep and
 * evicts its oldest entry while the face is suspended, so any one message has
 * to be enough on its own.
 */
struct StatsShown : public SDK::MessageBase {
  Stats::Snapshot stats;

  StatsShown()
    : SDK::MessageBase(STATS)
    , stats()
  {}

  explicit StatsShown(const Stats::Snapshot &stats)
    : StatsShown()
  {
    this->stats = stats;
  }
};

/**
 * @brief GUI to service: everything you know, again, now.
 *
 * Sent when the GUI resumes. The kernel suspends a clockface rather than
 * stopping it, so coming back from Settings brings no lifecycle message the
 * service could hang a re-read off. Answering this republishes the format and
 * re-reads the stats file.
 */
struct Refresh : public SDK::MessageBase {
  Refresh()
    : SDK::MessageBase(REFRESH)
  {}
};

// The kernel's message pools top out at 256 bytes and an oversized send is
// dropped silently; the simulator allocates with new[] and would not show it.
// The header is 32 bytes on the watch and 40 on a 64-bit PC, so these hold
// for both when they hold here.
static_assert(sizeof(Time) <= 256, "Time must fit the largest kernel message pool");
static_assert(sizeof(ClockFormat) <= 256, "ClockFormat must fit the largest kernel message pool");
static_assert(sizeof(StatsShown) <= 256, "StatsShown must fit the largest kernel message pool");
static_assert(sizeof(Refresh) <= 256, "Refresh must fit the largest kernel message pool");

} // namespace CustomMessage

#pragma pack(pop)

#endif // COMMANDS_HPP
