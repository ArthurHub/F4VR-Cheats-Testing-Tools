#pragma once

#include <vector>

#include "actions/ActionRegistry.h"
#include "ui/Pages.h"

namespace cheat_tools_vr::areas
{
    void registerActions(actions::ActionRegistry& registry);
    std::vector<ui::Area> panelAreas();
}
