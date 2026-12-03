#include "Config.h"

namespace
{
    const char* PANEL_SECTION = "Panel";

    // the shipped Back, move and recenter, Mods Config FO4 VR's: a tap of the grip is Back, and a hold of it longer than
    // a tap moves the panel
    constexpr input::InputBinding BACK_BINDING{ .hand = input::Hand::Any, .type = input::ActivationType::Tap, .button = vr::k_EButton_Grip };
    constexpr input::InputBinding MOVE_BINDING{ .hand = input::Hand::Any, .type = input::ActivationType::HoldDown, .button = vr::k_EButton_Grip, .duration = 0.3f };
    constexpr input::InputBinding RECENTER_BINDING{ .hand = input::Hand::Offhand, .type = input::ActivationType::LongPress, .button = vr::k_EButton_SteamVR_Touchpad };
}

namespace cheats_tools
{
    /**
     * Reads the mod's own values; the framework reads [Debug] itself. Runs on the file watcher's thread, so it only reads
     * values, and tells the panel to take them on the game thread.
     */
    void Config::loadConfigInternal(const toml::table& config)
    {
        // a panel too small to read or too near to point at is kept at a size and a distance that works
        const auto panel = config[PANEL_SECTION];
        panelScale = (std::max)(panel["fScale"].value_or(6.0f), 1.0f);
        panelDistance = (std::max)(panel["fDistance"].value_or(160.0f), 20.0f);
        backBinding = getInputBindingValue(config, PANEL_SECTION, "kBackBinding", BACK_BINDING);
        moveBinding = getInputBindingValue(config, PANEL_SECTION, "kMoveBinding", MOVE_BINDING);
        recenterBinding = getInputBindingValue(config, PANEL_SECTION, "kRecenterBinding", RECENTER_BINDING);

        consoleInSurvival = config["Console"]["bConsoleInSurvival"].value_or(false);

        specialCapAt11 = config["Player"]["bSpecialCapAt11"].value_or(true);

        magazinesWithWeapon = (std::max)(config["Items"]["iMagazinesWithWeapon"].value_or(5), 0);
        collapseSameNames = config["Items"]["bCollapseSameNames"].value_or(true);
        hideDataItems = config["Items"]["bHideDataItems"].value_or(true);
        hideSortingTags = config["Items"]["bHideSortingTags"].value_or(true);
        obtainableOnly = config["Items"]["bObtainableOnly"].value_or(true);
        oneNpcOfEachName = config["Actors"]["bOneNpcOfEachName"].value_or(true);

        showTestSwitch = config["Debug"]["bShowTestSwitch"].value_or(false);

        // last, so the panel takes the values when all of them are read
        panelChanged = true;
    }
}
