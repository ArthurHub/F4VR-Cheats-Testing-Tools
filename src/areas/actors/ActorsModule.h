#pragma once

#include "areas/AreaModule.h"

namespace cheats_tools::areas::actors
{
    /**
     * Actors: Spawn and Remove, into the session tracker's spawns, and the NPC records, read once the game's data is loaded.
     */
    class ActorsModule : public AreaModule
    {
    public:
        explicit ActorsModule(const ModuleContext& context);
        void onGameDataLoaded() override;
        void onPanelOpened() override;
        void onSessionLoaded() override;
        void onFrameUpdate() override;
    };
}
