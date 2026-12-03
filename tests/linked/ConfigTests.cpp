#include <catch2/catch_test_macros.hpp>

#include "Config.h"

// The mod's config as it ships: data/config/CheatsToolsFO4VR.toml in VR and CheatsToolsFO4.toml on flat, embedded in
// this executable as in the mod's DLL.

TEST_CASE("Config: the shipped config loads with its values")
{
    cheats_tools::Config config;

    // the embedded default alone, with no file in the user's Documents read or written
    config.loadEmbeddedDefaultOnly();

#ifdef ENABLE_FALLOUT_VR
    // the shipped [Debug] section, read by the framework: a value that differs from the code's default, so it shows the
    // file was read; the mod's own values get checks here as they land
    CHECK(config.debug.drawHudPlacement == "center-top-left");

    // [Panel], as the shipped file has it
    CHECK(f4cf::common::fEqual(config.panelScale, 6.0f));
    CHECK(f4cf::common::fEqual(config.panelDistance, 160.0f));
    CHECK(config.backBinding.type == f4cf::input::ActivationType::Tap);
    CHECK(config.backBinding.button == vr::k_EButton_Grip);
    CHECK(config.moveBinding.type == f4cf::input::ActivationType::HoldDown);
    CHECK(config.recenterBinding.hand == f4cf::input::Hand::Offhand);
#else
    // [Panel], as the shipped file has it: the window at the middle of the screen, at the default text size
    CHECK(f4cf::common::fEqual(config.flatPanel.width, 0.6f));
    CHECK(f4cf::common::fEqual(config.flatPanel.height, 0.667f));
    CHECK(f4cf::common::fEqual(config.flatPanel.centerX, 0.5f));
    CHECK(f4cf::common::fEqual(config.flatPanel.centerY, 0.5f));
    CHECK(f4cf::common::fEqual(config.flatPanel.textSize, 1.0f));
#endif
    CHECK(config.panelChanged);

    // [Debug]: the test switch is hidden
    CHECK_FALSE(config.showTestSwitch);
}
