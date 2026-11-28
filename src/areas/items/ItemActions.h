#pragma once

#include <cstdint>

#include "actions/ActionRegistry.h"
#include "items/ItemIndex.h"

namespace cheat_tools_vr::areas::items
{
    // the ids of the Items area's actions
    inline constexpr auto ADD = "items.add";
    inline constexpr auto ADD_EACH = "items.addEach";

    // the most items Add each adds at once
    inline constexpr std::size_t MAX_ADD_EACH = 1000;

    void registerItemActions(actions::ActionRegistry& registry);
    void setGameDataLoaded();
    const cheat_tools_vr::items::ItemIndex* itemIndex();
    int inventoryCount(std::uint32_t formId);
}
