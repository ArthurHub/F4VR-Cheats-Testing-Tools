#include "WorldModule.h"

#include "DifficultyActions.h"
#include "WeatherActions.h"
#include "WorldActions.h"

namespace cheats_tools::areas::world
{
    /**
     * Registers the area's actions.
     */
    WorldModule::WorldModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerWorldActions(context.registry);
        registerWeatherActions(context.registry);
        registerDifficultyActions(context.registry, context.tracker.settings());
    }

    /**
     * The weathers may be read from now on.
     */
    void WorldModule::onGameDataLoaded()
    {
        setWeatherDataLoaded();
    }

    /**
     * Reads the weathers, so the search finds them.
     */
    void WorldModule::onPanelOpened()
    {
        weatherList();
    }

    /**
     * Freeze and Hold the weather are off after a load.
     */
    void WorldModule::onSessionLoaded()
    {
        world::onSessionLoaded();
        onWeatherSessionLoaded();
    }

    /**
     * The frozen time written back, and the held weather forced back where the climate changed it.
     */
    void WorldModule::onFrameUpdate()
    {
        world::onFrameUpdate();
        onWeatherFrameUpdate();
    }
}
