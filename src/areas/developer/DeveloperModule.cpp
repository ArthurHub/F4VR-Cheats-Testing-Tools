#include "DeveloperModule.h"

#include "SessionActions.h"
#include "console/ConsoleActions.h"

namespace cheats_tools::areas::developer
{
    /**
     * Registers the area's actions.
     */
    DeveloperModule::DeveloperModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerSessionActions(context.registry, context.tracker);
        console::registerConsoleActions(context.registry);
    }
}
