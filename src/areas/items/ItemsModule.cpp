#include "ItemsModule.h"

#include "BulkActions.h"
#include "Config.h"
#include "ItemActions.h"
#include "RemoveAll.h"

namespace cheats_tools::areas::items
{
    /**
     * Registers the area's actions.
     */
    ItemsModule::ItemsModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerItemActions(context.registry);
        registerBulkActions(context.registry, std::filesystem::path(BASE_MOD_PATH) / KITS_FILE);
        registerRemoveAction(context.registry);
    }

    /**
     * The items may be read from now on.
     */
    void ItemsModule::onGameDataLoaded()
    {
        setGameDataLoaded();
    }

    /**
     * Reads the items, so the search finds them.
     */
    void ItemsModule::onPanelOpened()
    {
        itemIndex();
    }
}
