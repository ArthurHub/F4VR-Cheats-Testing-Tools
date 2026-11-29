#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <imgui.h>

#include "actions/Action.h"
#include "items/ItemIndex.h"
#include "ui/PageView.h"

namespace cheat_tools_vr::areas::items
{
    /**
     * What the item browser asks of the game, which a test gives without one.
     */
    struct ItemBrowserHost
    {
        // the load order's items, read on the first call; null before the game's data is loaded
        std::function<const cheat_tools_vr::items::ItemIndex*()> index;
        // how many of an item, by its form ID, the player has
        std::function<int(std::uint32_t formId)> inventoryCount;
        // runs Add with an item and an amount, as a press does, and has its result told
        std::function<actions::ActionResult(const actions::FormRef& item, int count)> add;
        // runs Add each with the list's source, type and query by their ids and an amount, and has its result told
        std::function<actions::ActionResult(const std::string& source, const std::string& type, const std::string& query, int count)> addEach;
    };

    // the stops of an item's amount slider
    inline constexpr std::array<int, 10> AMOUNT_STOPS{ 1, 2, 5, 10, 25, 50, 100, 250, 500, 1000 };

    // the stops of Each of the n listed's amount slider
    inline constexpr std::array<int, 7> EACH_STOPS{ 1, 2, 5, 10, 25, 50, 100 };

    // the seconds a press is held on Add before it opens the keyboard for an exact amount
    inline constexpr float LONG_PRESS_SECONDS = 0.5f;

    /**
     * Items » Browser, as the design system's ItemBrowser: From, Type and Each of the n listed pinned above the list of
     * the items of that source and type, which the panel's search narrows. Each row is an item with its amount control,
     * a slider over round stops and its Add button; a long press on Add types an exact amount on the framework's
     * keyboard. Each of the n listed adds an amount of every item the list shows.
     */
    class ItemBrowserView : public ui::PageView
    {
    public:
        explicit ItemBrowserView(ItemBrowserHost host)
            : _host(std::move(host))
        {}

        std::optional<ui::PointedRow> draw(float width, float height) override;
        std::size_t search(const search::SearchQuery& query) override;
        void shown(bool searching) override;

        void setSource(std::size_t source);
        void setFilter(std::size_t filter);

        [[nodiscard]] std::size_t source() const
        {
            return _source;
        }

        [[nodiscard]] std::size_t filter() const
        {
            return _filter;
        }

        // the places of the items the list shows, as it last drew them
        [[nodiscard]] const std::vector<std::size_t>& shownItems() const
        {
            return _shown;
        }

    private:
        /**
         * A section of the list, which folds where the list has more than one: by type with Type All, by group with a
         * type chosen (Other for the items in none), or the chosen group alone. An item in two groups is in both.
         */
        struct Section
        {
            std::string key;
            std::string name;
            std::vector<std::size_t> items;
        };

        void refresh(const cheat_tools_vr::items::ItemIndex& index);
        void buildSections(const cheat_tools_vr::items::ItemIndex& index);
        std::set<std::string>& folds();
        std::optional<ui::PointedRow> drawFiltersHeading(const ImVec2& pos, float width);
        std::optional<ui::PointedRow> drawSectionHeading(std::size_t section, float width);
        std::optional<ui::PointedRow> drawChoice(const char* key, const ImVec2& pos, float width, std::size_t& chosen, const std::vector<std::size_t>& places,
            const std::vector<std::string>& names, const std::vector<std::string>& counts, const std::vector<std::string>& leads, std::optional<std::size_t> ruleAfter,
            const std::string& help);
        std::optional<ui::PointedRow> drawEach(const cheat_tools_vr::items::ItemIndex& index, const ImVec2& pos, float width);
        std::optional<ui::PointedRow> drawItems(const cheat_tools_vr::items::ItemIndex& index, const ImVec2& pos, float width, float height);
        std::optional<ui::PointedRow> drawItem(const cheat_tools_vr::items::ItemIndex& index, std::size_t section, std::size_t item);
        void add(const cheat_tools_vr::items::ItemIndex& index, std::size_t item, int count);
        void drawMuted(const std::string& text, float width) const;

        ItemBrowserHost _host;
        std::size_t _source = 0;
        std::size_t _filter = 0;
        search::SearchQuery _query;

        // the items of the source and the type that match the query, in name order, and the From and Type lists' texts,
        // taken again as one of those or the index changes
        std::vector<std::size_t> _shown;
        std::vector<std::string> _sourceNames;
        std::vector<std::string> _sourceCounts;
        std::vector<std::string> _sourceLeads;
        std::vector<std::size_t> _sourcePlaces;
        std::vector<std::string> _filterNames;
        std::vector<std::string> _filterCounts;
        std::vector<std::string> _filterLeads;
        // the places of the types and groups the Type list shows: those the source has items of, and the chosen one
        std::vector<std::size_t> _filterPlaces;
        const cheat_tools_vr::items::ItemIndex* _shownIndex = nullptr;
        std::uint32_t _shownRevision = 0;
        bool _stale = true;
        bool _scrollToTop = false;

        // each row's amount, by its place among the stops, kept for the session; a row not moved is at the first
        std::map<std::size_t, std::size_t> _amounts;

        // the press held on a row's Add, and whether its long press opened the keyboard, so letting go adds nothing
        std::optional<std::size_t> _pressedItem;
        bool _longPressed = false;

        // the list's sections, the keys of the folded ones, and whether the filters are folded, kept for the session;
        // and the sections folded while the query is typed, which start open
        std::vector<Section> _sections;
        std::set<std::string> _folded;
        std::set<std::string> _searchFolded;
        bool _filtersFolded = false;

        // the row whose exact amount is typed, by its section and item, and its text input
        std::optional<std::size_t> _typedSection;
        std::optional<std::size_t> _typedItem;
        ImGuiID _typedId = 0;

        // Each of the n listed's amount, by its place among its stops, and its last result, with its mark until read
        std::size_t _eachStop = 0;
        std::optional<actions::ActionResult> _eachResult;
        bool _eachPointed = false;
        bool _eachRead = false;

        // the last Add's row and result, its mark on the row until it is read: the ray was on the row, then left it
        std::optional<std::size_t> _resultItem;
        actions::ActionResult _result;
        bool _resultPointed = false;
        bool _resultRead = false;
    };
}
