#pragma once

#include "areas/AreaModule.h"

namespace cheats_tools::areas::player
{
    /**
     * Player: the cheats and values, and the perk chart, read once the game's data is loaded.
     */
    class PlayerModule : public AreaModule
    {
    public:
        explicit PlayerModule(const ModuleContext& context);
        void onGameDataLoaded() override;
        void onPanelOpened() override;
        void onSessionLoaded() override;
        void onFrameUpdate() override;
    };
}
