#include <catch2/catch_test_macros.hpp>

#include "Config.h"
#include "areas/Areas.h"
#include "areas/developer/SessionActions.h"

using namespace cheat_tools_vr;

TEST_CASE("Areas: every row of the shipped areas runs a registered action")
{
    actions::ActionRegistry registry;
    areas::registerActions(registry);
    g_config.showTestSwitch = true;

    for (const auto& area : areas::panelAreas(nullptr)) {
        CHECK_FALSE(area.pages.empty());
        for (const auto& page : area.pages) {
            for (const auto& row : page.rows) {
                CHECK(registry.find(row.actionId));
            }
        }
    }
    g_config.showTestSwitch = false;
}

TEST_CASE("Areas: the Session page has the test switch only while the config shows it")
{
    g_config.showTestSwitch = false;
    auto shown = areas::panelAreas(nullptr);
    REQUIRE(shown.size() == 1);
    CHECK(shown[0].pages[0].rows.size() == 1);

    g_config.showTestSwitch = true;
    shown = areas::panelAreas(nullptr);
    REQUIRE(shown[0].pages[0].rows.size() == 2);
    CHECK(shown[0].pages[0].rows[1].actionId == areas::developer::TEST_SWITCH);
    CHECK(shown[0].pages[0].rows[1].kind == ui::RowKind::Switch);
    g_config.showTestSwitch = false;
}
