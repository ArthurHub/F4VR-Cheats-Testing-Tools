#pragma once

#include "core/imgui/controls/Controls.h"

namespace cheats_tools
{
    // the framework's controls, which the panel is drawn with
    namespace controls = f4cf::imgui::controls;
}

namespace cheats_tools::ui
{
    /**
     * The theme that is set, which the panel is drawn in: the framework's default, the design system's. Its sizes are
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
