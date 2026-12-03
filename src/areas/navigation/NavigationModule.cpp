#include "NavigationModule.h"

#include "BookmarksFile.h"
#include "Config.h"
#include "NavigationActions.h"

namespace cheats_tools::areas::navigation
{
    /**
     * Registers the area's actions, and makes the views of Map markers, Bookmarks and Test cells over the game. A
     * bookmark's row runs through the panel, as a row of a page does.
     */
    NavigationModule::NavigationModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerNavigationActions(context.registry, std::filesystem::path(BASE_MOD_PATH) / BOOKMARKS_FILE);
        _markersView = std::make_shared<MapMarkersView>(MapMarkersHost{ .markers =
                                                                            [] {
                                                                                return markerList();
                                                                            },
            .go =
                [this](const actions::FormRef& marker) {
                    auto result = _context.registry.run(GO_MARKER, { { "marker", marker } });
                    _context.panel.showResult(GO_MARKER, result);
                    return result;
                },
            .setFlags =
                [this](const std::string& actionId, const actions::FormRef& marker) {
                    auto result = _context.registry.run(actionId, { { "marker", marker } });
                    _context.panel.showResult(actionId, result);
                    return result;
                } });
        _bookmarksView = std::make_shared<BookmarksView>(BookmarksHost{ .read =
                                                                            [] {
                                                                                return readBookmarks(std::filesystem::path(BASE_MOD_PATH) / BOOKMARKS_FILE);
                                                                            },
            .place =
                [](const cheats_tools::navigation::Bookmark& bookmark) {
                    return bookmarkPlace(bookmark);
                },
            .run =
                [this](const std::string& actionId, const actions::ParamValues& params, ui::RowResultHandler onResult) {
                    _context.panel.runRow(actionId, params, std::move(onResult));
                } });
        _testCellsView = std::make_shared<TestCellsView>(TestCellsHost{ .loaded =
                                                                            [](const cheats_tools::navigation::TestCell& cell) {
                                                                                return testCellLoaded(cell);
                                                                            },
            .go =
                [this](const std::string& editorId) {
                    auto result = _context.registry.run(GO_TEST_CELL, { { "cell", editorId } });
                    _context.panel.showResult(GO_TEST_CELL, result);
                    return result;
                } });
    }

    /**
     * Navigation: Map markers, Bookmarks, Test cells.
     */
    ui::Area NavigationModule::panelArea() const
    {
        return { .id = "navigation",
            .pages = { { .id = "markers", .view = _markersView }, { .id = "bookmarks", .view = _bookmarksView }, { .id = "testCells", .view = _testCellsView } } };
    }

    /**
     * The map markers may be read from now on.
     */
    void NavigationModule::onGameDataLoaded()
    {
        setGameDataLoaded();
    }

    /**
     * Reads the map markers, so the search finds them.
     */
    void NavigationModule::onPanelOpened()
    {
        markerList();
    }

    /**
     * The map markers are read again on the next ask, as their flags are the save's.
     */
    void NavigationModule::onSessionLoaded()
    {
        navigation::onSessionLoaded();
    }
}
