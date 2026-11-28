#pragma once

#include <span>
#include <string_view>

#include <imgui_internal.h>

#include "Drawing.h"
#include "HelpLine.h"
#include "imgui/controls/Rows.h"
#include "imgui/controls/TextRange.h"

namespace cheat_tools_vr::ui
{
    /**
     * How a row of the panel looks: the amber dot after its name while the mod has it changed, the tone of its control,
     * whether it is disabled, and what of its name a search found.
     */
    struct RowLook
    {
        bool dot = false;
        controls::Tone tone = controls::Tone::Normal;
        bool disabled = false;

        // the ranges of its label a search found, which are underlined
        std::span<const controls::TextRange> found = {};
    };

    controls::Row buttonRow(std::string_view id, std::string_view label, std::string_view buttonText, const RowLook& look = {});
    controls::Row switchRow(std::string_view id, std::string_view label, bool on, const RowLook& look = {});

    float slotWidth();
    ImRect slotBox(float rowRight, float top);
    void drawFavoriteStar(const ImRect& box, bool pointed);
    PointedRow favoritePointed();
}
