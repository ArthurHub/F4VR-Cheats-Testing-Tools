#include "Areas.h"

#include "Config.h"
#include "developer/SessionActions.h"
#include "developer/console/ConsoleActions.h"

namespace cheat_tools_vr::areas
{
    /**
     * Registers the actions of every area that has shipped, once, at load.
     */
    void registerActions(actions::ActionRegistry& registry)
    {
        developer::registerSessionActions(registry);
        developer::console::registerConsoleActions(registry);
    }

    /**
     * The panel's areas and pages, in the design's order, as the shipped milestones and the config have them: an area or
     * page whose milestone has not shipped is left out. Built again as the config changes, so a row the config shows,
     * as the test switch, comes and goes.
     */
    std::vector<ui::Area> panelAreas()
    {
        std::vector<ui::PageRow> sessionRows{ { .actionId = developer::WHERE_AM_I } };
        if (g_config.showTestSwitch) {
            sessionRows.push_back({ .actionId = developer::TEST_SWITCH, .kind = ui::RowKind::Switch });
        }
        return { { .id = "developer", .pages = { { .id = "session", .rows = std::move(sessionRows) } } } };
    }
}
