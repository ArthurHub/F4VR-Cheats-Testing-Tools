#pragma once

#include <nlohmann/json.hpp>

#include "actions/ActionRegistry.h"

namespace cheats_tools::areas::world
{
    // a weather of the load order set, persistent: `weather` (a form) and `blend`
    inline constexpr auto SET_WEATHER = "world.setWeather";
    // the weather held, temporary, with `on`
    inline constexpr auto HOLD_WEATHER = "world.holdWeather";

    void registerWeatherActions(actions::ActionRegistry& registry);
    void onWeatherFrameUpdate();
    void onWeatherSessionLoaded();
    nlohmann::json readWeathers(const nlohmann::json& args);
}
