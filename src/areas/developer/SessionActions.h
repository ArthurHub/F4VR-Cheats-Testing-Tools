#pragma once

#include "actions/ActionRegistry.h"

namespace cheat_tools_vr::areas::developer
{
    // the ids of Developer » Session's actions
    inline constexpr auto WHERE_AM_I = "developer.whereAmI";
    inline constexpr auto TEST_SWITCH = "developer.testSwitch";

    void registerSessionActions(actions::ActionRegistry& registry);
}
