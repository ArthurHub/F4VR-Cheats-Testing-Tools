#pragma once

#include <chrono>
#include <vector>

#include "ModStack.h"
#include "actions/ActionRegistry.h"

namespace cheats_tools::areas::items
{
    // the ids of the mods' actions
    inline constexpr auto ATTACH_MOD = "items.attachMod";
    inline constexpr auto REMOVE_LEGENDARY = "items.removeLegendary";
    inline constexpr auto EQUIP = "items.equip";

    // how long an attach, a legendary effect's removal and an equip wait for the game to make them
    inline constexpr std::chrono::milliseconds MOD_TIMEOUT{ 5000 };

    void registerModActions(actions::ActionRegistry& registry);
    const cheats_tools::items::ModIndex* modIndex();
    std::vector<ModStack> modStacks();
}
