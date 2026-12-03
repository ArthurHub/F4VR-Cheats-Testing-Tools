#include "PlayerModule.h"

#include "PerkActions.h"
#include "PlayerActions.h"

namespace cheats_tools::areas::player
{
    /**
     * Registers the area's actions.
     */
    PlayerModule::PlayerModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerPlayerActions(context.registry, context.tracker.settings());
        registerPerkActions(context.registry);
    }

    /**
     * The perk chart may be read from now on.
     */
    void PlayerModule::onGameDataLoaded()
    {
        setGameDataLoaded();
    }

    /**
     * Reads the perk chart, so the search finds its perks.
     */
    void PlayerModule::onPanelOpened()
    {
        perkChart();
    }

    /**
     * Every cheat is off, as a load starts without them.
     */
    void PlayerModule::onSessionLoaded()
    {
        player::onSessionLoaded();
    }

    /**
     * The cheats refilled each frame.
     */
    void PlayerModule::onFrameUpdate()
    {
        player::onFrameUpdate();
    }
}
