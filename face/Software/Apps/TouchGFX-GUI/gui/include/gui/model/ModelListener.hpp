#ifndef MODELLISTENER_HPP
#define MODELLISTENER_HPP

#include <gui/model/Model.hpp>
#include <gui/common/FrontendApplication.hpp>

/**
 * @class ModelListener
 * @brief What the screen is told when something it draws has changed.
 *
 * All of these are pushed: the service is what watches the clock, the stats
 * file and the settings, and the screen only hears about a value that differs from
 * the one it was last given.
 */
class ModelListener
{
public:
    ModelListener() : model(0) {}

    virtual ~ModelListener() {}

    void bind(Model* m)
    {
        model = m;
    }

    /** @brief A new reading arrived, differing from the one on screen. */
    virtual void onTime(const WallTime &time) { (void)time; }

    /** @brief The stats to show changed. */
    virtual void onStats(const Stats::Snapshot &stats) { (void)stats; }

    /** @brief The watch's 12/24-hour setting changed, or arrived for the first time. */
    virtual void onClockStyle(const ClockStyle &style) { (void)style; }


protected:
    Model* model;
};

#endif // MODELLISTENER_HPP
