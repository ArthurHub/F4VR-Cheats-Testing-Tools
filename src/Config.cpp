#include "Config.h"

namespace cheat_tools_vr
{
    /**
     * Reads the mod's own values from [CheatToolsVR]; the framework reads [Debug] itself. Runs on the file watcher's
     * thread, so it only reads values. The mod has no values of its own yet.
     */
    void Config::loadConfigInternal(const toml::table&)
    {}
}
