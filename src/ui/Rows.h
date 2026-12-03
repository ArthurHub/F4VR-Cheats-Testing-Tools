#pragma once

#include <imgui_internal.h>

#include <string_view>

#include "Drawing.h"
#include "FavoriteStars.h"
#include "HelpLine.h"

namespace cheats_tools::ui
{
    float slotWidth();
    ImRect slotBox(float rowRight, float top);
    // the target kind of a row's favorite star, by the row's key, for devbench and the tests to press
    inline constexpr std::string_view STAR_TARGET = "star";

    bool drawFavoriteStar(const ImRect& box, bool rowHovered, const RowFavorite& favorite, std::string_view key);
    bool takeStarPressed();
    PointedRow favoritePointed();
}
