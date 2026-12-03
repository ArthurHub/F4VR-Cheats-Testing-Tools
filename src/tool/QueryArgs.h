#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

namespace cheats_tools::tool
{
    // how many entries a query lists where its call gives no limit
    inline constexpr std::size_t DEFAULT_LIMIT = 50;

    std::string textArg(const nlohmann::json& args, std::string_view name, std::string_view fallback);
    bool flagArg(const nlohmann::json& args, std::string_view name);
    std::size_t limitArg(const nlohmann::json& args, std::size_t max);
}
