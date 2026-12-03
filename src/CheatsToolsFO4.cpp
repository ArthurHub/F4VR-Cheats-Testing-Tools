#include "CheatsToolsFO4.h"

#include "areas/Areas.h"
#include "areas/actors/ActorActions.h"
#include "areas/developer/console/GameConsole.h"
#include "areas/favorites/FavoriteActions.h"
#include "areas/items/ItemActions.h"
#include "areas/items/ItemScan.h"
#include "areas/items/RemoveAll.h"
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
        _modules = areas::makeModules({ .registry = _actionRegistry, .tracker = _sessionTracker, .panel = _toolPanel });
        ui::setFavoriteStars(&_favoriteStars);
        _toolPanel.setAreas(areas::panelAreas(_modules));
        // on the game thread, before the next frame: a row the config shows comes and goes with it
        g_config.subscribeForConfigChangedEvent("CheatsToolsFO4VR_areas", [this](const std::string&) {
            _toolPanel.setAreas(areas::panelAreas(_modules));
        });
        _gamePanel.registerQuickLaunch();
        // a move minimizes the panel, from its row or from anywhere else, so the player sees where Go took them
        _actionRegistry.addRunListener([this](const actions::Action& action, const actions::Params&, const actions::ActionResult& result) {
            if (result.isDone() && std::ranges::contains(areas::navigation::MOVES, action.id)) {
                _gamePanel.minimizeForMove();
            }
        });
        // what the search finds is read as the panel opens, so its search finds it from the first open on
        _gamePanel.setOpenListener([this] {
            for (const auto& module : _modules) {
                module->onPanelOpened();
            }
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
        for (const auto& module : _modules) {
            module->onGameDataLoaded();
        }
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
        for (const auto& module : _modules) {
            module->onSessionLoaded();
        }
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
        for (const auto& module : _modules) {
            module->onFrameUpdate();
        }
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
