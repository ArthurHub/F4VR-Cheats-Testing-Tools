#pragma once

#include <format>
#include <string>
#include <string_view>

#include "Translations.h"

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheat_tools_vr::strings
{
    /**
     * Every text the panel shows, by its key, so translation files can be added without touching the pages. The texts
     * are in Mods Config FO4 VR's file format, the game's translation files: a `$` token, a tab and the text per line.
     * A key is the token without its `$` (`frontPage.title`). A missing key shows as its token, so it is seen.
     * Filled once at load and only read after, from any thread.
     */
    class Strings
    {
    public:
        void addFile(std::string_view bytes);

        [[nodiscard]] std::size_t size() const
        {
            return _translations.size();
        }

        [[nodiscard]] bool has(std::string_view key) const
        {
            return _translations.has(token(key));
        }

        [[nodiscard]] std::string get(std::string_view key) const
        {
            return _translations.translate(token(key));
        }

        /**
         * The text of the key with the arguments put in its `{}` (or `{0}`, `{1}` for a translation that orders them
         * otherwise). A text whose pattern does not fit the arguments shows as it is written.
         */
        template <typename... Args>
        [[nodiscard]] std::string format(const std::string_view key, const Args&... args) const
        {
            const auto text = get(key);
            try {
                return std::vformat(text, std::make_format_args(args...));
            } catch (const std::format_error&) {
                return text;
            }
        }

    private:
        static std::string token(const std::string_view key)
        {
            return "$" + std::string(key);
        }

        Translations _translations;
    };

    std::string decodeTextFile(std::string_view bytes);

    // The mod's texts, which the mod fills at load
    inline Strings g_strings;
}
