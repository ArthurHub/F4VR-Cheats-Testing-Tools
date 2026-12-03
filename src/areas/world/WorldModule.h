#pragma once

#include "areas/AreaModule.h"

namespace cheats_tools::areas::world
{
    /**
     * World: the date and time, the weather and the difficulty, and the weathers, read once the game's data is loaded.
     */
    class WorldModule : public AreaModule
    {
    public:
        explicit WorldModule(const ModuleContext& context);
        void onGameDataLoaded() override;
        void onPanelOpened() override;
        void onSessionLoaded() override;
        void onFrameUpdate() override;
    };
}
