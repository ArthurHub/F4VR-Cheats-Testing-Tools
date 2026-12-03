#include "ConsoleShortcuts.h"

#include <format>

#include <toml++/toml.hpp>

#include "Resources.h"
#include "core/common/CommonUtils.h"
#include "files/ModFiles.h"
#include "files/Toml.h"

namespace cheats_tools::areas::developer::console
{
    /**
     * The shortcuts of a file's text: each `[[shortcut]]` with a `name` and its `commands`, an array of texts or a
     * single text, in the file's order. One without a name or a command is left out and counted.
     */
    ShortcutsRead parseShortcuts(const std::string_view text)
    {
        ShortcutsRead read;
        auto fileTable = files::parseToml(text);
        if (const auto error = std::get_if<std::string>(&fileTable)) {
            read.error = *error;
            return read;
        }
        auto& table = std::get<toml::table>(fileTable);
        const auto* entries = table["shortcut"].as_array();
        if (!entries) {
            return read;
        }
        for (const auto& entry : *entries) {
            const auto* shortcut = entry.as_table();
            Shortcut parsed;
            if (shortcut) {
                parsed.name = (*shortcut)["name"].value_or(std::string());
                if (const auto* commands = (*shortcut)["commands"].as_array()) {
                    for (const auto& command : *commands) {
                        if (const auto value = command.value<std::string>(); value && !value->empty()) {
                            parsed.commands.push_back(*value);
                        }
                    }
                } else if (const auto command = (*shortcut)["commands"].value<std::string>(); command && !command->empty()) {
                    parsed.commands.push_back(*command);
                }
            }
            if (parsed.name.empty() || parsed.commands.empty()) {
                ++read.skipped;
                continue;
            }
            read.shortcuts.push_back(std::move(parsed));
        }
        return read;
    }

    /**
     * Reads the shortcut file, writing the embedded defaults to it first where it is missing, as on the first run.
     */
    ShortcutsRead readShortcuts(const std::filesystem::path& file)
    {
        const auto read = files::readModFile(file, f4cf::common::getEmbeddedResourceAsStringIfExists(IDR_SHORTCUTS));
        if (read.wroteDefaults) {
            logger::info("Wrote the default console shortcuts to '{}'", file.string());
        }
        if (!read.error.empty()) {
            return { .error = read.error };
        }
        return parseShortcuts(read.text);
    }
}
