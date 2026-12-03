#include "Areas.h"

#include "Config.h"
#include "actors/ActorActions.h"
#include "actors/CommonNpcs.h"
#include "developer/SessionActions.h"
#include "developer/console/ConsoleActions.h"
#include "favorites/FavoriteActions.h"
#include "items/BulkActions.h"
#include "items/ItemActions.h"
#include "items/RemoveAll.h"
#include "navigation/BookmarksFile.h"
#include "navigation/NavigationActions.h"
#include "player/PerkActions.h"
#include "player/PlayerActions.h"
#include "world/DifficultyActions.h"
#include "world/WeatherActions.h"
#include "world/WorldActions.h"

namespace cheats_tools::areas
{
    /**
     * Registers the actions of every area that has shipped, once, at load, and the favorites' own, with the check of a
     * favorite's forms. The session tracker holds the game settings an action changes and keeps the spawns, and its
     * last action is what Rerun runs.
     */
    void registerActions(actions::ActionRegistry& registry, actions::SessionTracker& tracker)
    {
        auto& settings = tracker.settings();
        auto& spawns = tracker.spawns();
        favorites::registerFavoriteActions(registry, std::filesystem::path(BASE_MOD_PATH) / cheats_tools::favorites::FAVORITES_FILE);
        favorites::setFormCheck(registry);
        developer::registerSessionActions(registry, tracker);
        developer::console::registerConsoleActions(registry);
        items::registerItemActions(registry);
        items::registerBulkActions(registry, std::filesystem::path(BASE_MOD_PATH) / items::KITS_FILE);
        items::registerRemoveAction(registry);
        player::registerPlayerActions(registry, settings);
        player::registerPerkActions(registry);
        navigation::registerNavigationActions(registry, std::filesystem::path(BASE_MOD_PATH) / navigation::BOOKMARKS_FILE);
        actors::registerActorActions(registry, std::filesystem::path(BASE_MOD_PATH) / actors::COMMON_NPCS_FILE, spawns);
        world::registerWorldActions(registry);
        world::registerWeatherActions(registry);
        world::registerDifficultyActions(registry, settings);
    }

    /**
     * The panel's areas and pages, in the design's order, as the shipped milestones and the config have them: an area or
     * page whose milestone has not shipped is left out. Built again as the config changes, so a row the config shows,
     * as the test switch, comes and goes. The areas come in the order a test session uses them: Favorites, Items,
     * Player, Navigation, World, Actors, Developer. Favorites is first, an area of one page, its view. Items » Browser, Items » Bulk adds and Developer » Console are views, each
     * left out without one, as Player » Perks, Actors » Spawn and Navigation's Map markers, Bookmarks and Test cells. Player » Cheats is the cheats' switches and Player » Character the
     * player's values, each in the design's sections, and World » Time the date and time, then the time's flow, before World » Weather where it has its view, and World » Difficulty last, its values with no section, the difficulty's own damage under its row and the damage with the multipliers under theirs.
     */
    std::vector<ui::Area> panelAreas(const PanelViews& views)
    {
        std::vector<ui::Area> areas;
        if (views.favorites) {
            areas.push_back({ .id = "favorites", .pages = { { .id = "favorites", .view = views.favorites } }, .onePage = true });
        }
        const auto cheat = [](const char* id, const char* section) {
            return ui::PageRow{ .actionId = id, .kind = ui::RowKind::Switch, .section = section };
        };
        const auto value = [](const char* id, const char* section) {
            return ui::PageRow{ .actionId = id, .kind = ui::RowKind::Value, .section = section };
        };
        std::vector<ui::Page> itemPages;
        if (views.itemBrowser) {
            itemPages.push_back({ .id = "browser", .view = views.itemBrowser });
        }
        if (views.bulkAdds) {
            itemPages.push_back({ .id = "bulk", .view = views.bulkAdds });
        }
        if (!itemPages.empty()) {
            areas.push_back({ .id = "items", .pages = std::move(itemPages) });
        }

        std::vector<ui::PageRow> characterRows{ value(player::HEALTH, "condition"),
            value(player::AP, "condition"),
            value(player::RADIATION, "condition"),
            { .actionId = player::RESTORE, .section = "condition" },
            value(player::CARRY_WEIGHT_BONUS, "movement"),
            value(player::SPEED, "movement"),
            value(player::ANIMATION_SPEED, "movement"),
            value(player::JUMP_HEIGHT, "movement") };
        for (const auto id : player::SPECIAL_IDS) {
            characterRows.push_back(value(id, "special"));
        }
        characterRows.push_back(value(player::LEVEL, "level"));
        characterRows.push_back({ .actionId = player::ADD_XP, .section = "level", .stops = { 100, 250, 500, 1000, 2500, 5000, 10000, 25000 } });
        characterRows.push_back({ .actionId = player::ADD_PERK_POINTS, .section = "level", .stops = { 1, 2, 3, 5, 10, 20 } });
        std::vector<ui::Page> playerPages{ { .id = "cheats",
                                               .rows = { cheat(player::GOD_MODE, "survival"),
                                                   cheat(player::IMMORTAL, "survival"),
                                                   cheat(player::NO_RADIATION, "survival"),
                                                   cheat(player::INFINITE_AMMO, "ammo"),
                                                   cheat(player::NO_RELOAD, "ammo"),
                                                   cheat(player::INFINITE_AP, "ammo"),
                                                   cheat(player::NO_CLIP, "movement"),
                                                   cheat(player::INFINITE_CARRY_WEIGHT, "movement"),
                                                   cheat(player::NO_FALL_DAMAGE, "movement") } },
            { .id = "character", .rows = std::move(characterRows) } };
        if (views.perks) {
            playerPages.push_back({ .id = "perks", .view = views.perks });
        }
        areas.push_back({ .id = "player", .pages = std::move(playerPages) });

        std::vector<ui::Page> navigationPages;
        if (views.markers) {
            navigationPages.push_back({ .id = "markers", .view = views.markers });
        }
        if (views.bookmarks) {
            navigationPages.push_back({ .id = "bookmarks", .view = views.bookmarks });
        }
        if (views.testCells) {
            navigationPages.push_back({ .id = "testCells", .view = views.testCells });
        }
        if (!navigationPages.empty()) {
            areas.push_back({ .id = "navigation", .pages = std::move(navigationPages) });
        }

        areas.push_back({ .id = "world",
            .pages = { { .id = "time",
                .rows = { value(world::HOUR, "date"),
                    value(world::DAY, "date"),
                    value(world::MONTH, "date"),
                    value(world::YEAR, "date"),
                    cheat(world::FREEZE_TIME, "flow"),
                    value(world::TIMESCALE, "flow") } } } });
        if (views.weather) {
            areas.back().pages.push_back({ .id = "weather", .view = views.weather });
        }
        auto difficultyRow = value(world::DIFFICULTY, "");
        difficultyRow.note = world::difficultyNote;
        // dealt before taken, as the notes say them
        auto takenRow = value(world::DAMAGE_TAKEN, "");
        takenRow.note = world::damageNote;
        areas.back().pages.push_back({ .id = "difficulty", .rows = { std::move(difficultyRow), value(world::DAMAGE_DEALT, ""), std::move(takenRow) } });

        if (views.npcSpawn) {
            areas.push_back({ .id = "actors", .pages = { { .id = "spawn", .view = views.npcSpawn } } });
        }

        std::vector<ui::PageRow> sessionRows{ { .actionId = developer::WHERE_AM_I }, { .actionId = developer::SAVE } };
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
