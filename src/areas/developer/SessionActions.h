#pragma once

#include "actions/ActionRegistry.h"
#include "actions/SessionTracker.h"

namespace cheats_tools::areas::developer
{
    // the ids of Developer » Session's actions
    inline constexpr auto WHERE_AM_I = "developer.whereAmI";
    inline constexpr auto TEST_SWITCH = "developer.testSwitch";
    inline constexpr auto SAVE = "session.save";
    inline constexpr auto RERUN = actions::RERUN_ACTION;

    void registerSessionActions(actions::ActionRegistry& registry, const actions::SessionTracker& tracker);
    [[nodiscard]] bool isSurvival();
}
