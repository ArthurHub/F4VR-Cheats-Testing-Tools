#pragma once

#include <filesystem>

#include <nlohmann/json.hpp>

#include "actions/ActionRegistry.h"
#include "favorites/Favorites.h"

namespace cheats_tools::areas::favorites
{
    using cheats_tools::favorites::ADD_FAVORITE;
    using cheats_tools::favorites::REMOVE_FAVORITE;

    void registerFavoriteActions(actions::ActionRegistry& registry, const std::filesystem::path& favoritesFile);
    void setFormCheck(actions::ActionRegistry& registry);
    cheats_tools::favorites::FavoritesRead readFavoritesFile();
    nlohmann::json favoritesQuery(const actions::ActionRegistry& registry, const cheats_tools::favorites::FavoritesRead& read);
}
