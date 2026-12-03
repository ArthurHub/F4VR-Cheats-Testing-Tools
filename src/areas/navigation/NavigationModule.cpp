#include "NavigationModule.h"

#include "BookmarksFile.h"
#include "Config.h"
#include "NavigationActions.h"

namespace cheats_tools::areas::navigation
{
    /**
     * Registers the area's actions.
     */
    NavigationModule::NavigationModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerNavigationActions(context.registry, std::filesystem::path(BASE_MOD_PATH) / BOOKMARKS_FILE);
    }

    /**
     * The map markers may be read from now on.
     */
    void NavigationModule::onGameDataLoaded()
    {
        setGameDataLoaded();
    }

    /**
     * Reads the map markers, so the search finds them.
     */
    void NavigationModule::onPanelOpened()
    {
        markerList();
    }

    /**
     * The map markers are read again on the next ask, as their flags are the save's.
     */
    void NavigationModule::onSessionLoaded()
    {
        navigation::onSessionLoaded();
    }
}
