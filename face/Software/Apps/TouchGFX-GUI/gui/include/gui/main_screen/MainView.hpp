#ifndef MAINVIEW_HPP
#define MAINVIEW_HPP

#include <gui_generated/main_screen/MainViewBase.hpp>
#include <gui/main_screen/MainPresenter.hpp>
#include <touchgfx/widgets/TextArea.hpp>
#include <touchgfx/widgets/TextAreaWithWildcard.hpp>
#include <touchgfx/widgets/canvas/Circle.hpp>
#include <touchgfx/widgets/canvas/PainterABGR2222.hpp>

#include "StatsSnapshot.hpp"

/**
 * @class MainView
 * @brief The Swampface: time and date in the middle, Rank above them, the
 *        Season pass as a ring round the edge.
 *
 * The screen layout in the generated MainViewBase is ClockfaceRetro's, which
 * cannot be regenerated without TouchGFX Designer (Windows only). So this
 * class keeps the base's clock and date widgets, moves them, hides the ones
 * the face does not use, and adds everything else itself: the ring, the Rank
 * lines, the pass tier, the age and the quiet no-stats line.
 */
class MainView : public MainViewBase
{
public:
    MainView();
    virtual ~MainView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();

    /** @brief Set the clock and the date line, if the reading has changed. */
    void setTime(const WallTime &time);

    /** @brief Adopt the clock format and the date order the watch is set to. */
    void setClockStyle(const ClockStyle &style);

    /** @brief Show the stats as the service last reported them. */
    void setStats(const Stats::Snapshot &stats);

private:
    /** @brief Centre the hour, separator and minute as one group on the face. */
    void layoutClock();

    /** Move a text area, repainting what it leaves as well as where it lands. */
    static void place(touchgfx::TextArea &area, int16_t x, int16_t width);

    void updateClockText();
    void updateDateText();

    /** Put a text area of the face's own in place, centred across the face. */
    void addLine(touchgfx::TextArea &area, int16_t y, int16_t height);

    /** Put a line with one wildcard in place, its buffer empty to start. */
    void addWildcardLine(touchgfx::TextAreaWithOneWildcard &area,
                         touchgfx::Unicode::UnicodeChar *buffer,
                         touchgfx::TypedTextId text, int16_t y, int16_t height);

    /** Put a rim ring in place, centred just inside the face's edge. */
    void addRing(touchgfx::Circle &ring, touchgfx::PainterABGR2222 &painter,
                 touchgfx::colortype color, int16_t sweep);

    /// Vertical placement of the clock band and the lines round it.
    static const int16_t kPassY = 14;
    static const int16_t kScoreY = 30;
    static const int16_t kTierY = 64;
    static const int16_t kClockY = 82;
    static const int16_t kClockHeight = 66;
    static const int16_t kDateY = 150;
    static const int16_t kAgeY = 178;

    /// What the design leaves between hour and minute in the 24-hour form,
    /// where there is no colon to separate them.
    static const int16_t kGap24 = 10;

    /// The ring: centred on the face, just inside its edge.
    static const int16_t kRingRadius = 114;
    static const int16_t kRingWidth = 6;

    /// Two rim rings fit in this; see writing-a-clockface.md in the SDK.
    static const uint32_t kCanvasBufferSize = 3600;
    uint8_t mCanvasBuffer[kCanvasBufferSize];

    touchgfx::Circle ringTrack;
    touchgfx::PainterABGR2222 ringTrackPainter;
    touchgfx::Circle ringFill;
    touchgfx::PainterABGR2222 ringFillPainter;

    touchgfx::TextAreaWithOneWildcard passText;
    touchgfx::Unicode::UnicodeChar passBuffer[8];
    touchgfx::TextAreaWithOneWildcard scoreText;
    touchgfx::Unicode::UnicodeChar scoreBuffer[8];
    touchgfx::TextAreaWithOneWildcard tierText;
    touchgfx::Unicode::UnicodeChar tierBuffer[24];
    touchgfx::TextAreaWithOneWildcard ageText;
    touchgfx::Unicode::UnicodeChar ageBuffer[8];
    touchgfx::TextArea statusText;

    WallTime        mShown;   ///< Reading currently on the display
    ClockStyle      mStyle;   ///< Settings the clock and date are drawn in
    Stats::Snapshot mStats;   ///< Stats currently on the display
    bool            mStatsDrawn;
};

#endif // MAINVIEW_HPP
