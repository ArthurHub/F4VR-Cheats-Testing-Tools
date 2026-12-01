#include "CommonNpcs.h"

#include <format>
#include <fstream>
#include <sstream>

#include <toml++/toml.hpp>

#include "Resources.h"
#include "common/CommonUtils.h"

namespace cheats_tools::areas::actors
{
    /**
     * The groups of a file's text: each `[[group]]` with a `name` and its `npcs`, each an inline table of a `plugin`
     * and a `form` (the form ID within the plugin), in the file's order. An NPC with no plugin or no form is left out
     * and counted, and so is a group with no name or no NPC left.
     */
    CommonNpcsRead parseCommonNpcs(const std::string_view text)
    {
        CommonNpcsRead read;
        toml::table table;
        try {
            table = toml::parse(text);
        } catch (const toml::parse_error& e) {
            read.error = std::format("line {}: {}", e.source().begin.line, e.description());
            return read;
        }
        const auto* entries = table["group"].as_array();
        if (!entries) {
            return read;
        }
        for (const auto& entry : *entries) {
            const auto* group = entry.as_table();
            cheats_tools::actors::CommonGroupDef parsed;
            if (group) {
                parsed.name = (*group)["name"].value_or(std::string());
                if (const auto* npcs = (*group)["npcs"].as_array()) {
                    for (const auto& npc : *npcs) {
                        const auto* fields = npc.as_table();
                        const auto plugin = fields ? (*fields)["plugin"].value<std::string>() : std::nullopt;
                        const auto form = fields ? (*fields)["form"].value<std::int64_t>() : std::nullopt;
                        if (!plugin || plugin->empty() || !form || *form <= 0 || *form > 0xFFFFFF) {
                            ++read.skipped;
                            continue;
                        }
                        parsed.npcs.push_back({ .plugin = *plugin, .localId = static_cast<std::uint32_t>(*form) });
                    }
                }
            }
            if (parsed.name.empty() || parsed.npcs.empty()) {
                ++read.skipped;
                continue;
            }
            read.groups.push_back(std::move(parsed));
        }
        return read;
    }

    /**
     * Reads the Common NPCs file, writing the embedded defaults to it first where it is missing, as on the first run.
     */
    CommonNpcsRead readCommonNpcs(const std::filesystem::path& file)
    {
        if (!std::filesystem::exists(file)) {
            if (const auto defaults = f4cf::common::getEmbeddedResourceAsStringIfExists(IDR_COMMON_NPCS)) {
                std::error_code ignored;
                std::filesystem::create_directories(file.parent_path(), ignored);
                std::ofstream(file, std::ios::binary) << *defaults;
                logger::info("Wrote the default Common NPCs to '{}'", file.string());
            }
        }
        std::ifstream stream(file, std::ios::binary);
        if (!stream) {
            return { .error = std::format("{} cannot be read", file.string()) };
        }
        std::stringstream text;
        text << stream.rdbuf();
        return parseCommonNpcs(text.str());
    }
}
