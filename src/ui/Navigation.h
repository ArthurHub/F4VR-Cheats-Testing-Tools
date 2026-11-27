#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "Pages.h"

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheat_tools_vr::ui
{
    /**
     * Where the panel is: the front page (no area), or a page of an area by their places in the area list.
     */
    struct Selection
    {
        std::optional<std::size_t> area;
        std::size_t page = 0;

        [[nodiscard]] bool isFrontPage() const
        {
            return !area.has_value();
        }

        bool operator==(const Selection&) const = default;
    };

    /**
     * Moving between the front page and the pages of the areas, as the design has it: selecting an area opens its first
     * page, and Back goes from a page to its area's first page, from there to the front page, and from the front page
     * closes the panel. Each move returns whether the selection changed.
     */
    class Navigation
    {
    public:
        [[nodiscard]] const Selection& selection() const
        {
            return _selection;
        }

        bool openFrontPage();
        bool openArea(const std::vector<Area>& areas, std::size_t area);
        bool openPage(const std::vector<Area>& areas, std::size_t area, std::size_t page);
        bool back();
        void fit(const std::vector<Area>& areas);

    private:
        bool select(Selection selection);

        Selection _selection;
    };
}
