#include "Areas.h"

#include "Config.h"
#include "developer/SessionActions.h"
#include "developer/console/ConsoleActions.h"
#include "items/ItemActions.h"

namespace cheat_tools_vr::areas
{
    /**
     * Registers the actions of every area that has shipped, once, at load.
     */
    void registerActions(actions::ActionRegistry& registry)
    {
        developer::registerSessionActions(registry);
        developer::console::registerConsoleActions(registry);
        items::registerItemActions(registry);
    }

    /**
     * The panel's areas and pages, in the design's order, as the shipped milestones and the config have them: an area or
     * page whose milestone has not shipped is left out. Built again as the config changes, so a row the config shows,
     * as the test switch, comes and goes. Items » Browser and Developer » Console are views, each left out without one.
     */
    std::vector<ui::Area> panelAreas(const PanelViews& views)
    {
        std::vector<ui::Area> areas;
        if (views.itemBrowser) {
            areas.push_back({ .id = "items", .pages = { { .id = "browser", .view = views.itemBrowser } } });
        }

        std::vector<ui::PageRow> sessionRows{ { .actionId = developer::WHERE_AM_I } };
        if (g_config.showTestSwitch) {
            sessionRows.push_back({ .actionId = developer::TEST_SWITCH, .kind = ui::RowKind::Switch });
        }
        std::vector<ui::Page> developerPages{ { .id = "session", .rows = std::move(sessionRows) } };
        if (views.console) {
            developerPages.push_back({ .id = "console", .view = views.console });
        }
        areas.push_back({ .id = "developer", .pages = std::move(developerPages) });
        return areas;
    }
}
