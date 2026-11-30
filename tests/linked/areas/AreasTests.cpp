#include <catch2/catch_test_macros.hpp>

#include "Config.h"
#include "areas/Areas.h"
#include "areas/developer/SessionActions.h"

using namespace cheats_tools;

TEST_CASE("Areas: every row of the shipped areas runs a registered action")
{
    actions::ActionRegistry registry;
    actions::HeldSettings settings;
    areas::registerActions(registry, settings);
    g_config.showTestSwitch = true;

    for (const auto& area : areas::panelAreas({})) {
        CHECK_FALSE(area.pages.empty());
        for (const auto& page : area.pages) {
            for (const auto& row : page.rows) {
                CHECK(registry.find(row.actionId));
            }
        }
    }
    g_config.showTestSwitch = false;
}

TEST_CASE("Areas: the Session page has Where am I, Save, and the test switch only while the config shows it")
{
    g_config.showTestSwitch = false;
    auto shown = areas::panelAreas({});
    REQUIRE(shown.size() == 1);
    REQUIRE(shown[0].pages[0].rows.size() == 2);
    CHECK(shown[0].pages[0].rows[0].actionId == areas::developer::WHERE_AM_I);
    CHECK(shown[0].pages[0].rows[1].actionId == areas::developer::SAVE);

    g_config.showTestSwitch = true;
    shown = areas::panelAreas({});
    REQUIRE(shown[0].pages[0].rows.size() == 3);
    CHECK(shown[0].pages[0].rows[2].actionId == areas::developer::TEST_SWITCH);
    CHECK(shown[0].pages[0].rows[2].kind == ui::RowKind::Switch);
    g_config.showTestSwitch = false;
}
