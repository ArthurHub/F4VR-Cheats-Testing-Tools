#include "ActorsModule.h"

#include "ActorActions.h"
#include "CommonNpcs.h"
#include "Config.h"

namespace cheats_tools::areas::actors
{
    /**
     * Registers the area's actions, and makes Spawn's view over the game.
     */
    ActorsModule::ActorsModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerActorActions(context.registry, std::filesystem::path(BASE_MOD_PATH) / COMMON_NPCS_FILE, context.tracker.spawns());
        _spawnView = std::make_shared<NpcSpawnView>(NpcSpawnHost{ .index = []() -> const cheats_tools::actors::NpcIndex* {
                                                                     return npcIndex();
                                                                 },
            .spawn =
                [this](const actions::FormRef& npc, const int count, const cheats_tools::actors::Disposition as) {
                    auto result = _context.registry.run(SPAWN, { { "npc", npc }, { "count", count }, { "as", std::string(cheats_tools::actors::dispositionId(as)) } });
                    _context.panel.showResult(SPAWN, result);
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
                    reloadCommonNpcs();
                } });
    }

    /**
     * Actors: Spawn, its view.
     */
    ui::Area ActorsModule::panelArea() const
    {
        return { .id = "actors", .pages = { { .id = "spawn", .view = _spawnView } } };
    }

    /**
     * The NPC records may be read from now on.
     */
    void ActorsModule::onGameDataLoaded()
    {
        setGameDataLoaded();
    }

    /**
     * Reads the NPC records, so the search finds them.
     */
    void ActorsModule::onPanelOpened()
    {
        npcIndex();
    }

    /**
     * The actors spawned before are the game's own now, so they are forgotten.
     */
    void ActorsModule::onSessionLoaded()
    {
        actors::onSessionLoaded();
    }

    /**
     * A foe starts combat with the player once its AI is up.
     */
    void ActorsModule::onFrameUpdate()
    {
        actors::onFrameUpdate();
    }
}
