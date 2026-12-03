#pragma once

#include <memory>
#include <vector>

#include "AreaModule.h"
#include "ui/Pages.h"

namespace cheats_tools::areas
{
    std::vector<std::unique_ptr<AreaModule>> makeModules(const ModuleContext& context);
    std::vector<ui::Area> panelAreas(const std::vector<std::unique_ptr<AreaModule>>& modules);
}
