#pragma once

#include "areas/AreaModule.h"

namespace cheats_tools::areas::developer
{
    /**
     * Developer: the session's actions (Where am I, Save, Rerun, the test switch) and the console.
     */
    class DeveloperModule : public AreaModule
    {
    public:
        explicit DeveloperModule(const ModuleContext& context);
    };
}
