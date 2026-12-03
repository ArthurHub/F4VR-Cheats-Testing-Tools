#pragma once

#include <format>
#include <string>
#include <string_view>
#include <variant>

#include <toml++/toml.hpp>

namespace cheats_tools::files
{
    /**
     * A file's text as a TOML table, or where it is not TOML, what is wrong and on which line ("line 4: expected ...").
     */
    inline std::variant<toml::table, std::string> parseToml(const std::string_view text)
    {
        try {
            return toml::parse(text);
        } catch (const toml::parse_error& e) {
            return std::format("line {}: {}", e.source().begin.line, e.description());
        }
    }
}
