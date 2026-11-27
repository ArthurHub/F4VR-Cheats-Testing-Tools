#pragma once

#include "actions/ActionRegistry.h"

namespace cheat_tools_vr::areas::developer::console
{
    inline constexpr auto RUN_COMMAND = "developer.console";

    void registerConsoleActions(actions::ActionRegistry& registry);
}
