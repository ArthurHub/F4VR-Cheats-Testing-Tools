#pragma once

#include <nlohmann/json.hpp>

#include "actions/ActionRegistry.h"
#include "navigation/MarkerList.h"

namespace cheats_tools::areas::navigation
{
    // the moves, persistent: to a map marker (`marker`, its reference), a test cell (`cell`, its editor ID in the
    // table), and a cell or worldspace's position (`place`, `x`, `y`, `z`, `heading` in degrees)
    inline constexpr auto GO_MARKER = "navigation.goMarker";
    inline constexpr auto GO_TEST_CELL = "navigation.goTestCell";
    inline constexpr auto GO_POSITION = "navigation.goPosition";
    // the markers listed shown on the map, and with Enable for fast travel too, persistent: `worldspace` and `query`
    inline constexpr auto SHOW_MARKERS = "navigation.showMarkers";
    inline constexpr auto ENABLE_MARKERS = "navigation.enableMarkers";

    void registerNavigationActions(actions::ActionRegistry& registry);
    void setGameDataLoaded();
    cheats_tools::navigation::MarkerList* markerList();
    nlohmann::json readMarkers(const nlohmann::json& args);
    nlohmann::json readPosition();
}
