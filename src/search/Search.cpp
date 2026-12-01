#include "Search.h"

#include <algorithm>
#include <optional>

// The matcher is Mods Config FO4 VR's (model/Search.cpp), copied as it is: a word of the query matches the start of a
// word of a name, with no regard to case or accent.

namespace
{
    using namespace cheats_tools::search;

    // the letter each character of Latin-1's upper half folds to, from U+00C0: `*` for a letter with no other,
    // which is only put in lower case, and `-` for the two signs that are no letter
    constexpr std::string_view LATIN_1 = "aaaaaa*ceeeeiiii*nooooo-ouuuuy**aaaaaa*ceeeeiiii*nooooo-ouuuuy*y";

    // the same of Latin Extended-A, from U+0100: a `*` there is a pair of an upper case and a lower case letter
    constexpr std::string_view LATIN_EXTENDED_A =
        "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiii**jjkkkllllllllllnnnnnnnnnoooooo**rrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
    static_assert(LATIN_1.size() == 0x40 && LATIN_EXTENDED_A.size() == 0x80);

    /**
     * The character of UTF-8 at a place of a text, and moves the place past it. A byte that starts no character,
     * and a character that is cut short, are U+FFFD, one byte each.
     */
    char32_t decode(const std::string_view text, std::size_t& place)
    {
        const auto lead = static_cast<unsigned char>(text[place++]);
        if (lead < 0x80) {
            return lead;
        }
        const int more = lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : -1;
        if (more < 0 || place + more > text.size()) {
            return U'�';
        }
        char32_t c = lead & (0x3F >> more);
        for (int i = 0; i < more; ++i) {
            const auto next = static_cast<unsigned char>(text[place]);
            if ((next & 0xC0) != 0x80) {
                return U'�';
            }
            c = (c << 6) | (next & 0x3F);
            ++place;
        }
        return c;
    }

    /**
     * Whether a character splits the words of a name: a space, a punctuation mark or a sign. Every other character
     * of a script is a letter.
     */
    bool isSeparator(const char32_t c)
    {
        if (c < 0x80) {
            return !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'));
        }
        return (c >= 0xA0 && c <= 0xBF) || c == 0xD7 || c == 0xF7 || (c >= 0x2000 && c <= 0x206F) || (c >= 0x3000 && c <= 0x303F) || (c >= 0xFF01 && c <= 0xFF0F) ||
               (c >= 0xFF1A && c <= 0xFF20) || (c >= 0xFF3B && c <= 0xFF40) || (c >= 0xFF5B && c <= 0xFF65);
    }

    /**
     * Whether a character is of a script that writes no space between its words: Chinese, Japanese and Korean.
     */
    bool isCjk(const char32_t c)
    {
        return (c >= 0x3040 && c <= 0x30FF) || (c >= 0x3400 && c <= 0x4DBF) || (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7AF) || (c >= 0xF900 && c <= 0xFAFF) ||
               (c >= 0xFF66 && c <= 0xFF9F);
    }

    /**
     * A character in lower case and without its accent, for Latin, Greek and Cyrillic: one character for one, so a
     * match in the folded name is a match of the same characters of the name. Any other character is as it is.
     */
    char32_t foldChar(const char32_t c)
    {
        if (c < 0x80) {
            return c >= 'A' && c <= 'Z' ? c + 0x20 : c;
        }
        if (c >= 0xC0 && c <= 0xFF) {
            const char letter = LATIN_1[c - 0xC0];
            if (letter == '-') {
                return c;
            }
            // ß is in the upper half and has no upper case
            return letter == '*' ? (c < 0xDF ? c + 0x20 : c) : static_cast<char32_t>(letter);
        }
        if (c >= 0x100 && c <= 0x17F) {
            const char letter = LATIN_EXTENDED_A[c - 0x100];
            return letter == '*' ? (c | 1) : static_cast<char32_t>(letter);
        }
        if (c >= 0x218 && c <= 0x21B) {
            // Romanian's s and t with a comma
            return c < 0x21A ? U's' : U't';
        }
        switch (c) {
        case 0x386:
        case 0x3AC:
            return 0x3B1;
        case 0x388:
        case 0x3AD:
            return 0x3B5;
        case 0x389:
        case 0x3AE:
            return 0x3B7;
        case 0x38A:
        case 0x3AA:
        case 0x3AF:
        case 0x390:
        case 0x3CA:
            return 0x3B9;
        case 0x38C:
        case 0x3CC:
            return 0x3BF;
        case 0x38E:
        case 0x3AB:
        case 0x3B0:
        case 0x3CB:
        case 0x3CD:
            return 0x3C5;
        case 0x38F:
        case 0x3CE:
            return 0x3C9;
        case 0x3C2:
            // the final sigma
            return 0x3C3;
        case 0x401:
        case 0x451:
            // Ё and ё are searched as Е
            return 0x435;
        default:
            break;
        }
        if (c >= 0x391 && c <= 0x3A9) {
            return c + 0x20;
        }
        if (c >= 0x410 && c <= 0x42F) {
            return c + 0x20;
        }
        if (c >= 0x400 && c <= 0x40F) {
            return c + 0x50;
        }
        return c;
    }

    /**
     * A name as the search matches it: its characters folded, each separator a space, with the byte of the name each
     * starts at and then the name's size. An accent that is a character of its own is left out, so it belongs to
     * the character before it.
     */
    struct Folded
    {
        std::u32string text;
        std::vector<std::size_t> bytes;
    };

    Folded fold(const std::string_view name)
    {
        Folded folded;
        std::size_t place = 0;
        while (place < name.size()) {
            const auto start = place;
            const char32_t c = decode(name, place);
            if (c >= 0x300 && c <= 0x36F) {
                continue;
            }
            folded.text.push_back(isSeparator(c) ? U' ' : foldChar(c));
            folded.bytes.push_back(start);
        }
        folded.bytes.push_back(name.size());
        return folded;
    }

    /**
     * Where a word of the query matches a name: at the start of a word of the name that it starts, or, for a word of
     * a script with no spaces, anywhere in the name. None where it does not.
     */
    std::optional<std::size_t> find(const std::u32string& text, const std::u32string& word)
    {
        if (std::ranges::any_of(word, isCjk)) {
            const auto at = text.find(word);
            return at == std::u32string::npos ? std::nullopt : std::optional(at);
        }
        for (std::size_t at = 0; at + word.size() <= text.size(); ++at) {
            if ((at == 0 || text[at - 1] == U' ') && text.compare(at, word.size(), word) == 0) {
                return at;
            }
        }
        return std::nullopt;
    }

    std::optional<std::size_t> find(const Folded& name, const std::u32string& word)
    {
        return find(name.text, word);
    }

    /**
     * Whether a name matches the query: every word of the query matches the name or a name it is under, as its area's
     * or its page's, and at least one matches the name itself.
     */
    bool matches(const SearchQuery& query, const Folded& name, const std::vector<Folded>& context)
    {
        bool inName = false;
        for (const auto& word : query.words()) {
            if (find(name, word)) {
                inName = true;
            } else if (std::ranges::none_of(context, [&word](const Folded& above) {
                           return find(above, word).has_value();
                       })) {
                return false;
            }
        }
        return inName;
    }

    /**
     * Searches the rows of a page, with its area's and its own name as their context: the rows that match, and the
     * entries of its view that match, or with none of them, every row of a page whose name matches. None for a page that
     * shows nothing.
     */
    std::optional<PageFound> searchPage(const SearchPage& page, const std::size_t place, const SearchQuery& query, const Folded& areaName, const bool all)
    {
        const auto name = fold(page.name);
        PageFound found{ .place = place, .viewCount = page.viewCount };
        if (!all) {
            const std::vector context{ areaName, name };
            for (const auto& row : page.rows) {
                if (matches(query, fold(row.name), context)) {
                    found.rows.push_back(row.place);
                }
            }
        }
        if (found.rows.empty() && found.viewCount == 0 && (all || matches(query, name, { areaName }))) {
            found.byName = true;
            for (const auto& row : page.rows) {
                found.rows.push_back(row.place);
            }
        }
        if (found.rows.empty() && found.viewCount == 0 && !found.byName) {
            return std::nullopt;
        }
        return found;
    }

    /**
     * Searches the pages of an area: the pages that show something, or with none of them, every page of an area whose
     * name matches. None for an area that shows nothing.
     */
    std::optional<AreaFound> searchArea(const SearchArea& area, const std::size_t place, const SearchQuery& query)
    {
        const auto name = fold(area.name);
        AreaFound found{ .place = place };
        for (const bool all : { false, true }) {
            if (all && (!found.pages.empty() || !matches(query, name, {}))) {
                break;
            }
            for (std::size_t pagePlace = 0; pagePlace < area.pages.size(); ++pagePlace) {
                if (auto page = searchPage(area.pages[pagePlace], pagePlace, query, name, all)) {
                    found.count += page->count();
                    found.pages.push_back(std::move(*page));
                }
            }
        }
        if (found.pages.empty()) {
            return std::nullopt;
        }
        return found;
    }
}

namespace cheats_tools::search
{
    /**
     * The words of a query, folded as a name is, split at its spaces and its punctuation.
     */
    SearchQuery::SearchQuery(const std::string_view text)
        : _text(text)
    {
        const auto folded = fold(text);
        std::u32string word;
        for (const char32_t c : folded.text) {
            if (c != U' ') {
                word.push_back(c);
            } else if (!word.empty()) {
                _words.push_back(std::move(word));
                word.clear();
            }
        }
        if (!word.empty()) {
            _words.push_back(std::move(word));
        }
    }

    /**
     * A name folded once, as the search matches it, for a list searched again and again.
     */
    FoldedName::FoldedName(const std::string_view name)
        : _text(fold(name).text)
    {}

    /**
     * Whether every word of a query matches a folded name, each at the start of a word of it. False for an empty query.
     */
    bool matchesName(const SearchQuery& query, const FoldedName& name)
    {
        return !query.empty() && std::ranges::all_of(query.words(), [&name](const std::u32string& word) {
            return find(name.text(), word).has_value();
        });
    }

    /**
     * Where the words of a query match a name, as its bytes, in their order: each word at the start of the first
     * word of the name it starts, or where it is in the name for a word of Chinese, Japanese or Korean. A word that
     * matches only a name the row is under has no range in it.
     */
    std::vector<TextRange> matchRanges(const SearchQuery& query, const std::string_view name)
    {
        const auto folded = fold(name);
        std::vector<TextRange> ranges;
        for (const auto& word : query.words()) {
            if (const auto at = find(folded, word)) {
                ranges.push_back({ .begin = folded.bytes[*at], .end = folded.bytes[*at + word.size()] });
            }
        }
        std::ranges::sort(ranges, {}, &TextRange::begin);
        return ranges;
    }

    /**
     * An editor ID as words, for the search, which matches the start of a word: a space before an upper-case letter after
     * a lower-case one, before the last of a run of upper-case letters that a lower-case one follows, and between a
     * letter and a digit. "DebugRange" is "Debug Range", "QASmoke" "QA Smoke", "zUnusedCellar02" "z Unused Cellar 02".
     * ASCII, as editor IDs are.
     */
    std::string identifierWords(const std::string_view id)
    {
        const auto isUpper = [](const char c) {
            return c >= 'A' && c <= 'Z';
        };
        const auto isLower = [](const char c) {
            return c >= 'a' && c <= 'z';
        };
        const auto isDigit = [](const char c) {
            return c >= '0' && c <= '9';
        };
        std::string words;
        for (std::size_t at = 0; at < id.size(); ++at) {
            const char c = id[at];
            if (at > 0) {
                const char before = id[at - 1];
                const bool next = at + 1 < id.size() && isLower(id[at + 1]);
                const bool upperStarts = isUpper(c) && (isLower(before) || isDigit(before) || (isUpper(before) && next));
                const bool digitStarts = isDigit(c) && (isUpper(before) || isLower(before));
                const bool letterAfterDigit = (isUpper(c) || isLower(c)) && isDigit(before);
                if (upperStarts || digitStarts || letterAfterDigit) {
                    words += ' ';
                }
            }
            words += c;
        }
        return words;
    }

    /**
     * Where a query matched an editor ID by its words (identifierWords), as ranges of the editor ID's own bytes, which
     * the panel underlines in the editor ID it shows.
     */
    std::vector<TextRange> matchIdentifierRanges(const SearchQuery& query, const std::string_view id)
    {
        const auto words = identifierWords(id);
        // each byte of the words at its byte of the editor ID; a space put in at the byte after it
        std::vector<std::size_t> origin;
        std::size_t at = 0;
        for (const char c : words) {
            origin.push_back(at);
            if (at < id.size() && c == id[at]) {
                ++at;
            }
        }
        origin.push_back(id.size());
        auto ranges = matchRanges(query, words);
        for (auto& range : ranges) {
            range = { .begin = origin[range.begin], .end = origin[range.end] };
        }
        return ranges;
    }

    /**
     * What a query finds in the panel's areas: in each, the rows that match, with the names of their area and page as
     * context, the pages they are on, and a page or an area found by its name with all of it. Nothing for an empty query.
     */
    PanelFound searchAreas(const std::vector<SearchArea>& areas, const SearchQuery& query)
    {
        PanelFound found;
        if (query.empty()) {
            return found;
        }
        for (std::size_t place = 0; place < areas.size(); ++place) {
            if (auto area = searchArea(areas[place], place, query)) {
                found.count += area->count;
                found.areas.push_back(std::move(*area));
            }
        }
        return found;
    }

    /**
     * The area the search shows at a place of the panel's areas, or null for one it does not show.
     */
    const AreaFound* PanelFound::area(const std::size_t place) const
    {
        const auto it = std::ranges::find(areas, place, &AreaFound::place);
        return it != areas.end() ? &*it : nullptr;
    }

    /**
     * The page the search shows at a place of an area, or null for one it does not show.
     */
    const PageFound* PanelFound::page(const std::size_t areaPlace, const std::size_t pagePlace) const
    {
        const auto found = area(areaPlace);
        if (!found) {
            return nullptr;
        }
        const auto it = std::ranges::find(found->pages, pagePlace, &PageFound::place);
        return it != found->pages.end() ? &*it : nullptr;
    }
}
