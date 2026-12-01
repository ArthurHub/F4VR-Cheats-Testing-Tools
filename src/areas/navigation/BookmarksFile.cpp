#include "BookmarksFile.h"

#include <cmath>
#include <format>
#include <fstream>
#include <sstream>

#include <toml++/toml.hpp>

using cheats_tools::navigation::Bookmark;
using cheats_tools::navigation::BookmarksRead;

namespace
{
    // the header the file is written with, so a hand edit knows what it is
    constexpr auto HEADER =
        "# Cheats and Tools FO4 VR: Navigation » Bookmarks. Written by the mod on each change.\n"
        "# Each [[bookmark]]: name, the place (plugin, form: the cell of an interior or the worldspace of an exterior,\n"
        "# its form ID within the plugin), its name when saved, the position, the heading in degrees, and when it was saved.\n";

    /**
     * A text as a TOML basic string: in quotes, with the quote, the backslash and the control characters escaped.
     */
    std::string tomlString(const std::string_view text)
    {
        std::string out = "\"";
        for (const char c : text) {
            switch (c) {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (static_cast<unsigned char>(c) < 0x20 || c == 0x7F) {
                    out += std::format("\\u{:04X}", static_cast<unsigned char>(c));
                } else {
                    out.push_back(c);
                }
                break;
            }
        }
        return out + "\"";
    }

    /**
     * A float as the file keeps it, with two decimals.
     */
    std::string decimal(const float value)
    {
        return std::format("{:.2f}", std::isfinite(value) ? value : 0.0f);
    }

    /**
     * A number of a table as a float, an integer read as one too.
     */
    std::optional<float> numberOf(const toml::table& table, const std::string_view key)
    {
        if (const auto value = table[key].value<double>()) {
            return static_cast<float>(*value);
        }
        return std::nullopt;
    }
}

namespace cheats_tools::areas::navigation
{
    /**
     * The bookmarks of a file's text: each `[[bookmark]]` with a `name`, a `plugin`, a `form` (its form ID within the
     * plugin), `x`, `y` and `z`, and optionally `place`, `heading` (0 where left out) and `saved`, in the file's order.
     * One missing what it needs, or with a name another one has, is left out and counted.
     */
    BookmarksRead parseBookmarks(const std::string_view text)
    {
        BookmarksRead read;
        toml::table table;
        try {
            table = toml::parse(text);
        } catch (const toml::parse_error& e) {
            read.error = std::format("line {}: {}", e.source().begin.line, e.description());
            return read;
        }
        const auto* entries = table["bookmark"].as_array();
        if (!entries) {
            return read;
        }
        for (const auto& entry : *entries) {
            const auto* fields = entry.as_table();
            const auto name = fields ? (*fields)["name"].value<std::string>() : std::nullopt;
            const auto plugin = fields ? (*fields)["plugin"].value<std::string>() : std::nullopt;
            const auto form = fields ? (*fields)["form"].value<std::int64_t>() : std::nullopt;
            const auto x = fields ? numberOf(*fields, "x") : std::nullopt;
            const auto y = fields ? numberOf(*fields, "y") : std::nullopt;
            const auto z = fields ? numberOf(*fields, "z") : std::nullopt;
            const auto clean = name ? cheats_tools::navigation::cleanBookmarkName(*name) : std::string();
            if (clean.empty() || !plugin || plugin->empty() || !form || *form < 0 || *form > 0xFFFFFF || !x || !y || !z ||
                cheats_tools::navigation::findBookmark(read.bookmarks, clean)) {
                ++read.skipped;
                continue;
            }
            read.bookmarks.push_back({ .name = clean,
                .plugin = *plugin,
                .localId = static_cast<std::uint32_t>(*form),
                .place = (*fields)["place"].value_or(std::string()),
                .x = *x,
                .y = *y,
                .z = *z,
                .heading = numberOf(*fields, "heading").value_or(0.0f),
                .saved = (*fields)["saved"].value_or(std::string()) });
        }
        return read;
    }

    /**
     * The file's text for the bookmarks, in their order: the header, then a `[[bookmark]]` each, its form in hex and
     * its numbers with two decimals.
     */
    std::string bookmarksText(const std::vector<Bookmark>& bookmarks)
    {
        std::string text = HEADER;
        for (const auto& bookmark : bookmarks) {
            text += std::format("\n[[bookmark]]\nname = {}\nplugin = {}\nform = 0x{:06X}\nplace = {}\nx = {}\ny = {}\nz = {}\nheading = {}\nsaved = {}\n",
                tomlString(bookmark.name),
                tomlString(bookmark.plugin),
                bookmark.localId,
                tomlString(bookmark.place),
                decimal(bookmark.x),
                decimal(bookmark.y),
                decimal(bookmark.z),
                decimal(bookmark.heading),
                tomlString(bookmark.saved));
        }
        return text;
    }

    /**
     * Reads the bookmarks file: none, with no error, where it is missing, as before the first bookmark.
     */
    BookmarksRead readBookmarks(const std::filesystem::path& file)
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
        return parseBookmarks(text.str());
    }

    /**
     * Writes the bookmarks file whole: to a file beside it, renamed over it once written, so a write cut short leaves
     * the file as it was. Returns what went wrong, empty where it was written.
     */
    std::string writeBookmarks(const std::filesystem::path& file, const std::vector<Bookmark>& bookmarks)
    {
        std::error_code error;
        std::filesystem::create_directories(file.parent_path(), error);
        auto temporary = file;
        temporary += ".tmp";
        {
            std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
            stream << bookmarksText(bookmarks);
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
