#pragma once

#include <memory>
#include <vector>

#include "actions/ActionRegistry.h"
#include "ui/Pages.h"

namespace cheat_tools_vr::areas
{
    void registerActions(actions::ActionRegistry& registry);
    std::vector<ui::Area> panelAreas(const std::shared_ptr<ui::PageView>& consoleView);
}
