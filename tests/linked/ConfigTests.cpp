#include <catch2/catch_test_macros.hpp>

#include "Config.h"

// The mod's config as it ships: data/config/CheatToolsVR.toml, embedded in this executable as in the mod's DLL.

TEST_CASE("Config: the shipped config loads with its values")
{
    cheat_tools_vr::Config config;

    // the embedded default alone, with no file in the user's Documents read or written
    config.loadEmbeddedDefaultOnly();

    // the shipped [Debug] section, read by the framework: a value that differs from the code's default, so it shows the
    // file was read; the mod's own values get checks here as they land
    CHECK(config.debug.drawHudPlacement == "center-top-left");
}
