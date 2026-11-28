#include "ConsoleShortcuts.h"

#include <format>
#include <fstream>
#include <sstream>

#include <toml++/toml.hpp>

#include "Resources.h"
#include "common/CommonUtils.h"

namespace cheat_tools_vr::areas::developer::console
{
    /**
     * The shortcuts of a file's text: each `[[shortcut]]` with a `name` and its `commands`, an array of texts or a
     * single text, in the file's order. One without a name or a command is left out and counted.
     */
    ShortcutsRead parseShortcuts(const std::string_view text)
    {
        ShortcutsRead read;
        toml::table table;
        try {
            table = toml::parse(text);
        } catch (const toml::parse_error& e) {
            read.error = std::format("line {}: {}", e.source().begin.line, e.description());
            return read;
        }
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
        if (!std::filesystem::exists(file)) {
            if (const auto defaults = f4cf::common::getEmbeddedResourceAsStringIfExists(IDR_SHORTCUTS)) {
                std::error_code ignored;
                std::filesystem::create_directories(file.parent_path(), ignored);
                std::ofstream(file, std::ios::binary) << *defaults;
                logger::info("Wrote the default console shortcuts to '{}'", file.string());
            }
        }
        std::ifstream stream(file, std::ios::binary);
        if (!stream) {
            return { .error = std::format("{} cannot be read", file.string()) };
        }
        std::stringstream text;
        text << stream.rdbuf();
        return parseShortcuts(text.str());
    }
}
