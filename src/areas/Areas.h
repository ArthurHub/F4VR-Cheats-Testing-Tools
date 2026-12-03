#pragma once

#include <memory>
#include <vector>

#include "actions/ActionRegistry.h"
#include "actions/HeldSettings.h"
#include "actors/SpawnRegistry.h"
#include "ui/Pages.h"

namespace cheats_tools::areas
{
    /**
     * The views of the pages that have one, each left out with its page where it is null.
     */
    struct PanelViews
    {
        std::shared_ptr<ui::PageView> favorites;
        std::shared_ptr<ui::PageView> itemBrowser;
        std::shared_ptr<ui::PageView> bulkAdds;
        std::shared_ptr<ui::PageView> npcSpawn;
        std::shared_ptr<ui::PageView> console;
        std::shared_ptr<ui::PageView> perks;
        std::shared_ptr<ui::PageView> markers;
        std::shared_ptr<ui::PageView> bookmarks;
        std::shared_ptr<ui::PageView> testCells;
        std::shared_ptr<ui::PageView> weather;
    };

    void registerActions(actions::ActionRegistry& registry, actions::HeldSettings& settings, cheats_tools::actors::SpawnRegistry& spawns);
    std::vector<ui::Area> panelAreas(const PanelViews& views);
}
