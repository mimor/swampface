/**
 ******************************************************************************
 * @file    Service.hpp
 * @brief   Swampface service: the clock, the clock format and the stats.
 ******************************************************************************
 */

#ifndef SERVICE_HPP
#define SERVICE_HPP

#include "SDK/Kernel/Kernel.hpp"

#include "StatsSnapshot.hpp"
#include "StatsSource.hpp"

#include <cstdint>
#include <ctime>

/**
 * @class Service
 * @brief Background half of the face: it owns everything the face draws.
 *
 * The face has no second hand, so the loop wakes once a minute, when the
 * minute turns, or when a message arrives. Each wake publishes the time; at
 * most once a minute, and whenever the GUI resumes, it also re-reads the stats
 * file the relay writes. Stale is judged against the wall clock on every read,
 * because the file does not change when its stats grow old.
 *
 * The face subscribes to no sensors: it draws none, and the heart-rate sensor
 * in particular would keep the optical sensor on for nothing.
 */
class Service
{
public:
    Service(SDK::Kernel &kernel);

    virtual ~Service() = default;

    void run();

private:
    /**
     * @brief Re-read the kernel's system settings and publish what changed.
     *
     * The settings are pull-only, so this runs when the GUI starts, when it
     * resumes, and on a once-a-minute poll that catches a change pushed from
     * the phone while the face is on screen.
     */
    void refreshSystemSettings();

    /** @brief Re-read the stats file and publish what the face should show. */
    void refreshStats();

    /** @brief Re-send everything the GUI draws, whether or not it has changed. */
    void republishAll();

    void publishTime(const std::tm &local);
    void publishClockFormat();
    void publishStats(const Stats::Snapshot &stats);

    SDK::Kernel &mKernel;
    Stats::StatsSource mStatsSource;

    uint8_t  mHour;                 ///< Last reading sent to the GUI
    uint8_t  mMinute;
    uint8_t  mMday;
    uint8_t  mWday;
    uint8_t  mMon;
    bool     mTimeSent;             ///< A time has reached the GUI

    uint32_t mSettingsAt;           ///< Monotonic tick of the last settings read
    bool     mIs12h;                ///< Clock format as last read from settings
    bool     mMonthFirst;           ///< Date order as last read from settings
    bool     mSentIs12h;            ///< Last format sent to the GUI
    bool     mSentMonthFirst;
    bool     mFormatSent;           ///< A format has reached the GUI

    uint32_t        mStatsAt;       ///< Monotonic tick of the last stats read
    Stats::Snapshot mSentStats;     ///< Last stats sent to the GUI
    bool            mStatsSent;     ///< Stats have reached the GUI
};

#endif // SERVICE_HPP
