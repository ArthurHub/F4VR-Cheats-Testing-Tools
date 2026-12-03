#include "ActorsModule.h"

#include "ActorActions.h"
#include "CommonNpcs.h"
#include "Config.h"

namespace cheats_tools::areas::actors
{
    /**
     * Registers the area's actions.
     */
    ActorsModule::ActorsModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerActorActions(context.registry, std::filesystem::path(BASE_MOD_PATH) / COMMON_NPCS_FILE, context.tracker.spawns());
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
