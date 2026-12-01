#pragma once

#include <array>
#include <string_view>

#include <nlohmann/json.hpp>

#include "actions/ActionRegistry.h"
#include "navigation/MarkerList.h"
#include "navigation/TestCells.h"

namespace cheats_tools::areas::navigation
{
    // the moves, persistent: to a map marker (`marker`, its reference), a test cell (`cell`, its editor ID in the
    // table), and a cell or worldspace's position (`place`, `x`, `y`, `z`, `heading` in degrees)
    inline constexpr auto GO_MARKER = "navigation.goMarker";
    inline constexpr auto GO_TEST_CELL = "navigation.goTestCell";
    inline constexpr auto GO_POSITION = "navigation.goPosition";
    // one marker (`marker`, its reference) shown on the map, and with Visit for fast travel too, persistent: a marker
    // row's Discover and Visit
    inline constexpr auto DISCOVER_MARKER = "navigation.discoverMarker";
    inline constexpr auto VISIT_MARKER = "navigation.visitMarker";
    // the markers listed shown on the map, and with Enable for fast travel too, persistent: `worldspace`, `filter` (all,
    // enabled, discovered, visited) and `query`
    inline constexpr auto SHOW_MARKERS = "navigation.showMarkers";
    inline constexpr auto ENABLE_MARKERS = "navigation.enableMarkers";

    // the actions that move the player, each of which minimizes the panel as it is done
    inline constexpr std::array<std::string_view, 3> MOVES{ GO_MARKER, GO_TEST_CELL, GO_POSITION };

    void registerNavigationActions(actions::ActionRegistry& registry);
    void setGameDataLoaded();
    void onSessionLoaded();
    bool testCellLoaded(const cheats_tools::navigation::TestCell& cell);
    cheats_tools::navigation::MarkerList* markerList();
    nlohmann::json readMarkers(const nlohmann::json& args);
    nlohmann::json readPosition();
}
