#pragma once

#include <cstdint>
#include <vector>

#include "items/ModIndex.h"

namespace cheats_tools::areas::items
{
    cheats_tools::items::ModIndex scanMods();
    std::vector<std::uint32_t> recordSlots(const RE::TESForm& item);
    std::vector<std::uint32_t> recordKeywords(const RE::TESForm& item);
    std::vector<std::uint32_t> keywordsOf(const RE::BGSKeywordForm& keywords);
}
