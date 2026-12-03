#pragma once

#include <filesystem>

#include "actions/ActionRegistry.h"
#include "favorites/Favorites.h"

namespace cheats_tools::areas::favorites
{
    using cheats_tools::favorites::ADD_FAVORITE;
    using cheats_tools::favorites::REMOVE_FAVORITE;

    void registerFavoriteActions(actions::ActionRegistry& registry, const std::filesystem::path& favoritesFile);
    void setFormCheck(actions::ActionRegistry& registry);
    cheats_tools::favorites::FavoritesRead readFavoritesFile();
}
