#pragma once

#include <string>
#include <vector>

#include "items/ItemIndex.h"

namespace cheats_tools::areas::items
{
    cheats_tools::items::ItemIndex scanItems();
    std::vector<std::string> keywordIds(const RE::TESForm& form);
    std::vector<int> bipedSlots(const RE::TESForm& form);
    std::string armorRace(const RE::TESForm& form);
    bool flaggedNotPlayable(const RE::TESForm& form);
}
