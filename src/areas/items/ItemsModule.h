#pragma once

#include <memory>

#include "BulkAddsView.h"
#include "ItemBrowserView.h"
#include "areas/AreaModule.h"

namespace cheats_tools::areas::items
{
    /**
     * Items: the item actions, the bulk adds and Remove every item, the Browser's and Bulk adds' views, and the load
     * order's items, read once the game's data is loaded.
     */
    class ItemsModule : public AreaModule
    {
    public:
        explicit ItemsModule(const ModuleContext& context);
        ui::Area panelArea() const override;
        void addQueries(tool::DevBenchTool& tool) override;
        void onGameDataLoaded() override;
        void onPanelOpened() override;

    private:
        // the Browser's view, which keeps its From, Type and amounts while the panel is closed
        std::shared_ptr<ItemBrowserView> _browserView;

        // Bulk adds' view, which keeps its amounts and plugin while the panel is closed
        std::shared_ptr<BulkAddsView> _bulkAddsView;
    };
}
