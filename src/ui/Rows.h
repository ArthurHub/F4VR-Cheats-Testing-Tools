#pragma once

#include <string_view>

#include "Drawing.h"
#include "imgui/controls/Rows.h"

namespace cheat_tools_vr::ui
{
    /**
     * How a row of the panel looks: the amber dot after its name while the mod has it changed, the tone of its control,
     * and whether it is disabled.
     */
    struct RowLook
    {
        bool dot = false;
        controls::Tone tone = controls::Tone::Normal;
        bool disabled = false;
    };

    controls::Row buttonRow(std::string_view id, std::string_view label, std::string_view buttonText, const RowLook& look = {});
    controls::Row switchRow(std::string_view id, std::string_view label, bool on, const RowLook& look = {});
}
