#pragma once

#include "actions/ActionRegistry.h"

namespace cheats_tools::areas::developer::console
{
    inline constexpr auto RUN_COMMAND = "developer.console";

    void registerConsoleActions(actions::ActionRegistry& registry);
}
