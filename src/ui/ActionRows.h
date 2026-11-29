#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <imgui.h>

#include "HelpLine.h"
#include "actions/Action.h"
#include "imgui/controls/Controls.h"
#include "imgui/controls/Marks.h"
#include "imgui/controls/TextRange.h"
#include "search/Search.h"

namespace cheats_tools::ui
{
    namespace controls = f4cf::imgui::controls;

    std::vector<controls::TextRange> foundIn(const search::SearchQuery& query, std::string_view name);
    void drawMutedText(const std::string& text, float width);
    controls::Mark resultMark(actions::ResultStatus status, bool read);

    /**
     * The last result of a row a view draws itself, as the panel keeps an action row's: its mark after the row's name,
     * the info mark until it is read (the ray was on the row, then left it), and its text in the help line.
     */
    struct RowResult
    {
        std::optional<actions::ActionResult> result;
        bool pointed = false;
        bool read = false;

        void set(actions::ActionResult value);
        void follow(bool hovered);
        [[nodiscard]] controls::Mark mark() const;
        void tell(PointedRow& row) const;
    };

    /**
     * What an action row drew: whether the ray is on it, on its favorite star, the amount a press on its button runs
     * the action with, and whether its exact amount is typed, while its row is drawn wherever it is.
     */
    struct ActionRowDrawn
    {
        bool hovered = false;
        bool onStar = false;
        std::optional<int> pressed;
        bool typing = false;
    };

    /**
     * How an action row is drawn: its target key and name, its amount's stops (none for a plain button), the button's
     * text for an amount and its tone, whether it can run, whether a long press types an exact amount, the amber dot
     * while changed and the mark after its name, what of its name a search found, and whether its slot has the star.
     */
    struct ActionRowSpec
    {
        std::string_view key;
        std::string_view label;
        std::span<const int> stops;
        std::function<std::string(int amount)> buttonText;
        controls::Tone tone = controls::Tone::Normal;
        bool enabled = true;
        bool exactAmount = false;
        bool dot = false;
        controls::Mark mark = controls::Mark::None;
        std::span<const controls::TextRange> found = {};
        bool star = true;
    };

    ActionRowDrawn drawActionRow(const ImVec2& pos, const ActionRowSpec& spec, std::size_t& stop);
}
