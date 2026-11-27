#pragma once

#include "imgui/controls/Controls.h"

namespace cheat_tools_vr
{
    // the framework's controls, which the panel is drawn with
    namespace controls = f4cf::imgui::controls;
}

namespace cheat_tools_vr::ui
{
    /**
     * The theme that is set, which the panel is drawn in: the design system's (`theme::designTheme()`). Its sizes are
     * read as the panel draws, not `Theme.h`'s constants.
     */
    inline const f4cf::imgui::Theme& look()
    {
        return controls::get().theme();
    }

    inline const controls::ControlsColors& colors()
    {
        return controls::get().colors();
    }
}
