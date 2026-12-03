#pragma once

#include <filesystem>

#include "actions/ActionRegistry.h"
#include "favorites/Favorites.h"

namespace cheats_tools::areas::favorites
{
    // the ids of the favorites' actions
    inline constexpr auto ADD_FAVORITE = "favorites.add";
    inline constexpr auto REMOVE_FAVORITE = "favorites.remove";

    void registerFavoriteActions(actions::ActionRegistry& registry, const std::filesystem::path& favoritesFile);
    void setFormCheck(actions::ActionRegistry& registry);
    cheats_tools::favorites::FavoritesRead readFavoritesFile();
}
