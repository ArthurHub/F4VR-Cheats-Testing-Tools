#pragma once

#include "areas/AreaModule.h"

namespace cheats_tools::areas::navigation
{
    /**
     * Navigation: the moves, the map markers' flags and the bookmarks, and the map markers, read once the game's data is loaded.
     */
    class NavigationModule : public AreaModule
    {
    public:
        explicit NavigationModule(const ModuleContext& context);
        void onGameDataLoaded() override;
        void onPanelOpened() override;
        void onSessionLoaded() override;
    };
}
