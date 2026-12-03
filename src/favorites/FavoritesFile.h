#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "Favorites.h"

namespace cheats_tools::favorites
{
    std::variant<actions::ParamValues, std::string> parseParams(std::string_view text);
    FavoritesRead parseFavorites(std::string_view text);
    std::string favoritesText(const std::vector<Favorite>& favorites);
    FavoritesRead readFavorites(const std::filesystem::path& file);
    std::string writeFavorites(const std::filesystem::path& file, const std::vector<Favorite>& favorites);
}
