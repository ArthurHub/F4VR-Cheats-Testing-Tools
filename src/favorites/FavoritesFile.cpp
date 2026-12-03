#include "FavoritesFile.h"

#include <format>
#include <fstream>
#include <limits>
#include <optional>
#include <sstream>

#include <toml++/toml.hpp>

namespace
{
    using cheats_tools::actions::FormRef;
    using cheats_tools::actions::ParamValues;
    using cheats_tools::actions::Value;

    // the header the file is written with, so a hand edit knows what it is
    constexpr auto HEADER =
        "# Cheats and Tools FO4 VR: Favorites. Written by the mod on each change.\n"
        "# Each [[favorite]]: the action's id, its params (a form as { plugin, form: its form ID within the plugin }),\n"
        "# the name it is shown by, and when it was kept. Favorites shows them in the order they were kept.\n";

    /**
     * A TOML value as a parameter's: a boolean, a whole number that fits an int, a float, a string, or a form as a table
     * of a `plugin` and a `form` within it. Empty for anything else.
     */
    std::optional<Value> valueOf(const toml::node& node)
    {
        if (const auto b = node.value_exact<bool>()) {
            return Value(*b);
        }
        if (const auto i = node.value_exact<std::int64_t>()) {
            if (*i < (std::numeric_limits<int>::min)() || *i > (std::numeric_limits<int>::max)()) {
                return std::nullopt;
            }
            return Value(static_cast<int>(*i));
        }
        if (const auto f = node.value_exact<double>()) {
            return Value(static_cast<float>(*f));
        }
        if (const auto s = node.value_exact<std::string>()) {
            return Value(*s);
        }
        if (const auto table = node.as_table()) {
            const auto plugin = (*table)["plugin"].value<std::string>();
            const auto form = (*table)["form"].value<std::int64_t>();
            if (table->size() == 2 && plugin && !plugin->empty() && form && *form >= 0 && *form <= 0xFFFFFF) {
                return Value(FormRef{ .plugin = *plugin, .localId = static_cast<std::uint32_t>(*form) });
            }
        }
        return std::nullopt;
    }

    /**
     * A TOML table's entries as parameters, or the name of the first that is no parameter's value.
     */
    std::variant<ParamValues, std::string> paramsOf(const toml::table& table)
    {
        ParamValues params;
        for (const auto& [key, node] : table) {
            const auto value = valueOf(node);
            if (!value) {
                return std::string(key.str());
            }
            params.emplace(std::string(key.str()), *value);
        }
        return params;
    }
}

namespace cheats_tools::favorites
{
    /**
     * A run's parameters from a TOML inline table, as `paramsText` writes them and `favorites.add` takes them, or what
     * is wrong with it: not a table, or an entry that is no parameter's value.
     */
    std::variant<actions::ParamValues, std::string> parseParams(const std::string_view text)
    {
        toml::table table;
        try {
            table = toml::parse(std::format("params = {}", text.empty() ? "{}" : text));
        } catch (const toml::parse_error& e) {
            return std::format("not a TOML table: {}", e.description());
        }
        const auto params = table["params"].as_table();
        if (!params) {
            return std::string("not a TOML table");
        }
        auto read = paramsOf(*params);
        if (const auto key = std::get_if<std::string>(&read)) {
            return std::format("{} is not true or false, a number, a text or a form", *key);
        }
        return read;
    }

    /**
     * The favorites of a file's text: each `[[favorite]]` with an `action`, and optionally `params` (a table), `name`
     * and `kept`, in the file's order. One with no action or with a parameter that is no value is left out and counted.
     */
    FavoritesRead parseFavorites(const std::string_view text)
    {
        FavoritesRead read;
        toml::table table;
        try {
            table = toml::parse(text);
        } catch (const toml::parse_error& e) {
            read.error = std::format("line {}: {}", e.source().begin.line, e.description());
            return read;
        }
        const auto* entries = table["favorite"].as_array();
        if (!entries) {
            return read;
        }
        for (const auto& entry : *entries) {
            const auto* fields = entry.as_table();
            const auto action = fields ? (*fields)["action"].value<std::string>() : std::nullopt;
            if (!action || action->empty()) {
                ++read.skipped;
                continue;
            }
            ParamValues params;
            if (const auto& node = (*fields)["params"]; node) {
                const auto* paramsTable = node.as_table();
                auto parsed = paramsTable ? paramsOf(*paramsTable) : std::variant<ParamValues, std::string>(std::string());
                if (std::holds_alternative<std::string>(parsed)) {
                    ++read.skipped;
                    continue;
                }
                params = std::get<ParamValues>(std::move(parsed));
            }
            read.favorites.push_back(
                { .action = *action, .params = std::move(params), .name = (*fields)["name"].value_or(std::string()), .kept = (*fields)["kept"].value_or(std::string()) });
        }
        return read;
    }

    /**
     * The file's text for the favorites, in their order: the header, then a `[[favorite]]` each, its parameters an
     * inline table (`paramsText`).
     */
    std::string favoritesText(const std::vector<Favorite>& favorites)
    {
        std::string text = HEADER;
        for (const auto& favorite : favorites) {
            text += std::format("\n[[favorite]]\naction = {}\nparams = {}\nname = {}\nkept = {}\n",
                tomlString(favorite.action),
                paramsText(favorite.params),
                tomlString(favorite.name),
                tomlString(favorite.kept));
        }
        return text;
    }

    /**
     * Reads the favorites file: none, with no error, where it is missing, as before the first favorite.
     */
    FavoritesRead readFavorites(const std::filesystem::path& file)
    {
        std::error_code error;
        if (!std::filesystem::exists(file, error)) {
            return {};
        }
        std::ifstream stream(file, std::ios::binary);
        if (!stream) {
            return { .error = std::format("{} cannot be read", file.filename().string()) };
        }
        std::stringstream text;
        text << stream.rdbuf();
        return parseFavorites(text.str());
    }

    /**
     * Writes the favorites file whole: to a file beside it, renamed over it once written, so a write cut short leaves
     * the file as it was. Returns what went wrong, empty where it was written.
     */
    std::string writeFavorites(const std::filesystem::path& file, const std::vector<Favorite>& favorites)
    {
        std::error_code error;
        std::filesystem::create_directories(file.parent_path(), error);
        auto temporary = file;
        temporary += ".tmp";
        {
            std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
            stream << favoritesText(favorites);
            if (!stream.flush()) {
                return std::format("{} cannot be written", temporary.filename().string());
            }
        }
        std::filesystem::rename(temporary, file, error);
        if (error) {
            std::filesystem::remove(temporary, error);
            return std::format("{} cannot be replaced", file.filename().string());
        }
        return {};
    }
}
