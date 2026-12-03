#pragma once

#include <mutex>
#include <string>
#include <vector>

#include "Config.h"
#include "ModBase.h"
#include "actions/ActionRegistry.h"
#include "actions/SessionTracker.h"
#include "areas/AreaModule.h"
#include "areas/actors/NpcSpawnView.h"
#include "areas/developer/console/ConsoleView.h"
#include "areas/favorites/FavoriteActions.h"
#include "areas/favorites/FavoritesView.h"
#include "areas/items/BulkAddsView.h"
#include "areas/items/ItemBrowserView.h"
#include "areas/navigation/BookmarksView.h"
#include "areas/navigation/MapMarkersView.h"
#include "areas/navigation/TestCellsView.h"
#include "areas/player/PerksView.h"
#include "areas/world/WeatherView.h"
#include "game/GamePanel.h"
#include "tool/DevBenchTool.h"
#include "ui/FavoriteStars.h"
#include "ui/ToolPanel.h"

namespace cheats_tools
{
    class CheatsToolsFO4 : public ModBase
    {
    public:
        CheatsToolsFO4()
            : ModBase(settings())
        {}

        [[nodiscard]] actions::ActionRegistry& actionRegistry()
        {
            return _actionRegistry;
        }

        [[nodiscard]] actions::SessionTracker& sessionTracker()
        {
            return _sessionTracker;
        }

    protected:
        static Settings settings();

        virtual void onModLoaded(const F4SE::LoadInterface* f4SE) override;
        virtual void onGameLoaded() override;
        virtual void onGameSessionLoaded() override;
        virtual void onFrameUpdate() override;
        virtual void onF4SEMessage(const F4SE::MessagingInterface::Message& msg) override;

    private:
        void showFinished(const std::vector<actions::FinishedRun>& finished);

        // every operation of the mod, which the panel and devbench run; the tracker follows its runs, so it comes after
        actions::ActionRegistry _actionRegistry;
        actions::SessionTracker _sessionTracker{ _actionRegistry };

        // the rows' favorite stars over the favorites file, which follow every run of the favorites' actions
        ui::FavoriteStars _favoriteStars{ _actionRegistry, [] {
                                             return areas::favorites::readFavoritesFile();
                                         } };

        // the panel, game-free, and the host that puts it in the world
        ui::ToolPanel _toolPanel{ _actionRegistry, _sessionTracker };
        GamePanel _gamePanel{ _toolPanel };

        // the area modules, in the area list's order, made at the mod's load; the mod calls each one's hooks
        std::vector<std::unique_ptr<areas::AreaModule>> _modules;

        // Favorites' view, which keeps its folds while the panel is closed
        std::shared_ptr<areas::favorites::FavoritesView> _favoritesView;

        // Developer » Console's view, which keeps its output and history while the panel is closed
        std::shared_ptr<areas::developer::console::ConsoleView> _consoleView;

        // Items » Browser's view, which keeps its From, Type and amounts while the panel is closed
        std::shared_ptr<areas::items::ItemBrowserView> _itemBrowserView;

        // Items » Bulk adds' view, which keeps its amounts and plugin while the panel is closed
        std::shared_ptr<areas::items::BulkAddsView> _bulkAddsView;

        // Actors » Spawn's view, which keeps its From, Type, Spawn as and amounts while the panel is closed
        std::shared_ptr<areas::actors::NpcSpawnView> _npcSpawnView;

        // Player » Perks' view, which keeps its folds while the panel is closed
        std::shared_ptr<areas::player::PerksView> _perksView;
        std::shared_ptr<areas::navigation::MapMarkersView> _markersView;
        std::shared_ptr<areas::navigation::BookmarksView> _bookmarksView;
        std::shared_ptr<areas::navigation::TestCellsView> _testCellsView;
        std::shared_ptr<areas::world::WeatherView> _weatherView;

        // the mod's devbench actions, which run the same actions and drive the same panel
        tool::DevBenchTool _devBenchTool{ _actionRegistry, _sessionTracker, _toolPanel };

        // the names of the saves the game wrote since the last frame, handed to the registry on the game thread
        std::mutex _savedMutex;
        std::vector<std::string> _savedNames;
    };

    // The mod's one instance: constructing it sets f4cf::g_mod, which the F4SE exports call
    inline CheatsToolsFO4 g_cheatsToolsFO4;
}
