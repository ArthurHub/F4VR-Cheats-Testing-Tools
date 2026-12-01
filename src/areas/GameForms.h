#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <utility>

#include "actions/Action.h"

namespace cheats_tools::areas
{
    std::optional<std::pair<std::string, std::uint32_t>> pluginOf(RE::TESForm& form);
    std::unordered_map<std::string, std::size_t> pluginRanks(RE::TESDataHandler& dataHandler);
    RE::TESFile* fileOf(const std::string& plugin);
    RE::TESForm* formOf(const actions::FormRef& ref);
}
