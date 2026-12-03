#include "ItemKits.h"

#include <format>

#include <toml++/toml.hpp>

#include "Resources.h"
#include "core/common/CommonUtils.h"
#include "files/ModFiles.h"
#include "files/Toml.h"

namespace
{
    // the most of one item a kit adds
    constexpr std::int64_t MAX_KIT_COUNT = 1'000'000;
}

namespace cheats_tools::areas::items
{
    /**
     * The kits of a file's text: each `[[kit]]` with a `name` and its `items`, each an inline table of a `plugin`, a
     * `form` (the form ID within the plugin) and a `count` (1 where it is left out), in the file's order. An item with
     * no plugin, no form or a count out of 1 to MAX_KIT_COUNT is left out and counted, and so is a kit with no name or
     * no item left.
     */
    KitsRead parseKits(const std::string_view text)
    {
        KitsRead read;
        auto fileTable = files::parseToml(text);
        if (const auto error = std::get_if<std::string>(&fileTable)) {
            read.error = *error;
            return read;
        }
        auto& table = std::get<toml::table>(fileTable);
        const auto* entries = table["kit"].as_array();
        if (!entries) {
            return read;
        }
        for (const auto& entry : *entries) {
            const auto* kit = entry.as_table();
            ItemKit parsed;
            if (kit) {
                parsed.name = (*kit)["name"].value_or(std::string());
                if (const auto* items = (*kit)["items"].as_array()) {
                    for (const auto& item : *items) {
                        const auto* fields = item.as_table();
                        const auto plugin = fields ? (*fields)["plugin"].value<std::string>() : std::nullopt;
                        const auto form = fields ? (*fields)["form"].value<std::int64_t>() : std::nullopt;
                        const auto count = fields ? (*fields)["count"].value_or(std::int64_t{ 1 }) : std::int64_t{ 0 };
                        if (!plugin || plugin->empty() || !form || *form <= 0 || *form > 0xFFFFFF || count < 1 || count > MAX_KIT_COUNT) {
                            ++read.skipped;
                            continue;
                        }
                        parsed.items.push_back({ .plugin = *plugin, .localId = static_cast<std::uint32_t>(*form), .count = static_cast<int>(count) });
                    }
                }
            }
            if (parsed.name.empty() || parsed.items.empty()) {
                ++read.skipped;
                continue;
            }
            read.kits.push_back(std::move(parsed));
        }
        return read;
    }

    /**
     * Reads the kits file, writing the embedded defaults to it first where it is missing, as on the first run.
     */
    KitsRead readKits(const std::filesystem::path& file)
    {
        const auto read = files::readModFile(file, f4cf::common::getEmbeddedResourceAsStringIfExists(IDR_KITS));
        if (read.wroteDefaults) {
            logger::info("Wrote the default item kits to '{}'", file.string());
        }
        if (!read.error.empty()) {
            return { .error = read.error };
        }
        return parseKits(read.text);
    }
}
