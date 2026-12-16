/**
 ******************************************************************************
 * @file    DateLabels.hpp
 * @brief   Text IDs the face selects between at runtime for the date line.
 ******************************************************************************
 */

#ifndef DATELABELS_HPP
#define DATELABELS_HPP

#include <texts/TextKeysAndLanguages.hpp>

namespace App::Labels
{

/**
 * @brief Abbreviated day name, indexed by std::tm::tm_wday (0 = Sunday).
 *
 * Static strings rather than literals in code: the set is known at build time,
 * and keeping them in the text database leaves translation a text-database
 * job. The face reads them back with TypedText::getText() and writes them into
 * the date wildcard, which is why every glyph they can hold is also in that
 * typography's WildcardCharacters.
 */
inline constexpr touchgfx::TypedTextId kDayLabels[7] = {
  T_TEXT_SUN,
  T_TEXT_MON,
  T_TEXT_TUE,
  T_TEXT_WED,
  T_TEXT_THU,
  T_TEXT_FRI,
  T_TEXT_SAT
};

/** @brief Abbreviated month name, indexed by std::tm::tm_mon (0 = January). */
inline constexpr touchgfx::TypedTextId kMonthLabels[12] = {
  T_TEXT_JAN,
  T_TEXT_FEB,
  T_TEXT_MAR,
  T_TEXT_APR,
  T_TEXT_MAY,
  T_TEXT_JUN,
  T_TEXT_JUL,
  T_TEXT_AUG,
  T_TEXT_SEP,
  T_TEXT_OCT,
  T_TEXT_NOV,
  T_TEXT_DEC
};

/** @brief AM / PM, indexed by whether the hour is 12 or later. */
inline constexpr touchgfx::TypedTextId kMeridiemLabels[2] = {
  T_TEXT_AM,
  T_TEXT_PM
};

} // namespace App::Labels

#endif // DATELABELS_HPP
