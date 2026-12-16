#include "Service.hpp"
#include "Commands.hpp"

#include "SDK/Messages/MessageBase.hpp"
#include "SDK/Messages/MessageTypes.hpp"
#include "SDK/Messages/MessageGuard.hpp"
#include "SDK/Messages/CommandMessages.hpp"

#include <ctime>

#define LOG_MODULE_PRX      "Service"
#define LOG_MODULE_LEVEL    LOG_LEVEL_INFO
#include "SDK/UnaLogger/Logger.h"

static constexpr uint32_t kSecondsPerMinute = 60;
static constexpr uint32_t kMsPerSecond      = 1000;

/// Grace period after launch for the GUI to come up. The service is started
/// just before its GUI, so the no-GUI exit in run() must not trip during a
/// normal launch.
static constexpr uint32_t kStartupGraceMs = 5u * kMsPerSecond;

/// How long to wait for the kernel to answer a settings request.
static constexpr uint32_t kSettingsTimeoutMs = 100;

/// How often to re-read the system settings unprompted.
static constexpr uint32_t kSettingsPollMs = 60u * kMsPerSecond;

/// How often to re-read the stats file unprompted. The relay refreshes every
/// five minutes at the most, and the age the face shows moves in minutes.
static constexpr uint32_t kStatsPollMs = 60u * kMsPerSecond;

/// The stats file, in the face's own folder: the kernel roots every path an
/// app opens there, so this is /Apps/<folder>/stats.json on the watch.
static constexpr const char *kStatsPath = "stats.json";

/** @brief Read the local time, to the minute. */
static void readLocalTime(std::tm &out)
{
  std::time_t utc = time(nullptr);

#if defined(_WIN32) || defined(_WIN64)
  localtime_s(&out, &utc);
#else
  localtime_r(&utc, &out);
#endif
}

/** @brief How much of the current minute is left, from a reading already taken. */
static uint32_t msToNextMinute(const std::tm &local)
{
  const uint32_t sec = static_cast<uint32_t>(local.tm_sec) % kSecondsPerMinute;
  return (kSecondsPerMinute - sec) * kMsPerSecond;
}

Service::Service(SDK::Kernel &kernel)
  : mKernel(kernel)
  , mStatsSource(kernel, kStatsPath)
  , mHour(0)
  , mMinute(0)
  , mMday(0)
  , mWday(0)
  , mMon(0)
  , mTimeSent(false)
  , mSettingsAt(0)
  , mIs12h(false)
  , mMonthFirst(false)
  , mSentIs12h(false)
  , mSentMonthFirst(false)
  , mFormatSent(false)
  , mStatsAt(0)
  , mSentStats()
  , mStatsSent(false)
{
}

void Service::run()
{
  LOG_INFO("Started\n");

  bool guiStarted = false;
  const uint32_t startTime = mKernel.sys.getTimeMs();

  while (true) {
    std::tm local {};
    readLocalTime(local);
    publishTime(local);

    uint32_t wait = msToNextMinute(local);

    const uint32_t nowMs = mKernel.sys.getTimeMs();
    if ((nowMs - mSettingsAt) >= kSettingsPollMs) {
      refreshSystemSettings();
    }
    if ((nowMs - mStatsAt) >= kStatsPollMs) {
      refreshStats();
    }

    // No GUI yet. One that has not come up by the end of the grace never
    // will, so leave once the grace has run out.
    if (!guiStarted) {
      const uint32_t elapsed = mKernel.sys.getTimeMs() - startTime;
      if (elapsed >= kStartupGraceMs) {
        LOG_INFO("GUI never started, exiting service\n");
        return;
      }
      if ((kStartupGraceMs - elapsed) < wait) {
        wait = kStartupGraceMs - elapsed;
      }
    }

    SDK::MessageBase *msg;
    if (!mKernel.comm.getMessage(msg, wait)) {
      continue;
    }

    bool done = false;

    switch (msg->getType()) {
      case SDK::MessageType::COMMAND_APP_NOTIF_GUI_RUN:
        LOG_INFO("GUI is now running\n");
        guiStarted = true;
        refreshSystemSettings();
        republishAll();
        break;

      // The GUI resumed after being off screen, possibly across a
      // settings change or a new stats file.
      case CustomMessage::REFRESH:
        republishAll();
        break;

      case SDK::MessageType::COMMAND_APP_STOP:
      case SDK::MessageType::COMMAND_APP_NOTIF_GUI_STOP:
        done = true;
        break;

      default:
        break;
    }

    mKernel.comm.releaseMessage(msg);

    if (done) {
      LOG_INFO("Exiting\n");
      return;
    }
  }
}

void Service::republishAll()
{
  mTimeSent   = false;
  mFormatSent = false;
  mStatsSent  = false;

  // The clock is republished by the loop's next turn, which is immediate.
  refreshSystemSettings();
  refreshStats();
}

void Service::refreshSystemSettings()
{
  // Stamped whether or not the read succeeds, so a kernel that is not
  // answering is retried on the next poll rather than on every turn.
  mSettingsAt = mKernel.sys.getTimeMs();

  if (auto msg = SDK::make_msg<SDK::Message::RequestSystemSettings>(mKernel)) {
    if (msg.send(kSettingsTimeoutMs) && msg.ok()) {
      mIs12h      = msg->timeFormat;
      mMonthFirst = msg->dateMonthFirst;
    }
  }

  publishClockFormat();
}

void Service::refreshStats()
{
  mStatsAt = mKernel.sys.getTimeMs();

  const uint32_t nowUtc = static_cast<uint32_t>(time(nullptr));
  publishStats(mStatsSource.poll(nowUtc));
}

void Service::publishTime(const std::tm &local)
{
  const uint8_t hour   = static_cast<uint8_t>(local.tm_hour);
  const uint8_t minute = static_cast<uint8_t>(local.tm_min);
  const uint8_t mday   = static_cast<uint8_t>(local.tm_mday);
  const uint8_t wday   = static_cast<uint8_t>(local.tm_wday);
  const uint8_t mon    = static_cast<uint8_t>(local.tm_mon);

  if (mTimeSent && (hour == mHour) && (minute == mMinute) &&
    (mday == mMday) && (wday == mWday) && (mon == mMon)) {
    return;
  }

  mHour     = hour;
  mMinute   = minute;
  mMday     = mday;
  mWday     = wday;
  mMon      = mon;
  // Set from the result, not before it: send_msg fails when the GUI's
  // queue is full, and a value recorded as sent is never offered again.
  mTimeSent = SDK::send_msg<CustomMessage::Time>(mKernel, hour, minute, mday, wday, mon);
}

void Service::publishClockFormat()
{
  if (mFormatSent && (mIs12h == mSentIs12h) &&
      (mMonthFirst == mSentMonthFirst)) {
    return;
  }

  mSentIs12h      = mIs12h;
  mSentMonthFirst = mMonthFirst;
  mFormatSent     = SDK::send_msg<CustomMessage::ClockFormat>(
    mKernel, mSentIs12h, mSentMonthFirst);
}

void Service::publishStats(const Stats::Snapshot &stats)
{
  if (mStatsSent && (stats == mSentStats)) {
    return;
  }

  mSentStats = stats;
  mStatsSent = SDK::send_msg<CustomMessage::StatsShown>(mKernel, mSentStats);
}
