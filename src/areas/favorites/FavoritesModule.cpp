#include "FavoritesModule.h"

#include "Config.h"
#include "FavoriteActions.h"
#include "favorites/FavoritesFile.h"

namespace cheats_tools::areas::favorites
{
    /**
     * Registers the area's actions.
     */
    FavoritesModule::FavoritesModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerFavoriteActions(context.registry, std::filesystem::path(BASE_MOD_PATH) / cheats_tools::favorites::FAVORITES_FILE);
        setFormCheck(context.registry);
    }
}
