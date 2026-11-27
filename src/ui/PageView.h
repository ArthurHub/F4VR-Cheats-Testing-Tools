#pragma once

#include <optional>

#include "HelpLine.h"

namespace cheat_tools_vr::ui
{
    /**
     * A page's own content, drawn above its rows where a list of action rows does not do, as the console's output and
     * command line. The panel keeps what is around it: the title bar, the area list, the help line, Back, the search
     * and the targets. The search finds its page by name only.
     */
    class PageView
    {
    public:
        virtual ~PageView() = default;

        /**
         * Draws the view at the cursor, in the content pane's width and the height given, and returns what the ray is
         * on, for the help line.
         */
        virtual std::optional<PointedRow> draw(float width, float height) = 0;
    };
}
