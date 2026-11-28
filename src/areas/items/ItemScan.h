#pragma once

#include <string>
#include <vector>

#include "items/ItemIndex.h"

namespace cheat_tools_vr::areas::items
{
    cheat_tools_vr::items::ItemIndex scanItems();
    std::vector<std::string> keywordIds(const RE::TESForm& form);
}
