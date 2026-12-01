#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <imgui.h>

#include "actions/Action.h"
#include "navigation/MarkerList.h"
#include "ui/ActionRows.h"
#include "ui/PageView.h"

namespace cheats_tools::areas::navigation
{
    /**
     * What Navigation » Map markers asks of the game, which a test gives without one.
     */
    struct MapMarkersHost
    {
        // the load order's map markers, read on the first call; null before the game's data is loaded
        std::function<const cheats_tools::navigation::MarkerList*()> markers;
        // runs Go with a marker, as a press does, and has its result told
        std::function<actions::ActionResult(const actions::FormRef& marker)> go;
        // runs a marker row's Discover or Visit (the action's id) with its marker, and has its result told
        std::function<actions::ActionResult(const std::string& actionId, const actions::FormRef& marker)> setFlags;
    };

    /**
     * Navigation » Map markers, as the design system's MapMarkersPage: From and Filter (All, Enabled, Discovered,
     * Visited) pinned under a folding heading above the markers of that worldspace and filter, which the panel's search
     * narrows.
     * With All worldspaces the markers are in a folding section per worldspace; with one, in one section with no
     * heading. Each marker is a row with Go, and a tag while the map does not show it (Not discovered) or it has no fast
     * travel (Not visited), with its button before Go (Discover, Visit).
     */
    class MapMarkersView : public ui::PageView
    {
    public:
        explicit MapMarkersView(MapMarkersHost host)
            : _host(std::move(host))
        {}

        std::optional<ui::PointedRow> draw(float width, float height) override;
        std::size_t search(const search::SearchQuery& query) override;
        void shown(bool searching) override;

        // From's choice: 0 for All worldspaces, else a worldspace's place in the list plus one
        void setFrom(std::size_t from);

        [[nodiscard]] std::size_t from() const
        {
            return _from;
        }

        // Filter's choice: its place in MARKER_FILTER_IDS
        void setFilter(std::size_t filter);

        [[nodiscard]] std::size_t filter() const
        {
            return _filter;
        }

        // the places of the markers the list shows, in its order, as it last took them
        [[nodiscard]] const std::vector<std::size_t>& shownMarkers() const
        {
            return _shown;
        }

    private:
        /**
         * A section of the list: a worldspace's place, and its markers that the list shows.
         */
        struct Section
        {
            std::size_t worldspace = 0;
            std::vector<std::size_t> markers;
        };

        void refresh(const cheats_tools::navigation::MarkerList& list);
        std::set<std::string>& folds();
        std::string choiceName() const;
        std::string worldspaceId(const cheats_tools::navigation::MarkerList& list) const;
        std::optional<ui::PointedRow> drawFiltersHeading(const ImVec2& pos, float width);
        std::optional<ui::PointedRow> drawFrom(const cheats_tools::navigation::MarkerList& list, const ImVec2& pos);
        std::optional<ui::PointedRow> drawFilter(const ImVec2& pos);
        std::optional<ui::PointedRow> drawList(const cheats_tools::navigation::MarkerList& list, const ImVec2& pos, float width, float height);
        std::optional<ui::PointedRow> drawHeading(const cheats_tools::navigation::MarkerList& list, const Section& section, float width);
        std::optional<ui::PointedRow> drawMarker(const cheats_tools::navigation::MarkerList& list, std::size_t place);

        MapMarkersHost _host;
        std::size_t _from = 0;
        std::size_t _filter = 0;
        search::SearchQuery _query;

        // the markers of From that match the query, in the list's order, by section, and From's texts, taken again as
        // one of those or the list changes
        std::vector<std::size_t> _shown;
        std::vector<Section> _sections;
        std::vector<std::string> _fromNames;
        std::vector<std::string> _fromCounts;
        std::vector<std::string> _filterNames;
        std::vector<std::string> _filterCounts;
        const cheats_tools::navigation::MarkerList* _shownList = nullptr;
        bool _stale = true;
        bool _scrollToTop = false;

        // the worldspaces folded, by id, and whether the filters are, kept for the session; and the worldspaces folded
        // while the query is typed, which start open
        std::set<std::string> _folded;
        std::set<std::string> _searchFolded;
        bool _filtersFolded = false;

        // the last press's marker (Go, Discover or Visit) and its result, its mark on the row until it is read
        std::optional<std::size_t> _resultMarker;
        ui::RowResult _result;
    };
}
