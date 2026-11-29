#pragma once

#include <vector>

#include "actions/ActionRegistry.h"
#include "items/KeepRule.h"

namespace cheats_tools::areas::items
{
    // the id of Remove every item, a destructive action of Items » Bulk adds
    inline constexpr auto REMOVE_ALL = "items.removeAll";

    void registerRemoveAction(actions::ActionRegistry& registry);
    std::vector<cheats_tools::items::ListedStack> playerStacks();
}
