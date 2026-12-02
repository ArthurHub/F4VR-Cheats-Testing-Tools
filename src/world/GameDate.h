#pragma once

#include <string>

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::world
{
    // the game's calendar globals as the game keeps them: GameMonth 1 to 12, GameYear the year less 2000 (287 is 2287)
    inline constexpr int MONTHS = 12;
    inline constexpr int YEAR_OFFSET = 2000;
    inline constexpr int MIN_YEAR = 2287;
    inline constexpr int MAX_YEAR = 2400;

    // the hours of a day: GameHour runs from 0 up to it, and the calendar turns the day at it
    inline constexpr float HOURS_PER_DAY = 24.0f;

    int daysInMonth(int month);
    int dayInMonth(int day, int month);
    std::string clockText(float hour);
}
