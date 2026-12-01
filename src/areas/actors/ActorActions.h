#pragma once

#include <nlohmann/json.hpp>

#include "actions/ActionRegistry.h"

namespace cheats_tools::areas::actors
{
    // persistent: places `count` (1 to 25) of an NPC (`npc`, its record) in front of the player, `as` ally, neutral or
    // foe; a Unique NPC's copy spawns as its record has it
    inline constexpr auto SPAWN = "actors.spawn";
    // persistent: disables and marks for deletion every actor the mod spawned this session
    inline constexpr auto REMOVE_SPAWNED = "actors.removeSpawned";

    void registerActorActions(actions::ActionRegistry& registry);
    void setGameDataLoaded();
    void onSessionLoaded();
    void onFrameUpdate();
    nlohmann::json readNpcs(const nlohmann::json& args);
    nlohmann::json readSpawned();
}
