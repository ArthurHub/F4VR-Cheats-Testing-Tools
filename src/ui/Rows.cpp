#include "Rows.h"

#include <imgui_internal.h>

#include "imgui/controls/Frames.h"
#include "imgui/controls/Icons.h"
#include "strings/Strings.h"

namespace cheats_tools::ui
{
    /**
     * The room at a row's right for its slot, as the design's control column has it: the gap before it and a control's
     * height. It holds Reset or the favorite star, and is kept where a row has neither, so the controls line up.
     */
    float slotWidth()
    {
        return ui::look().controlHeight + ui::look().space2;
    }

    /**
     * The slot's box at a row's right edge, a control's height square.
     */
    ImRect slotBox(const float rowRight, const float top)
    {
        return controls::controlBox(rowRight - ui::look().controlHeight, top, ui::look().controlHeight);
    }

    /**
     * The favorite star in a slot, in a button's frame: its outline muted, in the accent under the ray. It only draws:
     * Favorites come with milestone 8, so a press does nothing yet.
     */
    void drawFavoriteStar(const ImRect& box, const bool pointed)
    {
        controls::drawButtonFrame(box, pointed, false);
        controls::drawIcon(controls::Icon::Star, box.GetCenter(), pointed ? colors().accent : colors().muted);
    }

    /**
     * What the help line says while the ray is on a favorite star.
     */
    PointedRow favoritePointed()
    {
        return { .text = strings::g_strings.get("row.favorite"), .help = strings::g_strings.get("row.favorite.help") };
    }
}
