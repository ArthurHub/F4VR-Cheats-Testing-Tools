#pragma once

#include <memory>
#include <vector>

#include "actions/ActionRegistry.h"
#include "ui/Pages.h"

namespace cheats_tools::areas
{
    /**
     * The views of the pages that have one, each left out with its page where it is null.
     */
    struct PanelViews
    {
        std::shared_ptr<ui::PageView> itemBrowser;
        std::shared_ptr<ui::PageView> bulkAdds;
        std::shared_ptr<ui::PageView> console;
    };

    void registerActions(actions::ActionRegistry& registry);
    std::vector<ui::Area> panelAreas(const PanelViews& views);
}
