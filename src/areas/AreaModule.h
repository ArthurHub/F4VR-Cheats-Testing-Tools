#pragma once

#include <memory>
#include <vector>

#include "actions/ActionRegistry.h"
#include "actions/SessionTracker.h"
#include "ui/ToolPanel.h"

namespace cheats_tools::areas
{
    /**
     * What the mod gives each area module: the registry its actions go into, the session tracker that holds the game
     * settings they change and the spawns, and the panel, which tells a run's result.
     */
    struct ModuleContext
    {
        actions::ActionRegistry& registry;
        actions::SessionTracker& tracker;
        ui::ToolPanel& panel;
    };

    /**
     * An area module: one area of the panel, everything it brings to the mod. Constructed once at the mod's load, it
     * registers its actions; the mod calls its hooks for every module in the area list's order, so the mod class knows
     * no area by name. A hook a module does not need does nothing.
     */
    class AreaModule
    {
    public:
        explicit AreaModule(const ModuleContext& context)
            : _context(context)
        {}

        virtual ~AreaModule() = default;

        AreaModule(const AreaModule&) = delete;
        AreaModule& operator=(const AreaModule&) = delete;

        // once, when the game's data is loaded: what reads the load order may read it from then on
        virtual void onGameDataLoaded()
        {}

        // the panel opens: what the search finds is read now, so it finds it from the first open on
        virtual void onPanelOpened()
        {}

        // a new game or a save loaded: what the session before held is let go
        virtual void onSessionLoaded()
        {}

        // every frame while the player is loaded
        virtual void onFrameUpdate()
        {}

    protected:
        ModuleContext _context;
    };

    std::vector<std::unique_ptr<AreaModule>> makeModules(const ModuleContext& context);
}
