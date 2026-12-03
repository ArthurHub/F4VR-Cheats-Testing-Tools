#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <tuple>

#include "Config.h"
#include "areas/Areas.h"
#include "areas/actors/ActorActions.h"
#include "areas/developer/SessionActions.h"
#include "areas/developer/console/ConsoleActions.h"
#include "areas/favorites/FavoriteActions.h"
#include "areas/items/ItemActions.h"
#include "areas/navigation/NavigationActions.h"
#include "areas/player/PlayerActions.h"
#include "areas/world/DifficultyActions.h"
#include "areas/world/WeatherActions.h"
#include "areas/world/WorldActions.h"
#include "ui/PageView.h"

using namespace cheats_tools;

TEST_CASE("Areas: the seven area modules, made without the game, register every area's actions")
{
    actions::ActionRegistry registry;
    actions::SessionTracker tracker{ registry };
    ui::ToolPanel panel{ registry, tracker };

    const auto modules = areas::makeModules({ .registry = registry, .tracker = tracker, .panel = panel });

    CHECK(modules.size() == 7);
    for (const auto id : { std::string_view(areas::favorites::ADD_FAVORITE),
             std::string_view(areas::items::ADD),
             std::string_view(areas::player::GOD_MODE),
             std::string_view(areas::navigation::GO_MARKER),
             std::string_view(areas::world::SET_WEATHER),
             std::string_view(areas::actors::SPAWN),
             std::string_view(areas::developer::SAVE),
             std::string_view(areas::developer::console::RUN_COMMAND) }) {
        CHECK(registry.find(std::string(id)));
    }
}

TEST_CASE("Areas: every row of the shipped areas runs a registered action")
{
    actions::ActionRegistry registry;
    actions::SessionTracker tracker{ registry };
    ui::ToolPanel panel{ registry, tracker };
    const auto modules = areas::makeModules({ .registry = registry, .tracker = tracker, .panel = panel });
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
    REQUIRE(shown.size() == 3);
    REQUIRE(shown[2].id == "developer");
    REQUIRE(shown[2].pages[0].rows.size() == 2);
    CHECK(shown[2].pages[0].rows[0].actionId == areas::developer::WHERE_AM_I);
    CHECK(shown[2].pages[0].rows[1].actionId == areas::developer::SAVE);

    g_config.showTestSwitch = true;
    shown = areas::panelAreas({});
    REQUIRE(shown[2].pages[0].rows.size() == 3);
    CHECK(shown[2].pages[0].rows[2].actionId == areas::developer::TEST_SWITCH);
    CHECK(shown[2].pages[0].rows[2].kind == ui::RowKind::Switch);
    g_config.showTestSwitch = false;
}

TEST_CASE("Areas: Player comes first without the views, its Cheats page the cheats' switches in their sections")
{
    const auto shown = areas::panelAreas({});
    REQUIRE(shown[0].id == "player");
    REQUIRE(shown[0].pages.size() == 2);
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

TEST_CASE("Areas: the Character page has the player's values in their sections, Restore, and the amounts to add")
{
    const auto shown = areas::panelAreas({});
    const auto& character = shown[0].pages[1];
    REQUIRE(character.id == "character");
    std::vector<std::tuple<std::string, ui::RowKind, std::string>> expected{ { areas::player::HEALTH, ui::RowKind::Value, "condition" },
        { areas::player::AP, ui::RowKind::Value, "condition" },
        { areas::player::RADIATION, ui::RowKind::Value, "condition" },
        { areas::player::RESTORE, ui::RowKind::Action, "condition" },
        { areas::player::CARRY_WEIGHT_BONUS, ui::RowKind::Value, "movement" },
        { areas::player::SPEED, ui::RowKind::Value, "movement" },
        { areas::player::ANIMATION_SPEED, ui::RowKind::Value, "movement" },
        { areas::player::JUMP_HEIGHT, ui::RowKind::Value, "movement" } };
    for (const auto id : areas::player::SPECIAL_IDS) {
        expected.emplace_back(id, ui::RowKind::Value, "special");
    }
    expected.emplace_back(areas::player::LEVEL, ui::RowKind::Value, "level");
    expected.emplace_back(areas::player::ADD_XP, ui::RowKind::Action, "level");
    expected.emplace_back(areas::player::ADD_PERK_POINTS, ui::RowKind::Action, "level");
    REQUIRE(character.rows.size() == expected.size());
    for (std::size_t place = 0; place < expected.size(); ++place) {
        CHECK(character.rows[place].actionId == std::get<0>(expected[place]));
        CHECK(character.rows[place].kind == std::get<1>(expected[place]));
        CHECK(character.rows[place].section == std::get<2>(expected[place]));
    }
    CHECK(character.rows[16].stops == std::vector<int>{ 100, 250, 500, 1000, 2500, 5000, 10000, 25000 });
    CHECK(character.rows[17].stops == std::vector<int>{ 1, 2, 3, 5, 10, 20 });
}

TEST_CASE("Areas: Player has its Perks page last where it has its view")
{
    struct EmptyView : ui::PageView
    {
        std::optional<ui::PointedRow> draw(float, float) override
        {
            return std::nullopt;
        }
    };

    const std::shared_ptr<ui::PageView> view = std::make_shared<EmptyView>();
    const auto shown = areas::panelAreas({ .perks = view });

    REQUIRE(shown[0].pages.size() == 3);
    CHECK(shown[0].pages[2].id == "perks");
    CHECK(shown[0].pages[2].view == view);
}

TEST_CASE("Areas: Navigation comes after Items and Player and before World, its Map markers and Test cells pages where it has their views")
{
    struct EmptyView : ui::PageView
    {
        std::optional<ui::PointedRow> draw(float, float) override
        {
            return std::nullopt;
        }
    };

    const std::shared_ptr<ui::PageView> view = std::make_shared<EmptyView>();
    const auto shown = areas::panelAreas({ .itemBrowser = view, .markers = view, .bookmarks = view, .testCells = view });

    REQUIRE(shown.size() == 5);
    CHECK(shown[0].id == "items");
    CHECK(shown[1].id == "player");
    CHECK(shown[2].id == "navigation");
    REQUIRE(shown[2].pages.size() == 3);
    CHECK(shown[2].pages[0].id == "markers");
    CHECK(shown[2].pages[0].view == view);
    CHECK(shown[2].pages[1].id == "bookmarks");
    CHECK(shown[2].pages[2].id == "testCells");
    CHECK(shown[3].id == "world");
    CHECK(shown[4].id == "developer");
    CHECK(areas::panelAreas({}).size() == 3);
}

TEST_CASE("Areas: the areas in the order a test session uses them: Favorites, Items, Player, Navigation, World, Actors, Developer")
{
    struct EmptyView : ui::PageView
    {
        std::optional<ui::PointedRow> draw(float, float) override
        {
            return std::nullopt;
        }
    };

    const std::shared_ptr<ui::PageView> view = std::make_shared<EmptyView>();
    const auto shown = areas::panelAreas({ .favorites = view, .itemBrowser = view, .npcSpawn = view, .markers = view });

    std::vector<std::string> ids;
    for (const auto& area : shown) {
        ids.push_back(area.id);
    }
    CHECK(ids == std::vector<std::string>{ "favorites", "items", "player", "navigation", "world", "actors", "developer" });
    // Favorites alone is an area of one page; Actors keeps its pages with only Spawn shipped
    for (const auto& area : shown) {
        CHECK(area.onePage == (area.id == "favorites"));
    }
}

TEST_CASE("Areas: Actors comes after World and before Developer, with its Spawn page where it has its view")
{
    struct EmptyView : ui::PageView
    {
        std::optional<ui::PointedRow> draw(float, float) override
        {
            return std::nullopt;
        }
    };

    const std::shared_ptr<ui::PageView> view = std::make_shared<EmptyView>();
    const auto shown = areas::panelAreas({ .itemBrowser = view, .npcSpawn = view, .markers = view });

    REQUIRE(shown.size() == 6);
    CHECK(shown[3].id == "world");
    CHECK(shown[4].id == "actors");
    REQUIRE(shown[4].pages.size() == 1);
    CHECK(shown[4].pages[0].id == "spawn");
    CHECK(shown[4].pages[0].view == view);
    CHECK(shown[5].id == "developer");
}

TEST_CASE("Areas: World's Time page has the date and time, then Freeze and the timescale")
{
    const auto shown = areas::panelAreas({});
    REQUIRE(shown[1].id == "world");
    REQUIRE(shown[1].pages.size() == 2);
    const auto& time = shown[1].pages[0];
    CHECK(time.id == "time");
    const std::vector<std::tuple<std::string, ui::RowKind, std::string>> expected{ { areas::world::HOUR, ui::RowKind::Value, "date" },
        { areas::world::DAY, ui::RowKind::Value, "date" },
        { areas::world::MONTH, ui::RowKind::Value, "date" },
        { areas::world::YEAR, ui::RowKind::Value, "date" },
        { areas::world::FREEZE_TIME, ui::RowKind::Switch, "flow" },
        { areas::world::TIMESCALE, ui::RowKind::Value, "flow" } };
    REQUIRE(time.rows.size() == expected.size());
    for (std::size_t place = 0; place < expected.size(); ++place) {
        CHECK(time.rows[place].actionId == std::get<0>(expected[place]));
        CHECK(time.rows[place].kind == std::get<1>(expected[place]));
        CHECK(time.rows[place].section == std::get<2>(expected[place]));
    }
}

TEST_CASE("Areas: World has its Weather page after Time where it has its view")
{
    struct EmptyView : ui::PageView
    {
        std::optional<ui::PointedRow> draw(float, float) override
        {
            return std::nullopt;
        }
    };

    const std::shared_ptr<ui::PageView> view = std::make_shared<EmptyView>();
    const auto shown = areas::panelAreas({ .weather = view });

    REQUIRE(shown[1].id == "world");
    REQUIRE(shown[1].pages.size() == 3);
    CHECK(shown[1].pages[0].id == "time");
    CHECK(shown[1].pages[1].id == "weather");
    CHECK(shown[1].pages[1].view == view);
    CHECK(shown[1].pages[2].id == "difficulty");
}

TEST_CASE("Areas: World's Difficulty page has the difficulty and the damage multipliers, with no section")
{
    const auto shown = areas::panelAreas({});
    REQUIRE(shown[1].id == "world");
    const auto& difficulty = shown[1].pages.back();
    CHECK(difficulty.id == "difficulty");
    REQUIRE(difficulty.rows.size() == 3);
    CHECK(difficulty.rows[0].actionId == areas::world::DIFFICULTY);
    CHECK(difficulty.rows[1].actionId == areas::world::DAMAGE_DEALT);
    CHECK(difficulty.rows[2].actionId == areas::world::DAMAGE_TAKEN);
    CHECK(difficulty.rows[0].note);
    CHECK_FALSE(difficulty.rows[1].note);
    CHECK(difficulty.rows[2].note);
    for (const auto& row : difficulty.rows) {
        CHECK(row.kind == ui::RowKind::Value);
        CHECK(row.section.empty());
    }
}
