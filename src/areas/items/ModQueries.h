#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "ModStack.h"

namespace cheats_tools::areas::items
{
    /**
     * What devbench's mods asks of the game, so a test gives it without one: the mod index (null before the game's data
     * is loaded), the player's weapon and armor stacks, the held weapon first, and the editor ID of a keyword by its
     * form ID, for the item's own keywords.
     */
    struct ModQueriesHost
    {
        std::function<const cheats_tools::items::ModIndex*()> index;
        std::function<std::vector<ModStack>()> stacks;
        std::function<std::string(std::uint32_t formId)> keywordId;
    };

    nlohmann::json modsQuery(const ModQueriesHost& host, const nlohmann::json& args);
}
