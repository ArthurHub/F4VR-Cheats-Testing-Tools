#pragma once

#include <nlohmann/json.hpp>

#include "actions/ActionRegistry.h"
#include "player/PerkChart.h"

namespace cheats_tools::areas::player
{
    // a perk's rank, persistent: `perk` (its first rank's form) and `rank`
    inline constexpr auto PERK_RANK = "player.perkRank";

    void registerPerkActions(actions::ActionRegistry& registry);
    const cheats_tools::player::PerkChart& perkChart();
    nlohmann::json readPerks(const nlohmann::json& args);
}
