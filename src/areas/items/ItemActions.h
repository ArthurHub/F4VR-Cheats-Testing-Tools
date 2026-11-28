#pragma once

#include <cstdint>

#include "actions/ActionRegistry.h"
#include "items/ItemIndex.h"

namespace cheat_tools_vr::areas::items
{
    // the ids of the Items area's actions
    inline constexpr auto ADD = "items.add";

    void registerItemActions(actions::ActionRegistry& registry);
    void setGameDataLoaded();
    const cheat_tools_vr::items::ItemIndex* itemIndex();
    int inventoryCount(std::uint32_t formId);
}
