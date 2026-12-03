#include "CheatsToolsFO4.h"

#include "areas/Areas.h"
#include "areas/actors/ActorActions.h"
#include "areas/developer/console/ConsoleActions.h"
#include "areas/developer/console/GameConsole.h"
#include "areas/favorites/FavoriteActions.h"
#include "areas/items/BulkActions.h"
#include "areas/items/ItemActions.h"
#include "areas/items/ItemKits.h"
#include "areas/items/ItemScan.h"
#include "areas/items/RemoveAll.h"
#include "areas/navigation/BookmarksFile.h"
#include "areas/navigation/NavigationActions.h"
#include "areas/player/PerkActions.h"
#include "areas/player/PlayerActions.h"
#include "areas/world/WeatherActions.h"
#include "areas/world/WorldActions.h"
#include "f4vr/Console.h"
#include "game/GameSettings.h"
#include "strings/EmbeddedStrings.h"

// F4SE asks for the plugin's name and version
extern "C" DLLEXPORT bool F4SEAPI F4SEPlugin_Query(const F4SE::QueryInterface* a_f4se, F4SE::PluginInfo* a_info)
{
    return g_mod->onF4SEPluginQuery(a_f4se, a_info);
}

// F4SE loads the plugin: the framework sets up logging and the config, then calls onModLoaded
extern "C" DLLEXPORT bool F4SEAPI F4SEPlugin_Load(const F4SE::LoadInterface* a_f4se)
{
    return g_mod->onF4SEPluginLoad(a_f4se);
}

namespace cheats_tools
{
    /**
     * The mod's settings for the framework. 64 bytes of trampoline: the main loop, the overlays' player-space pass, the
     * scene depth capture and the console capture take 14 each. The panel opens only from Mods Config FO4 VR's quick launch and closes the
     * menu as it opens, which needs its API 2. Rendering is built before the game leaves the main menu, as the panel
     * draws with it.
     */
    ModBase::Settings CheatsToolsFO4::settings()
    {
        Settings settings(Version::PROJECT, Version::NAME, &g_config, 64, true);
        settings.modsConfigMinVersion = 2;
        settings.preloadRendering = true;
        return settings;
    }

    /**
     * F4SE load, before the game's data loads: the texts, the held settings' way into the game, the actions and the
     * panel's areas, the quick launch entry, and the mod's devbench tool.
     */
    void CheatsToolsFO4::onModLoaded(const F4SE::LoadInterface*)
    {
        strings::loadEmbeddedStrings();
        _sessionTracker.settings().setAccess(game::settingAccess());
        areas::registerActions(_actionRegistry, _sessionTracker.settings(), _sessionTracker.spawns());
        ui::setFavoriteStars(&_favoriteStars);
        _consoleView = std::make_shared<areas::developer::console::ConsoleView>(areas::developer::console::ConsoleViewHost{ .startCapture =
                                                                                                                                [] {
                                                                                                                                    return f4vr::console::startCapture();
                                                                                                                                },
            .selectedReference =
                [] {
                    return areas::developer::console::selectedReference();
                },
            .run =
                [this](const std::string& command) {
                    auto result = _actionRegistry.run(areas::developer::console::RUN_COMMAND, { { "command", command } });
                    _toolPanel.showResult(areas::developer::console::RUN_COMMAND, result);
                    return result;
                },
            .lines = &f4vr::console::lines(),
            .historyFile = std::filesystem::path(BASE_MOD_PATH) / "ConsoleHistory.txt",
            .shortcutsFile = std::filesystem::path(BASE_MOD_PATH) / "ConsoleShortcuts.toml" });
        _itemBrowserView = std::make_shared<areas::items::ItemBrowserView>(areas::items::ItemBrowserHost{ .index =
                                                                                                              [] {
                                                                                                                  return areas::items::itemIndex();
                                                                                                              },
            .inventoryCount =
                [](const std::uint32_t formId) {
                    return areas::items::inventoryCount(formId);
                },
            .add =
                [this](const actions::FormRef& item, const int count) {
                    auto result = _actionRegistry.run(areas::items::ADD, { { "item", item }, { "count", count } });
                    _toolPanel.showResult(areas::items::ADD, result);
                    return result;
                },
            .addEach =
                [this](const std::string& source, const std::string& type, const std::string& query, const int count) {
                    auto result = _actionRegistry.run(areas::items::ADD_EACH, { { "source", source }, { "type", type }, { "query", query }, { "count", count } });
                    _toolPanel.showResult(areas::items::ADD_EACH, result);
                    return result;
                },
            // a session override of the config's [Items] key, never written to the file, which Mods Config shows as one:
            // set only while it differs from the file's value, so it is cleared first, which loads the file's value
            .setOption =
                [](const areas::items::BrowserOption option, const bool on) {
                    const bool obtainable = option == areas::items::BrowserOption::ObtainableOnly;
                    const auto key = obtainable ? "bObtainableOnly" : "bCollapseSameNames";
                    const auto owner = std::string(Version::PROJECT);
                    g_config.clearConfigOverride(owner, "Items", key);
                    if ((obtainable ? g_config.obtainableOnly : g_config.collapseSameNames) == on) {
                        return;
                    }
                    if (const auto set = g_config.setConfigOverride(owner, "Items", key, on); !set) {
                        logger::warn("Items: the browser's option {} was not set: {}", key, set.error());
                    }
                } });
        _bulkAddsView = std::make_shared<areas::items::BulkAddsView>(areas::items::BulkAddsHost{ .kits =
                                                                                                     [] {
                                                                                                         return areas::items::readKits(
                                                                                                             std::filesystem::path(BASE_MOD_PATH) / areas::items::KITS_FILE);
                                                                                                     },
            .run =
                [this](const std::string& actionId, const actions::ParamValues& params, ui::RowResultHandler onResult) {
                    _toolPanel.runRow(actionId, params, std::move(onResult));
                } });
        _npcSpawnView = std::make_shared<areas::actors::NpcSpawnView>(areas::actors::NpcSpawnHost{ .index = []() -> const cheats_tools::actors::NpcIndex* {
                                                                                                      return areas::actors::npcIndex();
                                                                                                  },
            .spawn =
                [this](const actions::FormRef& npc, const int count, const cheats_tools::actors::Disposition as) {
                    auto result = _actionRegistry.run(areas::actors::SPAWN, { { "npc", npc }, { "count", count }, { "as", std::string(cheats_tools::actors::dispositionId(as)) } });
                    _toolPanel.showResult(areas::actors::SPAWN, result);
                    return result;
                },
            // a session override of the config's [Actors] key, as the item browser's options
            .setOneOfEachName =
                [](const bool on) {
                    const auto owner = std::string(Version::PROJECT);
                    g_config.clearConfigOverride(owner, "Actors", "bOneNpcOfEachName");
                    if (g_config.oneNpcOfEachName == on) {
                        return;
                    }
                    if (const auto set = g_config.setConfigOverride(owner, "Actors", "bOneNpcOfEachName", on); !set) {
                        logger::warn("Actors: One NPC of each name was not set: {}", set.error());
                    }
                },
            .reloadCommon =
                [] {
                    areas::actors::reloadCommonNpcs();
                } });
        _perksView = std::make_shared<areas::player::PerksView>(areas::player::PerksHost{ .chart =
                                                                                              [] {
                                                                                                  return areas::player::perkChart();
                                                                                              },
            .rank =
                [](const player::Perk& perk) {
                    return areas::player::perkRank(perk);
                },
            // a rank set tells nothing, as a value row's change: the row shows it
            .setRank =
                [this](const player::Perk& perk, const int rank) {
                    auto result =
                        _actionRegistry.run(areas::player::PERK_RANK, { { "perk", actions::FormRef{ .plugin = perk.plugin, .localId = perk.localId } }, { "rank", rank } });
                    if (!result.isDone()) {
                        _toolPanel.showResult(areas::player::PERK_RANK, result);
                    }
                    return result;
                },
            .rankText =
                [](const std::uint32_t formId) {
                    return areas::player::perkRankText(formId);
                } });
        _markersView = std::make_shared<areas::navigation::MapMarkersView>(areas::navigation::MapMarkersHost{ .markers =
                                                                                                                  [] {
                                                                                                                      return areas::navigation::markerList();
                                                                                                                  },
            .go =
                [this](const actions::FormRef& marker) {
                    auto result = _actionRegistry.run(areas::navigation::GO_MARKER, { { "marker", marker } });
                    _toolPanel.showResult(areas::navigation::GO_MARKER, result);
                    return result;
                },
            .setFlags =
                [this](const std::string& actionId, const actions::FormRef& marker) {
                    auto result = _actionRegistry.run(actionId, { { "marker", marker } });
                    _toolPanel.showResult(actionId, result);
                    return result;
                } });
        _bookmarksView = std::make_shared<areas::navigation::BookmarksView>(
            areas::navigation::BookmarksHost{ .read =
                                                  [] {
                                                      return areas::navigation::readBookmarks(std::filesystem::path(BASE_MOD_PATH) / areas::navigation::BOOKMARKS_FILE);
                                                  },
                .place =
                    [](const navigation::Bookmark& bookmark) {
                        return areas::navigation::bookmarkPlace(bookmark);
                    },
                .run =
                    [this](const std::string& actionId, const actions::ParamValues& params, ui::RowResultHandler onResult) {
                        _toolPanel.runRow(actionId, params, std::move(onResult));
                    } });
        _testCellsView = std::make_shared<areas::navigation::TestCellsView>(areas::navigation::TestCellsHost{ .loaded =
                                                                                                                  [](const navigation::TestCell& cell) {
                                                                                                                      return areas::navigation::testCellLoaded(cell);
                                                                                                                  },
            .go =
                [this](const std::string& editorId) {
                    auto result = _actionRegistry.run(areas::navigation::GO_TEST_CELL, { { "cell", editorId } });
                    _toolPanel.showResult(areas::navigation::GO_TEST_CELL, result);
                    return result;
                } });
        _weatherView = std::make_shared<areas::world::WeatherView>(areas::world::WeatherHost{ .list =
                                                                                                  [] {
                                                                                                      return areas::world::weatherList();
                                                                                                  },
            .now =
                [] {
                    return areas::world::weatherNow();
                },
            .held =
                [] {
                    return areas::world::weatherHeld();
                },
            .hold =
                [this](const bool on) {
                    auto result = _actionRegistry.run(areas::world::HOLD_WEATHER, { { "on", on } });
                    _toolPanel.showResult(areas::world::HOLD_WEATHER, result);
                    return result;
                },
            .set =
                [this](const world::Weather& weather, const bool blend) {
                    auto result = _actionRegistry.run(areas::world::SET_WEATHER,
                        { { "weather", actions::FormRef{ .plugin = weather.record.plugin, .localId = weather.record.localId } }, { "blend", blend } });
                    _toolPanel.showResult(areas::world::SET_WEATHER, result);
                    return result;
                } });
        _favoritesView = std::make_shared<areas::favorites::FavoritesView>(_actionRegistry,
            areas::favorites::FavoritesHost{ .read =
                                                 [] {
                                                     return areas::favorites::readFavoritesFile();
                                                 },
                .run =
                    [this](const std::string& actionId, const actions::ParamValues& params, ui::RowResultHandler onResult) {
                        _toolPanel.runRow(actionId, params, std::move(onResult));
                    } });
        const areas::PanelViews views{ .favorites = _favoritesView,
            .itemBrowser = _itemBrowserView,
            .bulkAdds = _bulkAddsView,
            .npcSpawn = _npcSpawnView,
            .console = _consoleView,
            .perks = _perksView,
            .markers = _markersView,
            .bookmarks = _bookmarksView,
            .testCells = _testCellsView,
            .weather = _weatherView };
        _toolPanel.setAreas(areas::panelAreas(views));
        // on the game thread, before the next frame: a row the config shows comes and goes with it
        g_config.subscribeForConfigChangedEvent("CheatsToolsFO4VR_areas", [this, views](const std::string&) {
            _toolPanel.setAreas(areas::panelAreas(views));
        });
        _gamePanel.registerQuickLaunch();
        // a move minimizes the panel, from its row or from anywhere else, so the player sees where Go took them
        _actionRegistry.addRunListener([this](const actions::Action& action, const actions::Params&, const actions::ActionResult& result) {
            if (result.isDone() && std::ranges::contains(areas::navigation::MOVES, action.id)) {
                _gamePanel.minimizeForMove();
            }
        });
        // the items, the NPCs, the perks, the map markers and the weathers are read as the panel first opens, so its search finds them from then on
        _gamePanel.setOpenListener([] {
            areas::items::itemIndex();
            areas::actors::npcIndex();
            areas::player::perkChart();
            areas::navigation::markerList();
            areas::world::weatherList();
        });

        _devBenchTool.setHost({ .isOpen =
                                    [this] {
                                        return _gamePanel.isOpen();
                                    },
            .isMinimized =
                [this] {
                    return _gamePanel.isMinimized();
                },
            .show =
                [this] {
                    return _gamePanel.show();
                },
            .close =
                [this] {
                    _gamePanel.close();
                } });
        _devBenchTool.setConsole({ .startCapture =
                                       [] {
                                           return f4vr::console::startCapture();
                                       },
            .isCapturing =
                [] {
                    return f4vr::console::isCapturing();
                },
            .selectedReference =
                [] {
                    return areas::developer::console::selectedReference();
                },
            .lines = &f4vr::console::lines() });
        _devBenchTool.setItems({ .index =
                                     [] {
                                         return areas::items::itemIndex();
                                     },
            .inventoryCount =
                [](const std::uint32_t formId) {
                    return areas::items::inventoryCount(formId);
                },
            .keywords =
                [](const std::uint32_t formId) {
                    const auto form = RE::TESForm::GetFormByID(formId);
                    return form ? areas::items::keywordIds(*form) : std::vector<std::string>();
                },
            .armor =
                [](const std::uint32_t formId) {
                    const auto form = RE::TESForm::GetFormByID(formId);
                    return form ? tool::ArmorFacts{ .slots = areas::items::bipedSlots(*form), .race = areas::items::armorRace(*form) } : tool::ArmorFacts();
                },
            .inventory =
                [] {
                    return areas::items::playerStacks();
                } });
        _devBenchTool.setPlayer([] {
            return areas::player::readPlayer();
        });
        _devBenchTool.setPerks([](const nlohmann::json& args) {
            return areas::player::readPerks(args);
        });
        _devBenchTool.setFavorites([] {
            return areas::favorites::readFavoritesFile();
        });
        _devBenchTool.setNavigation({ .markers =
                                          [](const nlohmann::json& args) {
                                              return areas::navigation::readMarkers(args);
                                          },
            .position =
                [] {
                    return areas::navigation::readPosition();
                } });
        _devBenchTool.setActors({ .npcs =
                                      [](const nlohmann::json& args) {
                                          return areas::actors::readNpcs(args);
                                      },
            .spawned =
                [] {
                    return areas::actors::readSpawned();
                } });
        _devBenchTool.setWorld({ .world =
                                     [] {
                                         return areas::world::readWorld();
                                     },
            .weathers =
                [](const nlohmann::json& args) {
                    return areas::world::readWeathers(args);
                } });
        _devBenchTool.registerTool();
    }

    /**
     * Once, when the game finishes loading: set up what lives for the whole run, such as the VR UI.
     */
    void CheatsToolsFO4::onGameLoaded()
    {
        areas::items::setGameDataLoaded();
        areas::player::setGameDataLoaded();
        areas::navigation::setGameDataLoaded();
        areas::actors::setGameDataLoaded();
        areas::world::setWeatherDataLoaded();
        _gamePanel.onGameLoaded();
    }

    /**
     * On a new game and on every save load: reset the state of the session before. The mod's cheats are off after a
     * load, and what the game saved is its own, so nothing tracked carries over.
     */
    void CheatsToolsFO4::onGameSessionLoaded()
    {
        _gamePanel.close();
        _sessionTracker.clear();
        areas::player::onSessionLoaded();
        areas::navigation::onSessionLoaded();
        areas::actors::onSessionLoaded();
        areas::world::onSessionLoaded();
        areas::world::onWeatherSessionLoaded();
        {
            std::scoped_lock lock(_savedMutex);
            _savedNames.clear();
        }
        // a run waiting for a save does not run in another game
        showFinished(_actionRegistry.dropPending());
    }

    /**
     * Every frame, from the game's main loop: the saves the game wrote end the run waiting for one of them, and a run
     * that waited too long fails, before the player is checked, as a save can come while the player is not loaded.
     */
    void CheatsToolsFO4::onFrameUpdate()
    {
        std::vector<std::string> saved;
        {
            std::scoped_lock lock(_savedMutex);
            saved.swap(_savedNames);
        }
        for (const auto& name : saved) {
            showFinished(_actionRegistry.onGameSaved(name));
        }
        showFinished(_actionRegistry.update());

        const auto player = RE::PlayerCharacter::GetSingleton();
        if (!player || !player->loadedData) {
            logger::sample(3000, "no player data - noop");
            return;
        }
        areas::player::onFrameUpdate();
        areas::world::onFrameUpdate();
        areas::world::onWeatherFrameUpdate();
        areas::actors::onFrameUpdate();
        _gamePanel.onFrameUpdate();
    }

    /**
     * F4SE's messages beyond the lifecycle: a save's name, kept for the next frame, as the registry is the game
     * thread's and the message comes on the thread that saved. Its data is the name, dataLen long, not null-terminated.
     */
    void CheatsToolsFO4::onF4SEMessage(const F4SE::MessagingInterface::Message& msg)
    {
        if (msg.type != F4SE::MessagingInterface::kPostSaveGame || !msg.data) {
            return;
        }
        std::scoped_lock lock(_savedMutex);
        _savedNames.emplace_back(static_cast<const char*>(msg.data), msg.dataLen);
    }

    /**
     * Shows each final result of a run that was pending as a run's, kept with its row and told by the help line.
     */
    void CheatsToolsFO4::showFinished(const std::vector<actions::FinishedRun>& finished)
    {
        for (const auto& run : finished) {
            logger::info("Pending run of {} ended: {}", run.actionId, run.result.message);
            _toolPanel.showResult(run.actionId, run.result);
        }
    }
}
