#include <catch2/catch_test_macros.hpp>

#include "Config.h"
#include "areas/Areas.h"
#include "areas/developer/SessionActions.h"
#include "areas/player/PlayerActions.h"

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
    REQUIRE(shown.size() == 2);
    REQUIRE(shown[1].id == "developer");
    REQUIRE(shown[1].pages[0].rows.size() == 2);
    CHECK(shown[1].pages[0].rows[0].actionId == areas::developer::WHERE_AM_I);
    CHECK(shown[1].pages[0].rows[1].actionId == areas::developer::SAVE);

    g_config.showTestSwitch = true;
    shown = areas::panelAreas({});
    REQUIRE(shown[1].pages[0].rows.size() == 3);
    CHECK(shown[1].pages[0].rows[2].actionId == areas::developer::TEST_SWITCH);
    CHECK(shown[1].pages[0].rows[2].kind == ui::RowKind::Switch);
    g_config.showTestSwitch = false;
}

TEST_CASE("Areas: Player comes first, its Cheats page the cheats' switches in their sections")
{
    const auto shown = areas::panelAreas({});
    REQUIRE(shown[0].id == "player");
    REQUIRE(shown[0].pages.size() == 1);
    const auto& cheats = shown[0].pages[0];
    CHECK(cheats.id == "cheats");
    const std::vector<std::pair<std::string, std::string>> expected{ { areas::player::GOD_MODE, "survival" },
        { areas::player::IMMORTAL, "survival" },
        { areas::player::NO_RADIATION, "survival" },
        { areas::player::INFINITE_AMMO, "ammo" },
        { areas::player::NO_RELOAD, "ammo" },
        { areas::player::INFINITE_AP, "ammo" },
        { areas::player::NO_CLIP, "movement" },
        { areas::player::INFINITE_CARRY_WEIGHT, "movement" },
        { areas::player::NO_FALL_DAMAGE, "movement" } };
    REQUIRE(cheats.rows.size() == expected.size());
    for (std::size_t place = 0; place < expected.size(); ++place) {
        CHECK(cheats.rows[place].actionId == expected[place].first);
        CHECK(cheats.rows[place].section == expected[place].second);
        CHECK(cheats.rows[place].kind == ui::RowKind::Switch);
    }
}
