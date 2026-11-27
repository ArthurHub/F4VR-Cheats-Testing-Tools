#include "Strings.h"

#include <cstdint>

namespace cheat_tools_vr::strings
{
    namespace
    {
        /**
         * Appends a code point as UTF-8.
         */
        void appendUtf8(std::string& out, const std::uint32_t cp)
        {
            if (cp < 0x80) {
                out += static_cast<char>(cp);
            } else if (cp < 0x800) {
                out += static_cast<char>(0xC0 | (cp >> 6));
                out += static_cast<char>(0x80 | (cp & 0x3F));
            } else if (cp < 0x10000) {
                out += static_cast<char>(0xE0 | (cp >> 12));
                out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (cp & 0x3F));
            } else {
                out += static_cast<char>(0xF0 | (cp >> 18));
                out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
                out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (cp & 0x3F));
            }
        }

        /**
         * UTF-16 LE bytes as UTF-8. A lone surrogate becomes U+FFFD, and an odd last byte is dropped.
         */
        std::string utf16LeToUtf8(const std::string_view bytes)
        {
            std::string out;
            out.reserve(bytes.size());
            const auto unitAt = [&](const std::size_t i) {
                return static_cast<std::uint16_t>(static_cast<std::uint8_t>(bytes[i]) | (static_cast<std::uint8_t>(bytes[i + 1]) << 8));
            };
            for (std::size_t i = 0; i + 1 < bytes.size(); i += 2) {
                const std::uint32_t unit = unitAt(i);
                if (unit >= 0xD800 && unit <= 0xDBFF && i + 3 < bytes.size()) {
                    const std::uint32_t low = unitAt(i + 2);
                    if (low >= 0xDC00 && low <= 0xDFFF) {
                        appendUtf8(out, 0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00));
                        i += 2;
                        continue;
                    }
                }
                appendUtf8(out, unit >= 0xD800 && unit <= 0xDFFF ? 0xFFFD : unit);
            }
            return out;
        }
    }

    /**
     * A text file's bytes as UTF-8: UTF-16 LE after its BOM, as the game's translation files are, or UTF-8 with or
     * without its BOM, as the mod's embedded English is kept for a readable diff.
     */
    std::string decodeTextFile(const std::string_view bytes)
    {
        if (bytes.starts_with("\xFF\xFE")) {
            return utf16LeToUtf8(bytes.substr(2));
        }
        if (bytes.starts_with("\xEF\xBB\xBF")) {
            return std::string(bytes.substr(3));
        }
        return std::string(bytes);
    }

    /**
     * Adds the texts of a translation file: each line a `$` token, a tab and the text. A line that is not one, as an
     * empty line, is skipped, and the first text of a token is kept.
     */
    void Strings::addFile(const std::string_view bytes)
    {
        const auto text = decodeTextFile(bytes);
        std::string_view rest = text;
        while (!rest.empty()) {
            const auto end = rest.find('\n');
            auto line = rest.substr(0, end);
            rest = end == std::string_view::npos ? std::string_view{} : rest.substr(end + 1);
            if (line.ends_with('\r')) {
                line.remove_suffix(1);
            }
            const auto tab = line.find('\t');
            if (!line.starts_with('$') || tab == std::string_view::npos || tab == 1) {
                continue;
            }
            _translations.add(std::string(line.substr(0, tab)), std::string(line.substr(tab + 1)));
        }
    }
}
