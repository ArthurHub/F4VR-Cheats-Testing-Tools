#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::search
{
    /**
     * A range of the bytes of a name: where a word of a query matched it, which the panel underlines.
     */
    struct TextRange
    {
        std::size_t begin = 0;
        std::size_t end = 0;

        bool operator==(const TextRange&) const = default;
    };

    /**
     * What the player typed in the search field, as the words it is matched by: folded to lower case without accents,
     * and split at spaces and punctuation. A query with no word finds nothing.
     */
    class SearchQuery
    {
    public:
        SearchQuery() = default;
        explicit SearchQuery(std::string_view text);

        [[nodiscard]] bool empty() const
        {
            return _words.empty();
        }

        [[nodiscard]] const std::vector<std::u32string>& words() const
        {
            return _words;
        }

        // the text as it was typed
        [[nodiscard]] const std::string& text() const
        {
            return _text;
        }

    private:
        std::vector<std::u32string> _words;
        std::string _text;
    };

    /**
     * A name as the search matches it, folded once, so a long list (the items) is not folded again for each query.
     */
    class FoldedName
    {
    public:
        FoldedName() = default;
        explicit FoldedName(std::string_view name);

        [[nodiscard]] const std::u32string& text() const
        {
            return _text;
        }

    private:
        std::u32string _text;
    };

    /**
     * The names the search matches, as the panel shows them: each area with its pages, each page with the rows it
     * shows, by their places among the page's rows.
     */
    struct SearchRow
    {
        std::size_t place = 0;
        std::string name;
    };

    struct SearchPage
    {
        std::string name;
        std::vector<SearchRow> rows;

        // how many entries of the page's view match the query, as the item browser's items
        std::size_t viewCount = 0;
    };

    struct SearchArea
    {
        std::string name;
        std::vector<SearchPage> pages;
    };

    /**
     * A page the search shows, by its place in its area, with the places of the rows it shows: the ones that match, or
     * every one for a page found by its name or its area's; and how many entries of its view match.
     */
    struct PageFound
    {
        std::size_t place = 0;
        std::vector<std::size_t> rows;
        bool byName = false;
        std::size_t viewCount = 0;

        [[nodiscard]] std::size_t count() const
        {
            return rows.size() + viewCount;
        }
    };

    /**
     * An area the search shows, by its place, with the pages it shows in their order.
     */
    struct AreaFound
    {
        std::size_t place = 0;
        std::vector<PageFound> pages;

        // how many rows it shows, of every page
        std::size_t count = 0;
    };

    /**
     * What a query found in the panel: the areas it shows, in their order, and how many rows of all of them.
     */
    struct PanelFound
    {
        std::vector<AreaFound> areas;
        std::size_t count = 0;

        [[nodiscard]] const AreaFound* area(std::size_t place) const;
        [[nodiscard]] const PageFound* page(std::size_t area, std::size_t page) const;
    };

    bool matchesName(const SearchQuery& query, const FoldedName& name);
    std::vector<TextRange> matchRanges(const SearchQuery& query, std::string_view name);
    std::string identifierWords(std::string_view id);
    std::vector<TextRange> matchIdentifierRanges(const SearchQuery& query, std::string_view id);
    PanelFound searchAreas(const std::vector<SearchArea>& areas, const SearchQuery& query);
}
