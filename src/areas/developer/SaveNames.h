#pragma once

#include <string>
#include <string_view>

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::areas::developer
{
    std::string cleanSaveName(std::string_view name);
    std::string timedSaveName(std::string_view prefix, int hour, int minute, int second);
}
