#include "CommonNpcs.h"

#include <format>

#include <toml++/toml.hpp>

#include "Resources.h"
#include "core/common/CommonUtils.h"
#include "files/ModFiles.h"
#include "files/Toml.h"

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
        auto fileTable = files::parseToml(text);
        if (const auto error = std::get_if<std::string>(&fileTable)) {
            read.error = *error;
            return read;
        }
        auto& table = std::get<toml::table>(fileTable);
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
        const auto read = files::readModFile(file, f4cf::common::getEmbeddedResourceAsStringIfExists(IDR_COMMON_NPCS));
        if (read.wroteDefaults) {
            logger::info("Wrote the default Common NPCs to '{}'", file.string());
        }
        if (!read.error.empty()) {
            return { .error = read.error };
        }
        return parseCommonNpcs(read.text);
    }
}
