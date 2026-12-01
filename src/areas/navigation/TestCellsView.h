#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <imgui.h>

#include "actions/Action.h"
#include "navigation/TestCells.h"
#include "search/Search.h"
#include "ui/ActionRows.h"
#include "ui/PageView.h"

namespace cheats_tools::areas::navigation
{
    /**
     * What Navigation » Test cells asks of the game, which a test gives without one.
     */
    struct TestCellsHost
    {
        // whether the load order has a test cell's plugin; false before the game's data is loaded
        std::function<bool(const cheats_tools::navigation::TestCell& cell)> loaded;
        // runs Go with a test cell by its editor ID, as a press does, and has its result told
        std::function<actions::ActionResult(const std::string& editorId)> go;
    };

    /**
     * Navigation » Test cells, as the design system's TestCellsPage: the test cells of the mod's table whose plugin the
     * load order has, which the panel's search narrows, under a folding heading per plugin where more than one plugin's
     * are listed. Each is a row with its editor ID, Go and the star; the help line says what the cell is for.
     */
    class TestCellsView : public ui::PageView
    {
    public:
        explicit TestCellsView(TestCellsHost host);

        std::optional<ui::PointedRow> draw(float width, float height) override;
        std::size_t search(const search::SearchQuery& query) override;
        void shown(bool searching) override;

        // the places in TEST_CELLS of the cells the list shows, in its order, as it last took them
        [[nodiscard]] const std::vector<std::size_t>& shownCells() const
        {
            return _shown;
        }

    private:
        /**
         * A section of the list: a plugin, and its cells that the list shows.
         */
        struct Section
        {
            std::string plugin;
            std::vector<std::size_t> cells;
        };

        void refresh();
        std::vector<std::size_t> find(const search::SearchQuery& query) const;
        std::set<std::string>& folds();
        std::optional<ui::PointedRow> drawHeading(const Section& section, float width);
        std::optional<ui::PointedRow> drawCell(std::size_t place);

        TestCellsHost _host;
        search::SearchQuery _query;

        // each cell's editor ID as words (search::identifierWords), folded once
        std::vector<search::FoldedName> _folded;

        // the cells the list shows, by plugin, taken again as the query changes or the page is shown
        std::vector<std::size_t> _shown;
        std::vector<Section> _sections;
        bool _stale = true;

        // the plugins folded, kept for the session; and those folded while the query is typed, which start open
        std::set<std::string> _foldedPlugins;
        std::set<std::string> _searchFolded;

        // the last Go's cell and result, its mark on the row until it is read
        std::optional<std::size_t> _resultCell;
        ui::RowResult _result;
    };
}
