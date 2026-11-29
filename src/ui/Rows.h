#pragma once

#include <imgui_internal.h>

#include "Drawing.h"
#include "HelpLine.h"

namespace cheats_tools::ui
{
    float slotWidth();
    ImRect slotBox(float rowRight, float top);
    void drawFavoriteStar(const ImRect& box, bool pointed);
    PointedRow favoritePointed();
}
