#pragma once

#include "actions/HeldSettings.h"

namespace cheats_tools::game
{
    RE::Setting* findSetting(const char* name);
    float floatSetting(const char* name);
    actions::SettingAccess settingAccess();
}
