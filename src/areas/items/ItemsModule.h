#pragma once

#include "areas/AreaModule.h"

namespace cheats_tools::areas::items
{
    /**
     * Items: the item actions, the bulk adds and Remove every item, and the load order's items, read once the game's data is loaded.
     */
    class ItemsModule : public AreaModule
    {
    public:
        explicit ItemsModule(const ModuleContext& context);
        void onGameDataLoaded() override;
        void onPanelOpened() override;
    };
}
