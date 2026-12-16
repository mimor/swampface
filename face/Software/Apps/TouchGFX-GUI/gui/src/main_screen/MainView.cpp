#include <gui/main_screen/MainView.hpp>
#include <gui/common/DateLabels.hpp>

#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>
#include <touchgfx/canvas_widget_renderer/CanvasWidgetRenderer.hpp>

/// The face is square and everything on it is centred.
static const int16_t kFaceWidth = 240;

/**
 * swamp-club's colours as the panel shows them. It has two bits per channel,
 * so each is the nearest of 0, 85, 170 and 255; the dim forms are what stale
 * stats are drawn in, since the panel has no alpha to fade them with.
 *
 * A dim form is one step below its full form with its main channels still at
 * 170. The fonts' edge pixels are blended in the same two bits, so text in a
 * colour that tops out at 85 loses all its edge pixels to the background: a
 * one-pixel skeleton in which open letters (Murk) fade into the background
 * and dense ones (Beast) still read as bright, so the line looks half dimmed.
 */
namespace Palette
{
static touchgfx::colortype rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return touchgfx::Color::getColorFromRGB(r, g, b);
}

static touchgfx::colortype green()      { return rgb(85, 255, 0); }   // #39ff14
static touchgfx::colortype greenDim()   { return rgb(0, 170, 0); }
static touchgfx::colortype greenTrack() { return rgb(0, 85, 0); }
static touchgfx::colortype cyan()       { return rgb(0, 170, 255); }  // #22d3ee
static touchgfx::colortype cyanDim()    { return rgb(0, 85, 170); }
static touchgfx::colortype amber()      { return rgb(255, 170, 0); }  // #fbbf24
static touchgfx::colortype amberDim()   { return rgb(170, 85, 0); }
static touchgfx::colortype magenta()    { return rgb(255, 85, 255); } // #e879f9
static touchgfx::colortype magentaDim() { return rgb(170, 0, 170); }
static touchgfx::colortype red()        { return rgb(255, 0, 85); }   // #ff003c
static touchgfx::colortype redDim()     { return rgb(170, 0, 0); }
static touchgfx::colortype background() { return rgb(0, 0, 0); }      // #060c0a rounds to black
} // namespace Palette

MainView::MainView()
    : mCanvasBuffer{}
    , mShown{ 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }  // nothing on screen yet, so the first reading draws
    , mStyle{ false, false }
    , mStats()
    , mStatsDrawn(false)
{
}

void MainView::addLine(touchgfx::TextArea &area, int16_t y, int16_t height)
{
    area.setPosition(0, y, kFaceWidth, height);
    add(area);
}

void MainView::addWildcardLine(touchgfx::TextAreaWithOneWildcard &area,
                               touchgfx::Unicode::UnicodeChar *buffer,
                               touchgfx::TypedTextId text, int16_t y, int16_t height)
{
    buffer[0] = 0;
    area.setWildcard(buffer);
    area.setTypedText(touchgfx::TypedText(text));
    addLine(area, y, height);
}

void MainView::addRing(touchgfx::Circle &ring, touchgfx::PainterABGR2222 &painter,
                       touchgfx::colortype color, int16_t sweep)
{
    ring.setPosition(0, 0, kFaceWidth, kFaceWidth);
    ring.setCenter(kFaceWidth / 2, kFaceWidth / 2);
    ring.setRadius(kRingRadius);
    ring.setLineWidth(kRingWidth);
    ring.setArc(0, sweep);
    painter.setColor(color);
    ring.setPainter(painter);
    add(ring);
}

void MainView::setupScreen()
{
    MainViewBase::setupScreen();

    __background.setColor(Palette::background());

    // Retro's battery, rules and day's readings are not part of this face.
    // They stay in the generated base, which cannot be regenerated on Linux,
    // so they are hidden rather than removed.
    touchgfx::Drawable *unused[] = {
        &battery, &ruleTop, &ruleBottom,
        &stepsIcon, &stepsText, &activityIcon, &activityText, &hrIcon, &hrText,
    };
    for (touchgfx::Drawable *d : unused) {
        d->setVisible(false);
    }

    hourText.setColor(Palette::green());
    colonText.setColor(Palette::green());
    minuteText.setColor(Palette::green());

    dateText.setPosition(0, kDateY, kFaceWidth, 24);
    dateText.setColor(Palette::cyan());

    // The Season pass ring: a track all the way round and a fill over it.
    touchgfx::CanvasWidgetRenderer::setupBuffer(mCanvasBuffer, kCanvasBufferSize);

    addRing(ringTrack, ringTrackPainter, Palette::greenTrack(), 360);

    ringFill.setCapPrecision(180);
    ringFill.setVisible(false);
    addRing(ringFill, ringFillPainter, Palette::green(), 0);

    addWildcardLine(passText, passBuffer, T_TMP_SF_SMALL, kPassY, 18);
    addWildcardLine(scoreText, scoreBuffer, T_TMP_SF_SCORE, kScoreY, 34);
    addWildcardLine(tierText, tierBuffer, T_TMP_SF_SMALL, kTierY, 18);

    ageText.setColor(Palette::red());
    addWildcardLine(ageText, ageBuffer, T_TMP_SF_SMALL, kAgeY, 18);

    statusText.setTypedText(touchgfx::TypedText(T_TEXT_SF_NO_STATS));
    addLine(statusText, kTierY - 18, 18);

    // The real readings go up before the first frame rather than after the
    // first tick. The clock style decides how the clock and the date read, so
    // it is adopted before either is written.
    mStyle = presenter->clockStyle();

    setTime(presenter->currentTime());
    setStats(presenter->stats());
}

void MainView::tearDownScreen()
{
    MainViewBase::tearDownScreen();
}

void MainView::place(touchgfx::TextArea &area, int16_t x, int16_t width)
{
    // Repaint where it was, then where it is: setPosition() invalidates
    // neither, and a widget that has moved has left a hole behind it.
    area.invalidate();
    area.setPosition(x, kClockY, width, kClockHeight);
    area.invalidate();
}

void MainView::layoutClock()
{
    const int16_t hourWidth   = static_cast<int16_t>(hourText.getTextWidth());
    const int16_t minuteWidth = static_cast<int16_t>(minuteText.getTextWidth());
    const int16_t colonWidth  = mStyle.is12h
                              ? static_cast<int16_t>(colonText.getTextWidth())
                              : kGap24;

    const int16_t total = static_cast<int16_t>(hourWidth + colonWidth + minuteWidth);

    int16_t x = static_cast<int16_t>((kFaceWidth - total) / 2);

    place(hourText, x, hourWidth);
    x = static_cast<int16_t>(x + hourWidth);

    place(colonText, x, colonWidth);
    x = static_cast<int16_t>(x + colonWidth);

    place(minuteText, x, minuteWidth);

    // invalidate(), not invalidateContent(): the latter does nothing on a
    // widget that has just been hidden.
    colonText.setVisible(mStyle.is12h);
    colonText.invalidate();
}

void MainView::updateClockText()
{
    if (mStyle.is12h) {
        const uint8_t hour12 = (mShown.hour % 12u) == 0u ? 12u : (mShown.hour % 12u);
        Unicode::snprintf(hourTextBuffer, HOURTEXT_SIZE, "%u",
                          static_cast<unsigned>(hour12));
    } else {
        Unicode::snprintf(hourTextBuffer, HOURTEXT_SIZE, "%02u",
                          static_cast<unsigned>(mShown.hour));
    }

    Unicode::snprintf(minuteTextBuffer, MINUTETEXT_SIZE, "%02u",
                      static_cast<unsigned>(mShown.minute));
}

void MainView::updateDateText()
{
    const touchgfx::TypedText day(App::Labels::kDayLabels[mShown.wday % 7u]);
    const touchgfx::TypedText month(App::Labels::kMonthLabels[mShown.mon % 12u]);

    // The weekday leads whichever way round the rest goes, so the setting
    // moves only the two parts after it.
    touchgfx::Unicode::UnicodeChar dayMonth[DATETEXT_SIZE];
    if (mStyle.monthFirst) {
        Unicode::snprintf(dayMonth, DATETEXT_SIZE, "%s %u",
                          month.getText(),
                          static_cast<unsigned>(mShown.mday));
    } else {
        Unicode::snprintf(dayMonth, DATETEXT_SIZE, "%u %s",
                          static_cast<unsigned>(mShown.mday),
                          month.getText());
    }

    if (mStyle.is12h) {
        const touchgfx::TypedText meridiem(
            App::Labels::kMeridiemLabels[mShown.hour >= 12u ? 1 : 0]);

        Unicode::snprintf(dateTextBuffer, DATETEXT_SIZE, "%s %s %s",
                          day.getText(),
                          dayMonth,
                          meridiem.getText());
    } else {
        Unicode::snprintf(dateTextBuffer, DATETEXT_SIZE, "%s %s",
                          day.getText(),
                          dayMonth);
    }

    dateText.invalidate();
}

void MainView::setTime(const WallTime &time)
{
    if (time == mShown) {
        return;
    }

    mShown = time;

    updateClockText();
    layoutClock();
    updateDateText();
}

void MainView::setClockStyle(const ClockStyle &style)
{
    if (style == mStyle) {
        return;
    }

    mStyle = style;

    updateClockText();
    layoutClock();
    updateDateText();
}

void MainView::setStats(const Stats::Snapshot &stats)
{
    if (mStatsDrawn && (stats == mStats)) {
        return;
    }
    mStats = stats;
    mStatsDrawn = true;

    const bool known = (stats.state == Stats::State::Fresh) ||
                       (stats.state == Stats::State::Stale);
    const bool stale = (stats.state == Stats::State::Stale);

    // No stats, or none that can be read: one quiet line where the Rank
    // would be, and an empty ring. Never a number that might be wrong.
    statusText.setTypedText(touchgfx::TypedText(
        stats.state == Stats::State::Unreadable ? T_TEXT_SF_BAD_STATS
                                                : T_TEXT_SF_NO_STATS));
    statusText.setColor(stats.state == Stats::State::Unreadable ? Palette::redDim()
                                                                : Palette::cyanDim());
    statusText.setVisible(!known);
    statusText.invalidate();

    const bool showRank = known && stats.hasRank;
    Unicode::strncpy(scoreBuffer, showRank ? stats.score : "", 8);
    scoreBuffer[7] = 0;
    scoreText.setColor(stale ? Palette::amberDim() : Palette::amber());
    scoreText.setVisible(showRank);
    scoreText.invalidate();

    tierBuffer[0] = 0;
    if (showRank) {
        Unicode::fromUTF8(reinterpret_cast<const uint8_t *>(stats.rankTier),
                          tierBuffer, 24);
        tierBuffer[23] = 0;
    }
    tierText.setColor(stale ? Palette::magentaDim() : Palette::magenta());
    tierText.setVisible(showRank);
    tierText.invalidate();

    const bool showPass = known && stats.hasPass;
    Unicode::strncpy(passBuffer, showPass ? stats.passTier : "", 8);
    passBuffer[7] = 0;
    passText.setColor(stale ? Palette::cyanDim() : Palette::cyan());
    passText.setVisible(showPass);
    passText.invalidate();

    // A zero-span arc still draws both round caps, so an empty fill is hidden
    // rather than drawn at nothing.
    const int16_t sweep = static_cast<int16_t>((static_cast<int32_t>(stats.passPermille) * 360) / 1000);
    ringFill.invalidate();
    ringFill.setArc(0, sweep);
    ringFillPainter.setColor(stale ? Palette::greenDim() : Palette::green());
    ringFill.setVisible(showPass && (sweep > 0));
    ringFill.invalidate();

    Unicode::strncpy(ageBuffer, stale ? stats.age : "", 8);
    ageBuffer[7] = 0;
    ageText.setVisible(stale);
    ageText.invalidate();
}
