#pragma once

#include <string>
#include <string_view>
#include <vector>

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheat_tools_vr::areas::developer::console
{
    std::vector<std::string> commandLines(std::string_view command);
}
